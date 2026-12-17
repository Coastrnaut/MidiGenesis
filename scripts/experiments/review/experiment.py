"""Bounded, offline evaluation of explicitly supplied alternatives to one parent."""
import argparse
import base64
from collections import Counter
from concurrent.futures import ThreadPoolExecutor,wait,FIRST_COMPLETED
import json
import os
from pathlib import Path
import re
import sys
import time
import uuid
import subprocess

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import review_queue as q
import card
import coverage as cov
from review_queue import atomic,load,safe,require,digest,fingerprint,binding

ID=re.compile("[a-zA-Z0-9_-]{1,48}")
KINDS=("completed","failed","skipped","pending")
WHEN={"dual","strict","tie","loss","scored","refused","no_gain","contact","coverage_loss"}


def routes(choices):
    require(isinstance(choices,list) and 1<=len(choices)<=256,"provide 1..256 request IDs")
    ids={}
    for c in choices:
        require(isinstance(c,dict) and isinstance(c.get("id"),str) and ID.fullmatch(c["id"])
                and c["id"] not in ids,"invalid or duplicate request ID")
        ids[c["id"]]=c
    for c in choices:
        r=c.get("round",1)
        require(type(r) is int and 1<=r<=3 and type(c.get("control",False)) is bool,
                "round must be 1..3 and control must be boolean")
        conditions=c.get("when",{})
        require(isinstance(conditions,dict),"when maps earlier IDs to observations")
        for key,signal in conditions.items():
            require(key in ids and ids[key].get("round",1)<r and signal in WHEN,
                    "branches must refer to earlier rounds and known predicates")
    return sorted(choices,key=lambda c:(c.get("round",1),c["id"]))


def expand(plan,base,remote):
    require(isinstance(plan.get("choices",[]),list),"choices must be an array")
    choices=list(plan.get("choices",[]))
    batches=plan.get("morph_batches",[])
    require(isinstance(batches,list) and len(batches)<=4,"use at most four supplied Morph50 batches")
    ref=plan["reference"]
    for batch in batches:
        require(isinstance(batch,dict) and set(batch)<={"id","round","when","control","edits","file","section"}
                and ("file" in batch)!=("edits" in batch),"use a pinned edits file or inline edits")
        name=batch["id"]
        require(isinstance(name,str) and ID.fullmatch(name) and len(name)<=44,"invalid batch ID")
        if "file" in batch:
            require(not remote,"MCP accepts inline edits only")
            entries=load(binding(base,batch["file"],8<<20))
        else:
            entries=batch["edits"]
        require(isinstance(entries,list) and 1<=len(entries)<=50,"expected 1..50 supplied Morph choices")
        for n,item in enumerate(entries,1):
            if isinstance(item,dict) and set(item)=={"replace"}:
                # MG-3644 (decisions 171-175): the full notes of whole lanes, pinned; may add, remove and repitch notes.
                # The digest is checked when the entry is read (entry) and again when it is applied (chart_review).
                r=item["replace"]
                require(not remote,"MCP accepts inline edits only")
                require(isinstance(r,dict) and set(r)=={"path","sha256"} and isinstance(r["path"],str)
                        and isinstance(r["sha256"],str),"a lane replace needs a pinned path and sha256")
                choices.append(dict(replace=dict(path=str(safe(base/r["path"])),sha256=r["sha256"]),id=f"{name}-{n:02d}",batch=name,
                                    section=batch.get("section",ref["section"]),round=batch.get("round",1),
                                    control=batch.get("control",False),when=batch.get("when",{})))
                continue
            if isinstance(item,dict) and set(item)=={"morph"}:
                m=item["morph"]
                require(isinstance(m,dict) and set(m)=={"changes"} and isinstance(m["changes"],list),
                        "only supplied morph.changes are accepted")
                require(all(isinstance(e,dict) and not set(e)&{"section","lane"} for e in m["changes"]),
                        "use a bundle for cross-scope edits")
                item=dict(bundle=[dict(e,lane=ref["lane"],section=batch.get("section",ref["section"]))
                                  for e in m["changes"]])
            require(isinstance(item,dict) and set(item)=={"bundle"},"expected a supplied linked bundle")
            choices.append(dict(item,id=f"{name}-{n:02d}",batch=name,
                                section=batch.get("section",ref["section"]),round=batch.get("round",1),
                                control=batch.get("control",False),when=batch.get("when",{})))
    return routes(choices)


def observed(row):
    if row["state"]!="completed":
        return set()
    if "scores" not in row:
        return {"refused"}
    flags={"scored"}
    if row["dual"]:
        flags.add("dual")
    if row["strict"]:
        flags.add("strict")
    if max(map(abs,row["delta"].values()))<=1e-9:
        flags.add("tie")
    if min(row["delta"].values())< -1e-9:
        flags.add("loss")
    if row.get("contacts"):
        flags.add("contact")
    if any(v["lost"] for v in row["coverage"].values()):
        flags.add("coverage_loss")
    if row["status"] in ("both scores must improve","identical MIDI"):
        flags.add("no_gain")
    elif not row["eligible"]:
        flags.add("refused")
    return flags


def conditions(choice,rows):
    """F18: a verified false condition skips; an unknown one (pending, failed or invalid prior) stays unresolved."""
    why,unresolved=[],[]
    for dependency,predicate in choice.get("when",{}).items():
        prior=rows[rows[dependency].get("alias",dependency)]
        if prior["state"] in ("pending","failed","invalid"):
            unresolved.append(dependency+" is "+prior["state"])
        elif predicate not in observed(prior):
            why.append(dependency+" did not satisfy "+predicate)
    return why,unresolved


def choose(rows,top=2):
    pool=[r for r in rows if r.get("eligible") and not r["control"]]
    pool.sort(key=lambda r:(-min(r["delta"].values()),-sum(r["delta"].values()),r["id"]))
    seen=set()
    distinct=[]
    for row in pool:
        if row["scores"]["midi_sha256"] not in seen:
            distinct.append(row)
            seen.add(row["scores"]["midi_sha256"])
    candidates=[r for r in distinct if r["strict"] and r.get("useful",True)]
    chosen=[]
    effects=set()
    while candidates and len(chosen)<top:
        r=candidates[0] if len(chosen)<2 else max(candidates,key=lambda v:len(set(v["effects"])-effects))
        effects.update(r["effects"])
        candidates.remove(r)
        chosen.append(r["id"])
    return [r["id"] for r in distinct],chosen


def account(rows):
    unique=[r for r in rows if not r.get("alias") and r["state"]!="invalid"]
    scored=[r for r in unique if "scores" in r]
    counts=Counter(r["state"] for r in rows)
    values={k:counts[k] for k in KINDS}
    values.update(requested=len(rows),aliases=counts["alias"],preflight_refused=counts["invalid"],
                  unique=len(unique),cache_hits=sum(bool(r.get("cached")) for r in unique),
                  scored=len(scored),distinct_scores=len({(r["scores"]["chart"],r["scores"]["midi"]) for r in scored}),
                  distinct_charts=len({r["source_sha256"] for r in scored}),
                  distinct_midi=len({r["scores"]["midi_sha256"] for r in scored}),
                  distinct_metrics=len({r["metrics"] for r in scored}),
                  distinct_effects=len({tuple(r["effects"]) for r in scored}),
                  refused=sum("refused" in observed(r) for r in unique),
                  no_gain=sum("no_gain" in observed(r) for r in unique),
                  controls=sum(r["control"] for r in unique))
    for key in ("dual","comparable","eligible","strict"):
        values[key]=sum(bool(r.get(key)) for r in scored)
    require(sum(values[k] for k in KINDS)==len(unique),"inconsistent progress")
    return values


def check_groups(groups,ids):
    """F18: declared linked groups. The primary is the combined choice; members are its single arms."""
    require(isinstance(groups,list) and len(groups)<=64,"groups must be a list of at most 64")
    seen=set()
    for g in groups:
        require(isinstance(g,dict) and set(g)<={"id","primary","members","required"} and ID.fullmatch(str(g.get("id")))
                and g["id"] not in seen,"each group needs a unique id, a primary and members")
        seen.add(g["id"])
        members,required=g.get("members",[]),g.get("required",[])
        require(g.get("primary") in ids and isinstance(members,list) and isinstance(required,list)
                and all(m in ids for m in members) and set(required)<=set(members) and g["primary"] not in members,
                "group members must be supplied choices other than the primary")


def group_results(groups,rows):
    """Test each declared primary intact, whatever its members did; a required member left open blocks the group."""
    out=[]
    for g in groups:
        p=rows[rows[g["primary"]].get("alias",g["primary"])]
        state=lambda m:rows[rows[m].get("alias",m)]["state"]
        open_required=[m for m in g.get("required",[]) if state(m) not in ("completed","skipped")]
        open_optional=[m for m in g.get("members",[]) if m not in g.get("required",[]) and state(m)!="completed"]
        out.append(dict(id=g["id"],primary=g["primary"],state=p["state"],strict=bool(p.get("strict")),
                        delta=p.get("delta"),members={m:dict(state=state(m),delta=rows[rows[m].get("alias",m)].get("delta"))
                                                      for m in g.get("members",[])},
                        qualified=not open_required and p["state"]=="completed",
                        unresolved_required=open_required,
                        attribution="complete" if not open_required and not open_optional else
                                    "unknown" if not open_required else "unresolved"))
    return out


def record(row,base,floor):
    """One comparison record of the final pair against one parent (base None = the row's own parent)."""
    final=dict(source_sha256=row["source_sha256"],midi_sha256=row["scores"]["midi_sha256"])
    if base is None:
        delta=dict(row["delta"])
        ok=dict(terms=True,lead=True)
        parent="parent"
    else:
        delta={s:row["scores"][s]-base["scores"][s] for s in ("chart","midi")}
        ok=dict(terms=base["terms"]==row["terms"],lead=base["track"]==row["lead_track"])
        parent=base.get("role","original")
    strict=row["scores"]["chart"]>.90 and all(v>floor for v in delta.values()) and all(ok.values()) \
        and row.get("comparable") is True and row["scores"].get("hard_gate") is True
    if base is None:
        strict=strict and bool(row.get("strict"))
    return dict(parent=parent,final=final,delta=delta,checks=ok,strict=strict)


def link_records(vs_original,vs_step):
    """10A: the same exact final pair must pass against the step and against the original. Deltas are never added."""
    reasons=[]
    if vs_original["final"]!=vs_step["final"]:
        reasons.append("the two records name different final pairs")
    for r in (vs_step,vs_original):
        if not r["strict"]:
            reasons.append("fails against "+r["parent"])
    return {"records":[vs_step,vs_original],"reasons":reasons,"pass":not reasons}


def low_notes(parent_raw,child_raw):
    """Notes of the child softer than the parent's quietest note on the same track (decisions 108 and 110)."""
    import score_audit
    floor={}
    for t in score_audit.read_smf(parent_raw)[1]:
        if t["notes"]:
            floor[t["name"]]=min([floor.get(t["name"],128)]+[n[3] for n in t["notes"]])
    lows=[]
    for t in score_audit.read_smf(child_raw)[1]:
        for start,_,key,vel,_ in t["notes"]:
            if t["name"] in floor and vel<floor[t["name"]]:
                lows.append(dict(track=t["name"],tick=start,key=key,velocity=vel,parent_min=floor[t["name"]]))
    return lows


def audibility_guard(parent,child,binding_,base,remote):
    """MG-3627: refuse a velocity below the parent lane minimum unless an MG-3608 receipt proves the cell audible.
    The receipts are checked by `studio audibility check`; every refusal names its cell (or its note, with no setup)."""
    lows=low_notes(Path(parent).read_bytes(),Path(child).read_bytes())
    if not lows:
        return dict(outcome="ok",new_low_notes=0,receipts_needed=0)
    if not binding_:
        return dict(outcome="refused",new_low_notes=len(lows),reason="no audibility receipts bound",
                    notes=[dict(n,status="refused",reason="no receipt for this cell") for n in lows])
    require(not remote and isinstance(binding_,dict) and set(binding_)=={"setup","receipts"},
            "audibility needs a pinned setup and a receipts folder (local only)")
    setup=binding(base,binding_["setup"],1<<20)
    receipts=safe(base/binding_["receipts"])
    p=subprocess.run([str(HERE/"midigenesis_studio_core.exe"),"studio","audibility","check",str(child),"--parent",str(parent),
                      "--setup",str(setup),"--receipts",str(receipts),"--json"],capture_output=True,timeout=120,
                     stdin=subprocess.DEVNULL)
    if p.returncode not in (0,):
        return dict(outcome="refused",new_low_notes=len(lows),reason="audibility check failed: "+p.stderr.decode(errors="replace")[:300],
                    notes=[dict(n,status="refused",reason="audibility check failed") for n in lows])
    result=json.loads(p.stdout)
    result=result.get("result",result)
    return dict(outcome=result["outcome"],new_low_notes=result["new_low_notes"],proven=result["proven"],
                refused=result["refused"],notes=[n for n in result["notes"] if n["status"]!="proven"])


def keymap_report(spec,parent,child,original,base,title,audibility=None,remote=False):
    """Decision 140: newly silent (silent_new) and unprobed (needs_probe) notes against an mg.kit.keymap/1 map.
    Blocking unless report_only; MG-3608 key receipts from the plan's audibility receipts folder clear proven cells."""
    import review_evidence
    require(isinstance(spec,dict) and set(spec)<={"path","sha256","report_only"} and type(spec.get("report_only",False)) is bool,
            "keymap needs a pinned path and sha256 and an optional report_only flag")
    data=load(binding(base,{k:spec[k] for k in ("path","sha256")},1<<20))
    o=binding(base,original["midi"],32<<20).read_bytes() if original and isinstance(original.get("midi"),dict) else None
    receipts=setup=None
    if audibility and not remote:
        require(isinstance(audibility,dict) and set(audibility)=={"setup","receipts"},"audibility needs setup and receipts")
        setup=binding(base,audibility["setup"],1<<20)
        receipts=safe(base/audibility["receipts"])
    return review_evidence.silent_with_receipts(data,Path(child).read_bytes(),Path(parent).read_bytes(),o,
                                                spec.get("report_only",False),title or "",receipts,
                                                HERE/"midigenesis_studio_core.exe",setup)


GUARDS_NOT_RUN="guards: not run in the runner (credit needs accept.py)"


def category(row):
    """Owner decision 181: the review row's category, from review_evidence.category_181 (the single definition)."""
    import review_evidence
    return row.get("category") or review_evidence.CATEGORY_NONE


def acceptance(row,root,ref,plan,base):
    """MG-3644 (decisions 171-173): a lane replace, or a step that added or removed notes, also runs the independent
    acceptance (accept.py: RG7, decision 154, E1 chain, 140, 141) against the parent and the original (or the parent).
    Never with a report-only switch; the plan's keymap is passed when present."""
    import accept
    folder=safe(root/"work"/row["proof"])
    manifest=load(folder/"manifest.json",256<<20)
    pair=(manifest["handoff"]+manifest["comparisons"])[0]
    pin=lambda p:dict(path=str(Path(p).resolve()),sha256=digest(Path(p)))
    final=dict(source=pin(folder/pair["chart"]),midi=pin(folder/pair["midi"]))
    parent=dict(source=pin(ref["source"]["path"]),midi=pin(ref["midi"]["path"]))
    original=plan.get("original")
    original=dict(source=pin(binding(base,original["source"],262144)),midi=pin(binding(base,original["midi"],32<<20))) \
        if isinstance(original,dict) and {"source","midi"}<=set(original) else parent
    contract=dict(schema="mg.accept.contract/1",title=plan.get("title") or "experiment",weights=ref["weights"],
                  dialect=ref["dialect"],lead=ref["lead"],final=final,parent=parent,original=original)
    path=safe(root/"acceptance")
    path.mkdir(exist_ok=True)
    path=path/("contract-"+fingerprint(contract)+".json")
    atomic(path,contract)
    keymap=None
    if isinstance(plan.get("keymap"),dict):
        keymap=load(binding(base,{k:plan["keymap"][k] for k in ("path","sha256")},1<<20))
    try:
        out=accept.accept(path,HERE,keymap=keymap)
        return dict(verdict=out["verdict"],causes=out["causes"],rules_stamp=out.get("rules_stamp"),contract=path.name)
    except Exception as error:   # a reader or input failure is an acceptance error, never a pass
        return dict(verdict="error",causes=[str(error)[:300]],contract=path.name)


def rules(plan,base):
    """The acceptance rules every row of this run is held to: accept.py's stamp and rule_hashes, computed the same way
    accept.py computes them (with the plan's keymap when there is one), whether or not acceptance runs on a row."""
    import accept
    keymap=None
    if isinstance(plan.get("keymap"),dict):
        keymap=load(binding(base,{k:plan["keymap"][k] for k in ("path","sha256")},1<<20))
    return accept.run_rules(keymap)


def write_once(path,data):
    if not path.exists():
        with safe(path).open("xb") as f:
            f.write(data)
    require(safe(path).read_bytes()==data,"immutable input changed")
    return dict(path=str(path),sha256=digest(path))


def inline(ref,folder):
    x=dict(ref)
    for name,key in (("source","sha256"),("midi","midi_sha256")):
        if name=="source":
            data=x.pop("source").encode()
        else:
            data=base64.b64decode(x.pop("reference_base64"),validate=True)
        x[name]=write_once(folder/("parent.mgchart" if name=="source" else "parent.mid"),data)
        require(x[name]["sha256"]==x.pop(key),"inline reference hash mismatch")
    return x


def entry(c,base,inputs,remote):
    require(set(c)<={"id","round","when","control","bundle","take","section","batch","replace"},"unsupported choice fields")
    if "section" in c:
        require(type(c["section"]) is int and c["section"]>0,"bad focus section")
    if "replace" in c:
        require(not remote and "bundle" not in c and "take" not in c,"a lane replace stands alone and is local only")
        edit={"replace":dict(path=str(binding(base,c["replace"],8<<20)),sha256=c["replace"]["sha256"])}
        return fingerprint(edit),write_once(inputs/(fingerprint(edit)+".json"),q.canonical([edit]).encode())
    edit={"bundle":c["bundle"]}
    # MG-3644: up to 4096 changes; more than 512 are applied as ordered parts of 512 in one credited step.
    require(isinstance(edit["bundle"],list) and 0<len(edit["bundle"])<=4096,
            "each choice needs 1..4096 specified changes (got %d)"%len(edit["bundle"]) if isinstance(edit["bundle"],list)
            else "each choice needs 1..4096 specified changes")
    for item in edit["bundle"]:
        require(isinstance(item,dict) and not set(item)&{"source","strategy","input_policy","seed"},
                "supply existing event edits or exact manual policy settings")
    if "take" in c:
        require(not remote,"inline requests may not open a file")
        ref=c["take"]
        binding(base,ref,262144)
        edit={"alternative":dict(path=str(safe(base/ref["path"])),sha256=ref["sha256"],changes=c["bundle"])}
    data=q.canonical([edit]).encode()
    require(len(data)<=4<<20,"choice exceeds local limit")
    key=fingerprint(edit)
    return key,write_once(inputs/(key+".json"),data)


def readback(report,root,lead=None):
    folder=safe(root/report["comparison"])
    manifest=load(folder/"manifest.json",256<<20)
    require(digest(folder/"manifest.json")==report["manifest_sha256"],"primary changed")
    r=manifest["results"][0]
    detail=dict(state="completed",status=r["status"],reason=r.get("reason"),
                lead_track=manifest["lead_track"],terms=r.get("known_metrics"),
                inspection=r.get("inspection",{}).get("failure"),
                baseline=fingerprint(manifest["baseline"]),manifest=report["manifest_sha256"],
                proof=report["comparison"],cached=report["reused"],bytes=report["peak_scratch_bytes"],
                actual_changes=cov.actual(r,lead))
    kept=next((k for k in manifest.get("ineligible",[]) if k["index"]==r["index"]),None)
    if kept:   # an ineligible row keeps its candidate pair and refusal record, checked against the scored hashes
        require(digest(safe(folder/kept["refusal"]))==kept["refusal_sha256"] and (kept["chart"] is None or (
                digest(safe(folder/kept["chart"]))==r["source_sha256"] and
                digest(safe(folder/kept["midi"]))==r["scores"]["midi_sha256"])),"kept ineligible pair drift")
        detail["kept"]={k:None if kept[k] is None else str(Path("work")/report["comparison"]/kept[k]).replace("\\","/")
                        for k in ("chart","midi","refusal")}
    if "scores" in r:
        s=r["scores"]
        detail.update(scores={k:s[k] for k in ("chart","midi","midi_sha256","hard_gate","chart_coverage","midi_coverage")},
                      source_sha256=r["source_sha256"],delta=r["delta"],eligible=r["status"]=="eligible",
                      strict=q.eligible(r,manifest["baseline"]),dual=min(r["delta"].values())>1e-9,
                      coverage=r["coverage_changes"],comparable=r["comparable"],
                      contacts=r.get("semitones",{}).get("introduced",0),
                      effects=sorted(json.dumps(v) for v in q.signature(r)),
                      metrics=fingerprint([s["bounds"],r["known_metrics"]]),
                      term_values=term_values(s),points=term_points(s),edit_fields=edit_fields(r),key_status=key_status(s),
                      margin_points=100*(s["chart"]-.9),worst_bar=r.get("worst_bar"))
        for key in ("parts","cost","mutation_cost","gross_added","gross_removed","replaced_lanes","notes_added",
                    "notes_removed","note_count_changed","category","category_added","category_removed","category_ambiguous"):
            if key in r:
                detail[key]=r[key]
    return detail,manifest["baseline"],report.get("fixed_timing")


def key_status(scores):
    """declared, estimated or unknown, as the chart analysis reports the key (industrial guard I1)."""
    k=scores.get("key_estimate")
    return k.get("status","unknown") if isinstance(k,dict) else "unknown"


def term_values(scores):
    return {t["metric"]:t["value"] for t in scores.get("bounds",{}).get("chart",{}).get("bottlenecks",[])}


def term_points(scores):
    return {t["metric"]:100*t["contribution"] for t in scores.get("bounds",{}).get("chart",{}).get("bottlenecks",[])}


def edit_fields(result):
    """The event fields a choice actually changed (start, release, pitch, velocity), from its review evidence."""
    names={"duration":"release","end":"release","release":"release","start":"start","pitch":"pitch","velocity":"velocity"}
    if "evidence" not in result:
        return []
    return sorted({names.get(f,f) for lane,section,f,_ in q.signature(result) if f not in ("removed","contact")})


def bundle_fields(bundle):
    """Fields a supplied bundle asks to change, for the card's frozen-field check before scoring."""
    found=set()
    for e in bundle:
        for k in e:
            if k in ("pitch","octaves"):
                found.add("pitch")
            elif k.startswith("start"):
                found.add("start")
            elif k.startswith("release") or k=="duration":
                found.add("release")
            elif k.startswith("velocity") or k=="accent_from":
                found.add("velocity")
    return found


def compare(edit,root,ref,build,seconds):
    job=dict(ref,id="choice",edits=edit,seconds=90)
    # Keep the cache identity independent of worker number and wall budget.
    start=time.monotonic()
    report=q.prepare(job,root,root/"work",build,None,experiment=True,cap=seconds)
    row,baseline,limit=readback(report,root/"work",ref["lead"])
    row["seconds"]=round(time.monotonic()-start,5)
    return row,baseline,limit


def quarantine(root,row,reason):
    """MG-3621: record drifted evidence so no later run trusts it; the files are kept, never deleted."""
    path=safe(root/"quarantine.json")
    items=load(path) if path.exists() else []
    entry=dict(proof=row.get("proof"),manifest=row.get("manifest"),reason=reason)
    if entry not in items:
        atomic(path,items+[entry])
    raise ValueError(reason)


def proven(row,root,ok,reason):
    if not ok:
        quarantine(root,row,reason)


def reprove(row,root,ref,build):
    folder=safe(root/"work"/row["proof"])
    proven(row,root,(folder/"manifest.json").is_file() and digest(folder/"manifest.json")==row["manifest"],"manifest drift")
    manifest=load(folder/"manifest.json",256<<20)
    pair=(manifest["handoff"]+manifest["comparisons"])[0]
    chart,midi=[safe(folder/pair[k]) for k in ("chart","midi")]
    proven(row,root,chart.is_file() and midi.is_file() and digest(chart)==row["source_sha256"]
           and digest(midi)==row["scores"]["midi_sha256"],"pair drift")
    proof=q.native_proof(chart,midi,ref,build,manifest["results"][0]["scores"],row["source_sha256"])
    require(proof["known_metrics"]==manifest["results"][0]["known_metrics"] and
            proof["track"]==manifest["lead_track"],"known metrics or track drift")
    return dict(chart=str(chart.relative_to(root)),midi=str(midi.relative_to(root)),
                source_sha256=digest(chart),midi_sha256=digest(midi),reader=pair["minimum_reader"])

def normalized(plan,base,root,remote):
    allowed={"schema","reference","choices","question","budget","objective","original","track","title","goal_only","morph_batches","minimum_gain","groups","card","guards","audibility","keymap",
             "$fields"}   # MG-3648: documentation only, ignored
    require(isinstance(plan,dict) and set(plan)<=allowed and plan["schema"]=="mg.experiment/1",
            "expected mg.experiment/1")
    require(isinstance(plan["question"],str) and 0<len(plan["question"])<=512,"supply a question")
    inputs=safe(root/"inputs")
    inputs.mkdir(exist_ok=True)
    ref=dict(plan["reference"])
    if remote:
        require("midi" not in ref,"inline references only")
        ref=inline(ref,inputs)
    for key,size in (("source",262144),("midi",32<<20)):
        f=binding(base,ref[key],size)
        if not remote:
            require(not f.is_relative_to(root),"keep original inputs outside workspace")
        ref[key]=dict(path=str(f),sha256=digest(f))
    guards=dict(ref.get("plan",{}))
    if "profiles" in guards:
        require(not remote and isinstance(guards["profiles"],dict),"no inline profile paths")
        guards["profiles"]={k:dict(path=str(binding(base,v,262144)),sha256=v["sha256"])
                             for k,v in guards["profiles"].items()}
    ref["plan"]=guards
    require(set(ref)=={"source","midi","lead","lead_section","lane","section","weights","dialect",
                       "plan","kit","mix"},"check reference fields")
    if "objective" in plan:
        require(not remote,"audio work is local only")
        require(isinstance(plan.get("title"),str) and ID.fullmatch(plan["title"]),
                "supply a stable title ID for optional audio")
        import queue_evidence
        queue_evidence.objective(plan["objective"])
    card.validate(plan,ref["weights"],plan.get("track"))
    return ref,inputs


def budget_for(plan,workers,seconds):
    b=plan.get("budget",{})
    require(isinstance(b,dict) and set(b)<={"workers","seconds","reserve","limit","top","deep"},"unknown budget")
    workers=b.get("workers",2) if workers is None else workers
    deep=b.get("deep",False)
    require(type(deep) is bool,"deep must be boolean")
    top=b.get("top",2)
    require(type(top) is int and 1<=top<=3,"choose 1..3 finalists")
    seconds=b.get("seconds",300 if deep else 90) if seconds is None else seconds
    reserve=b.get("reserve",min(15,seconds//5)) if type(seconds) is int else None
    limit=b.get("limit",200 if deep else 50)
    require(all(type(x) is int for x in (workers,seconds,reserve,limit)) and
            1<=workers<=2 and 1<=seconds<=3600 and 0<=reserve<seconds and 1<=limit<=200,
            "use 1..2 workers, 1..3600 seconds, reserve below cap, 1..200 unique choices")
    return workers,seconds,reserve,limit,top


def original_scores(original,ref,base,root,remote):
    if original is None:
        return None
    if remote:
        folder=safe(root/"inputs"/"original")
        folder.mkdir(exist_ok=True)
        original=inline(original,folder)
    require(set(original)=={"source","midi"},"original needs its pinned chart and MIDI")
    chart=binding(base,original["source"],262144)
    midi=binding(base,original["midi"],32<<20)
    check=subprocess.run([str(HERE/"midigenesis.exe"),"suggest",str(chart),"--reference-midi",str(midi),
        "--source-sha256",original["source"]["sha256"],"--midi-sha256",original["midi"]["sha256"],
        "--dialect",ref["dialect"],"--weights",ref["weights"],"--lead",ref["lead"],"--json"],
        stdin=subprocess.DEVNULL,capture_output=True,timeout=30)
    require(check.returncode==0,"original pair failed readback")
    result=json.loads(check.stdout)
    require(result["verified"] and result["hard_gate"],"original not eligible for comparison")
    return dict(track=result["track"],source_sha256=result["source_sha256"],midi_sha256=result["midi_sha256"],
                scores={k:result[k]["score"] for k in ("chart","midi")},
                terms={k:sorted(result[k]["known"]) for k in ("chart","midi")})


def handoff(plan,selected,ref,root,report):
    if not selected or "objective" not in plan:
        return
    # Keep the audio budget and private switch outside the CPU loop.
    table={c["id"]:c for c in plan["choices"]}
    choices=[dict(bundle=table[i]["bundle"]) if "bundle" in table[i] else dict(replace=table[i]["replace"]) for i in selected]
    data=q.canonical(choices,"spaced").encode()
    edits=write_once(root/"inputs"/("final-"+fingerprint(choices)+".json"),data)
    job=dict(ref,id=plan["title"],edits=edits,objective=plan["objective"],question=plan["question"])
    result=dict(schema="mg.shadow/1",titles=[job])
    file=root/("audio-"+fingerprint(result)+".json")
    if not file.exists():
        atomic(file,result)
    require(load(file)==result,"changed audio request")
    report["audio_request"]=dict(file=file.name,ids=selected,sha256=digest(file))


_JOB=[]


def cpu_seconds():
    """(CPU seconds, scope) of this run's process tree. On Windows the runner puts itself in its own job object
    once (nested inside any job it was started in), so the job's accounting covers the runner and every native
    child it starts afterwards, not the containing job. Elsewhere: this process and its waited-for children."""
    if os.name=="nt":
        import ctypes as ct
        k=ct.windll.kernel32
        k.CreateJobObjectW.restype=k.GetCurrentProcess.restype=ct.c_void_p
        k.AssignProcessToJobObject.argtypes=[ct.c_void_p,ct.c_void_p]
        k.QueryInformationJobObject.argtypes=[ct.c_void_p,ct.c_int,ct.c_void_p,ct.c_ulong,ct.c_void_p]
        if not _JOB:
            job=k.CreateJobObjectW(None,None)
            _JOB.append(job if job and k.AssignProcessToJobObject(job,k.GetCurrentProcess()) else None)
        counters=(ct.c_int64*6)()
        if _JOB[0] and k.QueryInformationJobObject(_JOB[0],1,ct.byref(counters),ct.sizeof(counters),None):
            return (counters[0]+counters[1])/1e7,"runner process tree (own job object)"
        return process_cpu(),"runner process only (no job object; native children not counted)"
    usage=os.times()
    return sum(usage[:4]),"runner process and waited-for children"


def process_cpu():
    """CPU seconds of this Python process alone (user plus system)."""
    usage=os.times()
    return usage[0]+usage[1]


MAX_WAIT=600   # default bound (seconds) on waiting for CPU, memory or disk to clear; QUIET never waits
STOPS={"QUIET":"QUIET","CPU":"CPU pressure","memory":"memory pressure","disk":"low disk space"}


def capacity_block(root,pressure):
    """Why dispatch must not start now: "QUIET", "memory", "disk", "CPU" or None (whole-machine CPU above 80%
    for two samples)."""
    import queue_render
    try:
        queue_render.capacity(root)
    except ValueError as error:
        return {"QUIET":"QUIET","memory pressure":"memory"}.get(str(error),"disk")
    return "CPU" if pressure.busy() else None


def wait_for_capacity(root,pressure,max_wait,cancelled=lambda:False,sleep=time.sleep):
    """Poll CPU, memory and disk with back-off (1, 2, 4 ... 30 s) until they clear, for at most max_wait seconds.
    QUIET and a cancel stop at once. Returns (block or None, seconds waited; 0 when it did not wait)."""
    why=capacity_block(root,pressure)
    if why in (None,"QUIET"):
        return why,0
    began=time.monotonic()
    pause=1
    while why not in (None,"QUIET") and not cancelled():
        left=max_wait-(time.monotonic()-began)
        if left<=0:
            break
        sleep(min(pause,left))
        pause=min(2*pause,30)
        why=capacity_block(root,pressure)
    return why,round(time.monotonic()-began,3)


def conditional_limit(plan,ref):
    """A timing ceiling cannot prune choices that might move or remove an onset."""
    if not plan.get("goal_only",False):
        return None
    require(plan["goal_only"] is True and "start" in ref["plan"].get("all_lanes",[]),
            "goal_only requires all attack starts locked")
    safe_fields={"lane","section","index","group","pitch","duration","velocity","scope_sha256"}
    for choice in plan["choices"]:
        require(isinstance(choice.get("bundle"),list) and choice["bundle"] and
                all(isinstance(e,dict) and set(e)<=safe_fields and "index" in e for e in choice["bundle"]),
                "cannot prove fixed attack population")
    args=[str(HERE/"midigenesis.exe"),"suggest",ref["source"]["path"],
          "--reference-midi",ref["midi"]["path"],"--lead",ref["lead"],"--dialect",ref["dialect"],
          "--weights",ref["weights"],"--source-sha256",ref["source"]["sha256"],
          "--midi-sha256",ref["midi"]["sha256"],"--require-above","0.90","--json"]
    p=subprocess.run(args,capture_output=True,timeout=30,stdin=subprocess.DEVNULL)
    require(p.returncode==0,"timing ceiling preflight failed")
    result=json.loads(p.stdout)
    require(result["verified"] and result["hard_gate"] and result["track"]==plan.get("track",result["track"]),
            "reference failed ceiling preflight")
    return result.get("fixed_timing")


def coverage_records(rows,asked):
    """MG-3647: one coverage record per request that ran or was refused; aliases are recorded under their source."""
    records=[]
    for name,row in rows.items():
        state,why=row["state"],row.get("reason")
        if row.get("alias"):
            continue
        if state=="completed" and "scores" in row:
            records.append(cov.record(name,asked.get(name,{}),row.get("actual_changes"),True,bool(row.get("eligible"))))
            continue
        outcome={"pending":"pending","failed":"failed","skipped":"no-op"}.get(state,"refused")
        why=why or row.get("status") or state
        if outcome=="refused" and "section notes" in why:
            outcome="empty-scope"
        records.append(cov.record(name,asked.get(name,{}),outcome=outcome,
                                  reason=("skipped: " if state=="skipped" else "")+why))
    return records


def action_result(root,action):
    require(load(root/"experiment.json")["run_id"],"unknown workspace")
    if action=="cancel":
        atomic(root/"cancel",dict(at=time.time_ns()))
    return load(root/"result.json",64<<20)


def run(plan,base,root,workers=None,seconds=None,remote=False,max_wait=MAX_WAIT):
    root=safe(root)
    require(type(max_wait) in (int,float) and 0<=max_wait<=86400,"max_wait is 0..86400 seconds")
    workers,seconds,reserve,limit,top=budget_for(plan,workers,seconds)
    minimum=plan.get("minimum_gain",1e-9)
    require(type(minimum) in (float,int) and 1e-9<=minimum<1,
            "minimum_gain is a strict floor on both 0..1 deltas, at least 1e-9")
    ordered=expand(plan,base,remote)
    check_groups(plan.get("groups",[]),{c["id"] for c in ordered})
    if not root.exists():
        root.mkdir()
    require(root.is_dir(),"expected directory")
    identity=root/"experiment.json"
    if not identity.exists():
        require(not any(root.iterdir()),"use a new workspace or a matching experiment")
        atomic(identity,dict(run_id=uuid.uuid4().hex,plan=fingerprint(plan)))
    owner=load(identity)
    require(owner["plan"]==fingerprint(plan),"plan changed, choose a fresh workspace")
    with q.exclusive(root):
        start=time.monotonic()
        deadline=start+seconds
        stop_at=deadline-reserve
        cpu_start,cpu_scope=cpu_seconds()
        own_start=process_cpu()
        ref,inputs=normalized(plan,base,root,remote)
        asked={}
        for c in ordered:
            try:
                asked[c["id"]]=(cov.requested_replace(c["replace"]["path"]) if "replace" in c else
                                cov.requested(c.get("bundle",[]),ref["lane"],c.get("section",ref["section"])))
            except (OSError,ValueError,KeyError,TypeError,AttributeError):
                asked[c["id"]]={}
        touched={k[1] for a in asked.values() for k in a if type(k[1]) is int and k[1]>0}|{ref["section"]}
        expected=cov.expected(HERE,ref["source"]["path"],ref["dialect"],touched)
        original=original_scores(plan.get("original"),ref,base,root,remote)
        run_plan=root/"intent.json"
        if not run_plan.exists():
            atomic(run_plan,plan)
        require(load(run_plan,48<<20)==plan,"changed intent")
        build=q.tool_hashes()
        build["experiment.py"]=digest(Path(__file__))
        pinned=root/"build.json"
        if not pinned.exists():
            atomic(pinned,build)
        require(load(pinned)==build,"reader or experiment changed, use a fresh workspace")
        work=safe(root/"work")
        work.mkdir(exist_ok=True)
        rows={}
        edits={}
        cache={}
        for c in ordered:
            name=c["id"]
            row=rows[name]=dict(id=name,category="171-none",state="pending",batch=c.get("batch"),section=c.get("section",ref["section"]),round=c.get("round",1),control=c.get("control",False))
            try:
                if "card" in plan:
                    frozen=card.frozen_breach(plan["card"],bundle_fields(c.get("bundle",[])))
                    require(not frozen,"changes card-frozen fields: "+", ".join(frozen))
                    lanes=card.lane_breach(plan["card"],ref["weights"],c.get("bundle",[]),ref["lead"])
                    require(not lanes,"refused before scoring: "+"; ".join(lanes))
                key,edit=entry(c,base,inputs,remote)
                if "replace" in c:
                    row["kind"]="lane replace"
                row["key"]=fingerprint([key,row["section"]])
                edits[name]=edit
            except (OSError,KeyError,ValueError,TypeError,AttributeError) as error:
                row.update(state="invalid",reason=str(error))
        require(len({r["key"] for r in rows.values() if "key" in r})<=limit,"too many unique choices")
        report=dict(minimum_gain=minimum,verified_controls=[],schema="mg.experiment.result/1",run_id=owner["run_id"],plan=owner["plan"],
                    build=fingerprint(build),question=plan["question"],decisions=list(rows.values()),
                    workers=workers,seconds=seconds,reserve=reserve,limit=limit,top=top,rounds=[],recommendation=None,
                    decision="retain",sound="unknown",primary_complete=False,verified=[],
                    promoted=False,owner_actions=0,baseline=None,original=original,
                    checkpoint_seconds=30,cpu_scope=cpu_scope,first_gain_seconds=None,**rules(plan,base))
        old=root/"cancel"
        stamp=old.stat().st_mtime_ns if old.exists() and (root/"result.json").exists() else None
        pressure=q.Pressure()
        report["capacity_waits"]=[]
        cancelled=lambda:old.exists() and old.stat().st_mtime_ns!=stamp
        def interruption(end):
            # CPU, memory and disk pressure wait (bounded by max_wait); the wait does not use up the time budget.
            nonlocal deadline,stop_at
            if cancelled():
                return "cancelled"
            why,waited=wait_for_capacity(root,pressure,max_wait,cancelled)
            if waited:
                deadline+=waited
                stop_at+=waited
                end+=waited
                report["capacity_waits"].append(dict(reason=STOPS[why] if why else "cleared",seconds=waited))
            if cancelled():
                return "cancelled"
            if why:
                return STOPS[why]
            if time.monotonic()>=end:
                return "budget"
            return None

        def save(reason):
            cpu,scope=cpu_seconds()
            sizes=sorted([r.get("bytes",0) for r in rows.values()],reverse=True)
            controls=[r for r in rows.values() if r["control"] and r["state"]!="skipped"]
            report["controls_complete"]=all(rows[r.get("alias",r["id"])]["state"]=="completed" for r in controls)
            report["control_ids"]=[r["id"] for r in controls]
            report.update(counts=account(report["decisions"]),stop=reason,
                          cpu_seconds=round(max(0,cpu-cpu_start),4) if scope==cpu_scope else None,
                          cpu_seconds_process=round(max(0,process_cpu()-own_start),4),
                          peak_scratch_estimate=sum(sizes[:workers]),
                          elapsed=round(time.monotonic()-start,4),
                          pending=[i for i,r in rows.items() if r["state"]=="pending"])
            receipt=cov.receipt(coverage_records(rows,asked),expected,ref["lead"],ref["source"]["sha256"])
            atomic(root/"coverage.json",receipt)
            report["coverage"]=dict(summary=receipt["summary"],file="coverage.json",sha256=receipt["sha256"],
                                    status=receipt["status"],lead_tested=receipt["lead_tested"])
            if reason!="running" and reason!="round complete":
                report["time_to_stop_seconds"]=report["elapsed"]
            atomic(root/"result.json",report)
            return report

        save("running")
        stop=interruption(stop_at)
        if stop:
            return save(stop)
        ceiling=conditional_limit(dict(plan,choices=ordered),ref)
        if ceiling and ceiling.get("at_max_span",1)<=.90:
            for row in rows.values():
                if row["state"]=="pending":
                    row.update(state="skipped",reason="fixed timing ceiling")
            report.update(fixed_timing=ceiling,primary_complete=True,shortlist=[],ranking=[])
            return save("conditional ceiling")
        last=start
        checkpoint=start+30
        for phase in (1,2,3):
            todo=[]
            for c in ordered:
                name=c["id"]
                row=rows[name]
                if row["round"]!=phase or row["state"]!="pending":
                    continue
                why,unresolved=conditions(c,rows)
                if unresolved:
                    row.update(reason="unresolved: "+", ".join(unresolved))
                elif why:
                    row.update(state="skipped",reason=", ".join(why))
                elif row["key"] in cache:
                    row.update(state="alias",alias=cache[row["key"]])
                else:
                    cache[row["key"]]=name
                    todo.append(name)
            active={}
            stop=None
            report["rounds"].append(dict(round=phase,dispatched=[],complete=False))
            with ThreadPoolExecutor(max_workers=workers) as pool:
                while todo or active:
                    stop=stop or interruption(stop_at)
                    while not stop and todo and len(active)<(1 if pressure.unknown else workers):
                        name=todo.pop(0)
                        future=pool.submit(compare,edits[name],root,dict(ref,section=rows[name]["section"]),build,
                                           max(1,min(90,int(stop_at-time.monotonic()))))
                        active[future]=name
                        report["rounds"][-1]["dispatched"].append(name)
                    if not active:
                        break
                    finished=wait(active,timeout=.2,return_when=FIRST_COMPLETED).done
                    for task in finished:
                        name=active.pop(task)
                        try:
                            details,baseline,bound=task.result()
                            if report["baseline"] is None:
                                report.update(baseline=baseline,fixed_timing=bound)
                            require(report["baseline"]==baseline,"reference changed across choices")
                            if plan.get("track") is not None:
                                require(plan["track"]==details["lead_track"],"wrong lead track")
                            if original is not None and "scores" in details:
                                require(details["lead_track"]==original["track"],"original track differs")
                                if original["terms"]==details["terms"]:
                                    details["delta_from_original"]={s:details["scores"][s]-original["scores"][s]
                                                                   for s in ("chart","midi")}
                                else:
                                    details["delta_from_original"]=None
                            # Gross (eng-r7 §16.1): any added or removed note runs the guards, not only a changed net count.
                            # R8-9: an unresolved tie ("171-ambiguous") may be an addition and a removal, so it runs them too.
                            if "scores" in details and (rows[name].get("kind")=="lane replace" or details.get("note_count_changed")
                                                        or details.get("category") in ("171-add-remove","171-ambiguous")):
                                # Only an eligible row keeps its pair; a row that is not eligible stays so unchecked.
                                details["acceptance"]=acceptance(details,root,ref,plan,base) if details.get("eligible") \
                                    else dict(verdict="not run",causes=["not eligible before acceptance"])
                                if details["acceptance"]["verdict"]!="strict pass":
                                    details["eligible"]=False
                            elif "scores" in details:   # R8-9: every row says why its guards did not run here
                                details["acceptance"]=dict(verdict="not run",causes=[GUARDS_NOT_RUN])
                            else:   # a completed row the review did not score (for example its per-choice cap ran out)
                                details["acceptance"]=dict(verdict="not run",causes=["not scored: %s%s" % (
                                    details.get("status"),": "+details["reason"] if details.get("reason") else "")])
                            # Owner decision 181: a choice that changes a lane's note count counts when every rule
                            # passes, but is always labelled as its own category, next to its verdict.
                            details["category"]=category(details)
                            details["useful"]=bool(details.get("eligible") and min(details["delta"].values())>minimum)
                            if "card" in plan and "scores" in details:
                                parent=term_values(baseline)
                                if "card_refused" not in report:
                                    try:
                                        card.check_terms(plan["card"],parent,ref["weights"],key_status(baseline))
                                        report["card_refused"]=None
                                    except ValueError as error:
                                        report["card_refused"]=str(error)
                                before=term_points(baseline)
                                details["card_outcome"]=card.outcome(plan["card"],plan,parent,details["term_values"],
                                    details["edit_fields"],{k:v-before.get(k,0) for k,v in details["points"].items()},
                                    details["delta"]["chart"],weights=ref["weights"],
                                    key_status=[key_status(baseline),details.get("key_status")])
                            rows[name].update(details)
                            if details.get("eligible") and report["first_gain_seconds"] is None:
                                report["first_gain_seconds"]=round(time.monotonic()-start,4)
                        except Exception as exc:
                            cause=str(exc)[:400]
                            if isinstance(exc,subprocess.TimeoutExpired) or any(t in cause.lower()
                                    for t in ("timeout","timed out","budget","work incomplete")):
                                stop="budget"
                                rows[name].update(state="pending",reason="unfinished at deadline")
                            else:
                                rows[name].update(state="failed",reason=cause)
                    if time.monotonic()>=checkpoint:
                        atomic(root/("checkpoint-"+str(round(checkpoint-start))+".json"),save("running"))
                        checkpoint+=30
                    if (finished and time.monotonic()-last>=.5) or time.monotonic()-last>=30:
                        save("running")
                        last=time.monotonic()
            stop=stop or interruption(deadline)
            if stop or any(r["state"]=="failed" for r in rows.values()):
                return save(stop or "required comparison failed")
            # Share evidence without letting an earlier control suppress a selectable request.
            for alias in rows.values():
                if alias["round"]==phase and alias.get("alias"):
                    source=rows[alias["alias"]]
                    if source["control"] and not alias["control"]:
                        for field,value in source.items():
                            if field not in ("seconds","bytes","cached"):
                                alias.setdefault(field,value)
            report["rounds"][-1]["complete"]=True
            save("round complete")
        if original is not None:
            for row in rows.values():
                if row.get("eligible"):
                    row["ten_a"]=link_records(record(row,dict(original,role="original"),minimum),
                                              record(row,None,minimum))
                    row["useful"]=row["useful"] and row["ten_a"]["pass"]
        for row in rows.values():   # an alias shares its source's edit, so it shares its category
            if row.get("alias"):
                for key in ("category","category_added","category_removed","category_ambiguous"):
                    if key in rows[row["alias"]]:
                        row[key]=rows[row["alias"]][key]
        ranking,selected=choose(report["decisions"],top)
        if "card" in plan:
            report["card_sha256"]=card.digest(plan["card"])
            if report.get("card_refused"):
                selected=[]
        report["groups"]=group_results(plan.get("groups",[]),rows)
        blocked={g["primary"] for g in report["groups"] if not g["qualified"]}
        selected=[i for i in selected if i not in blocked]
        report.update(primary_complete=True,ranking=ranking,shortlist=selected,
                      best_verified_gain=None,outstanding=[i for i,r in rows.items() if r["state"]=="pending"])
        if not all(r["state"]!="invalid" for r in rows.values() if r["control"]):
            return save("invalid required control")
        if any(r["state"]=="pending" for r in rows.values() if r["control"]):
            return save("required control unresolved")
        checked={}
        for name in dict.fromkeys(ranking[:top]+selected+report["control_ids"]):
            stop=interruption(deadline)
            if stop:
                return save(stop)
            try:
                row=rows[rows[name].get("alias",name)]
                if row["key"] not in checked:
                    if row.get("eligible"):
                        checked[row["key"]]=reprove(row,root,ref,build)
                    else:
                        folder=safe(root/"work"/row["proof"])
                        proven(row,root,(folder/"manifest.json").is_file()
                               and digest(folder/"manifest.json")==row["manifest"],"control proof drift")
                        checked[row["key"]]=dict(manifest=row["manifest"],status=row["status"])
                bucket="verified_controls" if rows[name]["control"] else "verified"
                report[bucket].append(dict(id=name,category=rows[name]["category"],category_added=rows[name].get("category_added",0),
                                           category_removed=rows[name].get("category_removed",0),**checked[row["key"]]))
            except Exception as error:
                return save("reproof failed: "+str(error)[:300])
        if interruption(deadline):
            return save("interrupted during verification")
        require(q.tool_hashes()=={k:v for k,v in build.items() if k!="experiment.py"},"build drift")
        require(normalized(plan,base,root,remote)[0]==ref,"reference changed")
        for c in ordered:
            if "take" in c and rows[c["id"]]["state"]!="invalid":
                binding(base,c["take"],262144)
        require(load(run_plan,48<<20)==plan and expand(plan,base,remote)==ordered,"intent drift")
        require(digest(Path(__file__))==build["experiment.py"],"scheduler changed")
        if interruption(deadline):
            return save("interrupted during verification")
        report["verified_seconds"]=round(time.monotonic()-start,4)
        report["best_verified_gain"]=ranking[0] if ranking else None
        report["best_comparisons"]=ranking[:top]
        report["finalists"]=[{k:rows[name][k] for k in
            ("id","category","category_added","category_removed","batch","scores","margin_points","delta","contacts","effects","strict","useful","worst_bar")} for name in ranking[:top]]
        report["batches"]={b["id"]:account([r for r in rows.values() if r["batch"]==b["id"]])
                           for b in plan.get("morph_batches",[])}
        # Round 6: the expanded per-note mutations per entry (row "cost") and per batch (summed over scored rows).
        report["batch_costs"]={b["id"]:{k:sum(r.get("cost",{}).get(k,0) for r in rows.values() if r["batch"]==b["id"])
                                         for k in ("changed","added","removed","total")} for b in plan.get("morph_batches",[])}
        guarded=[]
        for name in selected:
            row=rows[rows[name].get("alias",name)]
            pair=next(v for v in report["verified"] if v["id"]==name)
            row["audibility"]=audibility_guard(ref["midi"]["path"],root/pair["midi"],plan.get("audibility"),base,remote)
            if plan.get("keymap"):
                row["silent"]=keymap_report(plan["keymap"],ref["midi"]["path"],root/pair["midi"],plan.get("original"),base,
                                            plan.get("title"),plan.get("audibility"),remote)
                row["silent_new"]=row["silent"]["silent_new"]
                if row["silent"]["refused"]:
                    row["audibility"]=dict(row["audibility"],outcome="refused",reason="decision 140: "+", ".join(
                        "%s %d"%(c,row["silent"]["silent_new" if c=="silent_new" else "unknown_new"]) for c in row["silent"]["codes"]))
            if row["audibility"]["outcome"]=="ok":
                guarded.append(name)
        report["shortlist"]=selected=guarded
        if selected:
            report.update(recommendation=selected[0],decision="verified symbolic comparison")
        report["qualified_titles_per_minute"]=60*int(bool(selected))/max(report["verified_seconds"],.001)
        handoff(dict(plan,choices=ordered),selected,ref,root,report)
        return save("authorized choices exhausted")


# MG-3648: derive an indexed edit-list plan that reproduces a registered step from its parent.
NOTE_FIELDS=("pitch","start","duration","velocity")
KIT_MIX='a 64-hex lowercase sha256 of a registered kit or mix, or "symbolic" (no audio staged)'
FIELDS={
    "choices[].bundle[]":"one item per changed note: lane, section and index name the note, the other keys its new values",
    "lane":"lane code as chart-extract reports it (for example BASS, CLAV)",
    "section":"section number, 1-based, in the order of the chart's SECTION lines",
    "index":"1-based position of the note in `midigenesis chart-extract CHART --lane LANE --section N "
            "--boundary-policy preserve` (request.notes)",
    "pitch":"new MIDI key 0..127 (only when it changed)",
    "start":"new onset in ticks from the section start (only when it changed)",
    "duration":"new length in ticks (only when it changed)",
    "velocity":"new velocity 1..127 (only when it changed)",
    "reference.lead":"the lead lane code; the runner scores the lead track of this lane",
    "reference.lead_section":"the section whose lead the review context is pinned to (the first changed section by default)",
    "reference.lane":"default lane for edits that name none (the first changed lane)",
    "reference.section":"default section for edits that name none (the first changed section)",
    "reference.kit":KIT_MIX,
    "reference.mix":KIT_MIX}


def kit_mix(name,value):
    require(value=="symbolic" or re.fullmatch("[0-9a-f]{64}",value or ""),
            "%s must be %s; got %s"%(name,KIT_MIX,json.dumps(value)))
    return value


def chart_notes(chart,dialect,lane,section):
    """(notes, locked) of one lane and section as the runner indexes them; ([], []) for an empty section."""
    p=subprocess.run([str(HERE/"midigenesis.exe"),"chart-extract",str(chart),"--dialect",dialect,"--lane",lane,
                      "--section",str(section),"--boundary-policy","preserve"],capture_output=True,timeout=120,
                     stdin=subprocess.DEVNULL)
    if p.returncode:
        error=p.stderr.decode(errors="replace").strip()
        require("section notes" in error,"chart-extract %s %s section %d: %s"%(chart.name,lane,section,error[-200:]))
        return [],[]
    request=json.loads(p.stdout)["request"]
    return request["notes"],request["locked_notes"]


def step_edits(parent,step,dialect):
    """The indexed edits that turn the parent's notes into the step's, sorted by section, lane and index."""
    sections=[sum(line.startswith("SECTION ") for line in f.read_text(encoding="utf-8").splitlines()) for f in (parent,step)]
    require(sections[0]==sections[1],"scaffold: section count differs (%d vs %d)"%tuple(sections))
    numbers=list(range(1,sections[0]+1))
    lanes=sorted({e["lane"] for f in (parent,step) for e in cov.expected(HERE,f,dialect,numbers)["lanes"] if "lane" in e})
    edits=[]
    for section in numbers:
        for lane in lanes:
            (a,locked_a),(b,locked_b)=chart_notes(parent,dialect,lane,section),chart_notes(step,dialect,lane,section)
            require(len(a)==len(b),"scaffold: %s section %d has %d notes in the parent and %d in the step; indexed "
                    "edits cannot add or remove notes, use a lane replace"%(lane,section,len(a),len(b)))
            require(locked_a==locked_b,"scaffold: %s section %d changes locked notes"%(lane,section))
            for i,(x,y) in enumerate(zip(a,b),1):
                changed={f:y[f] for f in NOTE_FIELDS if x[f]!=y[f]}
                if changed:
                    edits.append(dict(lane=lane,section=section,index=i,**changed))
    require(len(edits)<=4096,"scaffold: %d changed notes exceed the 4096-edit limit"%len(edits))
    return edits


def scaffold(parent,step,lead,kit,mix,out,parent_midi=None,dialect="funk",weights=None,lead_section=None,
             choice="step",question=None,verify=True,max_wait=MAX_WAIT):
    """Write the plan (once) and return the report; verification runs it in a scratch workspace."""
    import tempfile
    kit_mix("kit",kit)
    kit_mix("mix",mix)
    parent,step,out=safe(parent),safe(step),safe(out)
    require(parent.is_file() and step.is_file(),"scaffold: parent and step charts must exist")
    require(not out.exists() and out.parent.is_dir(),"scaffold: --out must be a new file in an existing folder")
    require(digest(parent)!=digest(step),"scaffold: the step equals its parent")
    edits=step_edits(parent,step,dialect)
    require(edits,"scaffold: no note value differs; the step changes something indexed edits cannot express")
    if parent_midi is None:
        parent_midi=parent.with_suffix(".mid")
        if not parent_midi.is_file():
            parent_midi=out.parent/(parent.stem+".mid")
            require(not parent_midi.exists(),"scaffold: %s exists; pass it as --parent-midi"%parent_midi.name)
            p=subprocess.run([str(HERE/"midigenesis.exe"),"midi-export",str(parent),"--dialect",dialect,"--out",
                              str(parent_midi)],capture_output=True,timeout=120,stdin=subprocess.DEVNULL)
            require(p.returncode==0,"scaffold: midi-export failed: "+p.stderr.decode(errors="replace")[-200:])
    parent_midi=safe(parent_midi)
    pin=lambda f:dict(path=os.path.relpath(f,out.parent).replace("\\","/"),sha256=digest(f))
    first=edits[0]
    plan={"schema":"mg.experiment/1","$fields":FIELDS,
          "question":question or "Does step %s reproduce from its parent?"%step.name,
          "budget":dict(workers=1,seconds=300),
          "reference":dict(source=pin(parent),midi=pin(parent_midi),weights=weights or dialect,dialect=dialect,lead=lead,
                           lead_section=lead_section or first["section"],lane=first["lane"],section=first["section"],
                           kit=kit,mix=mix,plan={}),
          "choices":[dict(id=choice,bundle=edits)]}
    with open(out,"xb") as f:   # written once
        f.write(ev_canonical(plan))
    changed={}
    for e in edits:
        changed[(e["section"],e["lane"])]=changed.get((e["section"],e["lane"]),0)+1
    report=dict(schema="mg.experiment.scaffold/1",plan=str(out),plan_sha256=digest(out),edits=len(edits),
                changed=[dict(section=k[0],lane=k[1],notes=n) for k,n in sorted(changed.items())],
                parent_sha256=digest(parent),step_sha256=digest(step),verified=verify,reproduced=None,
                candidate_sha256=None,stop=None)
    if verify:
        with tempfile.TemporaryDirectory(prefix="mg-scaffold-") as tmp:
            ws=Path(tmp)/"ws"
            ws.mkdir()
            result=run(load(out),out.parent,ws,1,300,max_wait=max_wait)
            row=next(r for r in result["decisions"] if r["id"]==choice)
            report.update(stop=result["stop"],candidate_sha256=row.get("source_sha256"))
            if row.get("source_sha256"):
                report["reproduced"]=row["source_sha256"]==report["step_sha256"]
            else:
                report["reason"]=row.get("reason")
    return report


def ev_canonical(obj):
    import review_evidence
    return review_evidence.canonical(obj,"indent2").encode()


def scaffold_main(argv):
    parser=argparse.ArgumentParser(prog="experiment.py scaffold",description=(
        "MG-3648: write an mg.experiment/1 plan whose one choice holds the indexed edits that turn PARENT into STEP, "
        "then run it in a scratch workspace to prove the candidate chart equals STEP (sha256). Steps that add or "
        "remove notes are refused (use a lane replace). The plan's $fields block describes every field."))
    parser.add_argument("--parent",required=True,type=Path,help="parent chart (.mgchart)")
    parser.add_argument("--step",required=True,type=Path,help="step chart (.mgchart) derived from the parent")
    parser.add_argument("--lead",required=True,help="lead lane code (for example CLAV)")
    parser.add_argument("--kit",required=True,help=KIT_MIX)
    parser.add_argument("--mix",required=True,help=KIT_MIX)
    parser.add_argument("--out",required=True,type=Path,help="new plan file; input paths are pinned relative to it")
    parser.add_argument("--parent-midi",type=Path,help="parent MIDI (default: PARENT.mid beside it, else exported beside the plan)")
    parser.add_argument("--dialect",default="funk")
    parser.add_argument("--weights",help="weight profile (default: the dialect)")
    parser.add_argument("--lead-section",type=int,help="default: the first changed section")
    parser.add_argument("--id",default="step",help="choice id (default step)")
    parser.add_argument("--question")
    parser.add_argument("--no-verify",action="store_true",help="write the plan without the verification run")
    parser.add_argument("--max-wait",type=float,default=MAX_WAIT,metavar="SECONDS",help="pressure wait bound for the verification run")
    a=parser.parse_args(argv)
    try:
        report=scaffold(a.parent,a.step,a.lead,a.kit,a.mix,a.out,a.parent_midi,a.dialect,a.weights,a.lead_section,
                        a.id,a.question,not a.no_verify,a.max_wait)
    except ValueError as error:
        print(json.dumps(dict(error=str(error))),file=sys.stderr)
        return 2
    print(json.dumps(report,allow_nan=False))
    return 0 if report["reproduced"] or not report["verified"] else 3


def main():
    if sys.argv[1:2]==["arm"]:   # MG-3651: `midigenesis experiment arm ...` runs a declared arm (arm.py)
        import arm
        return arm.main(sys.argv[2:])
    if sys.argv[1:2]==["scaffold"]:
        return scaffold_main(sys.argv[2:])
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("plan",type=Path,nargs="?")
    parser.add_argument("--workspace",required=True,type=Path)
    parser.add_argument("--workers",type=int)
    parser.add_argument("--seconds",type=int)
    parser.add_argument("--deep",action="store_true")
    parser.add_argument("--top",type=int,choices=(1,2,3))
    parser.add_argument("--max-wait",type=float,default=MAX_WAIT,metavar="SECONDS",
                        help="wait at most this long (default 600) for CPU, memory or disk pressure to clear before "
                             "stopping; 0 stops at once. QUIET always stops at once")
    parser.add_argument("--keymap",type=Path,help="mg.kit.keymap/1 JSON; adds silent_new per row (report-only)")
    parser.add_argument("--silent-report-only",action="store_true",
                        help="diagnostics only: report newly silent notes without refusing (decision 140 blocks)")
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--status",action="store_true")
    mode.add_argument("--cancel",action="store_true")
    args=parser.parse_args()
    root=safe(args.workspace)
    if args.cancel or args.status:
        require(load(root/"experiment.json")["run_id"],"unknown workspace")
        if args.cancel:
            atomic(root/"cancel",dict(at=time.time_ns()))
        result=load(root/"result.json",64<<20)
    else:
        require(args.plan is not None,"expected a plan")
        path=safe(args.plan)
        plan=load(path,48<<20)
        if args.deep:
            plan.setdefault("budget",{}).update(deep=True)
        if args.top:
            plan.setdefault("budget",{})["top"]=args.top
        if args.keymap:
            k=safe(args.keymap)
            plan["keymap"]=dict(plan.get("keymap",{}),report_only=args.silent_report_only,path=os.path.relpath(k,path.parent).replace("\\","/"),
                                sha256=digest(k))
        result=run(plan,path.parent,root,args.workers,args.seconds,max_wait=args.max_wait)
    print(json.dumps(result,allow_nan=False))
    if "coverage" in result:
        print(result["coverage"]["summary"],file=sys.stderr)
    return 0 if result["stop"] in ("authorized choices exhausted","conditional ceiling") or args.status or args.cancel else 3


if __name__=="__main__":
    try:
        sys.exit(main())
    except Exception as e:
        print(json.dumps(dict(error=str(e))),file=sys.stderr)
        sys.exit(2)
