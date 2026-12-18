"""One offline call to compare up to 50 performance settings on an existing MG Chart performance."""
import argparse
import bisect
import json
import os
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
import receipts as rc

DYNAMICS = ("ex_accent_shaping", "ex_phrase_crescendo")


def skip_outcome(reason):
    """MG-3647: why a Morph strategy was not a test (the 'no ...' reasons mean it had nothing to change)."""
    return "unsupported" if reason=="disabled or incompatible" else "no-op" if reason.startswith("no ") else "refused"
COUNT = 50
DEEP_COUNT, DEEP_SECONDS = 200, 300   # MG-3641 --deep: experiment.py's deep budget (4 x 50 settings, 300 s)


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


def settings(notes, profiles, deadline, pins, max_strength=1.0, count=COUNT):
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
    first=max(1,count//max(1,len(profiles)))
    for steps in (first,first*2,first*4,first*8,first*16):
        for i in range(1,steps+1):
            if steps>first and i%2==0:
                continue
            for name in profiles:
                if len(edits)>=count:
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


def emit(path, edits, indices, count=COUNT):
    """MG-3641: the scored settings' explicit change lists in experiment.py's {"morph":{"changes":[...]}} form (at most
    50, or 200 with --deep, in setting order), for its morph_batches. Returns the new report fields (none without a path)."""
    if path is None:
        return {}
    chosen=[edits[i-1] for i in sorted(indices)][:count]
    cr.require(all(set(e)=={"morph"} and set(e["morph"])=={"changes"} for e in chosen),"only plain settings are emitted")
    target=ev.safe(Path(path)).resolve()
    data=json.dumps(chosen,separators=(",",":")).encode("utf-8")
    target.write_bytes(data)
    return dict(emitted_edits=dict(path=str(target),count=len(chosen),indices=sorted(indices)[:count],sha256=cr.digest(data)))


class ChartSink:
    """MG-3641: --emit-charts DIR keeps each scored alternative as NN.mgchart and its credited export as NN.mid (NN the
    setting index), so a winner goes straight into an accept.py contract. Each decision row names both files and hashes."""
    def __init__(self, folder):
        self.folder=ev.safe(Path(folder)).resolve()
        self.folder.mkdir(parents=True,exist_ok=True)
        self.rows={}

    def put(self, index, chart, midi):
        row={}
        for suffix,data,key in ((".mgchart",chart,"path"),(".mid",midi,"midi_path")):
            path=self.folder/("%02d%s"%(index,suffix))
            path.write_bytes(data)
            row[key]=str(path)
            row["sha256" if key=="path" else "midi_sha256"]=cr.digest(data)
        self.rows[index]=row

    def summary(self):
        return dict(emitted_charts=dict(folder=str(self.folder),count=len(self.rows),indices=sorted(self.rows)))


def batch_morph(runner, base, part, edits, knobs, trace, audit, raw, sha256, lead, credit, start, emit_edits,
                charts=None, count=COUNT):
    """MG-3641: apply each setting with chart-morph, then score O and every setting in one
    `midigenesis suggest --score-batch` start (CHART, MIDI, chart_v2 and the E1 delta). A screen only: the motion,
    patch, timing and protection checks of the full review do not run, so it never recommends."""
    work=runner.work
    o_mid=work/"original.mid"
    runner.call(runner.cli,"midi-export",base,"--dialect",runner.dialect,"--out",o_mid,
                *(("--credit",credit) if credit is not None else ()),binary=True)
    mids=work/"mids"
    mids.mkdir()
    cands,failed,proposals=[],{},{}
    for i,edit in enumerate(edits,1):
        request=work/"request.json"
        request.write_text(json.dumps({**part["request"],**edit},allow_nan=False),encoding="utf-8")
        out=work/("s%02d.mgchart"%i)
        try:
            proposal=runner.call(runner.cli,"chart-morph",request,"--base",base,"--out",out)
            data=out.read_bytes()
            cr.require(proposal["base_sha256"]==part["request"]["source_sha256"]
                       and proposal["source_sha256"]==cr.digest(data),"proposal hash mismatch")
            cands.append(dict(id="s%02d"%i,source=dict(path=str(out),sha256=cr.digest(data))))
            proposals[i]=proposal
        except ValueError as exc:
            failed[i]=str(exc)
    baseline,rows=None,{}
    if cands:
        doc=dict(schema="mg.suggest.score_batch.input/1",dialect=runner.dialect,weights=runner.weights,lead=lead,
                 original=dict(source=dict(path=str(base),sha256=sha256.lower()),
                               midi=dict(path=str(o_mid),sha256=cr.digest(o_mid.read_bytes()))),candidates=cands)
        (work/"batch.json").write_text(json.dumps(doc),encoding="utf-8")
        runner.call(runner.cli,"suggest","--score-batch",work/"batch.json","--out",work/"scores.json",
                    "--midi-dir",mids,"--json")
        report=json.loads((work/"scores.json").read_text(encoding="utf-8"))
        so=report["original"]["suggest"]
        baseline=dict(chart=so["chart"]["score"],midi=so["midi"]["score"],midi_sha256=so["midi_sha256"])
        rows={int(r["id"][1:]):r for r in report["candidates"]}
    decisions=[]
    for i,knob in enumerate(knobs,1):
        row=rows.get(i)
        d=dict(index=i,setting=knob,status="failed",reason=failed.get(i),chart=None,midi=None,delta=None,
               midi_sha256=None,source_sha256=None,e1=None,chart_v2=None)
        if row is not None and row["status"]=="scored":
            sg=row["suggest"]
            delta={k:sg[k]["score"]-baseline[k] for k in ("chart","midi")}
            v2=row["analysis"].get("chart_v2") or {}
            d.update(status="dual gain" if all(x>1e-9 for x in delta.values()) else "no dual gain",reason=None,
                     chart=sg["chart"]["score"],midi=sg["midi"]["score"],delta=delta,midi_sha256=sg["midi_sha256"],
                     source_sha256=sg["source_sha256"],e1=row["e1"],chart_v2=(v2.get("composite") or {}).get("value"))
            if charts is not None:
                charts.put(i,(work/("s%02d.mgchart"%i)).read_bytes(),Path(row["midi_path"]).read_bytes())
                d["emitted_chart"]=charts.rows[i]
        elif row is not None:
            d["reason"]=row["reason"]
        decisions.append(d)
    scored=[d for d in decisions if d["chart"] is not None]
    # MG-3647 coverage inputs per scored setting: (actual, scored, accepted). A screen accepts nothing.
    coverage={d["index"]:(cov.actual(dict(evidence=[evidence_of(part,proposals[d["index"]])]),lead),True,False)
              for d in scored}
    for control in trace:
        if control["index"] is not None:
            d=decisions[control["index"]-1]
            control.update(status=d["status"],delta=d["delta"],midi_sha256=d["midi_sha256"])
    shortlist=[d["index"] for d in sorted((d for d in scored if d["status"]=="dual gain"),
               key=lambda d:(min(d["delta"].values()),sum(d["delta"].values()),-d["index"]),reverse=True)]
    return dict(catalogue=audit,pinned=trace,scoring="batch",budget_seconds=runner.deadline-start,scorer_starts=1 if cands else 0,requested=count,
                proposed=len(edits),scored=len(scored),distinct=len({d["midi_sha256"] for d in scored}),
                eligible=len(shortlist),shortlist=shortlist,complete=False,completion_reason="batch_screen",
                primary_complete=len(scored)==len(edits),attribution_complete=False,decisions=decisions,
                baseline=baseline,source_sha256=sha256.lower(),recommendation=None,timed_out=False,
                decision="batch screen: confirm a shortlisted setting with the full review before keeping it",
                elapsed_seconds=round(time.monotonic()-start,4),**emit(emit_edits,edits,[d["index"] for d in scored],count),
                **(charts.summary() if charts is not None else {}),_coverage=coverage)


def evidence_of(part, proposal):
    """The evidence block coverage.actual reads, from chart-morph's own event_changes (no extra extract): changed
    fields per index against the extracted notes, ids as the full review names them."""
    notes=part["request"]["notes"]
    keys=("start","duration","pitch","velocity")
    after={}
    for change in proposal.get("event_changes",[]):
        after.setdefault(change["index"],{k:notes[change["index"]-1][k] for k in keys}).update({k:change[k] for k in keys if k in change})
    # before/after let coverage.replaced take a changed note out of the added and removed lists, as the full review does.
    events=[dict(index=i,id=ev.event_id(part,i),changed_fields=f,before={k:notes[i-1][k] for k in keys},after=a)
            for i,a in sorted(after.items()) for f in [[k for k in keys if a[k]!=notes[i-1][k]]] if f]
    return dict(lane=part["request"]["lane"],section=part["request"]["section"],events=events,
                added=proposal.get("added",[]),removed=proposal.get("removed",[]),omissions=[])


def morph(source, sha256, dialect, lane, section, lead, weights, strategy="both", seconds=30,
          indices=None, lead_section=None, credit=None, plan=None, patch_check=None, history=None,
          bin_dir=None, replay=None, resume=None, headroom_only=False, focus=None, pins=None, grid_tolerance_ticks=0, max_strength=1.0, policy=None, input_policy=None,
          emit_edits=None, batch_score=False, max_seconds=90, emit_charts=None, deep=False):
    start = time.monotonic()
    # MG-3641 --deep (local CLI only): up to 200 settings and a 300 s default budget, as experiment.py's deep budget.
    cr.require(deep in (False,True) and (not deep or max_seconds==900),"deep runs only from the local CLI")
    count=DEEP_COUNT if deep else COUNT
    if seconds is None:
        seconds=DEEP_SECONDS if deep else 90
    # MG-3641: local CLI runs may take up to 900 s; the MCP/stdio path keeps the 90 s cap (max_seconds is not an MCP field).
    cr.require(max_seconds in (90,900), "max_seconds is 90 (MCP) or 900 (local CLI)")
    cr.require(type(seconds) in (int,float) and 0 < seconds <= max_seconds, "seconds must be in (0,%d]" % max_seconds)
    cr.require(emit_edits is None or (policy is None and input_policy is None and not headroom_only),
               "--emit-edits writes plain morph.changes settings: no policy, input policy or headroom-only run")
    charts=ChartSink(emit_charts) if emit_charts is not None else None
    cr.require(batch_score in (False,True) and (not batch_score or (policy is None and input_policy is None
               and not headroom_only and history is None and replay is None and resume is None)),
               "batch_score scores plain settings without policy, history, replay or resume")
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
                return covered(dict(catalogue=audit,inspection=observation,requested=count,proposed=0,scored=0,eligible=0,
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
        edits,knobs,trace=settings(notes,profiles,start+seconds,pins,max_strength,count)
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
            return covered(dict(requested=count,proposed=0,scored=0,distinct=0,eligible=0,complete=False,
                        catalogue=audit,pinned=trace,primary_complete=True,attribution_complete=True,completion_reason="no_distinct_settings",timed_out=False,decision="retain original: no distinct performance settings",recommendation=None),untested())
        if batch_score:
            result=batch_morph(runner,base,part,edits,knobs,trace,audit,raw,sha256,lead,credit,start,emit_edits,charts,count)
            # MG-3647 coverage on the batch path too: one record per setting from chart-morph's event changes.
            done=result.pop("_coverage")
            return covered(result,[cov.record("setting-%d"%i,asked[i-1],*done[i]) if i in done else
                                   cov.record("setting-%d"%i,asked[i-1],outcome="refused",
                                              reason=result["decisions"][i-1]["reason"] or "not scored")
                                   for i in range(1,len(edits)+1)]+untested())
        path = work/"settings.json"
        path.write_text(json.dumps(edits,separators=(",",":")),encoding="utf-8")
        args = SimpleNamespace(source=src,sha256=sha256,edits=path,bin_dir=folder,plan=plan,
                               patch_check=patch_check,dialect=dialect,lane=lane,section=section,
                               lead=lead,lead_section=lead_section,weights=weights,credit=credit,
                               history=history,replay=replay,resume=resume,scope_only=False,
                               seconds=runner.remaining(),velocity_selection=selected,tie_tolerance=.0001,edit_limit=8388608,
                               max_seconds=max_seconds)
        if charts is not None:
            args.capture=lambda row,data,export:charts.put(row["index"],data,export)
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
        complete = distinct==count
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
        if charts is not None:
            for decision in decisions:
                if decision["index"] in charts.rows:
                    decision["emitted_chart"]=charts.rows[decision["index"]]
        if policy is not None or input_policy is not None:
            for decision,row in zip(decisions,rows):
                evidence=row.get("evidence",[])
                decision["policy_targets"]=sum(c.get("policy_targets",0) for c in evidence)
                decision["omitted_count"]=sum(len(c.get("omissions",[])) for c in evidence)
                decision["pitch_changes"]=sum("pitch" in e["changed_fields"] for c in evidence for e in c["events"])
        completion=("complete" if complete else "timeout" if report["timed_out"] else
                    "finite_settings" if len(edits)<count else "insufficient_distinct_exports")
        records=[cov.record("setting-%d"%r["index"],asked[r["index"]-1],cov.actual(r,lead),"scores" in r,
                            r.get("status")=="eligible",reason=None if "scores" in r else r.get("reason") or r.get("status"))
                 for r in rows]
        records+=[cov.record("setting-%d"%i,asked[i-1],outcome="pending",reason="not evaluated before the deadline")
                  for i in range(1,len(edits)+1) if i not in {r["index"] for r in rows}]
        emitted=emit(emit_edits,edits,[r["index"] for r in rows if "scores" in r],count)
        return covered(dict(catalogue=audit,pinned=trace,completion_reason=completion,requested=count,proposed=len(edits),scored=report["counts"]["evaluated"],
                    distinct=distinct,complete=complete,distinct_eligible_midi=report["distinct_eligible_midi"],
                    distinct_shortlist=report["distinct_shortlist"],raw_dual_gains=report["raw_dual_gains"],
                    dual_gains_with_motion_flags=report["dual_gains_with_motion_flags"],
                    excluded_only_by_motion=report["excluded_only_by_motion"],
                    motion_rejections=report["motion_rejections"],primary_complete=report["primary_complete"],
                    attribution_complete=report["attribution_complete"],eligible=len(report["ranking"]),ranking=report["ranking"],
                    decisions=decisions,source_sha256=report["source_sha256"],baseline=report.get("baseline"),
                    recommendation=top,decision=report["decision"] if complete else "retain original: fewer than %d distinct scored exports" % count,
                    velocity_ceiling=report.get("velocity_ceiling"),metric_vectors=report["metric_vectors"],
                    unique_score_pairs=report["unique_score_pairs"], contrasting_ties=report["contrasting_ties"],
                    history_record=report.get("history_record"),replay=report.get("replay"),
                    cache=dict(report.get("cache") or {},resumed=report.get("resumed",0)),  # MG-3650 receipt counts
                    elapsed_seconds=round(time.monotonic()-start,4),timed_out=report["timed_out"],
                    warning=report["warning"],near_ties=report["near_ties"],budget_seconds=seconds,**emitted,
                    **(charts.summary() if charts is not None else {})),records+untested())


def run_receipt(result,folder,started_ns,began,cpu_start,cpu_scope):
    """MG-3650: this Morph run's receipt. Reuse is measurements read from the history folder plus resumed checkpoint
    rows; computed is measurements made now. Written once under FOLDER when one is known; scores are not touched."""
    cache=result.get("cache") or result.get("comparison",{}).get("cache") or {}
    reused=cache.get("stored_hits",0)+cache.get("resumed",0)
    cpu,scope=rc.cpu_seconds()
    bin_dir=Path(__file__).resolve().parent
    hashes={p.name:ev.file_hash(p) for p in (bin_dir/n for n in ("morph.py","chart_review.py","review_evidence.py")) if p.is_file()}
    hashes.update(rc.own_hashes())
    for name in ("midigenesis","midigenesis_studio_core","mg_evidence"):
        exe=Path(os.environ.get("MG_BIN_DIR") or bin_dir)/(name+(".exe" if os.name=="nt" else ""))
        if exe.is_file():
            hashes[exe.name]=ev.file_hash(exe)
    receipt=rc.build("morph",started_ns,result.get("completion_reason") or result.get("decision"),time.monotonic()-began,
                     cpu-cpu_start if scope==cpu_scope else None,cpu_scope,1,reused,cache.get("computed",0),hashes,
                     dict(source_sha256=result.get("source_sha256")),None)
    if folder is not None:
        path,_=rc.write(folder,receipt)
        receipt=dict(receipt,file=str(path))
    return receipt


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
    parser.add_argument("--seconds",type=float)  # MG-3641: 90 by default (300 with --deep), up to 900 locally
    parser.add_argument("--deep",action="store_true",help="MG-3641: up to 200 settings and a 300 s default budget "
                        "(experiment.py's deep budget)")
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
    parser.add_argument("--emit-edits",type=Path,help="MG-3641: write the scored settings (at most 50) as "
                        "{\"morph\":{\"changes\":[...]}} items for experiment.py morph_batches")
    parser.add_argument("--emit-charts",type=Path,help="MG-3641: write each scored alternative as DIR/NN.mgchart "
                        "with its export DIR/NN.mid (NN the setting index); rows carry both sha256")
    parser.add_argument("--batch-score",action="store_true",help="MG-3641: score every setting in one batch scorer "
                        "start (a screen: no recommendation)")
    parser.add_argument("--coverage-out",type=Path,help="also write the MG-3647 coverage receipt to this file")
    parser.add_argument("--receipts",type=Path,help="MG-3650: keep this run's write-once receipt as DIR/run-NNNN.json "
                        "(default HISTORY/receipts with --history); the receipt is always printed as run_receipt")
    args=parser.parse_args()
    coverage_out=vars(args).pop("coverage_out")
    receipts_dir=vars(args).pop("receipts") or (args.history/"receipts" if args.history else None)
    started_ns=time.time_ns()
    began=time.monotonic()
    cpu_start,cpu_scope=rc.cpu_seconds()
    try:
        destination=vars(args).pop("deliver")
        cr.require(destination is None or args.edits,"--deliver requires --edits")
        compact=vars(args).pop("compact")
        cr.require(not compact or args.edits,"--compact requires --edits")
        if args.edits:
            import deliver_review as delivery
            cr.require(args.emit_edits is None and args.emit_charts is None and not args.batch_score and not args.deep,
                       "--emit-edits, --emit-charts, --batch-score and --deep go without --edits")
            del args.emit_edits,args.batch_score,args.emit_charts,args.deep
            args.seconds=90 if args.seconds is None else args.seconds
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
            result=morph(**vars(args),max_seconds=900)  # MG-3641: local CLI runs up to 900 s
        if coverage_out and "coverage" in result:
            cov.write(coverage_out,result["coverage"]["receipt"])
        result["run_receipt"]=run_receipt(result,receipts_dir,started_ns,began,cpu_start,cpu_scope)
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
