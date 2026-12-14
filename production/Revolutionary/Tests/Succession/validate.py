"""Read-only semantic checks for the 18 Neon v1 examples. No native calls."""
from copy import deepcopy
import json
from pathlib import Path
import sys

SOURCE = Path(__file__).with_name("succession_cases.reconciled.json")
OFFICES = {"lieutenant", "sergeant"}
SON = "patriot_00001"

def validate(doc):
    errors, conflicts = [], set()
    def require(ok, detail):
        if not ok:
            errors.append(f"{where} {detail}")
    where = "file"
    cases = doc["cases"]
    require(doc["schema"] == "revolutionary.founder_companion_acceptance.v1", "schema")
    require(sorted(r["id"][:8] for r in cases) == [f"case_{i:02d}_" for i in range(1,19)], "case set")
    for row in cases:
        key = row["id"][5:7]
        a,b,x = row["before"],row["after"],row["action"]
        for side, state in (("before",a),("after",b)):
            where = f"{key}.{side}"
            cmd = state["command"]
            party = {m["id"]:m for m in state["party"]}
            require(len(party)==len(state["party"]), "duplicate ID")
            active = {i for i,m in party.items() if m["status"]=="active"}
            reserved = sum(m["status"] in {"active","wounded","captured"} for m in party.values())
            require(len(active)==state["enlisted"] and reserved <= state["party_cap"] == 100, "roster/cap")
            for source in ("local","outside"):
                require(sum(m["source"]==source and m["status"]!="fallen" for m in party.values())==state[source+"_enlisted"],"mobilized count")
            founder,*officers = state["officers"]
            require(founder["id"]=="founder" and {o["role"] for o in officers}==OFFICES,"offices")
            ids = [o["member_id"] for o in officers]
            require(len(ids)==len(set(ids)), "double office")
            for o in officers:
                m=party[o["member_id"]]
                require(all(m[k]==o[k] for k in ("health","status","loyalty")), "stale officer")
                require(m["status"]!="active" or m["role"]==o["role"], "office mismatch")
            for m in [founder,*party.values()]:
                dead=m["status"]=="fallen"
                require((m["health"]==0)==dead and 0<=m["health"]<=100, "health")
                if dead and state["save_version"]!=2:
                    require(m["death_cause"] and m["death_date"],"death record")
            care=sum(m["status"]=="wounded" for m in [founder,*party.values()])
            require(care==state["care_labor_reserved"] and state["available_workers"]==state["population"]-state["local_enlisted"]-care,"care/labor")
            forces={}
            for force in state["autonomous_forces"]:
                require(force["commander_id"] in force["member_ids"] and force["strength"]==len(force["member_ids"]) and force["outside_player_control"],"force")
                for i in force["member_ids"]:
                    require(i not in forces,"duplicate force")
                    forces[i]=force["id"]
            require(forces=={i:m["force_id"] for i,m in party.items() if m["status"]=="independent"},"force ownership")
            require(all(m["force_id"]==forces.get(i,"") for i,m in party.items()),"force binding")
            field=founder["status"]=="field"
            require(cmd["founder_in_field"]==field==cmd["field_risk_warning_acknowledged"],"exposure")
            eligible=[i for i in ids if i in active]
            pov=cmd["first_person_officer_id"]
            require(pov is None or pov in eligible,"illegal POV")
            dead=founder["status"]=="fallen"
            if founder["status"] in ("headquarters","field"):
                leader,mode="founder","founder"
            else:
                leader=SON if SON in active else next(iter(eligible),None)
                mode="council" if not leader else "permanent_succession" if dead else "regency"
            require((leader,mode,dead)==(cmd["leader_id"],cmd["leadership_mode"],cmd["permanent_succession"]),"succession")
            if leader and leader==pov:
                conflicts.add(where+" simultaneous leader and POV")
        where=key
        old,new=({m["id"]:m for m in s["party"]} for s in (a,b))
        require(old.keys()==new.keys() and all(old[i]["name"]==new[i]["name"] for i in old),"identity changed")
        require(a["autonomous_forces"]==b["autonomous_forces"],"independent force changed")
        member=x.get("member_id")
        action=x["type"]
        outcome = row["expected_outcome"]
        require(outcome in {"accepted","rejected"},"unknown result")
        if outcome=="rejected":
            require(a==b,"rejection mutated state")
            require(key in {"01","03","06","07","13","14","15","17","18"},"unexpected rejection")
            rejected={
                "01":("deploy_founder_to_field",lambda: not x["risk_warning_acknowledged"]),
                "03":("take_first_person_control",lambda: x["target_id"]=="founder"),
                "06":("promote_commander",lambda: old[member]["status"]=="captured"),
                "07":("assign_officer_role",lambda: old[member]["status"]=="wounded"),
                "13":("founder_recover",lambda: a["officers"][0]["status"]=="fallen"),
                "14":("revive_or_heal_member",lambda: a["save_version"]==2 and old[member]["status"]=="fallen"),
                "15":("recall_independent_commander",lambda: old[member]["force_id"]==x["force_id"]),
                "17":("return_prisoner",lambda: x["return_id"] in a["processed_return_ids"]),
                "18":("assign_officer_role",lambda: old[member]["role"] in OFFICES-{x["role"]}),
            }
            require(key in rejected and action==rejected[key][0] and rejected[key][1](),"wrong rejection premise")
            continue
        require(key in {"02","04","05","08","09","10","11","12","16"} and a!=b,"unexpected acceptance")
        f,g=a["officers"][0],b["officers"][0]
        if action=="deploy_founder_to_field":
            require(x["risk_warning_acknowledged"] and f["status"]=="headquarters" and g["status"]=="field","deployment")
        elif action=="incapacitate_companion":
            require(old[member]["status"]=="active" and new[member]["status"]=="wounded" and new[member]["health"]==x["new_health"] and new[member]["family_impact"],"wound")
        elif action.startswith("capture_"):
            require(x["encounter_outcome"]=="lost" and not x["evacuated"] and (new[member] if member else g)["status"]=="captured","capture")
        elif action=="incapacitate_founder":
            require(f["status"]=="field" and g["status"]=="wounded" and g["health"]==x["new_health"],"founder wound")
        elif action=="founder_recover":
            require(f["status"]=="wounded" and g["status"]=="headquarters" and g["health"]==x["new_health"],"recovery")
        elif action=="kill_founder":
            require(f["status"]=="field" and g["status"]=="fallen" and all(g[k]==x[k] for k in ("death_cause","death_date")),"death")
        elif action=="return_prisoner":
            ticket=x["return_id"]
            require(old[member]["status"]=="captured" and new[member]["status"]=="active","release")
            require(ticket not in a["processed_return_ids"] and b["processed_return_ids"]==a["processed_return_ids"]+[ticket],"exchange replay")
            require(b["carried_goods_returned"]=={k:v+x["returned_goods"][k] for k,v in a["carried_goods_returned"].items()},"goods duplicated")
        else: require(False,"unrecognized acceptance")
    return errors, conflicts

def main():
    doc=json.loads((Path(sys.argv[1]) if len(sys.argv)>1 else SOURCE).read_text("utf-8-sig"))
    errors,conflicts=validate(doc)
    print(len(doc["cases"]),"cases /",len(errors),"fixture errors /",len(conflicts),"Family.h conflicts")
    for msg in errors+sorted(conflicts): print(msg)
    for num,field in [(1,"community_support"),(16,"goods"),(18,"office")]:
        trial=deepcopy(doc)
        b=next(c for c in trial["cases"] if c["id"].startswith(f"case_{num:02d}_"))["after"]
        if field=="goods": b["carried_goods_returned"]["food"]+=4
        elif field=="office": b["officers"][2]["member_id"]=SON
        else: b[field]+=1
        if not set(validate(trial)[0])-set(errors):
            raise RuntimeError("Negative control missed: "+field)
    trial=deepcopy(doc)
    state=next(c for c in trial["cases"] if c["id"].startswith("case_02_"))["after"]
    state["command"]["first_person_officer_id"]="founder"
    if not set(validate(trial)[0])-set(errors): raise RuntimeError("Founder POV accepted")
    trial=deepcopy(doc)
    state=next(c for c in trial["cases"] if c["id"].startswith("case_08_"))["after"]
    state["command"]["first_person_officer_id"]=state["command"]["leader_id"]
    if not any(e.startswith("08.after ") for e in validate(trial)[1]):
        raise RuntimeError("Dual duty accepted")
    print("5 negative controls detected")
    return 1 if errors else 2 if conflicts else 0

if __name__=="__main__": sys.exit(main())
