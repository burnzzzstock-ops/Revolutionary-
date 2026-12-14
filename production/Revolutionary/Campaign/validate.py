"""Validate Alder Brook content offline with Python 3.10+. No installation needed."""
from argparse import ArgumentParser
from copy import deepcopy
from itertools import product
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent

def check(condition, why):
    if not condition:
        raise ValueError(why)

def unique_keys(pairs):
    obj = dict(pairs)
    check(len(obj) == len(pairs), "duplicate JSON key")
    return obj

def read(file):
    return json.loads(file.read_text(encoding="utf-8-sig"), object_pairs_hook=unique_keys,
                      parse_constant=lambda word: check(False, f"nonfinite value {word}"))

def equal(a,b):
    return json.dumps(a,sort_keys=True)==json.dumps(b,sort_keys=True)

def shape(data,s,defs,at="$"):
    """Evaluate just the keywords used in the bundled, closed 2020-12 schema."""
    supported = {"$schema","title","$defs","$ref","type","const","enum","pattern","minimum","maximum",
                 "minLength","items","minItems","maxItems","uniqueItems","required","properties",
                 "minProperties","additionalProperties"}
    check(not set(s)-supported, f"{at} unsupported schema keyword {set(s)-supported}")
    if "$ref" in s:
        check(s["$ref"].startswith("#/$defs/") and len(s)==1, f"{at} reference")
        return shape(data,defs[s["$ref"].split("/")[-1]],defs,at)
    if "const" in s:
        check(equal(data,s["const"]), f"{at} must equal {s['const']}")
    if "enum" in s:
        check(any(equal(data,v) for v in s["enum"]), f"{at} invalid selection {data}")
    if "type" not in s:
        return
    kind = {"integer":int,"string":str,"object":dict,"array":list}[s["type"]]
    check(type(data) is kind,f"{at} expected {s['type']}")
    if kind is dict:
        fields=s["properties"]
        check(s["additionalProperties"] is False and set(data)<=set(fields),f"{at} unknown fields {set(data)-set(fields)}")
        check(set(s.get("required",[]))<=set(data), f"{at} missing {set(s.get('required',[]))-set(data)}")
        check(len(data)>=s.get("minProperties",0),f"{at} empty cost")
        for k,v in data.items():
            shape(v,fields[k],defs,at+"."+k)
    elif kind is list:
        check(s.get("minItems",0)<=len(data)<=s.get("maxItems",len(data)),f"{at} item count")
        if s.get("uniqueItems"):
            check(len({json.dumps(i,sort_keys=True) for i in data})==len(data), f"{at} duplicate item")
        for i,v in enumerate(data):
            shape(v,s["items"],defs,f"{at}[{i}]")
    elif kind is str:
        check(len(data)>=s.get("minLength",0) and re.search(s.get("pattern",""),data),f"{at} string")
    elif kind is int:
        check(s.get("minimum",data)<=data<=s.get("maximum",data),f"{at} range")

def indexed(rows):
    result={r["id"]:r for r in rows}
    check(len(rows)==len(result),"duplicate ID")
    return result

def member(n):
    return f"patriot_{n:05d}"

def validate(p,s):
    shape(p,s,s["$defs"])
    actors=indexed(p["companions"])
    r=p["rules"]
    f=p["founder"]
    expected=["Nathaniel Mercer","Isaac Ward","William Cooper","Caleb Warren","Joseph Carter","Benjamin Webb",
              "Ephraim Ellis","Daniel Sawyer","Josiah Hayes","Peter Mason","Henry Fletcher","Abel Reed"]
    check({member(i):n for i,n in enumerate(expected,1)}=={k:v["name"] for k,v in actors.items()},"roster identity drift")
    check([f["son"],f["trusted_sergeant"]]==[member(1),member(2)],"founder ties")
    roles={member(1):"lieutenant",member(2):"sergeant"}
    for k,v in actors.items():
        check(v["role"]==roles.get(k,"companion"),f"{k} opening appointment")
        targets=[edge["target"] for edge in v["relationships"]]
        check(len(set(targets))==len(targets) and k not in targets, f"{k} relationship duplicate/self")
        for t in targets:
            if t=="founder":
                check(k in roles,"unknown founder tie")
            else:
                check(t in actors and any(x["target"]==k for x in actors[t]["relationships"]), f"{k} missing reciprocal tie {t}")
    pos=r["possession"]
    check(set(pos["roles"])==set(roles.values()) and pos["status"]=="active" and
          all(pos[k] for k in ("requires_living","requires_current_appointment","requires_personal_command")), "unsafe possession")
    com=r["commission"]
    check(com["outside_player_control"] and not com["allow_direct_orders"] and not com["allow_recall"],"general control")
    check({a["id"]:a["condition"] for a in com["request"]["answers"]}==
          {"defer":"short_of_provisions","accept":"guarding_roads_and_supplied","decline":"other_priority"},"request replies")
    areas=indexed(p["regions"])
    check(set(areas)=={"massachusetts","hudson","pennsylvania","virginia","north_carolina","south_carolina","georgia"}
          and p["setting"]["region_id"]=="massachusetts","region IDs")
    sources=indexed(p["sources"])
    citations={claim["source_id"] for a in areas.values() for claim in a["history"]}
    check(citations==set(sources) and len({x["url"] for x in sources.values()})==len(sources),"missing or orphan source")
    m=p["mission"]
    stages=indexed(m["stages"])
    events=indexed(p["events"])
    check(m["route_id"]==r["route"]["id"],"unresolved wagon")
    step=m["entry_stage"]
    chain=[]
    while step is not None:
        check(step in stages and step not in chain,"missing stage or cycle")
        chain.append(step)
        step=stages[step]["next"]
    check(chain==["bread","muster","dispatch","crossing","defense","repairs","departure"],"stage order")
    check([stages[k]["event_id"] for k in chain]==["flour_book","forge_book","return_fare","last_cart",None,"span_account","seven_places"],"event sequence")
    check({x["id"]:(x["trigger"],x["route"]) for x in m["outcomes"]}==
          {"held":("friendly_at_encounter_end","inspection"),"withdrawn":("enemy_bridge_only","interrupted"),
           "occupied":("enemy_village","interrupted")},"encounter branches")
    all_ids=["founder",m["route_id"],*actors,*stages,*events,*areas,*sources]
    choices=indexed([c for e in events.values() for c in e["choices"]])
    expected_choices=["sealed_tally","two_witnesses","cash_wage","board_wage","both_fares","fodder_terms",
                      "cart_passage","walking_party","fresh_boards","salvage_crew","separate_roll","common_table"]
    check(list(choices)==expected_choices,"choice IDs or order")
    all_ids.extend(choices)
    check(len(all_ids)==len(set(all_ids)),"global ID collision")
    check([stages[k]["event_id"] for k in chain if k!="defense"]==list(events),"missing or misordered event")
    seen=set()
    for k,e in events.items():
        check(stages[e["stage"]]["event_id"]==k and e["speaker"] in actors and e["once"],f"{k} unresolved event")
        check(len({c["label"] for c in e["choices"]})==2,f"{k} duplicate option")
        for c in e["choices"]:
            key=c["id"]
            check(c["store"]==("army" if key=="walking_party" else "village"),f"{key} wrong payment store")
            check(c["cost"] and all(type(v) is int and v>0 for v in c["cost"].values())
                  and set(c["cost"])<=set(r["opening"][c["store"]]), f"{key} invalid debit")
            targets=[x["target"] for x in c["loyalty"]]
            seen.update(targets)
            check(set(targets)<=actors.keys() and len(targets)==len(set(targets)) and c["support"]!=0, f"{key} reactions")
            effect={"cart_passage":"hold_route","fresh_boards":"repair_route","salvage_crew":"repair_route",
                    "separate_roll":"commission"}.get(key,"spend")
            check(c["effect"]==effect and c["hold_seconds"]==(12 if effect=="hold_route" else 0), f"{key} effect")
    check(seen==actors.keys(),"unrepresented companion")
    check(choices["separate_roll"]["cost"]==com["cost"]==dict(funds=57,food=28,ammunition=42),"duplicate or wrong commission cost")
    check({c["effect"] for c in events["seven_places"]["choices"]}=={"commission","spend"} and
          all(c["effect"]=="repair_route" for c in events["span_account"]["choices"]),"missing recovery or commission")

def pay(store,cost):
    check(all(store.get(k,0)>=v>0 for k,v in cost.items()),"unaffordable")
    for k,v in cost.items():
        store[k]-=v

def credit(store,goods):
    for k,v in goods.items():
        store[k]=store.get(k,0)+v

def can_view(rule,role,status,health,appointed,personal):
    return role in rule["roles"] and status==rule["status"] and health>0 and appointed and personal

def transfer_preview(active,leader,volunteers,loyalty,health,rule):
    ids=[leader]+list(volunteers)
    check(len(ids)==len(set(ids))==1+rule["volunteers"] and set(ids)<=active and
          all(health[x]>0 for x in ids) and loyalty[leader]>=rule["min_loyalty"],"ineligible detachment")
    return set(ids)

def settle(state,event,c):
    check(event["id"] not in state["log"] and c in event["choices"],"repeated or foreign choice")
    pay(state[c["store"]],c["cost"])
    state["log"][event["id"]]=c["id"]
    state["support"]=min(100,max(0,state["support"]+c["support"]))
    for x in c["loyalty"]:
        k=x["target"]
        if k in state["loyalty"] and state["health"][k]>0:
            state["loyalty"][k]=min(100,max(0,state["loyalty"][k]+x["delta"]))

def budget(p,bits,origin,priority,show=False):
    """One controlled opening budget, with a single trip and a friendly crossing after combat.
    Isolate authored transactions from production, maintenance, casualties and battle spending.
    """
    r=p["rules"]
    opening=r["opening"]
    people=indexed(p["companions"])
    active={member(n) for n in range(1,opening["local_enlisted"]+1)}
    health={k:100 for k in active}
    health[member(2)]=74  # deliberately wounded transfer fixture
    state=dict(village=opening["village"].copy(),army=opening["army"].copy(),log={},support=opening["community_support"],
               loyalty={k:v["loyalty"] for k,v in people.items()},health=health)
    v,a=state["village"],state["army"]
    pay(v,r["farm_cost"])
    jobs=sum((count+(k=="farm"))*opening["workers_each"][k] for k,count in opening["staffed"].items())
    workers=opening["population"]-opening["local_enlisted"]-(origin=="local")
    check(jobs==19 and jobs<=workers,"workforce shortfall")
    co=r["commission"]
    route=r["route"]
    if show:
        print("The Return Fare | opening ledger only | no production or combat ticks")
        print(f"One more farm. After {origin} recruitment, {workers} available workers for {jobs} jobs.")
    for i,(e,bit) in enumerate(zip(p["events"],bits,strict=True)):
        c=e["choices"][bit]
        group=set()
        if c["effect"]=="commission":
            group=transfer_preview(active,member(2),[member(n) for n in range(3,9)],state["loyalty"],health,co)
        opening_balance=state[c["store"]].copy()
        settle(state,e,c)
        check(all(state[c["store"]][k]==qty-c["cost"].get(k,0) for k,qty in opening_balance.items()),"debit mismatch")
        if show:
            print(f"{i+1}. {e['title']} | {c['label']}".replace("’", "'"))
            print(f"   {c['store']} pays {c['cost']} | support {state['support']}")
        if i==1:
            charge=r["recruitment"][origin]
            check(len(active)<r["world"]["band_cap"],"personal band full")
            pay(v,charge)
            credit(a,{k:charge[k] for k in a})
            active.add(member(25))
            health[member(25)]=100
        if i==2:
            reserve=route["reserves"][priority]
            before={k:v[k]+a[k] for k in a}
            cargo={k:max(0,min(cap,v[k]-reserve[k],max(route["target_min"][k],len(active)*route["target_each"][k])-a[k]))
                   for k,cap in route["max_load"].items()}
            check(sum(cargo.values())>0,"no wagon load")
            pay(v,{k:q for k,q in cargo.items() if q})
            check(all(v[k]+a[k]+cargo[k]==before[k] and v[k]>=reserve[k] for k in cargo),"loading imbalance")
            if show:
                print(f"   {priority} wagon carries {cargo}")
            credit(a,cargo)
            cargo.clear()
            check(all(v[k]+a[k]==before[k] for k in before),"delivery imbalance")
        if i==3 and show:
            print(f"   Return leg {route['seconds_per_leg']} seconds plus {c['hold_seconds']} held. Assume bridge held.")
        if group:
            active-=group
            supplied={k:c["cost"][k] for k in a}
            check(len(active)==18 and len(group)==7 and not active.intersection(group) and health[member(2)]==74,"handoff identity")
            check(all(v[k]+supplied[k]==opening_balance[k] for k in supplied),"force goods imbalance")
            if show:
                print(f"   Isaac Ward leaves with six volunteers, health {health[member(2)]}, stores {supplied}.")
        if i==5:
            check(len(active)==(18 if group else 25),"headcount")
    check(len(state["log"])==6 and min(*v.values(),*a.values())>=0,"unsound ledger")
    if show:
        print(f"Final village {v} | army {a}")
        print(f"Personal band {len(active)} | independent {len(group)} | civilian pool {workers}")
        for k in (member(5),member(9)):
            print(f"{people[k]['name']} loyalty {state['loyalty'][k]}")
    return v,a,state["support"]

def refused(fn,*args):
    try:
        fn(*args)
    except (ValueError,KeyError):
        return
    raise ValueError("expected rejection")

def probes(p,s):
    mutations=[
        (("companions",1,"id"),member(1)),
        (("companions",3,"relationships",0,"target"),member(95)),
        (("companions",3,"role"),"sergeant"),
        (("companions",5,"possessable"),True),
        (("rules","possession","roles"),["lieutenant","sergeant","companion"]),
        (("rules","commission","outside_player_control"),False),
        (("rules","world","band_cap"),101),
        (("rules","world","battle_total_target"),15000),
        (("events",0,"choices",0,"cost"),{}),
        (("events",0,"choices",0,"cost"),{"food":-2}),
        (("events",1,"choices",1,"cost"),{"food":0}),
        (("events",3,"choices",1,"store"),"village"),
        (("events",1,"once"),False),
        (("events",2,"speaker"),member(33)),
        (("events",1,"choices",0,"loyalty",0,"target"),member(85)),
        (("events",5,"choices",0,"cost","food"),27),
        (("mission","stages",4,"next"),"dispatch"),
        (("mission","route_id"),"ghost"),
        (("regions",3,"history",0,"source_id"),"ghost"),
        (("events",4,"choices",0,"id"),"sealed_tally")
    ]
    for path,bad in mutations:
        copy=deepcopy(p)
        parent=copy
        for k in path[:-1]:
            parent=parent[k]
        parent[path[-1]]=bad
        refused(validate,copy,s)
    pos=p["rules"]["possession"]
    for role,status,health,appointed,personal in product(("lieutenant","sergeant","founder","commander","companion"),
        ("independent","active","fallen"),(0,74),(False,True),(False,True)):
        expected=role in ("lieutenant","sergeant") and status=="active" and health>0 and appointed and personal
        check(can_view(pos,role,status,health,appointed,personal)==expected,"possession boundary")
    event=p["events"][0]
    fixture=dict(village={"food":24,"funds":4},support=99,health={member(5):0},loyalty={member(5):55},log={})
    settle(fixture,event,event["choices"][0])
    check(fixture["support"]==100 and fixture["loyalty"][member(5)]==55,"bound or absent actor")
    saved=json.loads(json.dumps(fixture))
    saved["village"]["food"]=100
    original=deepcopy(saved)
    refused(settle,saved,event,event["choices"][1])
    check(saved==original,"repeated choice mutated a reloaded ledger")
    fixture["log"].clear()
    original=deepcopy(fixture)
    refused(settle,fixture,event,event["choices"][1])
    check(fixture==original,"partial debit")
    ids=[member(n) for n in range(1,8)]
    hp=dict.fromkeys(ids,74)
    rule=p["rules"]["commission"]
    for active,vol,loyalty,health in [(set(ids),ids[:-1],80,hp),(set(ids),ids[1:],59,hp),
                                    (set(ids[1:]),ids[1:],80,hp),(set(ids),ids[1:],80,{**hp,ids[6]:0})]:
        refused(transfer_preview,active,ids[0],vol,{ids[0]:loyalty},health,rule)
    return len(mutations)

def main():
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("pack",nargs="?",type=Path,default=ROOT/"campaign.json")
    parser.add_argument("--demo",type=str.upper,metavar="AABBAB",help="print one illustrative six-choice ledger, A or B per scene")
    parser.add_argument("--source",choices=["local","outside"],default="local")
    parser.add_argument("--priority",choices=["reserve","balanced","army"],default="balanced")
    args=parser.parse_args()
    try:
        p=read(args.pack)
        s=read(ROOT/"campaign.schema.json")
        validate(p,s)
        print(f"PASS schema, IDs, 12 companions, 6 scenes, 7 stages, 7 regions, {len(p['sources'])} citations")
        count=0
        for bits,source,priority in product(product((0,1),repeat=6),("local","outside"),p["rules"]["route"]["reserves"]):
            budget(p,bits,source,priority)
            count+=1
        print(f"PASS {count} opening budgets | 64 choice paths x 2 recruit sources x 3 reserves")
        print(f"PASS {probes(p,s)} rejected mutations, 120 control cases, repeat, shortfall and transfer guards")
        if args.demo is not None:
            check(re.fullmatch("[AB]{6}",args.demo),"--demo needs exactly six A or B letters")
            budget(p,[int(x=="B") for x in args.demo],args.source,args.priority,True)
    except (ValueError,TypeError,IndexError,KeyError,OSError) as exc:
        parser.exit(1,f"FAIL {exc}\n")

if __name__=="__main__":
    main()
