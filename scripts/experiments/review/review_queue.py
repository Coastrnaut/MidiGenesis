"""Offline, private review of pinned reference pairs and supplied manual edits."""
import argparse
import contextlib
from collections import Counter
import re
import shutil
import uuid
import wave
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
if __name__ in ("__main__","__mp_main__"):
    sys.path.insert(0,str(HERE))
    sys.modules["review_queue"]=sys.modules[__name__]


# MG-3618 (F11): the shared checks live once, in review_evidence.
from review_evidence import canonical, file_hash, fingerprint, require  # noqa: E402


def digest(path):
    return file_hash(path)


TOOLS = ("midigenesis.exe", "midigenesis_studio_core.exe", "deliver_review.py",
         "catalog_review.py", "chart_review.py", "review_summary.py", "review_audio.py",
         "review_evidence.py", "review_queue.py","queue_evidence.py","queue_store.py","queue_render.py")
LIMIT = 0.90


def safe(path):
    path = Path(path)
    require("holdout" not in str(path).lower() and not str(path).startswith(("//", "\\\\")),
            "restricted path")
    path = Path(os.path.abspath(path))
    for part in (*reversed(path.parents), path):
        require(not part.is_symlink() and not getattr(part, "is_junction", lambda: False)(),
                "linked path refused")
    require("holdout" not in str(path.resolve()).lower(), "restricted target")
    return path


def unique(pairs):
    result = {}
    for key, value in pairs:
        require(key not in result, "duplicate key: "+key)
        result[key] = value
    return result


def load(path, limit=8 << 20):
    safe(path)
    require(path.is_file() and path.stat().st_size <= limit, "missing or oversized JSON")
    value = json.loads(path.read_bytes(), object_pairs_hook=unique)
    fingerprint(value)
    return value


def atomic(path, obj):
    safe(path)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        tmp.write(canonical(obj, "indent2").encode())
        tmp.flush()
        os.fsync(tmp.fileno())
    os.replace(tmp.name, path)


@contextlib.contextmanager
def exclusive(root):
    # Kernel ownership ends on process exit, even after a crash.
    with safe(root/"queue.lock").open("a+b") as stream:
        if os.name == "nt":
            import msvcrt
            stream.seek(0)
            msvcrt.locking(stream.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(stream, fcntl.LOCK_EX | fcntl.LOCK_NB)
        yield


def binding(base, obj, max_bytes):
    require(isinstance(obj, dict) and set(obj) == {"path","sha256"}, "expected path and sha256")
    p = safe(base/obj["path"])
    require(p.is_file() and p.stat().st_size <= max_bytes and digest(p) == obj["sha256"],
            "missing, stale or oversized input: "+p.name)
    return p


def validate(job, base, experiment=False):
    required = {"id","source","midi","edits","dialect","weights","lead","lane","section",
                "lead_section","kit","mix","plan"}
    require(isinstance(job, dict) and required <= job.keys() <= required | {"seconds","objective","question","anchors"},
            "invalid title fields")
    for key in ("id","dialect","weights","lead","lane","kit","mix"):
        require(isinstance(job[key],str) and 0 < len(job[key].strip()) <= 256, "invalid "+key)
    for key in ("dialect","weights","lead","lane"):
        require(re.fullmatch("[a-zA-Z0-9_]+", job[key]), "invalid selector")
    for key in ("section","lead_section"):
        require(type(job[key]) is int and job[key] > 0, "invalid section")
    seconds = job.get("seconds", 90)
    require(type(seconds) is int and 1 <= seconds <= 90, "invalid budget")
    require(isinstance(job.get("question",""),str) and len(job.get("question",""))<=512 and
            isinstance(job.get("anchors",[]),list) and len(job.get("anchors",[]))<=512,
            "invalid question or anchors")
    if "objective" in job:
        import queue_evidence
        queue_evidence.objective(job["objective"])
    src = binding(base, job["source"], 262144)
    midi = binding(base, job["midi"], 32 << 20)
    choices = load(binding(base, job["edits"], 4 << 20))
    require(isinstance(choices,list) and 1 <= len(choices) <= 256, "expected 1..256 choices")
    for edit in choices:
        if experiment and isinstance(edit,dict) and set(edit)=={"replace"}:
            binding(base, edit["replace"], 8 << 20)   # MG-3644: a pinned lane replace, digest checked again here
            continue
        if experiment and isinstance(edit,dict) and set(edit)=={"alternative"}:
            alternative=edit["alternative"]
            binding(base,{k:alternative[k] for k in ("path","sha256")},262144)
            edit=dict(bundle=alternative["changes"])
        require(isinstance(edit,dict) and set(edit)=={"bundle"} and isinstance(edit["bundle"],list)
                and 1 <= len(edit["bundle"]) <= 4096, "only supplied manual bundles of 1..4096 changes accepted")
        for item in edit["bundle"]:
            require(isinstance(item,dict) and "strategy" not in item and "seed" not in item
                    and "input_policy" not in item and "source" not in item, "unsupported bundle")
    plan = job["plan"]
    require(isinstance(plan,dict) and "audio" not in plan and plan.get("goal",LIMIT)==LIMIT,
            "use an inline protection plan with goal 0.90 and separate evidence")
    plan = dict(plan,goal=LIMIT)
    if "profiles" in plan:
        require(isinstance(plan["profiles"],dict),"plan.profiles must be an object keyed by lane with path and sha256")
        plan["profiles"] = {code:str(binding(base,ref,262144)) for code,ref in plan["profiles"].items()}
    return src, midi, choices, plan


def signature(row):
    # Characterize measured differences without treating the score as a proxy for sound.
    effects = set()
    for block in row["evidence"]:
        for event in block["events"]:
            for field in event.get("changed_fields",()):
                before,after=event.get("before",{}),event.get("after",{})
                delta=after.get(field,0)-before.get(field,0)
                effects.add((block["lane"],block["section"],field,"up" if delta>0 else "down"))
        if block.get("omissions"):
            effects.add((block["lane"],block["section"],"removed","omitted"))
    for contact in row.get("semitones",{}).get("examples",[]):
        effects.add((contact["lower_track"],0,"contact",contact["upper_track"]))
    return effects


def shortlist(rows):
    # Preserve byte-distinct ties. Give different affected lanes and changes priority.
    unique_exports = {}
    for row in rows:
        unique_exports.setdefault(row["scores"]["midi_sha256"],row)
    pool = list(unique_exports.values())
    chosen, seen = [], set()
    while pool and len(chosen)<3:
        row = max(pool,key=lambda r:len(signature(r)-seen)) if chosen else pool[0]
        pool.remove(row)
        seen.update(signature(row))
        chosen.append(row["index"])
    return chosen


def eligible(row, baseline):
    scores = row.get("scores",{})
    return (row.get("status")=="eligible" and row.get("comparable") is True
            and scores.get("hard_gate") is True and scores["chart"]>LIMIT
            and all(scores[k]-baseline[k]>1e-9 for k in ("chart","midi"))
            and scores["midi_sha256"]!=baseline["midi_sha256"]
            and all(not c["lost"] and not c["gained"] for c in row["coverage_changes"].values()))

def check_result(folder, proof, job, choices, build):
    path = safe(folder/"manifest.json")
    require(digest(path)==proof, "review manifest drift")
    report=load(path,256 << 20)
    baseline=report["baseline"]
    require(report["primary_complete"] and not report["timed_out"] and
            len(report["results"])==len(choices) and not report["pending"], "primary work incomplete")
    require(report["source_sha256"]==job["source"]["sha256"] and
            baseline["midi_sha256"]==job["midi"]["sha256"] and baseline["hard_gate"],
            "reference validation failed")
    require(report["lead"]==job["lead"] and report["weights"]==job["weights"] and
            report["dialect"]==job["dialect"] and report["lead_section"]==job["lead_section"] and
            report["require_above"]==LIMIT, "review context mismatch")
    require(all(build.get(k)==v for k,v in report["dependencies"]["build"].items()),
            "analyzer build changed")
    verified={}
    for i,r in enumerate(report["results"],1):
        require(r["index"]==i and r["edit"]==choices[i-1], "choice mismatch")
        if eligible(r,baseline):
            verified[i]=r
    owners={}
    for pair in report["comparisons"]+report["handoff"]:
        i=pair["index"]
        row=report["results"][i-1]
        for alias in [i,*pair.get("aliases",[])]:
            require(alias in report["ranking"] and alias not in owners,"invalid pair alias")
            other=report["results"][alias-1]
            require(other["source_sha256"]==row["source_sha256"] and other["scores"]==row["scores"]
                    and (alias in verified)==(i in verified),"alias differs from canonical pair")
            owners[alias]=i
    require(set(owners)==set(report["ranking"]),"incomplete pair alias map")
    for pair in report["comparisons"]:
        i=pair["index"]
        row=report["results"][i-1]
        require(i not in verified and row["status"]=="eligible","bad comparison")
        for k,ext,sha in (("chart","mgchart",row["source_sha256"]),("midi","mid",row["scores"]["midi_sha256"])):
            require(pair[k]==f"comparison-{i:03d}/take.{ext}" and digest(safe(folder/pair[k]))==sha,
                    "comparison drift")
    pairs={}
    for pair in report["handoff"]:
        i=pair["index"]
        require(i in verified and i not in pairs, "unexpected handoff")
        r=verified[i]
        label="recommended" if not pairs else f"alternative-{i:03d}"
        for field,ext,expected in (("chart","mgchart",r["source_sha256"]),
                                   ("midi","mid",r["scores"]["midi_sha256"])):
            require(pair[field]==f"{label}/take.{ext}" and
                    digest(safe(folder/pair[field]))==expected, "handoff drift")
        pairs[i]=pair
    require(set(pairs)=={owners[i] for i in verified}, "missing eligible handoff")
    if not pairs:
        for key,ext in (("source","mgchart"),("midi","mid")):
            require(digest(safe(folder/"original"/("original."+ext)))==job[key]["sha256"],
                    "retained pair changed")
    rows=[verified[i] for i in report["ranking"] if i in verified]
    require(len(rows)==len(verified) and {r["index"] for r in rows}==set(verified), "ranking mismatch")
    selected=shortlist(rows)
    return dict(aliases={str(i):owners[i] for i in owners if i!=owners[i]},comparisons=len(report["comparisons"]),primary_complete=True,requested=len(choices),outcomes=report["outcomes"],
                score_eligible=len(rows),distinct_eligible=len({r["scores"]["midi_sha256"] for r in rows}),
                eligible_indices=[r["index"] for r in rows],shortlist=selected,
                ranking=report["ranking"],lead_track=report["lead_track"],
                reference_sha256=baseline["midi_sha256"],manifest_sha256=proof,
                reason="audio evidence missing" if selected else "no verified dual gain above 0.90")


def paused():
    return any((parent/".claude/worktrees/build-tokens/QUIET").exists() for parent in HERE.parents)


def native_proof(src,midi,job,build,scores,source_hash):
    require(not paused(),"QUIET")
    cmd=[str(HERE/"midigenesis.exe"),"suggest",str(src),"--reference-midi",str(midi),
         "--source-sha256",source_hash,"--midi-sha256",scores["midi_sha256"],"--lead",job["lead"],
         "--weights",job["weights"],"--dialect",job["dialect"],"--require-above","0.90","--json"]
    check=subprocess.run(cmd,capture_output=True,stdin=subprocess.DEVNULL,timeout=45)
    require(check.returncode==0,"native pair readback failed")
    result=json.loads(check.stdout,object_pairs_hook=unique)
    require(result["verified"] and result["hard_gate"] and result["source_sha256"]==source_hash
            and result["midi_sha256"]==scores["midi_sha256"] and result["lead"]==job["lead"]
            and result["reader"]["executable_sha256"]==build["midigenesis.exe"],"reader mismatch")
    for side in ("chart","midi"):
        require(abs(result[side]["score"]-scores[side])<1e-9 and
                abs(result[side]["coverage"]-scores[side+"_coverage"])<1e-9 and
                set(result[side]["terms"])=={term["metric"] for term in scores["bounds"][side]["bottlenecks"]},
                "score or known metrics changed on readback")
    result["known_metrics"]={k:sorted(result[k]["known"]) for k in ("chart","midi")}
    return {k:result[k] for k in ("known_metrics","reader","fixed_timing","track","tempo_tick_us","meter_bar_num_den",
                                  "midi_sha256","source_sha256","lead","tracks") if k in result}


def evidence(job,base,work,store,folder,manifest,outcome,midi,renderer,select,build):
    import queue_store
    import queue_evidence
    import queue_render

    request=queue_evidence.make_request(work,job,midi,folder,manifest,outcome)
    response=safe(work/"render-response.json")
    if renderer and not response.exists():
        count=len(outcome["shortlist"])
        if count>renderer["per_title"] or count>renderer["left"]:
            outcome["reason"]="shortlist exceeds private render budget"
            return
        queue_render.bounded(load(request))
        queue_render.reference_cache(request,renderer["adapter"])
        renderer["left"]-=count
        outcome["host_check"]=queue_render.preflight(request,renderer["adapter"])
        if renderer["validate_only"]:
            outcome["reason"]="validated offline, no render"
            return
        stamp=work/("dispatch-"+fingerprint([digest(request),renderer["adapter"][0]])+".json")
        require(not stamp.exists(),"previous host attempt incomplete or failed, no duplicate render")
        atomic(stamp,dict(state="dispatched",request=digest(request)))
        with ScratchMeter(work) as meter:
            queue_render.dispatch(request,response,renderer["adapter"])
        outcome["host_peak_work_bytes"]=meter.peak
        atomic(stamp,dict(state="finished",request=digest(request),response=digest(response)))
    if not response.exists():
        return
    queue_render.bounded(load(request))
    if renderer and "host_check" not in outcome:
        outcome["host_check"]=queue_render.preflight(request,renderer["adapter"])
    winner,reason,measurements,files=queue_evidence.evaluate(request,response,work,outcome.get("host_check"))
    if renderer:
        require(renderer["adapter"][0]["setup_sha256"]==job["objective"]["setup_sha256"] and
                all(v["rate"]==renderer["adapter"][0]["rate"] for v in measurements.values()),
                "render settings drift")
        queue_render.reference_cache(request,renderer["adapter"],response)
    outcome.update(sound=measurements,reason=reason,qualified=winner)
    if winner is None:
        return
    h=next(x for x in manifest["handoff"] if x["index"]==winner)
    parent={"take.mgchart":job["source"]["sha256"],"take.mid":job["midi"]["sha256"]}
    paths={"take.mgchart":folder/h["chart"],"take.mid":folder/h["midi"]}
    hashes={"take.mgchart":h["source_sha256"],"take.mid":h["midi_sha256"]}
    files[folder/"manifest.json"]=outcome["manifest_sha256"]
    files[work/"intent.json"]=digest(work/"intent.json")
    files.update({p:digest(p) for p in paths.values()})
    for i in measurements:
        p=work/("measure-"+str(i)+"-"+files[response]+".json")
        files[p]=digest(p)

    def check():
        require(not paused() and load(work/"intent.json")==job,"paused or intent drift")
        require(tool_hashes()==build,"toolchain drift")
        _,_,choices,_=validate(job,base)
        require(check_result(folder,outcome["manifest_sha256"],job,choices,build)["shortlist"]
                ==outcome["shortlist"],"recheck failed")

    check()
    queue_store.validate_files(files)
    selected=manifest["results"][winner-1]["scores"]
    fresh=native_proof(paths["take.mgchart"],paths["take.mid"],job,build,selected,h["source_sha256"])
    require(fresh["known_metrics"]==manifest["results"][winner-1]["known_metrics"],
            "selected metrics changed")
    require(fresh["track"]==outcome["lead_track"],"lead track changed")
    if select:
        summary=dict(index=winner,reader=h["minimum_reader"],decision=reason,proof=files[response])
        switched=queue_store.publish(store,work.name,parent,paths,hashes,files,summary,check)
        outcome.update(decision="private",selected=winner,switched=switched,shadow=False)
    else:
        outcome.update(decision="qualified shadow")


def remember(work,manifest,outcome):
    trials=[]
    question=load(work/"intent.json")
    for row in manifest["results"]:
        scores=row.get("scores",{})
        trial=dict(index=row["index"],status=row["status"],reason=row.get("reason"),
                   score={k:scores.get(k) for k in ("chart","midi","midi_sha256")},
                   effects=sorted(signature(row)) if "evidence" in row else [],
                   overlap=row.get("semitones",{}),worst=row.get("worst_bar"),
                   known_terms=row.get("coverage_changes"),windows=row.get("windows",[]))
        trial["edit_digest"]=fingerprint(row["edit"])
        trial["events"]=[e.get("id") for block in row.get("evidence",[]) for e in block["events"]]
        trial["gains"]=row.get("delta")
        trial["next"]=("do not repeat exact comparison" if row["status"]!="eligible" else
                       "retain diagnostic only" if scores.get("chart",0)<=LIMIT else
                       "requires matched evidence")
        trials.append(trial)
    history=dict(checkpoint=work.name,reference=manifest["baseline"],trials=trials,
                 question=question.get("question"),anchors=question.get("anchors",[]),
                 family={k:question[k] for k in ("kit","mix","lead","dialect","weights")},
                 context="primary.json",inputs="intent.json",fixed_timing=outcome["fixed_timing"],
                 proof=outcome["manifest_sha256"],reason=outcome["reason"],
                 decision=outcome["decision"],sound=outcome.get("sound"))
    path=work/("memory-"+fingerprint(history)+".json")
    if path.exists():
        require(fingerprint(load(path,256<<20))==fingerprint(history),"memory digest mismatch")
    else:
        atomic(path,history)
    outcome["memory"]=path.name
    # Only transfer the question to related experiments, never their edits or decisions.
    root=work.parent
    index=safe(root/"questions")
    index.mkdir(exist_ok=True)
    bucket=index/(fingerprint(history["family"])+".json")
    records=load(bucket) if bucket.exists() else {}
    prior=[item for k,item in records.items() if k!=work.name and item["question"]]
    if prior:
        outcome["related_questions"]=prior[-3:]
    records[work.name]=dict(question=history["question"],evidence=str(path.relative_to(root)))
    atomic(bucket,records)


def tool_hashes():
    result={name:digest(safe(HERE/name)) for name in TOOLS}
    exe=shutil.which("ffmpeg")
    if exe:
        result["ffmpeg"]=digest(safe(exe))
    result["python"]=digest(safe(sys.executable))
    return result


class ScratchMeter:
    """Sample only fresh, disposable job directories. Report an observed high water mark."""
    def __init__(self,path):
        import threading
        self.path=path
        self.peak=0
        self.done=threading.Event()
        self.thread=threading.Thread(target=self.sample,daemon=True)

    def size(self,root):
        total=0
        try:
            for p in root.iterdir():
                if "holdout" in p.name.lower() or p.is_symlink() or p.is_junction():
                    continue
                total+=self.size(p) if p.is_dir() else p.stat().st_size
        except OSError:
            pass
        return total

    def sample(self):
        while not self.done.wait(.1):
            self.peak=max(self.peak,self.size(self.path))

    def __enter__(self):
        self.thread.start()
        return self

    def __exit__(self,*_):
        self.done.set()
        self.thread.join()
        self.peak=max(self.peak,self.size(self.path))


def prepare(job,base,root,build,state,experiment=False,cap=None):
    import queue_store
    store=queue_store.location(root,job["id"])
    if state:
        hashes=state["hashes"]
        require((hashes["take.mid"]==job["midi"]["sha256"] and
                 hashes["take.mgchart"]==job["source"]["sha256"]) or
                queue_store.verify_pointer(store,state)["key"]==fingerprint(dict(job=job,build=build,threshold=LIMIT)),
                "stale private parent")
    src, midi, choices, plan = validate(job,base,experiment)
    key=fingerprint(dict(job=job,build=build,threshold=LIMIT))
    work=safe(root/key)
    work.mkdir(exist_ok=True)
    require(not safe(base/job["edits"]["path"]).is_relative_to(root) and
            all(not p.is_relative_to(root) or (state and p.parent==store/state["generation"])
                for p in (src,midi)), "use original inputs or current immutable private pair")
    record=work/"primary.json"
    intent=work/"intent.json"
    if intent.exists():
        require(load(intent)==job,"intent drift")
    else:
        atomic(intent,job)
    reused=record.exists()
    if reused:
        checkpoint=load(record)
        require(checkpoint["key"]==key and re.fullmatch("[a-f0-9]{32}",checkpoint["attempt"]),
                "checkpoint does not match")
        attempt=checkpoint["attempt"]
        proof=checkpoint["manifest_sha256"]
    else:
        require(shutil.disk_usage(work).free >= 512*(1<<20),"insufficient scratch space")
        attempt=uuid.uuid4().hex
        scratch=work/attempt
        scratch.mkdir()
        atomic(scratch/"edits.json",choices)
        atomic(scratch/"plan.json",plan)
        command=[sys.executable,"-I","-B",str(HERE/"deliver_review.py"),str(src),
                 "--bin-dir",str(HERE),"--reference-midi",str(midi),
                 "--sha256",job["source"]["sha256"],"--midi-sha256",job["midi"]["sha256"],
                 "--edits",str(scratch/"edits.json"),"--plan",str(scratch/"plan.json"),
                 "--deliver",str(scratch/"comparison"),"--diagnostics","primary",
                 "--keep-comparisons","--require-above","0.90","--seconds",str(cap or job.get("seconds",90))]
        for field in ("weights","lead","dialect","section","lane","lead_section"):
            command.extend(["--"+field.replace("_","-"),str(job[field])])
        if experiment:
            command.append("--keep-ineligible")
        require(not paused(),"QUIET")
        with tempfile.TemporaryDirectory(dir=scratch,prefix="review-work-") as temp:
            with ScratchMeter(scratch) as meter:
                child=subprocess.run(command,stdin=subprocess.DEVNULL,capture_output=True,cwd=scratch,
                                     env=dict(os.environ,TMP=temp,TEMP=temp,TMPDIR=temp),
                                     timeout=(cap or job.get("seconds",90))+15)
        if child.returncode:
            message=child.stderr.decode("utf8","replace").strip()
            try:
                message=str(json.loads(message)["error"])
            except (ValueError,KeyError,TypeError):
                if len(message)>400:
                    message=message[:180]+" ... "+message[-210:]
            raise ValueError(message[:400] or "comparison failed")
        proof=json.loads(child.stdout)["manifest_sha256"]
    folder=work/attempt/"comparison"
    outcome=check_result(folder,proof,job,choices,build)
    validate(job,base,experiment)
    manifest=load(folder/"manifest.json",256<<20)
    restored=reused and checkpoint.get("context_digest")!=fingerprint([key,proof,checkpoint.get("context")])
    if not reused or restored:
        context=native_proof(src,midi,job,build,manifest["baseline"],job["source"]["sha256"])
        require(context["track"]==outcome["lead_track"],"lead track changed")
        for row in manifest["results"]:
            if row.get("comparable"):
                require(context["known_metrics"]==row["known_metrics"],"baseline known terms differ")
        atomic(record,dict(key=key,attempt=attempt,manifest_sha256=proof,context=context,context_digest=fingerprint([key,proof,context]),
                           peak=checkpoint.get("peak",0) if reused else meter.peak))
    else:
        context=checkpoint["context"]
    outcome["context_reproved"]=restored
    outcome["peak_scratch_bytes"]=0 if reused else meter.peak
    outcome["fixed_timing"]=context.get("fixed_timing")
    if "start" in plan.get("all_lanes",[]) and outcome["fixed_timing"]:
        outcome["blocked_if_population_and_terms_held"]=outcome["fixed_timing"].get("at_max_span",1)<=LIMIT
    outcome.update(id=job["id"],checkpoint=key,reused=reused,decision="retain",
                   comparison=str(folder.relative_to(root)),shadow=True,selected=None)
    return outcome


def finish(job,base,root,build,renderer,select,outcome):
    import queue_store
    store=queue_store.location(root,job["id"])
    work=root/outcome["checkpoint"]
    record=work/"primary.json"
    intent=work/"intent.json"
    folder=safe(root/outcome["comparison"])
    midi=safe(base/job["midi"]["path"])
    manifest=load(folder/"manifest.json",256<<20)
    require(digest(folder/"manifest.json")==outcome["manifest_sha256"],"primary evidence drift")
    status=work/"status.json"
    if status.exists():
        prior=load(status)
        name=prior["memory"]
        require(re.fullmatch(r"memory-[0-9a-f]{64}[.]json",name) and
                fingerprint(load(work/name,256<<20))==name[7:-5],"memory digest mismatch")
    if outcome["shortlist"] and "objective" in job:
        try:
            evidence(job,base,work,store,folder,manifest,outcome,midi,renderer,select,build)
        except (ValueError,KeyError,TypeError,IndexError,OSError,RuntimeError,AttributeError,wave.Error,
                OverflowError,subprocess.TimeoutExpired,EOFError) as exc:
            outcome.update(reason="inconclusive: "+str(exc)[:320],qualified=None)
    remember(work,manifest,outcome)
    outcome["storage_bytes"]=sum(p.stat().st_size for p in
        (record,intent,folder/"manifest.json",work/outcome["memory"],folder.parent/"edits.json",
         folder.parent/"plan.json"))
    for pair in manifest["handoff"]+manifest["comparisons"]:
        outcome["storage_bytes"]+=sum((folder/pair[k]).stat().st_size for k in ("chart","midi"))
    atomic(work/"status.json",outcome)
    return outcome


class Pressure:
    """Sample aggregate Windows idle time between dispatches, ignoring one-off bursts."""
    def __init__(self):
        self.last=self.sample()
        self.high=0
        self.unknown=self.last is None

    @staticmethod
    def sample():
        if os.name!="nt":
            return None
        import ctypes
        idle,kernel,user=[ctypes.c_ulonglong() for _ in range(3)]
        if not ctypes.windll.kernel32.GetSystemTimes(ctypes.byref(idle),ctypes.byref(kernel),ctypes.byref(user)):
            return None
        return (time.monotonic(),idle.value,kernel.value+user.value)

    def busy(self):
        now=self.sample()
        if not now or not self.last:
            self.unknown=True
            return False
        if now[0]-self.last[0]<.5:
            return self.high>=2
        total=now[2]-self.last[2]
        idle=now[1]-self.last[1]
        self.last=now
        if total<=0:
            self.unknown=True
            return False
        self.high=self.high+1 if 1-idle/total>.8 else 0
        return self.high>=2


def dispatchable(root):
    import queue_render
    try:
        queue_render.capacity(root)
        return True
    except ValueError:
        return False


def run_primary(job,base,root,build,state):
    start=time.monotonic()
    if not dispatchable(root):
        return None
    try:
        result=prepare(job,base,root,build,state)
    except Exception as exc:
        result=failed(job,exc)
    result["primary_seconds"]=round(time.monotonic()-start,3)
    return result


def failed(job,exc):
    return dict(id=job["id"],decision="retain",reason=str(exc)[:400],primary_complete=False,
                selected=None,shadow=True)


def execute_batch(jobs,base,root,build,renderer,select,workers,report):
    # Workers only prepare disjoint title receipts. Finalize in input order so a
    # render budget never depends on the operating system's process scheduling.
    from concurrent.futures import ProcessPoolExecutor,wait,FIRST_COMPLETED,Future
    import queue_store
    ready={}
    pending={}
    submit=0
    finish_at=0
    pressure=Pressure()
    if pressure.unknown:
        workers=report["workers"]=1
    report["telemetry_fallback"]=pressure.unknown
    pool=ProcessPoolExecutor(max_workers=workers) if workers>1 else None
    try:
        while finish_at<len(jobs):
            if pressure.busy():
                report["paused_for_pressure"]=True
                break
            report["telemetry_fallback"]=pressure.unknown
            while (submit<len(jobs) and len(pending)<(1 if pressure.unknown else workers) and
                   submit-finish_at<2*workers and dispatchable(root)):
                job=jobs[submit]
                try:
                    state=queue_store.recover(queue_store.location(root,job["id"]))
                    args=(job,base,root,build,state)
                    if pool:
                        task=pool.submit(run_primary,*args)
                    else:
                        task=Future()
                        task.set_result(run_primary(*args))
                    pending[task]=submit
                except Exception as exc:
                    ready[submit]=failed(job,exc)
                submit+=1
            if pending:
                for task in wait(pending,return_when=FIRST_COMPLETED).done:
                    index=pending.pop(task)
                    try:
                        ready[index]=task.result()
                    except Exception as exc:
                        ready[index]=failed(jobs[index],exc)
            if not pending and finish_at not in ready:
                break
            while finish_at in ready:
                job=jobs[finish_at]
                row=ready.pop(finish_at)
                if row is None or not dispatchable(root):
                    return
                start=time.monotonic()
                if renderer and pending:
                    # Drain currently dispatched score jobs before audio work.
                    wait(pending)
                if row["primary_complete"]:
                    try:
                        row=finish(job,base,root,build,renderer,select,row)
                    except Exception as exc:
                        row=failed(job,exc)
                row["seconds"]=round(row.get("primary_seconds",0)+time.monotonic()-start,3)
                report["titles"].append(row)
                finish_at+=1
                atomic(root/"progress.json",report)
    finally:
        if pool:
            pool.shutdown(wait=True,cancel_futures=True)


def run(queue,root,renderer=None,select=False,workers=2):
    started=time.monotonic()
    queue=safe(queue)
    root=safe(root)
    require(root!=queue.parent and not queue.is_relative_to(root),"choose a separate queue workspace")
    request=load(queue)
    require(set(request)=={"schema","titles"} and request["schema"]=="mg.shadow/1","expected mg.shadow/1")
    jobs=request["titles"]
    require(isinstance(jobs,list) and 1<=len(jobs)<=200,"expected 1..200 titles")
    ids=[x.get("id") if isinstance(x,dict) else None for x in jobs]
    require(all(isinstance(x,str) and x.strip() for x in ids) and len(set(ids))==len(ids),
            "each title needs a unique id")
    build=tool_hashes()
    if not root.exists():
        root.mkdir()
        atomic(root/"identity.json",dict(schema="mg.shadow.workspace/1",build=build))
    require((root/"identity.json").is_file(),"--workspace must be a fresh path or a prior queue workspace")
    require(load(root/"identity.json")==dict(schema="mg.shadow.workspace/1",build=build),
            "use a fresh workspace for a different build")
    with exclusive(root):
        report=dict(schema="mg.shadow.report/1",shadow=not select,queue_sha256=digest(queue),
                    build=fingerprint(build),titles=[],promoted=0,owner_actions=0)
        require(type(workers) is int and 1<=workers<=6,"invalid worker count")
        # Cached checkpoints do not need process startup.
        warm=all(safe(root/fingerprint(dict(job=j,build=build,threshold=LIMIT))/"primary.json").is_file()
                 for j in jobs)
        report["workers"]=1 if warm else min(len(jobs),workers)
        execute_batch(jobs,queue.parent,root,build,renderer,select,report["workers"],report)
        titles=report["titles"]
        wins=sum(bool(t.get("switched")) for t in titles)
        elapsed=time.monotonic()-started
        samples=sorted((r.get("peak_scratch_bytes",0) for r in titles),reverse=True)
        report.update(peak_scratch_estimate_bytes=max(sum(samples[:report["workers"]]),
                      max((r.get("host_peak_work_bytes",0) for r in titles),default=0)),
                      render_budget_left=renderer["left"] if renderer else 0,promoted=wins,elapsed=elapsed,
                      largest_comparison_bytes=max((r.get("storage_bytes",0) for r in titles),default=0),
                      wins_per_hour=3600*wins/max(elapsed,.001),
                      reasons=dict(Counter(t["reason"] for t in titles)),
                      slowest=[(t["id"],t["seconds"]) for t in sorted(titles,key=lambda t:-t["seconds"])[:3]],
                      retained=sum(t["decision"]!="private" for t in titles),pending=len(jobs)-len(report["titles"]),
                      failed=sum(not r["primary_complete"] for r in report["titles"]),
                      shortlisted=sum(bool(r.get("shortlist")) for r in report["titles"]))
        atomic(root/"report.json",report)
        return {k:v for k,v in report.items() if k!="titles"}


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("queue",type=Path)
    parser.add_argument("--workspace",required=True,type=Path)
    parser.add_argument("--renderer",type=Path)
    parser.add_argument("--renderer-sha256")
    parser.add_argument("--validate-renderer",action="store_true")
    parser.add_argument("--select-private",action="store_true")
    parser.add_argument("--max-finalists",type=int,choices=(1,2,3),default=1)
    parser.add_argument("--render-budget",type=int,choices=range(1,601),metavar="N",default=1)
    parser.add_argument("--workers",type=int,choices=range(1,7),default=2)
    args=parser.parse_args()
    try:
        import queue_render
        require(bool(args.renderer)==bool(args.renderer_sha256),"pin renderer configuration")
        require(not args.validate_renderer or (args.renderer and not args.select_private),
                "no-launch host validation needs a pinned renderer and shadow mode")
        renderer=None
        if args.renderer:
            renderer=dict(adapter=queue_render.configuration(args.renderer,args.renderer_sha256),
                          per_title=args.max_finalists,left=args.render_budget,validate_only=args.validate_renderer)
        status=run(args.queue,args.workspace,renderer,args.select_private,args.workers)
        print(json.dumps(status))
        sys.exit(3 if status["pending"] else 0)
    except (ValueError,KeyError,TypeError,OSError) as exc:
        print(json.dumps({"error":str(exc)}),file=sys.stderr)
        sys.exit(2)
