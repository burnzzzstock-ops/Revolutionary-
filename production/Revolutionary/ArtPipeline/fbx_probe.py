"""Read only the mesh subset written by the Alder Brook Blender generator.

This deliberately rejects unrelated FBX layouts. Scene graph evaluation here assumes
flat root meshes, baked pivots, XYZ Euler rotations, and one render mesh per file.
"""
import math
import struct
import zlib


def insist(condition, message):
    if not condition:
        raise ValueError(message)


class Records:
    def __init__(self, data):
        insist(data.startswith(b"Kaydara FBX Binary  \0\x1a\0") and len(data) >= 27,
               "Expected binary FBX")
        self.data = data
        version, = struct.unpack_from("<I", data, 23)
        insist(7400 <= version < 8000, f"Unexpected FBX version {version}")
        self.header = struct.Struct("<IIIB" if version < 7500 else "<QQQB")
        self.root = (0, 0, 27, len(data))

    def children(self, parent, name):
        pos, end = parent[2:]
        while pos + self.header.size <= end:
            stop, count, size, length = self.header.unpack_from(self.data, pos)
            if stop == 0:
                break
            pos += self.header.size
            key = self.data[pos:pos + length]
            pos += length
            insist(pos + size <= stop <= end, "Malformed FBX node range")
            if key == name:
                yield (pos, count, pos + size, stop)
            pos = stop

    def one(self, parent, name):
        node = next(self.children(parent, name), None)
        insist(node, f"Missing FBX record {name!r}")
        return node

    def values(self, node):
        pos, count, end, _ = node
        vals = []
        for _ in range(count):
            kind = chr(self.data[pos])
            pos += 1
            if kind in "SR":
                size, = struct.unpack_from("<I", self.data, pos)
                pos += 4
                vals.append(self.data[pos:pos + size])
                pos += size
            elif kind in "difl":
                n, compressed, size = struct.unpack_from("<III", self.data, pos)
                pos += 12
                fmt = "<" + str(n) + ("q" if kind == "l" else kind)
                insist(n <= 4_000_000 and compressed in (0, 1) and pos + size <= end,
                       "Unsupported FBX array")
                chunk = self.data[pos:pos + size]
                if compressed:
                    inflater = zlib.decompressobj()
                    chunk = inflater.decompress(chunk, struct.calcsize(fmt) + 1)
                    insist(inflater.eof, "Truncated or oversized compressed FBX array")
                vals.append(struct.unpack(fmt, chunk))
                pos += size
            else:
                code = {"Y": "h", "C": "?", "I": "i", "F": "f", "D": "d", "L": "q"}.get(kind)
                insist(code, f"Unexpected FBX property type {kind}")
                vals.append(struct.unpack_from("<" + code, self.data, pos)[0])
                pos += struct.calcsize("<" + code)
            insist(pos <= end, "FBX property size mismatch")
        insist(pos == end, "Unexpected FBX property data")
        return vals

    def settings(self, node):
        fields = self.one(node, b"Properties70")
        return {v[0]: v[4:] for v in (self.values(p) for p in self.children(fields, b"P"))}

    def array(self, node, key):
        return self.values(self.one(node, key))[0]


def geometry_points(coords, props, meta):
    """Undo the FBX file axis convention and express points in Blender XYZ metres."""
    trans = props.get(b"Lcl Translation", [0, 0, 0])
    insist(all(abs(c) < 1e-6 for c in trans), f"Render mesh off its pivot {trans}")
    insist(not any(any(props.get(p, [])) for p in
                   [b"PreRotation", b"PostRotation", b"RotationPivot", b"RotationOrder",
                    b"GeometricTranslation", b"GeometricRotation"]), "Expected baked XYZ transform")
    scale = props.get(b"Lcl Scaling", [1, 1, 1])
    theta = [math.radians(x) for x in props.get(b"Lcl Rotation", [0, 0, 0])]
    c, s = [math.cos(x) for x in theta], [math.sin(x) for x in theta]
    axes = [meta[a + b"Axis"][0] for a in (b"Coord", b"Front", b"Up")]
    sign = [meta[a + b"AxisSign"][0] for a in (b"Coord", b"Front", b"Up")]
    sign[1] *= -1
    metres = meta[b"UnitScaleFactor"][0] / 100.0
    insist(sorted(axes) == [0, 1, 2] and all(abs(n) == 1 for n in sign)
           and metres > 0 and all(v > 0 for v in scale), "Bad FBX unit or axes")
    insist(len(coords) >= 9 and not len(coords) % 3 and all(map(math.isfinite, coords)),
           "Bad FBX vertex stream")
    for i in range(0, len(coords), 3):
        x, y, z = (coords[i + j] * scale[j] for j in range(3))
        y, z = y*c[0] - z*s[0], y*s[0] + z*c[0]
        x, z = x*c[1] + z*s[1], -x*s[1] + z*c[1]
        x, y = x*c[2] - y*s[2], x*s[2] + y*c[2]
        yield tuple((x, y, z)[axis] * sign[j] * metres for j, axis in enumerate(axes))


def geometry_bounds(coords, props, meta):
    low, high = [math.inf] * 3, [-math.inf] * 3
    for point in geometry_points(coords, props, meta):
        for j, value in enumerate(point):
            low[j], high[j] = min(low[j], value), max(high[j], value)
    return low, high


def inspect_file(path):
    f = Records(path.read_bytes())
    meta = f.settings(f.one(f.root, b"GlobalSettings"))
    objects = f.one(f.root, b"Objects")
    connections = f.one(f.root, b"Connections")
    links = {v[1]: v[2] for v in (f.values(n) for n in f.children(connections, b"C"))
             if v[0] == b"OO"}
    models = {}
    for node in f.children(objects, b"Model"):
        mid, name, kind = f.values(node)
        insist(kind == b"Mesh" and links.get(mid) == 0, "Only root mesh objects are supported")
        models[mid] = (name.split(b"\0")[0].decode(), node)
    materials = [f.values(m)[1].split(b"\0")[0].decode() for m in f.children(objects, b"Material")]
    render, hulls = [], []
    for geom in f.children(objects, b"Geometry"):
        mid = links[f.values(geom)[0]]
        name, node = models[mid]
        verts = f.array(geom, b"Vertices")
        if name.startswith("UCX_"):
            insist(len(verts) >= 12 and all(map(math.isfinite, verts)), f"{name} invalid hull")
            hulls.append(name)
            continue
        low, high = geometry_bounds(verts, f.settings(node), meta)
        uvs = f.array(f.one(geom, b"LayerElementUV"), b"UV")
        insist(len(uvs) >= 6 and all(math.isfinite(v) and -0.0001 <= v <= 1.0001 for v in uvs),
               f"{name} expected one atlas UV tile")
        indices = f.array(geom, b"PolygonVertexIndex")
        insist(all(0 <= (i if i >= 0 else ~i) < len(verts)//3 for i in indices),
               f"{name} bad polygon index")
        ntri = len(indices) - 2 * sum(i < 0 for i in indices)
        insist(ntri > 0, f"{name} empty polygon stream")
        render.append(dict(node=name, min_m=low, max_m=high, triangles=ntri))
    insist(len(render) == 1, f"Expected one render mesh, found {len(render)}")
    uid = render[0]["node"]
    insist(len(set(hulls)) == len(hulls) and all(h.startswith(f"UCX_{uid}_") for h in hulls),
           f"UCX names must match {uid}")
    return dict(**render[0], collision=sorted(hulls), materials=materials)


