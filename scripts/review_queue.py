"""Offline, shadow-only review of pinned reference pairs and supplied manual edits."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent


def require(value, reason):
    if not value:
        raise ValueError(reason)


def fingerprint(value):
    data = json.dumps(value, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
    return hashlib.sha256(data).hexdigest()


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

import contextlib
import shutil
import re
import uuid

TOOLS = ("midigenesis.exe", "midigenesis_studio_core.exe", "deliver_review.py",
         "catalog_review.py", "chart_review.py", "review_summary.py", "review_audio.py",
         "review_evidence.py", "review_queue.py")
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
        tmp.write(json.dumps(obj, sort_keys=True, allow_nan=False, indent=2).encode())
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


def validate(job, base):
    required = {"id","source","midi","edits","dialect","weights","lead","lane","section",
                "lead_section","kit","mix","plan"}
    require(isinstance(job, dict) and required <= job.keys() <= required | {"seconds","objective"},
            "invalid title fields")
    for key in ("id","dialect","weights","lead","lane","kit","mix"):
        require(isinstance(job[key],str) and 0 < len(job[key].strip()) <= 256, "invalid "+key)
    for key in ("dialect","weights","lead","lane"):
        require(re.fullmatch("[a-zA-Z0-9_]+", job[key]), "invalid selector")
    for key in ("section","lead_section"):
        require(type(job[key]) is int and job[key] > 0, "invalid section")
    seconds = job.get("seconds", 90)
    require(type(seconds) is int and 1 <= seconds <= 90, "invalid budget")
    src = binding(base, job["source"], 262144)
    midi = binding(base, job["midi"], 32 << 20)
    choices = load(binding(base, job["edits"], 524288))
    require(isinstance(choices,list) and 1 <= len(choices) <= 256, "expected 1..256 choices")
    for edit in choices:
        require(isinstance(edit,dict) and set(edit)=={"bundle"} and isinstance(edit["bundle"],list)
                and 1 <= len(edit["bundle"]) <= 512, "only supplied manual bundles accepted")
        for item in edit["bundle"]:
            require(isinstance(item,dict) and "strategy" not in item and "seed" not in item
                    and "input_policy" not in item and "source" not in item, "unsupported bundle")
    plan = job["plan"]
    require(isinstance(plan,dict) and "audio" not in plan and plan.get("goal",LIMIT)==LIMIT,
            "use an inline protection plan with goal 0.90 and separate evidence")
    plan = dict(plan,goal=LIMIT)
    if "profiles" in plan:
        plan["profiles"] = {code:str(binding(base,ref,262144)) for code,ref in plan["profiles"].items()}
    return src, midi, choices, plan


def signature(row):
    # Characterize measured differences without treating the score as a proxy for sound.
    effects = set()
    for block in row["evidence"]:
        for event in block["events"]:
            for field in event.get("changed_fields",()):
                effects.add((block["lane"],block["section"],field))
        if block.get("omissions"):
            effects.add((block["lane"],block["section"],"removed"))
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
    require(set(pairs)==set(verified), "missing eligible handoff")
    if not pairs:
        for key,ext in (("source","mgchart"),("midi","mid")):
            require(digest(safe(folder/"original"/("original."+ext)))==job[key]["sha256"],
                    "retained pair changed")
    rows=[verified[i] for i in report["ranking"] if i in verified]
    require(len(rows)==len(verified), "ranking mismatch")
    selected=shortlist(rows)
    return dict(primary_complete=True,requested=len(choices),outcomes=report["outcomes"],
                score_eligible=len(rows),distinct_eligible=len({r["scores"]["midi_sha256"] for r in rows}),
                eligible_indices=[r["index"] for r in rows],shortlist=selected,
                ranking=report["ranking"],lead_track=report["lead_track"],
                reference_sha256=baseline["midi_sha256"],manifest_sha256=proof,
                reason="audio evidence missing" if selected else "no verified dual gain above 0.90")


def paused():
    return any((parent/".claude/worktrees/build-tokens/QUIET").exists() for parent in HERE.parents)


def process(job, base, root, build):
    src, midi, choices, plan = validate(job,base)
    key=fingerprint(dict(job=job,build=build,threshold=LIMIT))
    work=safe(root/key)
    work.mkdir(exist_ok=True)
    record=work/"primary.json"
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
                 "--require-above","0.90","--seconds",str(job.get("seconds",90))]
        for field in ("weights","lead","dialect","section","lane","lead_section"):
            command.extend(["--"+field.replace("_","-"),str(job[field])])
        require(not paused(),"QUIET")
        child=subprocess.run(command,stdin=subprocess.DEVNULL,capture_output=True,cwd=scratch,
                             timeout=job.get("seconds",90)+15)
        if child.returncode:
            raise ValueError(child.stderr.decode("utf8","replace")[-400:].strip() or "comparison failed")
        proof=json.loads(child.stdout)["manifest_sha256"]
    folder=work/attempt/"comparison"
    outcome=check_result(folder,proof,job,choices,build)
    validate(job,base)
    if not reused:
        atomic(record,dict(key=key,attempt=attempt,manifest_sha256=proof))
    outcome.update(id=job["id"],checkpoint=key,reused=reused,decision="retain",
                   comparison=str(folder.relative_to(root)),shadow=True,selected=None)
    atomic(work/"status.json",outcome)
    return outcome


def run(queue, root):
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
    build={name:digest(safe(HERE/name)) for name in TOOLS}
    if not root.exists():
        root.mkdir()
        atomic(root/"identity.json",dict(schema="mg.shadow.workspace/1",build=build))
    require(load(root/"identity.json")==dict(schema="mg.shadow.workspace/1",build=build),
            "use a fresh workspace for a different build")
    with exclusive(root):
        report=dict(schema="mg.shadow.report/1",shadow=True,queue_sha256=digest(queue),
                    build=fingerprint(build),titles=[],promoted=0,owner_actions=0)
        for job in jobs:
            if paused():
                break
            start=time.monotonic()
            try:
                row=process(job,queue.parent,root,build)
            except (ValueError,KeyError,TypeError,IndexError,AttributeError,RuntimeError,OSError,
                    subprocess.TimeoutExpired,OverflowError) as exc:
                row=dict(id=job["id"],decision="retain",reason=str(exc)[:400],primary_complete=False,
                         selected=None,shadow=True)
            row["seconds"]=round(time.monotonic()-start,3)
            report["titles"].append(row)
            atomic(root/"progress.json",report)
        report.update(retained=len(report["titles"]),pending=len(jobs)-len(report["titles"]),
                      failed=sum(not r["primary_complete"] for r in report["titles"]),
                      shortlisted=sum(bool(r.get("shortlist")) for r in report["titles"]))
        atomic(root/"report.json",report)
        return {k:v for k,v in report.items() if k!="titles"}


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("queue",type=Path)
    parser.add_argument("--workspace",required=True,type=Path)
    args=parser.parse_args()
    try:
        status=run(args.queue,args.workspace)
        print(json.dumps(status))
        sys.exit(3 if status["pending"] else 0)
    except (ValueError,KeyError,TypeError,OSError) as exc:
        print(json.dumps({"error":str(exc)}),file=sys.stderr)
        sys.exit(2)
