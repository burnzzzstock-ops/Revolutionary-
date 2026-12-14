"""Read-only RVSL inspector. Village 6 through 12 and ALDER2 through ALDER9 require canonical native validation."""
import argparse
from collections import Counter
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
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
    require(-48 <= x <= (244 if geometry in (11,12) else 86) and -40 <= y <= (171 if geometry==12 else 40), "off map")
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
    if raw[24:].startswith(b"ALDER9 "):
        raise NativeValidationRequired("ALDER9 winter shares need the native StoryCodec.")
    if raw[24:].startswith(b"ALDER8 "):
        raise NativeValidationRequired("ALDER8 promises need the native StoryCodec.")
    if raw[24:].startswith(b"ALDER7 "):
        raise NativeValidationRequired("ALDER7 Orchard Ridge needs the native StoryCodec.")
    if raw[24:].startswith(b"ALDER6 "):
        raise NativeValidationRequired("ALDER6 standing grain orders need the native StoryCodec.")
    if raw[24:].startswith(b"ALDER5 "):
        raise NativeValidationRequired("ALDER5 Harvest needs the native StoryCodec.")
    if raw[24:].startswith(b"ALDER4 "):
        raise NativeValidationRequired("ALDER4 Mill Road needs the native StoryCodec.")
    if raw[24:].startswith(b"ALDER3 "):
        raise NativeValidationRequired("ALDER3 Council needs the native StoryCodec. Only the framing was checked.")
    if raw[24:].startswith(b"ALDER2 "):
        raise NativeValidationRequired("ALDER2 recovery needs native StoryCodec validation; framing only checked, no save-validity verdict (see SCHEMA.md)")
    if raw[24:].startswith(b"ALDER1 "):
        return inspect_story(raw[24:], gen)
    body = raw[24:].decode("ascii")
    require(body.endswith("\n") and not re.search(r'[^\x20-\x7e\n]',body), "invalid text")
    lines = iter(body[:-1].split("\n"))
    header = next(lines,None)
    schemas = {f'RV-VILLAGE {v} massachusetts founder "Elias Mercer"':v for v in (1,3,4,5,6,7,8,9,10,11,12)}
    require(header in schemas, "unsupported village schema (reads 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 and 12)")
    schema = schemas[header]
    migrated = 0

    def position(tokens):
        nonlocal migrated
        migrated += point(tokens, schema) != (tuple(map(float,tokens)) if schema>=11 else point(tokens))

    def row(n):
        tokens = line_tokens(next(lines,""))
        require(len(tokens)==n, f"expected {n} fields")
        return tokens

    def ints(*limits):
        return [integer(t,0,m) for t,m in zip(row(len(limits)), limits)]

    ordered_march = schema>=10
    if ordered_march:
        require(row(2)==["FORMATION","1"], "formation mode")
    if schema == 12:
        ridge = line_tokens(next(lines, ""))
        require(len(ridge) >= 6 and ridge[:2] == ["RIDGE", "1"], "ridge header")
        ridge_cursor = integer(ridge[2], 0, 944)
        ridge_closed = integer(ridge[3], 0, 1)
        ridge_returning = integer(ridge[4], 0, 5000)
        count = integer(ridge[5], 0, 96)
        require(len(ridge) == 6 + 2*count and bool(ridge_returning) == bool(count), "ridge return path")
        ridge_path = [point(ridge[k:k+2], 12) for k in range(6, len(ridge), 2)]
    ticks, paused, slow, officer, support, cooldown, defense, raid, pressure = ints(
        1999999999,1,1,5000,100,600,3,900,100)
    require(((not raid and not pressure), raid<900, raid==900 and pressure>=60,
             raid==900 and pressure<60)[defense], "defense state")
    held = duty = seats = cover = rest = 0
    lot = -1
    if schema>=5:
        watch = row(7)
        require(watch[0]=="WATCH", "watch header")
        held = integer(watch[1],0,ticks)
        duty = integer(watch[2],NORMAL,FINISHED)
        require(schema>=6 or held or duty, "redundant village version 5")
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
    home_pos = (0.,0.)
    home_elapsed = 0
    home_crew = [0,0]
    home_pose = [(0.,0.)]*3
    home_active = False
    site_kind, delivery, route = 3, 0, []
    if schema>=6:
        home = row(6)
        require(home[0]=="HOME", "homestead header")
        home_pos = point(home[1:3])
        home_elapsed = integer(home[3],0,min(4199 if schema>=9 else 1199,ticks))
        home_crew = [integer(value,0,136) for value in home[4:]]
        home_active = bool(home_crew[0])
        require(home_active==bool(home_crew[1]), "incomplete homestead crew")
        if schema>=9:
            work = row(4)
            require(work[0]=="SITEWORK" and work[1] in ("1","3"), "unknown construction type")
            site_kind = int(work[1])
            delivery = integer(work[2],0,3600)
            route = [point(row(2)) for _ in range(integer(work[3],0,12))]
            if site_kind==1:
                require(home_active and len(route)>=2 and delivery and home_elapsed<delivery+600,
                        "yard delivery and assembly time")
                require(route[0]==(0.,0.) and all(a!=b for a,b in zip(route,route[1:])),
                        "yard departure and travel")
                require(route[-1]==(home_pos[0],home_pos[1]+(6.5 if home_pos[1]<0 else -6.5)),
                        "yard drop point")
            else:
                require(not delivery and not route and home_elapsed<1200, "unexpected yard route")
        pose = row(7)
        require(pose[0]=="SITEPOSE", "homestead pose header")
        home_pose = [point(pose[i:i+2]) for i in (1,3,5)]
        if home_active:
            require(home_crew[0]!=home_crew[1] and -43<=home_pos[0]<=28 and 11<=abs(home_pos[1])<=35,
                    "homestead position or crew")
        else:
            require(home_pos==(0.,0.) and not home_elapsed and home_pose==[(0.,0.)]*3,
                    "inactive homestead must be empty")
    care_fields = {}
    reserved = 0
    if schema>=8:
        fields = row(13)
        require(fields[0]=="CARE", "household care header")
        if schema>=9 and fields[1]=="0":
            require(fields[2:]==["0","0","0","-1","-1","0","0","0","0","0","0"], "nonempty idle care fields")
            care_fields = dict(care_phase=0)
        else:
            limits = ((1,7),(1,136),(1,136),(0,136),(0,15),(0,15),(1,4),
                      (0,ticks),(0,ticks),(0,600),(0,ticks),(0,3))
            phase, carer, kin, replacement, original, returning, care_target, opened, decided, remaining, resolved, choice = (
                integer(value,*bounds) for value,bounds in zip(fields[1:],limits))
            require(carer!=kin and replacement not in (carer,kin), "duplicate care identities")
            reserved = 2 if phase in (2,3) else 0
            require(bool(replacement)==(choice==2) and bool(remaining)==bool(reserved), "care reservation")
            care_fields = dict(care_phase=phase,care_worker=carer,care_relative=kin,care_cover=replacement,
                               care_lot=original,care_return_lot=returning,care_target=care_target,care_opened=opened,
                               care_decided=decided,care_remaining=remaining,care_resolved=resolved,care_choice=choice)
    movement = row(7)
    position(movement[:2])
    position(movement[2:4])
    position(movement[4:6])
    delay = integer(movement[6],0,274 if schema>=11 else 108)
    wagon, blocked, trips, priority = ints(879,1,ticks,2)
    require(not wagon or trips, "unrecorded wagon trip")
    stock = [1_000_000_000]*5
    town = ints(*stock)
    army = ints(600,*stock[1:4],1800)
    cargo = ints(12,0,0,0,80)
    require(bool(sum(cargo)) == (0<wagon<440), "cargo on wrong leg")
    pack = ints(600,0,0,0,1800) if schema!=1 else [0]*5
    ints(*([999]*6))
    homes = farms = custom_homes = custom_yards = 0
    targets, kinds = [], []
    labor_order = list(range(1,137))
    buildings = integer(row(1)[0],6,16)
    for i in range(buildings):
        fields = row(4 if schema>=4 else 3)
        kind, x, y = fields[:3]
        k = integer(kind,0,3)
        kinds.append(k)
        location = point([x,y])
        custom = location!=LOTS[i]
        require(i>=6 or k==(0,0,1,2,3,3)[i], "seeded building kind")
        if custom:
            require(schema>=6 and i>=6 and (k==3 or (k==1 and schema>=9)) and -43<=location[0]<=28 and 11<=abs(location[1])<=35,
                    "custom house position or kind")
            custom_homes += k==3
            custom_yards += k==1
        target = -1
        if schema>=4 and fields[3]!="-1":
            target = integer(fields[3],0,CAPACITY[k]-1)
        targets.append(target)
        homes += k==3
        farms += k==0
    if schema>=6:
        require(schema>=10 or home_active or custom_homes or custom_yards, "redundant construction schema")
        if schema==9:
            require(site_kind==1 or custom_yards, "redundant village version 9")
        require(not home_active or buildings<16, "homestead beyond housing register")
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
    residents, service = {}, {}
    traveling = 0
    if schema>=7:
        census = row(2)
        require(census[0]=="RESIDENTS", "household header")
        count = integer(census[1],0 if schema>=9 else 4,40)
        require(count==4*custom_homes, "incomplete household")
        lots = Counter()
        for _ in range(count):
            record = row(14)
            identity = integer(record[0],1,136)
            home_lot = integer(record[1],6,buildings-1)
            require(identity not in residents and kinds[home_lot]==3, "duplicate resident or invalid home")
            lots[home_lot] += 1
            integer(record[2],18,90)
            member = integer(record[3],0,5000)
            job = -1 if record[4]=="-1" else integer(record[4],0,buildings-1)
            elapsed, duration = integer(record[5],0,20000), integer(record[6],0,20000)
            require(elapsed<=duration, "resident journey clock")
            traveling += elapsed<duration
            points, history = integer(record[7],1,12), integer(record[8],1,32)
            residents[identity] = [text(token) for token in record[9:]][0]
            if member:
                require(member not in service and job==-1, "resident already in service")
                service[member] = identity
            for __ in range(points):
                point(row(2))
            for __ in range(history):
                text(row(1)[0])
        require(all(total==4 for total in lots.values()), "residents per household")
    people = integer(row(1)[0],24,5000)
    require(all(24<member<=people for member in service), "resident member link")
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
        if serial in service:
            require(local and name==residents[service[serial]], "resident service identity")
            allowed_names.add(name)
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
    workers = 88+4*homes-locals_count-int(away)-2*int(home_active)-reserved
    require(living[0]<=100 and workers>=0, "company or labor cap")
    if away:
        stop = 135-local_recruits
        require(workers<=stop and labor_order[stop]==3, "missing reserved civilian before local service tail")
    if schema>=8 and care_fields.get("care_phase"):
        require(carer in residents and kin in residents and (not replacement or replacement in residents),
                "unknown household member")
        require(original<buildings and returning<buildings and care_target<=CAPACITY[kinds[original]]
                and CAPACITY[kinds[returning]]>0, "invalid care workplace")
        if reserved:
            stop = 136-local_recruits-int(away)
            require(workers<=stop-2 and labor_order[stop-2:stop]==[carer,kin], "reserved care workers")
    if home_active:
        end = 136-local_recruits-int(away)-reserved
        require(2<=end<=136 and workers<=end-2 and labor_order[end-2:end]==home_crew,
                "homestead crew must occupy its exact reserved register positions")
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
    report = dict(generation=gen,schema=schema,ordered_march=ordered_march,ticks=ticks,people=people,personal=personal,forces=forces,
                wounded=wounded,fallen=fallen,officer=officer,delay=delay,wagon=wagon,cargo_food=cargo[0],
                cargo_ammunition=cargo[4],pack_food=pack[0],pack_ammunition=pack[4],issued=allocated,
                geometry_migrations=migrated,paused=paused,blocked=blocked,
                staffing_overrides=sum(value!=-1 for value in targets),
                worker_priority_changed=labor_order!=list(range(1,137)),civilian_register=136)
    if schema>=5:
        report.update(held_at=held,duty=duty,shift_lot=lot,shift_seats=seats,shift_cover=cover,shift_rest=rest)
    if schema>=6:
        report.update(home_active=home_active,home_x=home_pos[0],home_y=home_pos[1],home_elapsed=home_elapsed,
                      home_crew=home_crew,home_cart=list(home_pose[0]),home_crew_positions=[list(p) for p in home_pose[1:]],
                      custom_homes=custom_homes,available_civilians=workers)
    if schema>=7:
        report.update(residents=len(residents),residents_serving=len(service),residents_traveling=traveling)
    if schema>=9:
        report.update(custom_yards=custom_yards,site_kind=site_kind,delivery_ticks=delivery,
                      delivery_route=[list(p) for p in route])
    if schema == 12:
        report.update(ridge_tick=ridge_cursor, ridge_closed=bool(ridge_closed), ridge_returning=ridge_returning,
                      ridge_path_points=len(ridge_path))
    report.update(care_fields)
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
                for v in (3,4,5,6,7,8,9,10,11,12)), "story requires one v3, v4, v5, v6, v7, v8, v9, v10, v11 or v12 village record")
    report, context = inspect(inner)
    # Story::load reserializes its whole payload, so a legacy inner Village
    # cannot round-trip through this story reader. Standalone v1 is supported.
    require(report.get("story_page") is None and report["generation"]==1 and report["schema"] in (3,4,5,6,7,8,9,10,11,12),
            "story requires one generation-1 v3, v4, v5, v6, v7, v8, v9, v10, v11 or v12 village record")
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

def canonical_check(raw, executable, scratch=None):
    """Ask the portable live codec about these exact bytes, never the original file."""
    executable = Path(executable).resolve()
    if not executable.is_file():
        raise NativeValidationRequired("Native inspector is missing; no validity verdict")
    try:
        with tempfile.TemporaryDirectory(prefix="rv-schema-",dir=scratch) as temporary:
            candidate = Path(temporary)/"candidate.sav"
            candidate.write_bytes(raw)
            result = subprocess.run([str(executable),str(candidate)],capture_output=True,text=True,timeout=20)
    except (OSError,subprocess.TimeoutExpired) as error:
        raise NativeValidationRequired("Native inspector could not complete; no validity verdict") from error
    if result.returncode==2:
        raise NativeValidationRequired("Native codec reports an unsupported format; preserve the original slot")
    if result.returncode==1:
        raise ValueError("native canonical validation rejected the record")
    if result.returncode!=0 or not result.stdout.startswith("PASS generation="):
        raise NativeValidationRequired("Unexpected native inspector result; no validity verdict")


def recovery_report(raw):
    """Extract display fields only after the complete native ALDER2 check passes."""
    body = raw[24:]
    first = body.find(b"\n")
    require(0<first<80 and re.fullmatch(rb"ALDER2 [0-9a-f]{64}",body[:first]), "recovery header")
    end = body.find(b"\n",first+1)
    require(first<end<=first+8, "recovery length field")
    length = integer(body[first+1:end].decode("ascii"),0,65536)
    nested = body[end+1+length:]
    require(nested[24:].startswith(b"ALDER1 "), "recovery requires one ALDER1 record")
    report, _ = inspect(nested)
    require(report["generation"]==1, "recovery inner generation")
    report.update(generation=struct.unpack_from("<Q",raw,8)[0],story_format="ALDER2",
                  recovery_content_hash=body[7:first].decode("ascii"),recovery_state_bytes=length)
    return report


def war_report(raw):
    """Only called after the native codec has validated every nested state."""
    signature, meta, payload = raw[24:].split(b"\n", 2)
    require(signature == b"ALDER3 COUNCIL-1", "council header")
    length, support, defense, fraction = map(int, meta.split())
    require(0 < length <= 128*1024 and length < len(payload), "council length")
    fields = payload[:length].split(b"\n", 1)[0].split()
    require(fields[:2] == [b"REV-WAR", b"1"] and len(fields) == 10, "regional version")
    home, month, seconds, secure, lost, sent, encounters, outcome = map(int, fields[2:])
    nested = payload[length:]
    if nested[24:].startswith(b"ALDER2 "):
        report = recovery_report(nested)
    else:
        require(nested[24:].startswith(b"ALDER1 "), "council needs an ordinary chapter")
        report, _ = inspect(nested)
    require(report["generation"] == 1, "council inner generation")
    report.update(generation=struct.unpack_from("<Q",raw,8)[0],story_format="ALDER3",
                  campaign_month=month, campaign_seconds=seconds, campaign_fraction=fraction,
                  secure_streak=secure, occupation_streak=lost, shipments_sent=sent,
                  resolved_encounters=encounters, home_region=home, campaign_outcome=outcome,
                  civilian_support=support, local_defense=defense)
    return report


def road_report(raw):
    """Called only after canonical validation, including return load and clock."""
    header, trail, nested = raw[24:].split(b"\n", 2)
    fields = trail.split()
    require(header==b"ALDER4 MILL-ROAD-1" and fields[:2] in ([b"MILL",b"1"],[b"MILL",b"2"]), "road account")
    version = int(fields[1])
    require(len(fields)==(16 if version==1 else 17), "road display fields")
    if nested[24:].startswith(b"ALDER3 "):
        report = war_report(nested)
    elif nested[24:].startswith(b"ALDER2 "):
        report = recovery_report(nested)
    else:
        report, _ = inspect(nested)
    report.update(generation=struct.unpack_from("<Q",raw,8)[0],story_format="ALDER4",
                  mill_account_bytes=len(trail),mill_version=version,
                  mill_food=int(fields[5]),mill_timber=int(fields[6]),mill_funds=int(fields[7]),
                  mill_trades=int(fields[8]),mill_returns=int(fields[9]),
                  mill_donated_food=int(fields[16]) if version==2 else 0)
    return report


def farm_report(raw):
    """Unwrap only after canonical native crop, calendar and road validation."""
    header, crop, nested = raw[24:].split(b"\n", 2)
    require(header == b"ALDER5 HARVEST-1" and crop.startswith(b"FARM 1 "), "farm account")
    if nested[24:].startswith(b"ALDER4 "):
        report = road_report(nested)
    elif nested[24:].startswith(b"ALDER3 "):
        report = war_report(nested)
    elif nested[24:].startswith(b"ALDER2 "):
        report = recovery_report(nested)
    else:
        report, _ = inspect(nested)
    report.update(generation=struct.unpack_from("<Q", raw, 8)[0], story_format="ALDER5",
                  farm_account_bytes=len(crop))
    return report


def orders_report(raw):
    """Display only. Native validation owns identities, stock and courier accounting."""
    header, size, payload = raw[24:].split(b"\n", 2)
    require(header==b"ALDER6 HARVEST-CONTRACTS-1", "standing orders header")
    length = integer(size.decode("ascii"),1,24000)
    require(length<len(payload), "standing orders length")
    ledger, nested = payload[:length], payload[length:]
    fields = ledger.split()
    require(fields[:2]==[b"HARVEST-CONTRACT",b"2"], "standing orders display version")
    require(len(fields)>=11 and len(fields)==11+12*int(fields[10]), "standing orders display fields")
    require(nested[24:].startswith(b"ALDER5 "), "standing orders require one farm journal")
    report = farm_report(nested)
    require(report["generation"]==1, "standing orders inner generation")
    report.update(generation=struct.unpack_from("<Q",raw,8)[0],story_format="ALDER6",
                  contract_version=2,contract_account_bytes=length,
                  contract_last_tick=int(fields[2]),contract_baseline=int(fields[3]),
                  contract_baseline_donated=int(fields[4]),contract_force=int(fields[5]),
                  contract_leader=int(fields[6]),contract_field_approach=int(fields[7]),
                  contract_priority=int(fields[8]),contract_refused=bool(int(fields[9])),
                  contract_receipts=int(fields[10]))
    return report


def inner_report(raw):
    """Read an already verified story nested below ALDER7."""
    for tag, reader in ((b"ALDER6 ", orders_report), (b"ALDER5 ", farm_report),
                        (b"ALDER4 ", road_report), (b"ALDER3 ", war_report),
                        (b"ALDER2 ", recovery_report)):
        if raw[24:].startswith(tag):
            return reader(raw)
    require(raw[24:].startswith(b"ALDER1 "), "Orchard Ridge inner story")
    return inspect(raw)[0]


def orchard_report(raw):
    """Display only after native validation of the road, repair and inventory."""
    header, size, payload = raw[24:].split(b"\n", 2)
    require(header == b"ALDER7 ORCHARD-1", "Orchard Ridge header")
    length = integer(size.decode("ascii"), 1, len(payload)-1)
    fields = payload[:length].split()
    require(len(fields) == 27 and fields[:2] == [b"ORCHARD", b"1"], "Orchard Ridge ledger")
    report = inner_report(payload[length:])
    require(report["generation"] == 1, "Orchard Ridge inner generation")
    report.update(generation=struct.unpack_from("<Q", raw, 8)[0], story_format="ALDER7",
                  orchard_account_bytes=length, orchard_started=int(fields[2]),
                  orchard_last_tick=int(fields[3]), orchard_elapsed=int(fields[4]),
                  orchard_choice=int(fields[5]), orchard_repair=int(fields[6]),
                  orchard_visited=bool(int(fields[7])), orchard_unloaded=bool(int(fields[8])),
                  orchard_food=int(fields[9]), orchard_timber=int(fields[10]),
                  orchard_funds=int(fields[11]), orchard_trades=int(fields[25]))
    return report


def promise_report(raw):
    """Read the receipt only after the native codec has checked the full story."""
    header, size, payload = raw[24:].split(b"\n", 2)
    require(header == b"ALDER8 PROMISE-1", "promise header")
    length = integer(size.decode("ascii"), 1, 2048)
    fields = payload[:length].split()
    keys = ("opened", "attempts", "companion", "hunger_at", "reed", "vale",
            "outcome", "pledge", "baseline_trades", "receipt_trade", "support_before",
            "support_award", "paid_funds", "paid_loyalty", "general", "general_force",
            "general_serial", "general_reply")
    require(len(fields) == len(keys) + 2 and fields[:2] == [b"RIDGE-PROMISE", b"1"],
            "promise ledger")
    report = orchard_report(payload[length:])
    require(report["generation"] == 1, "promise inner generation")
    report.update(generation=struct.unpack_from("<Q", raw, 8)[0], story_format="ALDER8",
                  promise_account_bytes=length)
    report.update(("promise_" + key, int(value)) for key, value in zip(keys, fields[2:]))
    return report


def winter_report(raw):
    """Report the nested promise only after native validation."""
    header, size, payload = raw[24:].split(b"\n", 2)
    require(header == b"ALDER9 WINTER-1", "winter header")
    length = integer(size.decode("ascii"), 1, 2048)
    require(payload[:length].startswith(b"WINTER-SHARE 1 "), "winter ledger")
    report = promise_report(payload[length:])
    require(report["generation"] == 1, "winter inner generation")
    report.update(generation=struct.unpack_from("<Q", raw, 8)[0], story_format="ALDER9",
                  winter_account_bytes=length)
    return report


def validate(raw, native=None, scratch=None):
    if native is not None:
        require(24<len(raw)<=LIMIT+24, "record length")
        canonical_check(raw,native,scratch)
    try:
        report, _ = inspect(raw)
    except NativeValidationRequired:
        if native is None:
            raise
        if raw[24:].startswith(b"ALDER9 "):
            report = winter_report(raw)
        elif raw[24:].startswith(b"ALDER8 "):
            report = promise_report(raw)
        elif raw[24:].startswith(b"ALDER7 "):
            report = orchard_report(raw)
        else:
            report = inner_report(raw)
    if report["schema"]>=6 and native is None:
        raise NativeValidationRequired("Village 6 through 12 requires --native with the current InspectSave executable for canonical geometry and derived poses; no validity verdict")
    if native is not None:
        report["native_canonical"] = True
    return report

if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files",nargs="+")
    parser.add_argument("--native",type=Path,default=os.environ.get("REV_INSPECT_SAVE_EXE"))
    parser.add_argument("--scratch",type=Path,help="Existing folder for disposable native-check candidates")
    args = parser.parse_args()
    code = 0
    for path in args.files:
        try:
            with Path(path).open("rb") as f:
                report = validate(f.read(LIMIT+25),native=args.native,scratch=args.scratch)
            print(path, "PASS", *(f"{k}={v}" for k,v in report.items()))
        except NativeValidationRequired as error:
            print(path,"NATIVE VALIDATION REQUIRED",error,file=sys.stderr)
            if code==0:
                code=2
        except (OSError,ValueError) as error:
            print(path,"REJECT",error,file=sys.stderr)
            code=1
    sys.exit(code)
