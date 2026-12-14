"""Read-only RVSL inspector: Village 1/3/4/5 and ALDER1. ALDER2 needs native validation."""
from collections import Counter
from pathlib import Path
import re
import struct
import sys
import zlib

LIMIT = 8 * 1024 * 1024
LOTS = [(-23,-12),(-23,13),(17,15),(15,-12),(-9,12),(4,13),
        (-34,26),(-20,26),(-6,26),(8,26),(22,26),(-34,-26),(-20,-26),(-6,-26),(8,-26),(22,-26)]
FIRST = ("Samuel Thomas William Caleb Joseph Benjamin Ephraim Daniel Josiah Peter Henry Abel "
         "Robert David Silas James Levi Jonathan Nathan Amos Matthew Andrew Simon Edward").split()
LAST = ("Hale Brooks Reed Carter Bennett Parker Hayes Turner Collins Foster Webb Cole Hughes "
        "Mason Cooper Baker Morris Ellis Porter Cook Fletcher Warren Bishop Price Sawyer").split()
TOKEN = re.compile(r'"(?:[^"\\]|\\["\\])*"|[^ "\\]+')
CAPACITY = (3, 4, 4, 0)
NORMAL, SHELTER, LATE, HURT, RETURNED, HEALED, FINISHED = range(7)
CIVILIAN_FIRST = "Ezra Amos Jonas Isaiah Enoch Caleb Reuben Solomon Elijah Asa Nathan Abel Joseph Jesse Gideon Daniel John".split()
CIVILIAN_LAST = "Pike Holt Wheeler Munroe Winthrop Avery Fiske Whiting".split()

class NativeValidationRequired(ValueError):
    """Framing was checked, but no complete validity verdict was made."""

def civilian_name(serial):
    require(1 <= serial <= 136, "civilian id")
    n = serial - 1
    return CIVILIAN_FIRST[n % 17] + " " + CIVILIAN_LAST[(n//17+(n % 17)*3) % 8]

def require(ok, error):
    if not ok:
        raise ValueError(error)

def name_for(serial):
    n = serial - 1
    generated = FIRST[n % 24] + " " + LAST[(n*7+n//24) % 25]
    if n >= 600:
        generated += " " + str(n//600+1)
    return {1:"Nathaniel Mercer", 2:"Isaac Ward"}.get(serial, generated)

def line_tokens(line):
    tokens = TOKEN.findall(line)
    require(tokens and " ".join(tokens) == line, "invalid separators or quoting")
    return tokens

def text(token):
    require(token.startswith('"') and token.endswith('"'), "expected quoted text")
    value = re.sub(r'\\(["\\])', r'\1', token[1:-1])
    require(0 < len(value) <= 256, "invalid string length")
    return value

def integer(token, lo=0, hi=1_000_000_000):
    require(len(token) <= 10 and re.fullmatch(r'0|[1-9][0-9]*', token), "invalid integer")
    n = int(token)
    require(lo <= n <= hi, f"{n} outside {lo}..{hi}")
    return n

def point(tokens, geometry=None):
    require(len(tokens)==2 and all(len(t)<=32 and re.fullmatch(r'-?[0-9]+(?:\.[0-9]+)?(?:e[+-]?[0-9]+)?', t)
                for t in tokens), "invalid coordinate")
    x, y = map(float,tokens)
    require(-48 <= x <= 86 and -40 <= y <= 40, "off map")
    if geometry==1:
        require(abs(x-38)>=3.5 or abs(y)<=4.5, "legacy position in water")
        if not (x<=32.62 or x>=43.38 or abs(y)<=1.12):
            if abs(y)<=4.5:
                y *= 1.12/4.5
            else:
                x = 32.62 if x<38 else 43.38
    if geometry is not None:
        require(x<=32.62 or x>=43.38 or abs(y)<=1.12, "position in water")
    return x, y

def inspect(raw):
    require(24 < len(raw) <= LIMIT+24, "record length")
    magic, version, gen, size, crc = struct.unpack_from("<4sIQII", raw)
    require(magic==b"RVSL" and version==1 and gen>0, "unknown format or generation")
    require(size==len(raw)-24 and crc==zlib.crc32(raw[:20]+raw[24:]), "length or CRC mismatch")
    if raw[24:].startswith(b"ALDER2 "):
        raise NativeValidationRequired("ALDER2 recovery needs native StoryCodec validation; framing only checked, no save-validity verdict (see SCHEMA.md)")
    if raw[24:].startswith(b"ALDER1 "):
        return inspect_story(raw[24:], gen)
    body = raw[24:].decode("ascii")
    require(body.endswith("\n") and not re.search(r'[^\x20-\x7e\n]',body), "invalid text")
    lines = iter(body[:-1].split("\n"))
    header = next(lines,None)
    schemas = {f'RV-VILLAGE {v} massachusetts founder "Elias Mercer"':v for v in (1,3,4,5)}
    require(header in schemas, "unsupported village schema (reads 1, 3, 4 and 5)")
    schema = schemas[header]
    migrated = 0

    def position(tokens):
        nonlocal migrated
        migrated += point(tokens, schema) != point(tokens)

    def row(n):
        tokens = line_tokens(next(lines,""))
        require(len(tokens)==n, f"expected {n} fields")
        return tokens

    def ints(*limits):
        return [integer(t,0,m) for t,m in zip(row(len(limits)), limits)]

    ticks, paused, slow, officer, support, cooldown, defense, raid, pressure = ints(
        1999999999,1,1,5000,100,600,3,900,100)
    require(((not raid and not pressure), raid<900, raid==900 and pressure>=60,
             raid==900 and pressure<60)[defense], "defense state")
    held = duty = seats = cover = rest = 0
    lot = -1
    if schema==5:
        watch = row(7)
        require(watch[0]=="WATCH", "watch header")
        held = integer(watch[1],0,ticks)
        duty = integer(watch[2],NORMAL,FINISHED)
        require(held or duty, "redundant village version 5")
        require(not held or (defense==2 and held>=900), "invalid crossing victory tick")
        lot = -1 if watch[3]=="-1" else integer(watch[3],0,15)
        seats, cover, rest = (integer(token,0,limit) for token,limit in zip(watch[4:],(4,136,900)))
        if duty==NORMAL:
            require((lot,seats,cover,rest)==(-1,0,0,0), "normal shift fields")
        else:
            require(lot>=0 and seats and cover!=3, "shift assignment")
        if duty==HURT:
            require(rest and defense, "invalid injury timer")
        else:
            require(not rest, "unexpected injury timer")
    movement = row(7)
    position(movement[:2])
    position(movement[2:4])
    position(movement[4:6])
    delay = integer(movement[6],0,108)
    wagon, blocked, trips, priority = ints(879,1,ticks,2)
    require(not wagon or trips, "unrecorded wagon trip")
    stock = [1_000_000_000]*5
    town = ints(*stock)
    army = ints(600,*stock[1:4],1800)
    cargo = ints(12,0,0,0,80)
    require(bool(sum(cargo)) == (0<wagon<440), "cargo on wrong leg")
    pack = ints(600,0,0,0,1800) if schema!=1 else [0]*5
    ints(*([999]*6))
    homes = farms = 0
    targets, kinds = [], []
    labor_order = list(range(1,137))
    buildings = integer(row(1)[0],6,16)
    for i in range(buildings):
        fields = row(4 if schema>=4 else 3)
        kind, x, y = fields[:3]
        k = integer(kind,0,3)
        kinds.append(k)
        require((i>=6 or k==(0,0,1,2,3,3)[i]) and point([x,y])==LOTS[i], "building lot")
        target = -1
        if schema>=4 and fields[3]!="-1":
            target = integer(fields[3],0,CAPACITY[k]-1)
        targets.append(target)
        homes += k==3
        farms += k==0
    if duty:
        require(lot<buildings and seats<=CAPACITY[kinds[lot]], "shift site or original seats")
        if duty in (LATE,FINISHED):
            require(not cover and kinds[lot] in (0,1), "late shift worksite or relief")
    if schema>=4:
        labor = row(138)
        require(labor[0]=="LABOR" and integer(labor[1],136,136)==136, "labor register header")
        labor_order = [integer(value,1,136) for value in labor[2:]]
        require(len(set(labor_order))==136, "labor register must be a complete permutation")
        if schema==4:
            require(any(value!=-1 for value in targets) or labor_order!=list(range(1,137)),
                    "default workforce must use canonical village version 3")
    people = integer(row(1)[0],24,5000)
    owners, offices, founders = Counter(), {}, set()
    living, membership, health = Counter(), {}, {}
    locals_count = local_recruits = wounded = fallen = allocated = 0
    for serial in range(1,people+1):
        p = row(14 if schema!=1 else 13)
        require(integer(p[0])==serial, "member id")
        local = integer(p[1],0,1)
        require(serial>24 or local, "starting resident")
        locals_count += local
        health[serial] = integer(p[2],0,100)
        wounded += 0 < health[serial] < 100
        fallen += health[serial] == 0
        integer(p[3],0,100)
        owner = integer(p[4],0,people)
        membership[serial] = owner
        living[owner] += health[serial] > 0
        role = integer(p[5],0,3)
        issued = integer(p.pop(6),0,12) if schema!=1 else 0
        require(not owner or not issued, "independent member has personal allocation")
        allocated += issued
        position(p[6:8])
        name, trade, trait, relation = map(text,p[8:12])
        allowed_names = {name_for(serial)}
        if local and serial>24:
            require(local_recruits<136, "local recruit register overflow")
            allowed_names.add(civilian_name(labor_order[135-local_recruits]))
            local_recruits += 1
        require(name in allowed_names, "member name")
        for _ in range(integer(p[12],1,4096)):
            text(row(1)[0])
        if owner:
            require(role==(3 if owner==serial else 0), "independent role")
        elif role:
            require(role in (1,2), "field office")
            if health[serial]:
                require(role not in offices, "duplicate living officer")
                offices[role] = serial
        if owner == serial:
            founders.add(serial)
        if owner:
            owners[owner] += 1
        else:
            owners[0] += 1
    require(not officer or officer in offices.values(), "ineligible control")
    require(allocated<=pack[4], "issued balances exceed carried ammunition")
    away = duty in (SHELTER,HURT)
    workers = 88+4*homes-locals_count-int(away)
    require(living[0]<=100 and workers>=0, "company or labor cap")
    if away:
        stop = 135-local_recruits
        require(workers<=stop and labor_order[stop]==3, "missing reserved civilian before local service tail")
    owners.pop(0,0)
    personal = living[0]
    forces = integer(row(1)[0],0,people//7)
    for _ in range(forces):
        leader, founded, funded, objective = row(4)
        key = integer(leader,1,people)
        require(key in founders and owners.pop(key,0)>=7 and living[key]<=24, "commission size or duplicate force")
        born = integer(founded,0,ticks)
        integer(funded,0,1)
        text(objective)
        ints(stock[0],0,0,0,stock[4])
        s = ints(people,people,ticks,38,1,249,60,4,4,2147483647,2,5,25)
        require(s[0]==key and membership.get(s[1])==key and (not health[key] or s[1]==key)
                and born<=s[2] and (s[2]-born)%20==0 and ticks-s[2]<20
                and s[6]<=(s[2]-born)//20 and not (living[key] and s[7]==4),
                "strategy identity or timer")
        require(s[3]%2==0 and (s[3]!=0 or not s[4]) and (s[3]!=38 or s[4]), "route")
        require(bool(s[9])==bool(s[10])==bool(s[11]), "petition")
        require(not s[12] or (s[11]==1 and (s[12]==25 or s[7]==(1 if s[10]==1 else 0))),
                "petition commitment")
    require(not any(owners.values()) and next(lines,None) is None, "orphan force or trailing data")
    report = dict(generation=gen,schema=schema,ticks=ticks,people=people,personal=personal,forces=forces,
                wounded=wounded,fallen=fallen,officer=officer,delay=delay,wagon=wagon,cargo_food=cargo[0],
                cargo_ammunition=cargo[4],pack_food=pack[0],pack_ammunition=pack[4],issued=allocated,
                geometry_migrations=migrated,paused=paused,blocked=blocked,
                staffing_overrides=sum(value!=-1 for value in targets),
                worker_priority_changed=labor_order!=list(range(1,137)),civilian_register=136)
    if schema==5:
        report.update(held_at=held,duty=duty,shift_lot=lot,shift_seats=seats,shift_cover=cover,shift_rest=rest)
    return report, dict(buildings=buildings,farms=farms,founders=founders,trips=trips,
                        defense=defense,duty=duty,raid=raid)

def inspect_story(body, generation):
    eol = body.find(b"\n")
    require(0<eol<=50, "story header length")
    h = line_tokens(body[:eol].decode("ascii"))
    require(len(h)==5 and h[0]=="ALDER1" and re.fullmatch(r'-|[AB]{1,6}',h[1]), "story header")
    trail = "" if h[1]=="-" else h[1]
    page = len(trail)
    hold, leader, reply = integer(h[2],0,240), integer(h[3],0,5000), integer(h[4],0,3)
    inner = body[eol+1:]
    require(any(inner[24:].startswith(f'RV-VILLAGE {v} massachusetts founder "Elias Mercer"\n'.encode())
                for v in (3,4,5)), "story requires one v3, v4 or v5 village record")
    report, context = inspect(inner)
    # Story::load reserializes its whole payload, so a legacy inner Village
    # cannot round-trip through this story reader. Standalone v1 is supported.
    require(report.get("story_page") is None and report["generation"]==1 and report["schema"] in (3,4,5),
            "story requires one generation-1 v3, v4 or v5 village record")
    require(not reply or leader, "story reply without leader")
    require((page==6 and trail[-1:]=="A")==bool(leader), "story commission outcome")
    require(not leader or leader in context["founders"], "story general identity")
    require(not (page>=1 or context["buildings"]==16) or context["farms"]>=3, "story farm prerequisite")
    require(page<2 or report["people"]>24, "story recruit prerequisite")
    require(page>=3 or not (report["wagon"] or context["trips"]), "premature story wagon")
    duty, defense = context["duty"], context["defense"]
    require(page>=4 or (defense==0 and duty==NORMAL), "premature story defense or duty")
    require(page<5 or duty not in (SHELTER,LATE), "unresolved duty after crossing")
    require(not (duty==LATE and defense==3) and not (duty==SHELTER and defense==2),
            "unsettled duty after defense")
    require(defense or duty not in (RETURNED,HEALED,FINISHED), "premature return")
    if page==4 and defense==1 and duty==HURT:
        # ALDER1 can retry after a loss without leaving page 4. The earliest
        # prior defeat needs one delivery and a complete 45-second defense.
        raid = context["raid"]
        require(raid>=500 or report["ticks"]-raid>=440+45*20, "injury before opening defense checkpoint")
    require(page<4 or (context["trips"] and not (context["trips"]==1 and 0<report["wagon"]<440)),
            "story delivery prerequisite")
    require(not hold or (page==4 and trail[-1:]=="A" and report["wagon"]>=440 and context["defense"]==0),
            "story road hold")
    require(not (page==4 and context["defense"] in (1,2) and not hold) or report["blocked"],
            "story defense route closure")
    require(page!=5 or context["defense"]==2, "story victory prerequisite")
    require(page!=6 or context["defense"]!=0, "story final defense prerequisite")
    report.update(generation=generation,story_page=page,story_trail=h[1],story_hold=hold,
                  story_leader=leader,story_reply=reply)
    return report, context

def validate(raw):
    return inspect(raw)[0]

if __name__=="__main__":
    if len(sys.argv)<2:
        sys.exit("Usage: python validate.py FILE.sav [FILE.sav ...]")
    code = 0
    for path in sys.argv[1:]:
        try:
            with Path(path).open("rb") as f:
                report = validate(f.read(LIMIT+25))
            print(path, "PASS", *(f"{k}={v}" for k,v in report.items()))
        except NativeValidationRequired as error:
            print(path,"NATIVE VALIDATION REQUIRED",error,file=sys.stderr)
            if code==0:
                code=2
        except (OSError,ValueError) as error:
            print(path,"REJECT",error,file=sys.stderr)
            code=1
    sys.exit(code)
