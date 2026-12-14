"""Run after portable builds of Continuity, HomesteadTests and InspectSave."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

from validate import NativeValidationRequired, line_tokens, name_for, validate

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


def mutate_village(raw, change):
    """Repair every journal CRC while altering only the nested Village text."""
    body = raw[24:]
    generation = struct.unpack_from("<Q",raw,8)[0]
    if body.startswith(b"RV-VILLAGE "):
        rows = body.decode("ascii").splitlines()
        change(rows)
        return pack(("\n".join(rows)+"\n").encode("ascii"),generation)
    first = body.index(b"\n")
    if body.startswith(b"ALDER1 "):
        offset = first+1
    else:
        assert body.startswith(b"ALDER2 ")
        end = body.index(b"\n",first+1)
        offset = end+1+int(body[first+1:end])
    return pack(body[:offset]+mutate_village(body[offset:],change),generation)


def homestead_checks(binary, native, temporary):
    directory = Path(temporary)/"live-homesteads"
    directory.mkdir()
    subprocess.run([str(binary),str(directory)],check=True)
    paths = {name:directory/(name+".sav") for name in (
        "active-village6","foundation-village6","completed-village6","active-alder1-v6","occupied-alder2-v6")}
    paths["completed-village6"] = HERE/"completed-village6.sav"
    check(hashlib.sha256(paths["completed-village6"].read_bytes()).hexdigest()=="cbaa3522be8f3a09c12f4fdbafef0e1eb0aa0d699c5f8b96df545179e5b5a0ee")
    records = {name:path.read_bytes() for name,path in paths.items()}
    originals = dict(records)
    for name,raw in records.items():
        result = validate(raw,native=native,scratch=temporary)
        check(result["schema"]==6 and result["native_canonical"] is True)
        check(result["home_active"] == (name!="completed-village6"))
        try:
            validate(raw)
        except NativeValidationRequired:
            check(True)
        else:
            raise AssertionError("v6 returned a verdict without the canonical native check")
    check(validate(records["completed-village6"],native=native,scratch=temporary)["custom_homes"]==1)
    check(validate(records["occupied-alder2-v6"],native=native,scratch=temporary)["story_format"]=="ALDER2")
    check(validate(pack(records["active-village6"][24:],17),native=native,scratch=temporary)["generation"]==17)

    def reject_native(raw):
        try:
            validate(raw,native=native,scratch=temporary)
        except NativeValidationRequired:
            raise AssertionError("Corruption was treated as unavailable validation")
        except ValueError:
            check(True)
        else:
            raise AssertionError("Corrupt v6 accepted")

    for name,moving,serving in (("completed",0,0),("commute",1,0),("enlisted",0,1)):
        raw = (directory/(name+"-village7.sav")).read_bytes()
        report = validate(raw,native=native,scratch=temporary)
        check(report["schema"]==7 and report["residents"]==4)
        check(report["residents_serving"]==serving and report["residents_traveling"]==moving)
        try:
            validate(raw)
        except NativeValidationRequired:
            check(True)
        else:
            raise AssertionError("Resident data accepted without native verification")
        def corrupt(rows):
            index = next(i for i,line in enumerate(rows) if line.startswith("RESIDENTS "))+1
            fields = rows[index].split()
            fields[1] = "0"
            rows[index] = " ".join(fields)
        reject_native(mutate_village(raw,corrupt))
    active = records["active-village6"]
    home = next(line for line in active[24:].decode("ascii").splitlines() if line.startswith("HOME "))
    fields = home.split()
    for field,value in ((0,"WRONG"),(1,"29"),(2,"0"),(3,"1200"),(3,"-1"),(4,"137"),(4,"0"),(5,fields[4])):
        altered = fields.copy()
        altered[field] = value
        reject_native(mutate_village(active,lambda rows,v=" ".join(altered): rows.__setitem__(3,v)))
    # Equal numeric values with different spellings are not canonical saves.
    altered = fields.copy()
    altered[1] += ".0" if "." not in altered[1] else "0"
    reject_native(mutate_village(active,lambda rows: rows.__setitem__(3," ".join(altered))))
    def bad_pose(rows):
        values = rows[4].split()
        values[1] = str(float(values[1])+.01)
        rows[4] = " ".join(values)
    for name in ("active-village6","foundation-village6","active-alder1-v6","occupied-alder2-v6"):
        reject_native(mutate_village(records[name],bad_pose))
    def noncanonical_pose(rows):
        values = rows[4].split()
        values[1] = "0.0"  # The newly started cart is at the depot's exact zero.
        rows[4] = " ".join(values)
    reject_native(mutate_village(active,noncanonical_pose))
    def switched_crew(rows):
        index = next(i for i,line in enumerate(rows) if line.startswith("LABOR "))
        values = rows[index].split()
        first = values.index(fields[4],2)
        second = values.index(fields[5],2)
        values[first],values[second] = values[second],values[first]
        rows[index] = " ".join(values)
    reject_native(mutate_village(active,switched_crew))
    def changed_house(rows):
        labor = next(i for i,line in enumerate(rows) if line.startswith("LABOR "))
        values = rows[labor-1].split()
        values[0] = "0"
        rows[labor-1] = " ".join(values)
    reject_native(mutate_village(records["completed-village6"],changed_house))
    reject_native(mutate_village(records["completed-village6"],bad_pose))
    damaged = bytearray(active)
    damaged[-2] ^= 1
    reject_native(damaged)
    reject_native(active+b"\n")

    future = mutate_village(active,lambda rows: rows.__setitem__(0,rows[0].replace("VILLAGE 6", "VILLAGE 12")))
    try:
        validate(future,native=native,scratch=temporary)
    except NativeValidationRequired:
        check(True)
    else:
        raise AssertionError("Future schema was not protected")
    for native_args,expected in (([],2),(["--native",str(native)],0)):
        result = subprocess.run([sys.executable,"-B",str(HERE/"validate.py"),str(paths["occupied-alder2-v6"]),
                                 "--scratch",str(temporary),*native_args],capture_output=True,text=True,
                                env={key:value for key,value in os.environ.items() if key.upper()!="REV_INSPECT_SAVE_EXE"})
        check(result.returncode==expected)
    for name,raw in originals.items():
        check(paths[name].read_bytes()==raw)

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
    test_root = Path(os.environ.get("REV_SCHEMA_TEST_ROOT",binary.parent))
    with tempfile.TemporaryDirectory(prefix="schema-check-",dir=test_root) as temporary:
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
        homestead = Path(os.environ.get("REV_HOMESTEAD_EXE",HERE.parent/"Tests/build/HomesteadTests.exe")).resolve()
        native = Path(os.environ.get("REV_INSPECT_SAVE_EXE",HERE.parent/"Tests/build/InspectSave.exe")).resolve()
        homestead_checks(homestead,native,temporary)
        war = binary.parent/"WarJournal.exe"
        target = Path(temporary)/"council.sav"
        subprocess.run([str(war),str(target)],check=True)
        record = target.read_bytes()
        try:
            validate(record)
        except NativeValidationRequired:
            check(True)
        else:
            raise AssertionError("ALDER3 accepted without native validation")
        info = validate(record,native=native,scratch=temporary)
        check(info["story_format"]=="ALDER3" and info["campaign_month"]==20)
        check(info["shipments_sent"]==6 and info["resolved_encounters"]==1)
        check(info["native_canonical"] and info["campaign_outcome"]==0)
        sig, meta, tail = record[24:].split(b"\n",2)
        damaged = pack(sig+b"\n"+meta[:-1]+b"20\n"+tail)
        try:
            validate(damaged,native=native,scratch=temporary)
        except NativeValidationRequired:
            raise AssertionError("Malformed council mistaken for a future version")
        except ValueError:
            check(True)
        else:
            raise AssertionError("Impossible subsecond remainder accepted")
        check(record==target.read_bytes())
        calls = Path(os.environ.get("REV_CALL_EXE",binary.parent/"CallJourney.exe")).resolve()
        files = [Path(temporary)/f"call-{index}.sav" for index in (0,1)]
        subprocess.run([str(calls), *map(str,files)],check=True)
        seen = {}
        for path in files:
            raw = path.read_bytes()
            item = validate(raw,native=native,scratch=temporary)
            check(item["schema"] in (8,10) and item["native_canonical"] and item["care_choice"]==2)
            check((item["care_worker"],item["care_relative"],item["care_cover"])==(73,74,75))
            seen[item["generation"]]=item["care_phase"]
            for col, value in ((1,"9"), (3,"73"), (4,"0"), (7,"0"), (10,"601"), (12,"1")):
                def broken(rows):
                    pos = next(i for i,row in enumerate(rows) if row.startswith("CARE "))
                    parts = rows[pos].split()
                    parts[col] = value
                    rows[pos] = " ".join(parts)
                try:
                    validate(mutate_village(raw,broken),native=native,scratch=temporary)
                except NativeValidationRequired:
                    raise AssertionError("unsupported instead of rejecting a corrupt family record")
                except ValueError:
                    check(True)
                else:
                    raise AssertionError("accepted corrupt care field")
        check(seen=={1:2,2:4})
        formation = Path(os.environ.get("REV_FORMATION_EXE",binary.parent/"FormationCodec.exe")).resolve()
        formed = Path(temporary)/"formation-v10.sav"
        subprocess.run([str(formation),str(formed)],check=True)
        raw = formed.read_bytes()
        result = validate(raw,native=native,scratch=temporary)
        check(result["schema"]==10 and result["ordered_march"])
        for value in ("FORMATION 0","FORMATION 2","FORMATION -1","FORMATION 01","FORMATION 1 1","MARCH 1"):
            def corrupt_mode(rows):
                rows[1] = value
            try:
                validate(mutate_village(raw,corrupt_mode),native=native,scratch=temporary)
            except NativeValidationRequired:
                raise AssertionError("malformed formation was treated as unsupported")
            except ValueError:
                check(True)
            else:
                raise AssertionError("accepted malformed formation")
        journeys = Path(os.environ.get("REV_YARD_EXE",binary.parent/"YardJourney.exe")).resolve()
        yards = [Path(temporary)/f"yard-{n}.sav" for n in range(6)]
        subprocess.run([str(journeys), *map(str,yards)],check=True)
        for index, path in enumerate(yards):
            raw = path.read_bytes()
            item = validate(raw,native=native,scratch=temporary)
            check(item["schema"] in (9,10) and item["native_canonical"])
            active = index<3
            check(item["home_active"]==active and item["custom_yards"]==int(not active))
            check(item["residents"]==(0 if index in (2,3) else 4))
            check(item["site_kind"]==(1 if active else 3))
            check(item["care_phase"]==(3 if index==4 else 5 if index==5 else 0))
            if active:
                check(len(item["delivery_route"])>=4 and item["delivery_ticks"]==661)
            changes=[("SITEWORK ",0,1,"2"),("SITEWORK ",0,2,"3601"),("SITEWORK ",0,3,"13")]
            if active:
                changes.extend([("SITEWORK ",1,0,"1"),("SITEWORK ",2,1,"1"),
                                ("SITEWORK ",0,2,"659"),("SITEPOSE ",0,1,"-36")])
            if index<4:
                changes.append(("CARE ",0,3,"74"))
            for key, offset, column, token in changes:
                def corrupt_work(rows):
                    row = next(i for i,v in enumerate(rows) if v.startswith(key))+offset
                    parts = rows[row].split()
                    assert parts[column]!=token
                    parts[column] = token
                    rows[row] = " ".join(parts)
                try:
                    validate(mutate_village(raw,corrupt_work),native=native,scratch=temporary)
                except NativeValidationRequired:
                    raise AssertionError("unverified timber yard")
                except ValueError:
                    check(True)
                else:
                    raise AssertionError(f"accepted corrupt yard record {index}, {key}, {column}")

    for name, raw in originals.items():
        check((HERE/name).read_bytes()==raw)
    print(f"PASS | {checks} schema checks; legacy fixtures unchanged; live v6/v7/v8/v9/v10 and canonical mutation checks passed; temporary files removed.")

if __name__=="__main__":
    run()
