"""One offline call to compare up to 50 performance settings on an existing MG Chart performance."""
import argparse
import bisect
import json
from pathlib import Path
import sys
import tempfile
import time
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parent))
import chart_review as cr
import review_evidence as ev

import catalog_review as registry

DYNAMICS = ("ex_accent_shaping", "ex_phrase_crescendo")
COUNT = 50


def settings(notes, profiles, deadline):
    """Measure blends of the selected existing-event performance fields only."""
    seen=set()
    edits,knobs=[],[]
    first=max(1,COUNT//max(1,len(profiles)))
    for steps in (first,first*2,first*4,first*8,first*16):
        for i in range(1,steps+1):
            if steps>first and i%2==0:
                continue
            for name,target in profiles.items():
                if time.monotonic()>=deadline:
                    raise cr.BudgetExpired()
                changes=[]
                for j,fields in target.items():
                    original=notes[j-1]
                    change={"index":j}
                    for key,value in fields.items():
                        v=round(original[key]+(value-original[key])*i/steps)
                        if v!=original[key]:
                            change[key]=v
                    if len(change)>1:
                        changes.append(change)
                identity=tuple(tuple(sorted(c.items())) for c in changes)
                if not changes or identity in seen:
                    continue
                seen.add(identity)
                edits.append({"morph":{"changes":changes}})
                knobs.append(dict(strategy=name,strength=i/steps))
                if len(edits)==COUNT:
                    return edits,knobs
    return edits,knobs


def morph(source, sha256, dialect, lane, section, lead, weights, strategy="both", seconds=30,
          indices=None, lead_section=None, credit=None, plan=None, patch_check=None, history=None,
          bin_dir=None, replay=None, resume=None, headroom_only=False):
    start = time.monotonic()
    cr.require(type(seconds) in (int,float) and 0 < seconds <= 30, "seconds must be in (0,30]")
    cr.require(isinstance(strategy,str) and strategy,"select a strategy ID")
    guards=json.loads(cr.bounded_file(ev.safe(plan),262144),object_pairs_hook=cr.unique) if plan else {}
    ev.plan_scopes(guards,[],lane,section)
    src = ev.safe(source).resolve()
    raw = cr.bounded_file(src,262144)
    cr.require(cr.digest(raw)==sha256.lower(),"stale source SHA-256")
    folder = ev.safe(bin_dir).resolve() if bin_dir else Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix="mg-dynamics-") as tmp:
        work = Path(tmp)
        runner = cr.Review(folder,start+seconds,work,dialect,weights,credit)
        base = work/"input.mgchart"
        base.write_bytes(raw)
        catalogue = runner.call(runner.cli,"chart-morph","--catalog")["catalog"]
        enabled = {s["id"] for s in catalogue if s["enabled"] and s["accepts_shape_notes"]}
        part = runner.extract(base,lane,section)
        notes = part["request"]["notes"]
        selected = set(range(1,len(notes)+1)) if indices is None else set(indices)
        cr.require(selected and all(type(i) is int and 1<=i<=len(notes) for i in selected)
                   and (indices is None or len(indices)==len(selected)), "invalid editable note indices")
        names={s["id"] for s in catalogue}
        cr.require(strategy in names or strategy in ("all","both"),"unknown strategy")
        if headroom_only:
            cr.require(headroom_only is True,"headroom_only must be boolean")
            pin=part if lane==lead and (lead_section or section)==section else runner.extract(base,lead,lead_section or section)
            baseline,_=runner.score(base,lead,pin["track"],fresh=True)
            goal=guards.get("goal",.9)
            cr.require(cr.bounded_file(src,262144)==raw,"original changed")
            return dict(baseline=baseline,lead=lead,track=pin["track"],source_sha256=sha256,
                        goal_check=ev.goal_check(baseline,goal),scored=0,proposed=0,recommendation=None,
                        velocity_ceiling=ev.velocity_bounds(runner.tracks,part,selected,baseline,goal,guards),
                        elapsed_seconds=time.monotonic()-start,decision="baseline only")
        locks={j:set(guards.get("all_lanes",[])) for j in selected}
        for lock in guards.get("locks",[]):
            if (lock["lane"],lock["section"])==(lane,section):
                j=ev.resolve(part,lock)
                if j in locks:
                    locks[j].update(lock.get("fields",["start","duration","pitch","velocity"]))
        controls={s["id"]:s["edit_fields"].split() for s in catalogue if s["id"] in enabled and s.get("edit_fields")}
        cr.require(controls,"native performance metadata missing, use matching binaries")
        audit=dict(registered=len(names),direct=sorted(controls),skipped={},active={})
        if strategy=="all" or strategy not in (*controls,"both"):
            scopes=[dict(lane=lane,section=section)]
            if indices is not None:
                scopes[0]["event_ids"]=[ev.event_id(part,j) for j in sorted(selected)]
            if lane!=lead or (lead_section or section)!=section:
                scopes.append(dict(lane=lead,section=lead_section or section))
            observation=registry.inspect(raw.decode(),sha256.lower(),dialect,lead,scopes,
                {k:guards[k] for k in ("locks","all_lanes","stops") if k in guards},folder,start+seconds,
                None if strategy=="all" else {"ids":[strategy]})
            audit["observations"]={k:observation[k] for k in ("counts","distinct_reviews","reason_counts")}
            if strategy!="all":
                return dict(catalogue=audit,inspection=observation,requested=COUNT,proposed=0,scored=0,eligible=0,
                            distinct=0,complete=False,recommendation=None,decision="observation only: no verified performance adapter")
        profiles={}
        audit["alignment"]={}
        starts={m["start"]:1920//m["denominator"] for m in part["context"]["metres"]}
        bars=sorted(starts)
        def on_grid(note):
            t=note["start"]
            bar=bars[bisect.bisect_right(bars,t)-1]
            return (t-bar)%max(1,starts[bar]//2)==0
        for name in (DYNAMICS if strategy=="both" else controls if strategy=="all" else (strategy,)):
            if name not in enabled:
                audit["skipped"][name]="disabled or incompatible"
                continue
            fields=controls[name]
            allowed=sorted(j for j in selected if not locks[j].intersection(fields)
                           and not ("release" in locks[j] and ("duration" in fields or "start" in fields)))
            if not allowed:
                audit["skipped"][name]="field locked"
                continue
            candidates=[notes[j-1] for j in allowed]
            aligned=sum(map(on_grid,candidates))
            audit["alignment"][name]=dict(selected=len(candidates),exact_half_beats=aligned,
                upper_register=sum(n["pitch"]>=69 for n in candidates),lane=lane,section=section)
            req=work/"shape.json"
            req.write_text(json.dumps(dict(part["request"],morph={"strategy":name,"seed":0,"indices":allowed})),encoding="utf-8")
            try:
                proposal=runner.call(runner.cli,"chart-morph",req,"--base",base)
            except ValueError as exc:
                if strategy!="all":
                    raise
                audit["skipped"][name]=str(exc)
                continue
            target={}
            for item in proposal["event_changes"]:
                j=item["index"]
                cr.require(j in allowed and all(notes[j-1][k]==item[k] for k in
                    {"start","pitch","duration","velocity"}-set(fields)), "unexpected profile field or event")
                target[j]={k:item[k] for k in fields if item[k]!=notes[j-1][k]}
            if any(target.values()):
                profiles[name]=target
                audit["active"][name]=sum(bool(v) for v in target.values())
            else:
                reason="no change in selection"
                if name=="gv_accent_redistribution" and not any(n["pitch"]>=69 for n in candidates):
                    reason="no upper-register attacks (MIDI key >= 69)"
                elif name=="gv_laid_back_bass" and all(n["pitch"]>=69 for n in candidates):
                    reason="no lower-register attacks (MIDI key < 69)"
                elif not aligned and name in ("groove_swing_riff","gv_swing_curve","gv_accent_redistribution",
                                               "ex_ensemble_timing","ot_timbral_handoff","additive_meter_riff"):
                    reason="no exact half-beat grid matches"
                audit["skipped"][name]=reason
        edits,knobs=settings(notes,profiles,start+seconds)
        if not edits:
            return dict(requested=COUNT,proposed=0,scored=0,distinct=0,eligible=0,complete=False,
                        catalogue=audit,decision="retain original: no distinct performance settings",recommendation=None)
        path = work/"settings.json"
        path.write_text(json.dumps(edits,separators=(",",":")),encoding="utf-8")
        args = SimpleNamespace(source=src,sha256=sha256,edits=path,bin_dir=folder,plan=plan,
                               patch_check=patch_check,dialect=dialect,lane=lane,section=section,
                               lead=lead,lead_section=lead_section,weights=weights,credit=credit,
                               history=history,replay=replay,resume=resume,scope_only=False,
                               seconds=runner.remaining(),velocity_selection=selected,tie_tolerance=.0001,edit_limit=8388608)
        report = cr.review(args)
        cr.require(cr.bounded_file(src,262144)==raw,"original changed")
        rows = report["results"]
        top = report["recommendation"]
        distinct = report["counts"]["distinct_changed_midi"]
        complete = distinct==COUNT
        if top:
            top["setting"]=knobs[top["index"]-1]
            pitches=[entry["before"]["pitch"] for scope in top["sections"] for entry in scope["events"]]
            top["target"]=dict(lane=lane,track=part["track"],section=section,changed_events=len(pitches),
                               written_range=[min(pitches),max(pitches)] if pitches else None)
        if not complete:
            top=None
        decisions = [dict(index=r["index"],setting=knobs[r["index"]-1],status=r["status"],
                          motion=r.get("motion"),velocity=r.get("scores",{}).get("velocity"),coverage_changes=r.get("coverage_changes"),range_policy=r.get("range_policy"),
                          reason=r.get("reason"),chart=r.get("scores",{}).get("chart"),
                          midi=r.get("scores",{}).get("midi"),midi_sha256=r.get("scores",{}).get("midi_sha256"),
                          source_sha256=r.get("source_sha256"),delta=r.get("delta")) for r in rows]
        return dict(catalogue=audit,requested=COUNT,proposed=len(edits),scored=report["counts"]["evaluated"],
                    distinct=distinct,complete=complete,distinct_eligible_midi=report["distinct_eligible_midi"],
                    distinct_shortlist=report["distinct_shortlist"],raw_dual_gains=report["raw_dual_gains"],
                    dual_gains_with_motion_flags=report["dual_gains_with_motion_flags"],
                    excluded_only_by_motion=report["excluded_only_by_motion"],
                    motion_rejections=report["motion_rejections"],primary_complete=report["primary_complete"],
                    attribution_complete=report["attribution_complete"],eligible=len(report["ranking"]),ranking=report["ranking"],
                    decisions=decisions,source_sha256=report["source_sha256"],baseline=report.get("baseline"),
                    recommendation=top,decision=report["decision"] if complete else "retain original: fewer than 50 distinct scored exports",
                    velocity_ceiling=report.get("velocity_ceiling"),metric_vectors=report["metric_vectors"],
                    unique_score_pairs=report["unique_score_pairs"], contrasting_ties=report["contrasting_ties"],
                    history_record=report.get("history_record"),replay=report.get("replay"),
                    elapsed_seconds=round(time.monotonic()-start,4),timed_out=report["timed_out"],
                    warning=report["warning"],near_ties=report["near_ties"])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    for name in ("sha256","dialect","weights","lane","lead"):
        parser.add_argument("--"+name,required=True)
    parser.add_argument("--section",type=int,required=True)
    parser.add_argument("--strategy",help="both (dynamics), all (performance), or a registry ID. Other IDs return observations.",default="both")
    parser.add_argument("--seconds",type=float,default=30)
    parser.add_argument("--lead-section",type=int)
    parser.add_argument("--indices",type=lambda text:[int(x) for x in text.split(",")])
    parser.add_argument("--credit")
    for name in ("plan","patch-check","history","bin-dir","resume","replay"):
        parser.add_argument("--"+name,type=Path)
    parser.add_argument("--headroom-only",action="store_true")
    parser.add_argument("--edits",type=Path,help="compare up to 50 explicit existing-event bundles")
    parser.add_argument("--reference-midi",type=Path)
    parser.add_argument("--midi-sha256")
    parser.add_argument("--require-above",type=float)
    try:
        args=parser.parse_args()
        if args.edits:
            import deliver_review as delivery
            cr.require(args.reference_midi and args.midi_sha256 and args.strategy=="both" and args.indices is None and not args.headroom_only and
                       all(getattr(args,k) is None for k in ("history","resume","replay","credit")),
                       "supply credited reference MIDI and hash without profile or history options")
            supplied=delivery.load(args.edits)
            cr.require(isinstance(supplied,list) and 1<=len(supplied)<=50,"use 1..50 supplied Morph alternatives")
            with tempfile.TemporaryDirectory(prefix="mg-linked-") as scratch:
                args.deliver=Path(scratch)/"verified"
                args.roles=None
                args.bin_dir=args.bin_dir or Path(__file__).resolve().parent
                del args.history,args.replay,args.resume,args.credit
                status=delivery.execute(args)
                status.pop("path")
                report=json.loads((args.deliver/"manifest.json").read_bytes())
                report.pop("handoff")
                result=dict(summary=status,comparison=report)
        else:
            cr.require(args.reference_midi is None and args.midi_sha256 is None and args.require_above is None,
                       "use --edits to compare reference pairs")
            del args.edits,args.reference_midi,args.midi_sha256,args.require_above
            result=morph(**vars(args))
        print(json.dumps(result,allow_nan=False,separators=(",",":")))
    except cr.BudgetExpired:
        print(json.dumps({"timed_out":True,"complete":False,"recommendation":None}))
        return 3
    except (ValueError,RuntimeError,KeyError,IndexError,OSError,TypeError,AttributeError) as exc:
        print(json.dumps({"error":str(exc),"recommendation":None}),file=sys.stderr)
        return 2
    return 0


if __name__=="__main__":
    sys.exit(main())
