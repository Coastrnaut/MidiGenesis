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
import coverage as cov

DYNAMICS = ("ex_accent_shaping", "ex_phrase_crescendo")


def skip_outcome(reason):
    """MG-3647: why a Morph strategy was not a test (the 'no ...' reasons mean it had nothing to change)."""
    return "unsupported" if reason=="disabled or incompatible" else "no-op" if reason.startswith("no ") else "refused"
COUNT = 50


def grid_diagnostics(name, candidates, metres, length, tolerance=0):
    """Explain exact-grid percussion skips without changing any onset."""
    toms={50,48,47,45,43,41}
    if name not in ("pc_brush_accents","pc_tom_fill","pc_phrase_boundary_fills","tr_drum_fill"):
        return {}
    keys=({38} if name=="pc_brush_accents" else toms|{38} if name=="pc_phrase_boundary_fills" else toms)
    ends=[m["start"] for m in metres[1:]]+[length]
    points=[]
    windows=[]
    for i,(m,end) in enumerate(zip(metres,ends)):
        beat=1920//m["denominator"]
        step=beat//(2 if m["numerator"]==6 and name!="tr_drum_fill" else 4)
        slots=(end-m["start"])//step
        final=i+1==len(metres)
        if name=="tr_drum_fill" and not final:
            continue
        if name=="pc_phrase_boundary_fills" and not final and (i+1)%(4 if len(metres)>=4 else 2):
            continue
        offset=slots//2 if name in ("pc_tom_fill","pc_phrase_boundary_fills") else 0
        windows.append((m["start"]+offset*step,end))
        points.extend(m["start"]+j*step for j in range(offset,slots))
    relevant=[n for n in candidates if n["pitch"] in keys]
    distances=[]
    for n in relevant:
        i=bisect.bisect_left(points,n["start"])
        if points:
            distances.append(min(abs(t-n["start"]) for t in points[max(0,i-1):i+1]))
    distances.sort()
    def pct(k):
        return distances[((len(distances)-1)*k)//100] if distances else None
    return dict(matching_keys=len(relevant),in_profile_window=sum(
                    any(a<=n["start"]<b for a,b in windows) for n in relevant),exact_profile_slots=distances.count(0),
                nearest_slot_ticks=pct(0),median_slot_ticks=pct(50),p95_slot_ticks=pct(95),
                max_slot_ticks=pct(100),tolerance_ticks=tolerance,
                within_distance=sum(d<=tolerance for d in distances),profile_grid="nearest" if tolerance else "exact")


def settings(notes, profiles, deadline, pins, max_strength=1.0):
    """Place explicit controls first, then deduplicate quantized blends."""
    seen={}
    edits,knobs,trace=[],[],[]

    def add(name,strength):
        if time.monotonic()>=deadline:
            raise cr.BudgetExpired()
        changes=[]
        for j,fields in profiles[name].items():
            note=notes[j-1]
            change={"index":j}
            for key,value in fields.items():
                adjusted=round(note[key]+(value-note[key])*strength)
                if adjusted!=note[key]:
                    change[key]=adjusted
            if len(change)>1:
                changes.append(change)
        if not changes:
            return None
        identity=tuple(tuple(sorted(c.items())) for c in changes)
        if identity not in seen:
            edits.append({"morph":{"changes":changes}})
            knobs.append(dict(strategy=name,strength=strength))
            seen[identity]=len(edits)
        return seen[identity]

    for pin in pins:
        name=pin["strategy"]
        idx=add(name,pin["strength"]) if name in profiles else None
        trace.append(dict(pin,index=idx,status="queued" if idx else "no change" if name in profiles else "skipped"))
    first=max(1,COUNT//max(1,len(profiles)))
    for steps in (first,first*2,first*4,first*8,first*16):
        for i in range(1,steps+1):
            if steps>first and i%2==0:
                continue
            for name in profiles:
                if len(edits)>=COUNT:
                    return edits,knobs,trace
                add(name,max_strength*(i/steps))
    return edits,knobs,trace


def choose_profiles(controls,strategy,focus,pins):
    if focus is not None:
        cr.require(strategy in ("both","all") and isinstance(focus,list) and 1<=len(focus)<=COUNT
                   and all(isinstance(n,str) and n in controls for n in focus)
                   and len(focus)==len(set(focus)), "choose unique supported editors in focus")
    chosen=list(focus or (DYNAMICS if strategy=="both" else controls if strategy=="all" else (strategy,)))
    cr.require(isinstance(pins,list) and len(pins)<=COUNT, "pin up to 50 prior settings")
    for pin in pins:
        cr.require(isinstance(pin,dict) and set(pin)=={"strategy","strength"} and
                   isinstance(pin["strategy"],str) and pin["strategy"] in controls and
                   type(pin["strength"]) in (int,float) and 0<pin["strength"]<=1,
                   "each pin requires a supported strategy and strength in (0,1]")
        cr.require(pin["strategy"] in chosen, "include every pin in the selected profiles")
    return chosen


def morph(source, sha256, dialect, lane, section, lead, weights, strategy="both", seconds=30,
          indices=None, lead_section=None, credit=None, plan=None, patch_check=None, history=None,
          bin_dir=None, replay=None, resume=None, headroom_only=False, focus=None, pins=None, grid_tolerance_ticks=0, max_strength=1.0, policy=None, input_policy=None):
    start = time.monotonic()
    cr.require(type(seconds) in (int,float) and 0 < seconds <= 90, "seconds must be in (0,90]")
    cr.require(type(max_strength) in (int,float) and 0<max_strength<=1,"max_strength must be in (0,1]")
    cr.require(type(grid_tolerance_ticks) is int and 0<=grid_tolerance_ticks<=30,"use 0..30 whole ticks")
    cr.require(isinstance(strategy,str) and strategy,"select a strategy ID")
    if input_policy is not None:
        cr.require(policy is None and isinstance(input_policy,dict) and input_policy and not headroom_only
                   and input_policy.get("scope","selection")=="selection","choose one input policy with selection scope")
    if policy is not None:
        cr.require(isinstance(policy,dict) and policy and not headroom_only,"expected a nonempty edit policy for a performance comparison")
        policy={"scope":"changed",**policy}
    cr.require(all("join_touching" not in rule for rule in (policy or {},input_policy or {})),
               "join_touching requires a standalone policy via --edits")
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
        registry_data = runner.call(runner.cli,"chart-morph","--catalog")
        catalogue = registry_data["catalog"]
        if input_policy is not None:
            cr.require(set(input_policy)-{"scope"} and set(input_policy)<=(set(registry_data["policy_editors"])|{"scope"}),
                       "unknown or empty input policy")
        if policy is not None:
            cr.require(set(policy)-{"scope"} and set(policy)<=(set(registry_data["policy_editors"])|{"scope"}),"unknown or empty edit policy")
        enabled = {s["id"] for s in catalogue if s["enabled"] and s["accepts_shape_notes"]}
        def covered(result, records):
            """MG-3647: intended-versus-actual coverage of this run (evidence only)."""
            receipt=cov.receipt(records,cov.expected(folder,src,dialect,[section]),lead,sha256.lower())
            return dict(result,coverage=dict(summary=receipt["summary"],receipt=receipt))
        def untested():
            return [cov.record("strategy-"+name,{(lane,section,cov.field_of(f)):len(selected) for f in controls.get(name,["other"])},
                               outcome=skip_outcome(why),reason=why) for name,why in sorted(audit["skipped"].items())]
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
        pins=[] if pins is None else pins
        chosen=choose_profiles(controls,strategy,focus,pins)
        cr.require(all(pin["strength"]<=max_strength for pin in pins),"pinned strength exceeds max_strength")
        audit=dict(max_strength=max_strength,requested_profiles=chosen,registered=len(names),direct=sorted(controls),skipped={},active={})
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
                return covered(dict(catalogue=audit,inspection=observation,requested=COUNT,proposed=0,scored=0,eligible=0,
                            distinct=0,complete=False,recommendation=None,decision="observation only: no verified performance adapter"),
                    [cov.record("strategy-"+strategy,{(lane,section,"other"):len(selected)},outcome="unsupported",
                                reason="observation only: no verified performance adapter")])
        profiles={}
        audit["alignment"]={}
        policy_indices={}
        input_ops={}
        if input_policy is not None:
            audit["input_policy"]=input_policy
        if policy is not None:
            audit["policy"]=policy
        starts={m["start"]:1920//m["denominator"] for m in part["context"]["metres"]}
        bars=sorted(starts)
        def on_grid(note):
            t=note["start"]
            bar=bars[bisect.bisect_right(bars,t)-1]
            return (t-bar)%max(1,starts[bar]//2)==0
        for name in chosen:
            if name not in enabled:
                audit["skipped"][name]="disabled or incompatible"
                continue
            fields=controls[name]
            allowed=sorted(j for j in selected if not locks[j].intersection(fields)
                           and not ("release" in locks[j] and ("duration" in fields or "start" in fields)))
            if policy is not None or input_policy is not None:
                # Protect the entire original event if any of its fields is locked.
                allowed=[j for j in allowed if not locks[j]]
                policy_indices[name]=allowed
            if not allowed:
                audit["skipped"][name]="field locked"
                continue
            candidates=[notes[j-1] for j in allowed]
            if name=="ax_rhythmic_mask":
                audit["release_anchors"]=[dict(index=i,anchor_index=j,anchor_tick=notes[j-1]["start"],
                    intervening_indices=j-i-1) for i,j in zip(allowed,allowed[1:])]
            aligned=sum(map(on_grid,candidates))
            audit["alignment"][name]=dict(selected=len(candidates),exact_half_beats=aligned,
                upper_register=sum(n["pitch"]>=69 for n in candidates),lane=lane,section=section)
            residual=grid_diagnostics(name,candidates,part["context"]["metres"],part["end_tick"]-part["begin_tick"],grid_tolerance_ticks)
            audit["alignment"][name].update(residual)
            req=work/"shape.json"
            op={"strategy":name,"seed":0,"indices":allowed}
            if input_policy is not None:
                op["input_policy"]=input_policy
                input_ops[name]=op
            if residual and grid_tolerance_ticks:
                op["grid_tolerance_ticks"]=grid_tolerance_ticks
            req.write_text(json.dumps(dict(part["request"],morph=op)),encoding="utf-8")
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
                    {"start","pitch","duration","velocity"}-set(fields)-({"pitch"} if input_policy is not None else set())), "unexpected profile field or event")
                target[j]={k:item[k] for k in fields if item[k]!=notes[j-1][k]}
            if any(target.values()):
                # Half a quantization unit is a lower bound. Python rounds ties to even.
                largest=max(abs(value-notes[j-1][k]) for j,fields in target.items() for k,value in fields.items())
                audit["alignment"][name]["first_change_boundary"]=0.5/largest
                if not any(round(notes[j-1][k]+(value-notes[j-1][k])*max_strength)!=notes[j-1][k]
                           for j,fields in target.items() for k,value in fields.items()):
                    audit["skipped"][name]="no integer field changes within strength cap"
                    continue
                profiles[name]=target
                audit["active"][name]=sum(bool(v) for v in target.values())
            else:
                reason="no change in selection"
                if name in ("euclidean_melody","cantor_rhythm","thue_morse_rhythm","fibonacci_word_rhythm",
                            "ca_rule30_rhythm","tent_map_rhythm","tresillo_bass"):
                    reason="no selected gate of at least eight ticks near a matching pulse"
                if residual and not residual["matching_keys"]:
                    reason="no matching GM keys"
                elif residual and not residual["within_distance"]:
                    reason="no attacks on the required grid in the profile window"
                elif name.startswith("arp_") and len({n["start"] for n in notes})==len(notes):
                    reason="no simultaneous supplied voices"
                elif name.startswith("drums_"):
                    reason="no unique matching key/onset needing an accent change"
                elif name=="gv_accent_redistribution" and not any(n["pitch"]>=69 for n in candidates):
                    reason="no upper-register attacks (MIDI key >= 69)"
                elif name=="gv_laid_back_bass" and all(n["pitch"]>=69 for n in candidates):
                    reason="no lower-register attacks (MIDI key < 69)"
                elif not aligned and name in ("groove_swing_riff","gv_swing_curve","gv_accent_redistribution",
                                               "ex_ensemble_timing","ot_timbral_handoff","additive_meter_riff"):
                    reason="no exact half-beat grid matches"
                audit["skipped"][name]=reason
        edits,knobs,trace=settings(notes,profiles,start+seconds,pins,max_strength)
        asked=[cov.requested(e["morph"]["changes"],lane,section) for e in edits]
        if policy is not None:
            for edit,knob in zip(edits,knobs):
                op=edit["morph"]
                op["policy"]=policy
                if policy.get("scope")!="changed" and len(policy_indices[knob["strategy"]])!=len(notes):
                    op["indices"]=policy_indices[knob["strategy"]]
        if input_policy is not None:
            # Replay the actual editor on the corrected input, preserving original indices.
            edits=[{"morph":dict(input_ops[k["strategy"]],strength=k["strength"])} for k in knobs]
        for control in trace:
            if control["status"]=="skipped":
                control["reason"]=audit["skipped"].get(control["strategy"],"unavailable")
        if not edits:
            return covered(dict(requested=COUNT,proposed=0,scored=0,distinct=0,eligible=0,complete=False,
                        catalogue=audit,pinned=trace,primary_complete=True,attribution_complete=True,completion_reason="no_distinct_settings",timed_out=False,decision="retain original: no distinct performance settings",recommendation=None),untested())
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
        for control in trace:
            idx=control["index"]
            if idx is not None:
                row=rows[idx-1] if idx<=len(rows) else {}
                control.update(status=row.get("status","pending"),delta=row.get("delta"),
                               midi_sha256=row.get("scores",{}).get("midi_sha256"))
        audit["coverage"]={}
        for name in profiles:
            planned=[i for i,knob in enumerate(knobs,1) if knob["strategy"]==name]
            checked=[r for r in rows if r["index"] in planned]
            audit["coverage"][name]=dict(requested=len(planned),evaluated=sum("scores" in r for r in checked),
                    pending=len(planned)-len(checked),eligible=sum(r["status"]=="eligible" for r in checked),
                    distinct_exports=len({r["scores"]["midi_sha256"] for r in checked if "scores" in r}))
        hashes={}
        for row in rows:
            if "scores" in row:
                digest=row["scores"]["midi_sha256"]
                hashes.setdefault(digest,set()).add(knobs[row["index"]-1]["strategy"])
        audit["cross_editor_shared_exports"]=sum(len(ids)>1 for ids in hashes.values())
        audit["cross_editor_duplicate_count"]=sum(len(ids)-1 for ids in hashes.values())
        top = report["recommendation"]
        distinct = report["counts"]["distinct_changed_midi"]
        complete = distinct==COUNT
        if top:
            top["setting"]=knobs[top["index"]-1]
            pitches=[entry["before"]["pitch"] for scope in top["sections"]
                     for entry in scope["events"]+scope.get("omissions",[])]
            top["target"]=dict(lane=lane,track=part["track"],section=section,changed_events=len(pitches),
                               written_range=[min(pitches),max(pitches)] if pitches else None)
        if not complete:
            top=None
        decisions = [dict(index=r["index"],setting=knobs[r["index"]-1],status=r["status"],
                          motion=r.get("motion"),velocity=r.get("scores",{}).get("velocity"),coverage_changes=r.get("coverage_changes"),range_policy=r.get("range_policy"),
                          reason=r.get("reason"),chart=r.get("scores",{}).get("chart"),
                          midi=r.get("scores",{}).get("midi"),midi_sha256=r.get("scores",{}).get("midi_sha256"),
                          source_sha256=r.get("source_sha256"),delta=r.get("delta")) for r in rows]
        if policy is not None or input_policy is not None:
            for decision,row in zip(decisions,rows):
                evidence=row.get("evidence",[])
                decision["policy_targets"]=sum(c.get("policy_targets",0) for c in evidence)
                decision["omitted_count"]=sum(len(c.get("omissions",[])) for c in evidence)
                decision["pitch_changes"]=sum("pitch" in e["changed_fields"] for c in evidence for e in c["events"])
        completion=("complete" if complete else "timeout" if report["timed_out"] else
                    "finite_settings" if len(edits)<COUNT else "insufficient_distinct_exports")
        records=[cov.record("setting-%d"%r["index"],asked[r["index"]-1],cov.actual(r,lead),"scores" in r,
                            r.get("status")=="eligible",reason=None if "scores" in r else r.get("reason") or r.get("status"))
                 for r in rows]
        records+=[cov.record("setting-%d"%i,asked[i-1],outcome="pending",reason="not evaluated before the deadline")
                  for i in range(1,len(edits)+1) if i not in {r["index"] for r in rows}]
        return covered(dict(catalogue=audit,pinned=trace,completion_reason=completion,requested=COUNT,proposed=len(edits),scored=report["counts"]["evaluated"],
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
                    warning=report["warning"],near_ties=report["near_ties"]),records+untested())


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    for name in ("sha256","dialect","weights","lane","lead"):
        parser.add_argument("--"+name,required=True)
    parser.add_argument("--section",type=int,required=True)
    parser.add_argument("--strategy",help="both (dynamics), all (performance), or a registry ID. Other IDs return observations.",default="both")
    parser.add_argument("--input-policy",type=lambda text:json.loads(text,object_pairs_hook=cr.unique),
                        help="apply fixed edits before each selected performance editor")
    parser.add_argument("--policy",type=lambda text:json.loads(text,object_pairs_hook=cr.unique),
                        help="fixed section pitch and cleanup rules, applied after each performance setting")
    parser.add_argument("--max-strength",type=float,default=1.0)
    parser.add_argument("--grid-tolerance-ticks",type=int,default=0)
    parser.add_argument("--focus",type=lambda v:v.split(","),help="comma-separated performance editor IDs")
    parser.add_argument("--pins",type=json.loads,help="JSON array of prior strategy/strength pairs")
    parser.add_argument("--seconds",type=float,default=30)
    parser.add_argument("--lead-section",type=int)
    parser.add_argument("--indices",type=lambda text:[int(x) for x in text.split(",")])
    parser.add_argument("--credit")
    for name in ("plan","patch-check","history","bin-dir","resume","replay"):
        parser.add_argument("--"+name,type=Path)
    parser.add_argument("--headroom-only",action="store_true")
    cr.diagnostic_options(parser)
    parser.add_argument("--deliver",type=Path,help="keep the verified --edits handoff in a fresh private directory")
    parser.add_argument("--compact",action="store_true",help="compact diagnostics with --edits")
    parser.add_argument("--edits",type=Path,help="compare up to 50 explicit existing-event bundles")
    parser.add_argument("--reference-midi",type=Path)
    parser.add_argument("--midi-sha256")
    parser.add_argument("--require-above",type=float)
    parser.add_argument("--coverage-out",type=Path,help="also write the MG-3647 coverage receipt to this file")
    args=parser.parse_args()
    coverage_out=vars(args).pop("coverage_out")
    try:
        destination=vars(args).pop("deliver")
        cr.require(destination is None or args.edits,"--deliver requires --edits")
        compact=vars(args).pop("compact")
        cr.require(not compact or args.edits,"--compact requires --edits")
        if args.edits:
            import deliver_review as delivery
            cr.require(args.reference_midi and args.midi_sha256 and args.input_policy is None and args.policy is None and args.strategy=="both" and args.indices is None and not args.headroom_only and args.focus is None and args.pins is None and not args.grid_tolerance_ticks and args.max_strength==1 and
                       all(getattr(args,k) is None for k in ("history","resume","replay","credit")),
                       "supply credited reference MIDI and hash without profile or history options")
            supplied=delivery.load(args.edits)
            cr.require(isinstance(supplied,list) and 1<=len(supplied)<=50,"use 1..50 supplied Morph alternatives")
            with tempfile.TemporaryDirectory(prefix="mg-linked-") as scratch:
                args.deliver=destination or Path(scratch)/"verified"
                args.roles=None
                args.bin_dir=args.bin_dir or Path(__file__).resolve().parent
                del args.history,args.replay,args.resume,args.credit
                status=delivery.execute(args)
                if destination is None:
                    status.pop("path")
                report=json.loads((args.deliver/"manifest.json").read_bytes())
                report.pop("handoff")
            if compact:
                import review_summary
                result=dict(summary=status,inspection=review_summary.compact(report))
            else:
                result=dict(summary=status,comparison=report)
            asked=[cov.requested(e["morph"]["changes"] if "morph" in e else e.get("bundle",[]),args.lane,args.section)
                   if isinstance(e,dict) else {} for e in supplied]
            records=[cov.record("edit-%d"%r["index"],asked[r["index"]-1] if r["index"]<=len(asked) else {},
                                cov.actual(r,args.lead),"scores" in r,r.get("status")=="eligible",
                                reason=None if "scores" in r else r.get("reason") or r.get("status"))
                     for r in report.get("results",[]) if isinstance(r.get("index"),int)]
            receipt=cov.receipt(records,cov.expected(args.bin_dir,args.source,args.dialect,[args.section]),
                                args.lead,args.sha256.lower())
            result["coverage"]=dict(summary=receipt["summary"],receipt=receipt)
        else:
            cr.require(args.reference_midi is None and args.midi_sha256 is None and args.require_above is None,
                       "use --edits to compare reference pairs")
            cr.require(args.diagnostics=="full" and args.diagnostic_rows is None,"diagnostic selection requires --edits")
            del args.diagnostics,args.diagnostic_rows
            del args.edits,args.reference_midi,args.midi_sha256,args.require_above
            result=morph(**vars(args))
        if coverage_out and "coverage" in result:
            cov.write(coverage_out,result["coverage"]["receipt"])
        print(json.dumps(result,allow_nan=False,separators=(",",":")))
        if "coverage" in result:
            print(result["coverage"]["summary"],file=sys.stderr)
    except cr.BudgetExpired:
        print(json.dumps({"timed_out":True,"completion_reason":"timeout","complete":False,"recommendation":None}))
        return 3
    except (ValueError,RuntimeError,KeyError,IndexError,OSError,TypeError,AttributeError) as exc:
        failure={"error":str(exc),"recommendation":None}
        if "section notes" in str(exc) and not getattr(args,"edits",None):
            # MG-3647: an empty edit scope is listed as such, never as a test.
            receipt=cov.receipt([cov.record("scope",{(args.lane,args.section,"other"):0},outcome="empty-scope",reason=str(exc))],
                                cov.expected(args.bin_dir or Path(__file__).resolve().parent,args.source,args.dialect,
                                             [args.section]),args.lead,args.sha256.lower())
            failure["coverage"]=dict(summary=receipt["summary"],receipt=receipt)
            print(receipt["summary"],file=sys.stderr)
            if coverage_out:
                cov.write(coverage_out,receipt)
        print(json.dumps(failure),file=sys.stderr)
        return 2
    return 0


if __name__=="__main__":
    sys.exit(main())
