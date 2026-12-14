"""Read-only ALDER6/MILL 2 checks against actual native-generated fixtures."""
import argparse
import hashlib
from pathlib import Path
import struct
import tempfile
import zlib

from validate import NativeValidationRequired, validate

checks = 0


def check(value, reason="assertion"):
    global checks
    assert value, reason
    checks += 1


def pack(body, generation=1):
    header = struct.pack("<4sIQI", b"RVSL", 1, generation, len(body))
    return header + struct.pack("<I", zlib.crc32(header + body)) + body


def inner_offset(body):
    first = body.index(b"\n")
    if body.startswith(b"ALDER1 "):
        return first + 1
    second = body.index(b"\n", first + 1)
    if body.startswith((b"ALDER4 ", b"ALDER5 ")):
        return second + 1
    if body.startswith((b"ALDER2 ", b"ALDER3 ", b"ALDER6 ")):
        return second + 1 + int(body[first + 1:second].split()[0])
    raise AssertionError("Unknown wrapper in native fixture")


def change_layer(raw, prefix, change):
    """Alter one known layer while repairing every containing RVSL checksum."""
    generation = struct.unpack_from("<Q", raw, 8)[0]
    body = raw[24:]
    if body.startswith(prefix):
        changed = change(body)
        check(changed != body, "Mutation must change real bytes")
        return pack(changed, generation)
    check(body.startswith(b"ALDER"), "Requested nested layer exists")
    offset = inner_offset(body)
    return pack(body[:offset] + change_layer(body[offset:], prefix, change), generation)


def orders_parts(body):
    tag, size, payload = body.split(b"\n", 2)
    count = int(size)
    return tag, payload[:count], payload[count:]


def change_ledger(body, change):
    tag, ledger, nested = orders_parts(body)
    tokens = ledger.split()
    change(tokens)
    ledger = b" ".join(tokens)
    return tag + b"\n" + str(len(ledger)).encode() + b"\n" + ledger + nested


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native", type=Path, required=True)
    parser.add_argument("--fixtures", type=Path, required=True,
                        help="Directory of actual OrdersJournal-generated .sav files")
    parser.add_argument("--legacy", type=Path, nargs="*", default=[])
    parser.add_argument("--scratch", type=Path, required=True)
    args = parser.parse_args()
    paths = sorted(args.fixtures.glob("*.sav")) + args.legacy
    check(bool(paths), "Native fixture files are required")
    originals = {path: path.read_bytes() for path in paths}
    args.scratch.mkdir(parents=True, exist_ok=True)
    reports = []
    contracts = []
    relief = []
    with tempfile.TemporaryDirectory(prefix="orders-schema-", dir=args.scratch) as temporary:
        def verdict(raw):
            return validate(raw, native=args.native, scratch=temporary)

        def reject(raw, future=False):
            try:
                verdict(raw)
            except NativeValidationRequired:
                check(future, "Known corruption must be rejected, not called unsupported")
            except ValueError:
                check(not future, "Future formats must remain protected as unsupported")
            else:
                raise AssertionError("Corrupt or future record accepted")

        for path, raw in originals.items():
            info = verdict(raw)
            check(info["native_canonical"])
            reports.append((path.name, info.get("story_format", "Village"), info["schema"]))
            if raw[24:].startswith(b"ALDER6 "):
                contracts.append(raw)
                check(info["story_format"] == "ALDER6" and info["contract_version"] == 2)
                check(info["contract_last_tick"]==info["ticks"])
                check(0<=info["pack_food"]<=600 and 0<=info["pack_ammunition"]<=1800)
                check(verdict(pack(raw[24:], 17))["generation"] == 17)
                try:
                    validate(raw)
                except NativeValidationRequired:
                    check(True)
                else:
                    raise AssertionError("Orders accepted without native validation")
            if info.get("mill_version") == 2:
                relief.append(raw)
                check(info["mill_donated_food"] > 0)
        check(bool(contracts), "Need a real ALDER6 positive fixture")
        check(bool(relief), "Need a real MILL 2 relief fixture")

        for raw in contracts:
            reject(raw[:-1])
            reject(raw + b"\n")
            broken = bytearray(raw)
            broken[-1] ^= 1
            reject(bytes(broken))
            reject(pack(raw[24:] + b"\n"))
            reject(change_layer(raw, b"ALDER6 ", lambda body: body.replace(
                b"HARVEST-CONTRACTS-1\n", b"HARVEST-CONTRACTS-2\n", 1)), future=True)
            reject(change_layer(raw, b"ALDER6 ", lambda body: change_ledger(
                body, lambda fields: fields.__setitem__(1, b"3"))), future=True)
            reject(change_layer(raw, b"ALDER6 ", lambda body: change_ledger(
                body, lambda fields: fields.__setitem__(2, str(int(fields[2]) + 1).encode()))))
            tag, ledger, nested = orders_parts(raw[24:])
            fields = ledger.split()
            mutations = [(3,b"1000000"),(7,b"-1"),(8,b"4"),(9,b"2"),
                         (10,str(int(fields[10])+1).encode())]
            if int(fields[10]):
                mutations += [(11,b"2"),(13,b"1"),(14,b"99"),(15,b"-1"),(20,b"4")]
            for column, value in mutations:
                reject(change_layer(raw, b"ALDER6 ", lambda body, col=column, val=value:
                                    change_ledger(body, lambda row: row.__setitem__(col,val))))
            for size in (b"0", b"024000", b"24001", str(len(ledger) + 1).encode()):
                reject(pack(tag + b"\n" + size + b"\n" + ledger + nested))
            reject(pack(tag + b"\n" + str(len(ledger)).encode() + b"\n" + ledger + pack(raw[24:])))
            reject(pack(tag + b"\n" + str(len(ledger)).encode() + b"\n" + ledger + pack(nested[24:],2)), future=True)
            reject(change_layer(raw, b"ALDER5 ", lambda body: body.replace(b"FARM 1 ", b"FARM 2 ", 1)), future=True)
            reject(change_layer(raw, b"ALDER4 ", lambda body: body.replace(b"MILL 1 ", b"MILL 3 ", 1)
                                if b"MILL 1 " in body[:200] else body.replace(b"MILL 2 ", b"MILL 3 ", 1)), future=True)
            reject(change_layer(raw, b"RV-VILLAGE ", lambda body: b"RV-VILLAGE 12 " + body.split(b" ", 2)[2]), future=True)

        for raw in relief:
            def invalid_aid(body):
                tag, row, nested = body.split(b"\n", 2)
                values = row.split()
                values[-1] = str(int(values[-1]) + 1).encode()
                return tag + b"\n" + b" ".join(values) + b"\n" + nested
            reject(change_layer(raw, b"ALDER4 ", invalid_aid))

    for path, raw in originals.items():
        check(path.read_bytes() == raw, "Original fixture changed")
    print(f"PASS {checks} orders schema checks across {len(originals)} native/legacy files.")
    for name, kind, schema in reports:
        print(f"{name} {kind} village={schema} sha256={hashlib.sha256(originals[next(p for p in originals if p.name == name)]).hexdigest()}")


if __name__ == "__main__":
    main()
