"""Evidence for one predeclared, local comparison. Never render or adopt here."""
import math
from pathlib import Path
import re
import time
import wave

import review_audio as audio
from review_queue import atomic, digest, load, paused, require, safe


def number(x):
    return type(x) in (int, float) and math.isfinite(x)


def objective(o):
    require(isinstance(o,dict),"objective must be an object")
    fields={"metric","minimum_db","setup_sha256","windows"}
    require(set(o)==fields,f"objective missing {sorted(fields-set(o))}, unsupported {sorted(set(o)-fields)}")
    require(isinstance(o["setup_sha256"],str) and re.fullmatch("[a-f0-9]{64}",o["setup_sha256"]),
            "objective.setup_sha256 must be a lowercase SHA-256 digest")
    require(o["metric"] in ("attack_db","rest_db","stem_margin_db"),
            "objective.metric must be attack_db, rest_db or stem_margin_db")
    require(number(o["minimum_db"]) and o["minimum_db"]>0,"objective.minimum_db must be positive")
    require(isinstance(o["windows"],list) and 5<=len(o["windows"])<=64,"missing risk windows")
    roles=set()
    for w in o["windows"]:
        require(set(w)=={"role","start","seconds","rests","attacks"} and
                all(number(w[k]) for k in ("start","seconds")) and
                0<=w["start"] and .5<=w["seconds"]<=12,"bad window")
        roles.add(w["role"])
        for key in ("rests","attacks"):
            require(isinstance(w[key],list) and len(w[key])<=128,"bad cues")
            for lo,hi in w[key]:
                require(number(lo) and number(hi) and 0<=lo<hi<=w["seconds"],"bad cue")
        if w["role"]=="stop":
            require(w["rests"],"missing stop cue")
        if w["role"]=="pickup":
            require(w["attacks"],"missing pickup cue")
        if w["role"] in ("control","changed") and o["metric"]!="stem_margin_db":
            require(w["attacks" if o["metric"]=="attack_db" else "rests"], "missing objective cue")
    require(roles=={"changed","pickup","decay","stop","control"},"incomplete window roles")
    controls=[w for w in o["windows"] if w["role"]=="control"]
    for a in controls:
        for b in o["windows"]:
            if b["role"]=="changed":
                require(a["start"]>=b["start"]+b["seconds"] or b["start"]>=a["start"]+a["seconds"],
                        "control overlaps test")


def make_request(work,job,midi,folder,manifest,outcome):
    objective(job["objective"])
    pairs={h["index"]:h for h in manifest["handoff"]}
    candidates=[]
    for i in outcome["shortlist"]:
        h=pairs[i]
        require(h["minimum_reader"] in (None,"Review34"),"unsupported reader")
        row=manifest["results"][i-1]
        probes=[]
        edges=[]
        for block in row["evidence"]:
            for p in block["patch_evidence"]:
                event=next(e for e in block["events"] if e["index"]==p["index"])
                motion=event["motion"]
                edges.append(p["attack_seconds"])
                if motion["start_ms"]:
                    edges.append(p["attack_seconds"]-motion["start_ms"]/1000)
                if motion["release_ms"]:
                    edges.extend((p["release_seconds"],p["release_seconds"]-motion["release_ms"]/1000))
                if p["status"]!="within measured band" or p["response_changed"]:
                    probes.append(dict(lane=p["lane"],section=p["section"],index=p["index"],
                                       written=p["written"],tick=event["location"]["tick"],track=block["track"],
                                       original_tick=event["original"]["tick"],
                                       controllers=p["attack"]["values"],calibration_id=p["calibration_id"],
                                       duration=p["duration"],velocity=p["velocity"],
                                       trigger=p["trigger"],attack=p["attack_seconds"]))
        candidates.append(dict(index=i,path=str(safe(folder/h["midi"])),sha256=h["midi_sha256"],
                               probes=probes,changes=edges))
    req=dict(schema="mg.render/1",key=work.name,id=job["id"],kit=job["kit"],mix=job["mix"],
             objective=job["objective"],reference=dict(path=str(midi),sha256=job["midi"]["sha256"]),
             candidates=candidates)
    file=work/"render-request.json"
    if file.exists():
        existing=load(file)
        existing.pop("cached_reference",None)
        require(existing==req,"render request drift")
    else:
        atomic(file,req)
    return file


class Budget:
    def __init__(self,seconds):
        self.end=time.monotonic()+seconds

    def remaining(self):
        seconds=self.end-time.monotonic()
        if seconds<=0:
            raise TimeoutError("measurement budget exhausted")
        require(not paused(),"QUIET")
        return seconds


def validate_binding(side,req,sha,files,stem=False):
    setup=req["objective"]["setup_sha256"]
    require(side["midi_sha256"]==sha and side["setup_sha256"]==setup and
            side["kit"]==req["kit"] and side["mix"]==req["mix"] and number(side["origin"]) and
            isinstance(side["pass_id"],str) and side["pass_id"], "wrong render binding")
    path=safe(side["wav"])
    require(Path(side["wav"]).is_absolute() and path.suffix.lower()==".wav" and path not in files
            and path.is_file() and digest(path)==side["sha256"],"reused, missing or stale audio")
    files[path]=side["sha256"]
    with wave.open(str(path),"rb") as stream:
        fmt=(stream.getframerate(),stream.getsampwidth(),stream.getnchannels(),
             stream.getnframes(),side["origin"])
    if not stem:
        for k in ("target_stem","backing_stem"):
            if req["objective"]["metric"]=="stem_margin_db" or k in side:
                require(k in side and side[k]["pass_id"]==side["pass_id"] and
                        validate_binding(side[k],req,sha,files,True)==fmt,"missing or unaligned stem")
    return fmt


def check_probes(c,receipt,req,files,budget,staged=None,rate=None):
    if not c["probes"]:
        return
    # Require a separate, digest-bound isolated attack measurement for each uncovered event.
    probes=receipt.get("isolated",{}).get(c["sha256"],[])
    require(len(probes)==len(c["probes"]),"missing isolated patch evidence")
    for expected,item in zip(c["probes"],probes):
        if staged is not None or expected["trigger"] is None:
            require(staged,"missing trusted trigger validation")
            actual=next(staged,None)
            require(actual and actual["tick"]==expected["tick"] and actual["controllers"]==expected["controllers"]
                    and actual["trigger"]==item["trigger"],"unverified probe mapping")
        require(item["event"]==expected and type(item["trigger"]) is int and 0<=item["trigger"]<=127
                and expected["trigger"] in (None,item["trigger"]), "wrong isolated event")
        side=item["binding"]
        fmt=validate_binding(side,req,c["sha256"],files,True)
        require(rate==fmt[0],"probe rate drift")
        m=audio.window(side,c["sha256"],expected["attack"],.5,budget.remaining,{})
        require(m["peak_dbfs"]>-60 and m["true_peak_dbtp"]<0 and not m["rail_samples"],
                "isolated response too weak or clipped")


def value(m,side,metric):
    s=m[side]
    if metric=="stem_margin_db":
        result=m["masking"][side]
        require("mean_backing_minus_target_db" in result,"no measured target")
        return [-result["mean_backing_minus_target_db"]]
    return s["attacks"] if metric=="attack_db" else [-v for v in s["rests"]]


def judge(o,measurements):
    gains=[]
    uncertainty=0.
    for w,passes in zip(o["windows"],measurements,strict=True):
        require(len(passes)==2,"missing repeat")
        for n,m in enumerate(passes,1):
            where=f'{w["role"]} at {w["start"]:.3f}s pass {n}: '
            require(m["status"]=="measured",where+m.get("reason","unmeasured"))
            require(not m["flags"],where+", ".join(m["flags"]))
            require(not m["possible_lost_attacks"],where+"possible lost attack")
            require(not m["increased_rest_leakage"],where+"increased leakage in rest")
            require(m["before"]["true_peak_dbtp"]<0 and not m["before"]["rail_samples"],
                    where+"reference clipping")
        if w["role"] not in ("changed","control"):
            continue
        left,right=passes
        a,b,c,d=[value(m,k,o["metric"]) for m in (left,right) for k in ("before","after")]
        require(a and len(a)==len(b)==len(c)==len(d),"missing comparable measurements")
        for x,y,u,v in zip(a,b,c,d):
            require(all(map(number,(x,y,u,v))),"nonfinite measurements")
            noise=max(abs(x-u),abs(y-v))
            uncertainty=max(uncertainty,noise)
            if w["role"]=="control":
                require(max(abs(x-y),abs(u-v),noise)<=o["minimum_db"],"control changed")
            else:
                gains.extend((y-x,v-u))
    require(gains,"no objective readings")
    return dict(worst_db=min(gains),best_db=max(gains),noise_db=uncertainty,
                passes=min(gains)>max(o["minimum_db"],uncertainty))


def decide(results,minimum):
    ranked=sorted(results,key=lambda i:results[i]["worst_db"],reverse=True)
    first=results[ranked[0]]
    if not first["passes"]:
        return None,"insufficient repeatable improvement"
    if any(first["worst_db"]-r["best_db"]<=max(minimum,r["noise_db"]+first["noise_db"])
           for i,r in results.items() if i!=ranked[0]):
        return None,"tie or contradictory evidence"
    return ranked[0],"clear repeated objective gain"


def evaluate(request_file,response_file,work,host_check=None):
    req=load(request_file)
    o=req["objective"]
    objective(o)
    receipt=load(response_file,32<<20)
    require(receipt["schema"]=="mg.evidence/1" and receipt["request_sha256"]==digest(request_file)
            and receipt["setup_sha256"]==o["setup_sha256"],"stale render receipt")
    files={request_file:digest(request_file),response_file:digest(response_file)}
    budget=Budget(900)
    takes=receipt["takes"]
    ref=req["reference"]["sha256"]
    if "cached_reference" in req:
        require(takes[ref]==req["cached_reference"],"reference was substituted")
    expected={ref,*[c["sha256"] for c in req["candidates"]]}
    require(set(takes)==expected,"missing or extra renders")
    formats=set()
    ids=set()
    for sha,sides in takes.items():
        require(len(sides)==2,"missing repeat")
        for side in sides:
            formats.add(validate_binding(side,req,sha,files))
            require(side["pass_id"] not in ids,"duplicate pass")
            ids.add(side["pass_id"])
    require(len(formats)==1,"different render alignment")
    rate,_,_,frames,origin=next(iter(formats))
    require(frames<=rate*12,"render exceeds time budget")
    results={}
    staged=iter(host_check["probes"]) if host_check else None
    for c in req["candidates"]:
        if "changes" in c:
            require(c["changes"] and all(any(w["role"]=="changed" and
                    w["start"]<=at<w["start"]+w["seconds"] for w in o["windows"])
                    for at in c["changes"]),"changed attacks outside declared windows")
        check_probes(c,receipt,req,files,budget,staged,rate)
        pairs=[dict(index=1,before=a,after=b,**w) for w in o["windows"]
               for a,b in zip(takes[ref],takes[c["sha256"]])]
        report=dict(baseline=dict(midi_sha256=ref),results=[dict(scores=dict(midi_sha256=c["sha256"]))])
        audio.assess(pairs,report,budget)
        raw=report["audio"]
        atomic(work/("measure-"+str(c["index"])+"-"+files[response_file]+".json"),raw)
        results[c["index"]]=judge(o,[raw[i:i+2] for i in range(0,len(raw),2)])
        results[c["index"]]["rate"]=raw[0]["before"]["rate"]
    require(staged is None or next(staged,None) is None,"unexpected extra probe")
    winner,reason=decide(results,o["minimum_db"])
    return winner,reason,results,files
