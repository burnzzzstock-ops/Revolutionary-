"""Run with python -B Schemas/test_validate.py; requires Tests/build/Continuity.exe."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

from validate import line_tokens, name_for, validate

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

def watch_checks(fresh):
    # Extend the native fixture by a farm and a single local recruit. The
    # reserved civilian must now be immediately BEFORE that recruit's slot.
    def record(watch, defense="2 900 70", reserved=False, managed=False, ticks=1020):
        rows = fresh[24:].decode("ascii").splitlines()
        rows[0] = rows[0].replace("VILLAGE 3", "VILLAGE 5" if watch else "VILLAGE 4")
        rows[1] = f"{ticks} 1 0 9 70 380 " + defense
        rows[3] = "520 1 1 0"
        rows[-1] = rows[-1].replace(" 520 ", f" {ticks-ticks%20} ")
        rows[-4:-4] = [f'25 1 100 70 0 0 0 12 0 "{name_for(25)}" "farmer" "steady" "Neighbor" 1',
                       '"Joined the company."']
        register = list(range(1,137))
        if reserved:
            register[2],register[134] = register[134],register[2]
        labor = "LABOR 136 " + " ".join(map(str,register))
        sites = [line+" -1" for line in rows[10:16]] + ["0 -34 26 -1"]
        if managed:
            sites[0] = "0 -23 -12 2"
        rows[9:17] = ["7",*sites,labor,"25"]
        if watch:
            rows.insert(2,"WATCH "+watch)
        return pack(("\n".join(rows)+"\n").encode("ascii"))

    reject(record(None))
    check(validate(record(None,managed=True))["schema"]==4)
    won = record("900 0 -1 0 0 0")
    result = validate(won)
    check(result["schema"]==5 and result["held_at"]==900 and not result["worker_priority_changed"])
    check(validate(pack(b"ALDER1 AAAB 0 0 0\n"+won))["story_page"]==4)
    for line in ("0 0 -1 0 0 0", "899 0 -1 0 0 0", "1021 0 -1 0 0 0",
                 "900 0 0 0 0 0", "0 7 0 3 0 0", "0 2 7 3 0 0", "0 2 0 4 0 0",
                 "0 2 0 0 0 0", "0 2 3 3 0 0", "0 6 0 3 1 0", "0 4 0 3 3 0",
                 "0 4 0 3 137 0", "0 5 0 3 0 1", "0 1 0 3 0 0"):
        reject(record(line))
    reject(record("900 0 -1 0 0 0","3 900 59"))
    reject(edit(won,2,"WRONG 900 0 -1 0 0 0"))
    reject(edit(won,18,"LABOR 136 "+"1 "*135+"1"))
    injured = "0 3 0 3 14 "
    check(validate(record(injured+"900","1 500 12",True))["shift_rest"]==900)
    # A later defense can begin while Jonas is still recovering from the first.
    for tick in (0,1,499,500):
        saved = record(injured+"813",f"1 {tick} 0",True)
        check(validate(saved)["shift_rest"]==813)
        check(validate(pack(b"ALDER1 AAABAB 0 0 0\n"+saved))["shift_rest"]==813)
        opening = pack(b"ALDER1 AAAB 0 0 0\n"+saved)
        if tick<500:
            reject(opening)
        else:
            check(validate(opening)["shift_rest"]==813)
    # Recovery disabled. The late shift ends in a loss, then B retries
    # directly on page 4 with Jonas still reserved and all 900 rest ticks.
    def page_four(ticks, defense):
        inner = record("0 3 0 3 0 900",defense,True,managed=True,ticks=ticks)
        return pack(b"ALDER1 AAAB 0 0 0\n"+inner)
    check(validate(page_four(1540,"3 900 10"))["shift_rest"]==900)
    for elapsed in (0,1,20,499):
        active = f"1 {elapsed} 0"
        reject(page_four(1339+elapsed,active))
        check(validate(page_four(1340+elapsed,active))["shift_rest"]==900)
        check(validate(page_four(1540+elapsed,active))["duty"]==3)
    for rest, defense in ((0,"1 500 12"),(901,"1 500 12"),(30,"0 0 0")):
        reject(record(injured+str(rest),defense,True))
    reject(record(injured+"40","3 900 59"))
    for duty, defense in ((1,"0 0 0"),(2,"1 250 10"),(3,"3 900 20"),(4,"2 900 90"),
                          (5,"2 900 65"),(6,"3 900 20"),(6,"2 900 60")):
        inner = record(f"0 {duty} 0 3 0 {15 if duty==3 else 0}",defense,duty in (1,3))
        check(validate(pack(b"ALDER1 AAAB 0 0 0\n"+inner))["duty"]==duty)
    for duty, defense in ((1,"2 900 80"),(2,"3 900 55"),(6,"0 0 0")):
        reject(pack(b"ALDER1 AAAB 0 0 0\n"+record(f"0 {duty} 0 3 0 0",defense,duty==1)))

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

    binary = Path(os.environ.get("REV_CONTINUITY_EXE",HERE.parent/"Tests/build/Continuity.exe")).resolve()
    with tempfile.TemporaryDirectory(prefix="schema-check-",dir=binary.parent) as temporary:
        path = Path(temporary)/"continuity-v3.sav"
        subprocess.run([str(binary),str(path)],check=True)
        fresh = path.read_bytes()
        watch_checks(fresh)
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
