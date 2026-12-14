"""Validate a Return Fare capture and compute nearest-rank frame statistics."""
import csv, hashlib, json, math, statistics, struct, sys
from pathlib import Path


def check(condition, message):
    if not condition:
        raise ValueError(message)


def stats(series):
    a=sorted(series)
    check(a and all(math.isfinite(v) and v>=0 for v in a),"invalid sample")
    return dict(n=len(a),mean=statistics.fmean(a),maximum=a[-1],
                **{f"p{p}":a[math.ceil(len(a)*p/100)-1] for p in (50,95,99)})


def read(path):
    with path.open(encoding="utf-8-sig",newline="") as f:
        return list(csv.DictReader(f))


def validate(d):
    scene=json.loads((d/"scene.json").read_text())
    memory=read(d/"memory.csv")
    check("CHAPTER_CAPTURE_OK" in (d/"engine.log").read_text() and not (d/"stderr.txt").stat().st_size,"engine errors")
    check(scene["display"]!="headless" and scene["gpu"] and scene["vsync"]==scene["fps_cap"]==0,"renderer")
    for asset in ["EnglishBarn","TimberBridge","TimberDwelling","SupplyWagon","VillageSmithy"]:
        check(asset in scene["village_library"] and scene["village_instances"].get(asset,0)>0,"missing "+asset)
    for tag in ("defense","village","officer"):
        buf=(d/(tag+".png")).read_bytes()
        check(buf[:8]==b"\x89PNG\r\n\x1a\n" and struct.unpack(">II",buf[16:24])==(2560,1440)
              and scene[tag+"_image"]==[2560,1440,0],"invalid screenshot "+tag)
    results={}
    for tag in ("village","officer"):
        v=scene[tag]
        a,b=v["start"],v["end"]
        fighting=tag=="officer"
        check(v["invalid_frames"]==0,tag+" changed state")
        for x in (a,b):
            check(x["resolution"]==[2560,1440] and x["scale"]==1 and x["buildings"]==8 and x["routes"]==1,"environment")
            check(x["battle"]==x["first_person"]==x["enemy_renderer"]==fighting and
                  not (x["paused"] or x["journal"] or x["party_panel"]),"view")
            check(x["workers"]+x["local_enlisted"]==x["population"] and
                  x["active_party"]==x["enlisted"]==x["patriots_alive"],"population")
        check(b["elapsed_s"]>a["elapsed_s"] and b["food"]!=a["food"],"economy frozen")
        if fighting:
            check(a["stage"]==b["stage"]=="defense" and b["battle_seconds"]>a["battle_seconds"]
                  and a["controlled"]==b["controlled"]==0 and b["enemy_active"]>0,"officer")
            if scene["requested_s"]>=15:
                check(b["shots"]>a["shots"],"no exchange")
        else:
            check(a["stage"]==b["stage"]=="dispatch" and b["wagon_progress"]>a["wagon_progress"]
                  and b["cargo_food"]>0 and b["wagon_position"]!=a["wagon_position"],"wagon")
        rows=read(d/(tag+".csv"))
        check(v["samples"]==len(rows)>0,"frame count")
        prev=v["start_us"]
        for row in rows:
            dt=int(row["frame_us"])
            check(dt>0 and prev+dt==int(row["end_us"]),"clock discontinuity")
            check(float(row["draws"])>0 and float(row["primitives"])>0,"no render")
            check((int(row["active_enemies"])>0)==fighting,"enemy active")
            prev+=dt
        check(prev==v["end_us"] and prev-v["start_us"]>=scene["requested_s"]*1e6,"partial time")
        times=[int(r["frame_us"])/1000 for r in rows]
        mem=[r for r in memory if r["phase"]==tag]
        check(len(mem)>scene["requested_s"]*3 and all(int(r["working_set_bytes"])>0 for r in mem),"memory")
        out=dict(frame_ms=stats(times),seconds=math.fsum(times)/1000,
                 render_rate_hz=1000/statistics.fmean(times),above_60hz=sum(t>1000/60 for t in times),
                 above_33ms=sum(t>100/3 for t in times),above_50ms=sum(t>50 for t in times),
                 shots_delta=b["shots"]-a["shots"],start=a,end=b)
        for k in ("working_set_bytes","private_bytes"):
            out[k.replace("_bytes","_mib")]=stats([int(r[k])/2**20 for r in mem])
        for k in ("draws","primitives","viewport_cpu_ms","viewport_gpu_ms","static_bytes","video_bytes"):
            out[k]=stats([float(r[k]) for r in rows])
        results[tag]=out
        print(d.name,tag,out["frame_ms"],"rate",round(out["render_rate_hz"],2),
              "misses",out["above_60hz"],"max MiB",out["working_set_mib"]["maximum"],
              "private",out["private_mib"]["maximum"],"shots delta",out["shots_delta"])
    result=dict(views=results,hardware={k:scene[k] for k in ("engine","gpu","cpu","api","driver","renderer","display")},
                sha256={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in d.iterdir()
                        if p.suffix in (".png",".csv",".gd") or p.name=="scene.json"},
                scope="Uncapped offscreen post-draw intervals, small 0.4 chapter only. No presentation or input latency measurement.")
    (d/"summary.json").write_text(json.dumps(result,indent=2))


for folder in sys.argv[1:]:
    validate(Path(folder))

