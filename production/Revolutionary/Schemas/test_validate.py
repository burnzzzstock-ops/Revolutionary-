"""Run with python -B Schemas/test_validate.py; requires Tests/build/Continuity.exe."""
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

from validate import line_tokens, validate

HERE = Path(__file__).resolve().parent
FIXTURES = {
    "interrupted.sav": "37f07c1d55afce1c33b210ca4e5c0733475bb478ac6c0634f195b5406d6271e7",
    "succession.sav": "05fd2410123f87ee5bf8a079ee79afd781e491c182267c80c665983f021b9773",
}

def pack(body, generation=1):
    header = struct.pack("<4sIQI", b"RVSL", 1, generation, len(body))
    return header + struct.pack("<I", zlib.crc32(header+body)) + body

def edit(raw, index, fields):
    lines = raw[24:].decode("ascii").splitlines()
    lines[index] = fields
    return pack(("\n".join(lines)+"\n").encode("ascii"))

checks = 0
def check(condition):
    global checks
    assert condition
    checks += 1

def reject(raw):
    try:
        validate(raw)
    except ValueError:
        check(True)
    else:
        raise AssertionError("malformed record accepted")

def run():
    originals = {name:(HERE/name).read_bytes() for name in FIXTURES}
    for name, raw in originals.items():
        check(hashlib.sha256(raw).hexdigest()==FIXTURES[name])
        result = validate(raw)
        check(result["schema"]==1 and result["pack_food"]==result["pack_ammunition"]==result["issued"]==0)
    check(validate(originals["succession.sav"])["geometry_migrations"]==13)
    old = originals["interrupted.sav"]
    check(validate(edit(old,2,"34 2 34 2 34 2 0"))["geometry_migrations"]==3)
    reject(edit(old,2,"38 5 34 2 34 2 0"))

    with tempfile.TemporaryDirectory(prefix="schema-check-",dir=HERE) as temporary:
        path = Path(temporary)/"continuity-v3.sav"
        subprocess.run([str(HERE.parent/"Tests/build/Continuity.exe"),str(path)],check=True)
        fresh = path.read_bytes()
        report = validate(fresh)
        check(report["schema"]==3 and report["issued"]==report["pack_ammunition"]==204)
        check(report["pack_food"]==33 and report["geometry_migrations"]==0)
        check(validate(pack(fresh[24:],7))["generation"]==7)
        for row in ("33 0 0 0 203", "33 1 0 0 204", "601 0 0 0 204", "33 0 0 0 1801", "-1 0 0 0 204"):
            reject(edit(fresh,7,row))
        reject(edit(fresh,2,"34 2 34 2 34 2 0"))
        reject(edit(fresh,0,'RV-VILLAGE 2 massachusetts founder "Elias Mercer"'))

        lines = fresh[24:].decode("ascii").splitlines()
        first_person = 11+int(lines[9])
        # Fallen member 1 still owns 12 reserved units; excluding it would
        # incorrectly allow the undersized pack rejected above.
        first = line_tokens(lines[first_person])
        check(first[0]=="1" and first[2]=="0" and first[6]=="12")
        first[6] = "13"
        reject(edit(fresh,first_person," ".join(first)))
        second_person = first_person+1+int(first[-1])
        second = line_tokens(lines[second_person])
        check(second[4]=="2" and second[6]=="0")
        second[6] = "1"
        reject(edit(fresh,second_person," ".join(second)))

        # A structural page-zero envelope: no wagon has departed yet.
        inner = edit(fresh,3,"0 0 0 0")
        story = pack(b"ALDER1 - 0 0 0\n"+inner)
        check(validate(story)["story_page"]==0)
        check(validate(pack(story[24:],9))["generation"]==9)
        for header in (b"ALDER1 - 0 0 1\n",b"ALDER1 C 0 0 0\n",b"ALDER1 - 1 0 0\n",b"ALDER1 A 0 0 0\n"):
            reject(pack(header+inner))
        reject(pack(b"ALDER1 - 0 0 0\n"+old))
        reject(pack(b"ALDER1 - 0 0 0\n"+pack(inner[24:],2)))
        reject(pack(b"ALDER1 - 0 0 0\n"+story))
        damaged = bytearray(inner)
        damaged[-2] ^= 1
        reject(pack(b"ALDER1 - 0 0 0\n"+damaged))
        reject(fresh+b"\n")
        reject(fresh[:-1])

    for name, raw in originals.items():
        check((HERE/name).read_bytes()==raw)
    print(f"PASS | {checks} schema checks; both legacy fixtures unchanged; temporary v3 removed.")

if __name__=="__main__":
    run()
