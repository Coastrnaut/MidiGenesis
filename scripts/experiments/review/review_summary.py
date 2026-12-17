"""Compact read-only summaries of completed and in-flight supplied comparisons."""
from collections import Counter, defaultdict
import re
import time


class Phases:
    def __init__(self, start):
        self.start=start
        self.elapsed=Counter()
        self.phase="primary"
        self.index=None

    def switch(self, phase, index=None):
        now=time.monotonic()
        self.elapsed[self.phase]+=now-self.start
        self.phase,self.index,self.start=phase,index,now

    def snapshot(self):
        self.switch(self.phase,self.index)
        return dict(phase=self.phase,current_row=self.index,
                    wall_seconds={k:self.elapsed[k] for k in ("primary","groups","events","finalize")})


def progress(report, clock, count_trials):
    rows=report["results"]
    groups=events=0
    mode=report.get("diagnostics","full")
    selected=report.get("diagnostic_rows")
    deferred=dict(groups=0,events=0)
    results={"groups":[],"events":[]}
    for row in rows:
        if "scores" not in row:
            continue
        edit=row["edit"] if isinstance(row["edit"],dict) else {}
        items=edit.get("bundle",[])
        events+=len(items)
        group_count=len(count_trials(items))-len(items)
        groups+=group_count
        skip=mode=="primary" or (selected and row["index"] not in selected)
        if skip:
            deferred["groups"]+=group_count-len(row.get("remove_group",[]))
        if skip or mode=="groups":
            deferred["events"]+=len(items)-len(row.get("remove_one",[]))
        results["groups"].extend(row.get("remove_group",[]))
        results["events"].extend(row.get("remove_one",[]))

    def totals(requested,checks):
        measured=sum("scores" in c for c in checks)
        return dict(requested=requested,returned=len(checks),measured=measured,
                    unavailable=len(checks)-measured,pending=requested-len(checks))
    overall=totals(events+groups,results["groups"]+results["events"])
    primary=totals(report["requested"],rows)
    remaining=overall["pending"]-sum(deferred.values())
    return dict(diagnostics=mode,diagnostic_rows=selected,deferred=deferred,
                requested_work_complete=not primary["pending"] and remaining==0,
                requested_checks_pending=remaining,primary=primary,groups=totals(groups,results["groups"]),events=totals(events,results["events"]),
                attribution=overall,primary_complete=not primary["pending"],
                attribution_complete=not (primary["pending"] or overall["pending"]),
                checkpoint=report.get("checkpoint"),**clock.snapshot())


def original_context(tracks,track,before,after):
    # The native before-event can belong to an intermediate linked rewrite.
    # Compare it to the original SMF, never the most recently scored candidate.
    if not tracks or not 0<=track<len(tracks) or "tick" not in before:
        return {"status":"unavailable"}
    name=list(tracks)[track]
    data=tracks[name]
    if "note_order" not in data:
        return {"status":"unavailable"}
    tick=before["tick"]
    notes=data["note_order"].get(tick,[])
    def positions(e):
        if e.get("tick")!=tick:
            return None
        event=(e["channel"],e["kind"],e["key"],e["velocity"])
        return [i for i,n in enumerate(notes,1) if n==event]
    original=positions(before)
    neighborhood=[]
    start=max(0,(original or [1])[0]-3)
    for pos,(channel,kind,key,velocity) in enumerate(notes[start:start+5],start+1):
        match=data.get("verified_indices",{}).get((tick,key,velocity)) if kind=="note-on" else None
        neighborhood.append(dict(position=pos,channel=channel,kind=kind,key=key,velocity=velocity,
                                 editable=match))
    return dict(status="present" if original else "absent",track_name=name,track_sha256=data["digest"],
                tick=tick,note_messages=len(notes),neighborhood=neighborhood,before_positions=original,after_positions=positions(after))


def conflict(reason,tracks=None):
    overlap=re.search(r"(\S+) pitch (\d+) at absolute tick (\d+) precedes its previous release at (\d+) by (\d+) ticks",reason)
    if overlap:
        lane,pitch,tick,end,amount=overlap.groups()
        return dict(kind="overlap",lane=lane,key=int(pitch),tick=int(tick),previous_release=int(end),
                    overlap_ticks=int(amount))
    order=re.search(r"mismatch on (.+?) \(track (\d+), conductor \d+\), before: (.*?), after: (.*?)(?: \(same-tick|$)",reason)
    if order:
        lane,track,before,after=order.groups()
        def event(text):
            match=re.fullmatch(r"tick (\d+) channel (\d+) (note-on|note-off) (\d+) (\d+)",text)
            if not match:
                return dict(text=text)
            tick,channel,kind,key,velocity=match.groups()
            return dict(tick=int(tick),channel=int(channel),kind=kind,key=int(key),velocity=int(velocity))
        left,right=event(before),event(after)
        return dict(kind="protected MIDI",lane=lane,track=int(track),before=left,after=right,
                    same_tick_reorder="(same-tick event order changed)" in reason,
                    original=original_context(tracks,int(track),left,right))
    return dict(kind="other")


def inspect_row(row,lane,section,tracks=None):
    edit=row["edit"] if isinstance(row["edit"],dict) else {}
    items=edit.get("bundle",[])
    if isinstance(edit.get("alternative"),dict):
        items=edit["alternative"].get("changes",[])
    if "scores" not in row:
        items=[i for i in items if isinstance(i,dict) and isinstance(i.get("section"),int) and isinstance(i.get("lane",lane),str)] if isinstance(items,list) else []
    requested={(item.get("lane",lane),item["section"]) for item in items} or {(lane,section)}
    changed=set()
    lookup=defaultdict(list)
    for scope in row.get("evidence",[]):
        key=(scope["lane"],scope["section"])
        for entry in scope["events"]+scope.get("omissions",[]):
            changed.add(key)
            location=entry.get("original",entry.get("location",{}))
            lookup[key].append(dict(index=entry.get("index"),event_id=entry.get("id"),tick=location.get("tick")))
    report=dict(requested=sorted(requested),changed=sorted(changed),unavailable=[])
    if row.get("reason"):
        report["failure"]=conflict(row["reason"],tracks)
    checks=row.get("remove_group",[])
    for check in checks+row.get("remove_one",[]):
        if check.get("status")!="unavailable":
            continue
        entries=[]
        for ordinal in check["indices"]:
            item=items[ordinal-1]
            key=(item.get("lane",lane),item["section"])
            found=[e for e in lookup[key] if "policy" in item or e["index"]==item.get("index")
                   or (item.get("id") and item["id"]==e["event_id"])]
            entries.append(dict(position=ordinal,lane=key[0],section=key[1],events=found))
        failed=set(check["indices"])
        larger=[g for g in checks if failed<set(g["indices"])]
        valid=[g for g in larger if "gain_with_change" in g]
        best=min(valid,key=lambda g:len(g["indices"]),default=None)
        group=None
        if best:
            group={k:best[k] for k in ("by","label","indices","scores","gain_with_change")}
            group["smaller_groups_tested"]=sum(failed<set(g["indices"])<set(best["indices"]) for g in larger)
        reason=check.get("reason","")
        report["unavailable"].append(dict(entries=entries,reason=reason,conflict=conflict(reason,tracks),
                                          smallest_tested_comparable_group=group))
    return report


def lead_line(notes):
    top={}
    for at,_,key,*_ in notes:
        top[at]=max(key,top.get(at,-1))
    return sorted(top.items())


def lead_counts(line,observed,metrics):
    movements=[abs(b[1]-a[1]) for a,b in zip(line,line[1:]) if a[1]!=b[1]]
    leaps=[b[0] for a,b in zip(line,line[1:]) if abs(b[1]-a[1])>4]
    moves=len(movements)
    steps=sum(m<=2 for m in movements)
    share=steps/moves if moves else None
    agrees=(len(line)==observed["onsets"] and moves==observed["moves"] and
            (abs(share-observed["stepwise_share"])<1e-8 if moves else observed["stepwise_share"]=="unknown"))
    terms=("melody.stepwise_ratio","melody.leap_recovery","melody.motif_recurrence")
    return dict(steps=steps,moves=moves,share=share,matches_chart_observation=agrees,
                qualifying_leaps=len(leaps),last_leap_tick=leaps[-1] if leaps else None,
                **{side:{term:values.get(term) for term in terms} for side,values in metrics.items()})


def lead_diff(original,edited,changes,lead):
    def neighbors(line):
        return {t:dict(tick=t,pitch=p,incoming=p-line[i-1][1] if i else None,
                       outgoing=line[i+1][1]-p if i+1<len(line) else None)
                for i,(t,p) in enumerate(line)}
    before,after=neighbors(original),neighbors(edited)
    rows=[]
    for tick in sorted(before.keys()|after.keys()):
        if before.get(tick)!=after.get(tick):
            rows.append(dict(tick=tick,before=before.get(tick),after=after.get(tick)))
    scopes=[dict(section=c["section"],lane=lead) for c in changes if c["lane"]==lead]
    def figures(line):
        intervals=[b[1]-a[1] for a,b in zip(line,line[1:])]
        windows={line[i][0]:tuple(intervals[i:i+4]) for i in range(len(intervals)-3)}
        counts=Counter(windows.values())
        return {at:dict(intervals=w,occurrences=counts[w]) for at,w in windows.items()}
    left,right=figures(original),figures(edited)
    affected=[t for t in sorted(left.keys()|right.keys()) if left.get(t)!=right.get(t)]
    lost=[r for r in rows if abs((r["before"] or {}).get("incoming") or 0)>4
          and abs((r["after"] or {}).get("incoming") or 0)<=4]
    return dict(scopes=scopes,lost_leap_arrivals=len(lost),last_lost_leap=lost[-1] if lost else None,
                affected=len(rows),examples=rows[:16],omitted=max(0,len(rows)-16),
                affected_figures=len(affected),figures=[dict(tick=t,before=left.get(t),after=right.get(t))
                                                       for t in affected[:16]])


def contacts(tracks):
    """Exact one-semitone overlaps between pitched tracks, independent of velocity."""
    hits=sorted((start,start+duration,pitch,name) for name,t in tracks.items()
                for start,duration,pitch,_,channel in t["notes"] if channel!=9)
    active=defaultdict(list)
    result=set()
    for start,end,key,name in hits:
        for other in (key-1,key+1):
            live=[n for n in active[other] if n[0]>start]
            active[other]=live
            for stop,track in live:
                if name==track:
                    continue
                pair=(name,track) if key<other else (track,name)
                result.add((start,min(stop,end),*pair,min(key,other)))
                if len(result)>50000:
                    return None
        active[key].append((end,name))
    return result


def contact_diff(original,current,seconds):
    if original is None or current is None:
        return dict(status="unavailable",reason="contact limit")
    added=current-original
    rows=[]
    for start,end,low,high,key in sorted(added,key=lambda p:(p[0]-p[1],p))[:24]:
        rows.append(dict(start_tick=start,end_tick=end,start_seconds=seconds(start),end_seconds=seconds(end),
                         duration_ms=1000*(seconds(end)-seconds(start)),lower_track=low,upper_track=high,
                         lower_key=key,upper_key=key+1))
    return dict(status="measured",introduced=len(added),cleared=len(original-current),
                examples=rows,omitted=len(added)-len(rows))


def bind_indices(tracks,scopes):
    # Resolve only already-extracted original sections. No re-extraction of
    # an intermediate score, and never substitute a MIDI ordinal for a source ID.
    for (lane,section),scope in scopes.items():
        track=tracks.get(scope["track"])
        if not track:
            continue
        indices=track.setdefault("verified_indices",{})
        for idx,n in enumerate(scope["request"]["notes"],1):
            key=(scope["begin_tick"]+n["start"],n["pitch"],n["velocity"])
            indices[key]=None if key in indices else dict(lane=lane,section=section,index=idx)


def finish(report,goal,tracks=None):
    plan=report.get("plan",{})
    report["lead_before"]=report.get("baseline",{}).get("stepwise")
    report["protected_scopes"]=sorted({(item["lane"],item["section"]) for field in ("locks","stops")
                                       for item in plan.get(field,[])})
    report["global_locks"]=plan.get("all_lanes",[])
    report["velocity_before"]=report.get("baseline",{}).get("velocity")
    pairs=defaultdict(list)
    for row in report["results"]:
        row["inspection"]=inspect_row(row,report["lane"],report["section"],tracks)
        if "scores" not in row:
            continue
        scores=row["scores"]
        row["lead_after"]=scores.get("stepwise")
        row["velocity_after"]=scores.get("velocity")
        row["threshold"]=dict(lead=report["lead"],track=report["lead_track"],chart=scores["chart"],
                              midi=scores["midi"],goal=goal,above=scores["chart"]>goal,
                              chart_margin_points=100*(scores["chart"]-goal))
        pairs[scores["chart"],scores["midi"]].append(row)
        meter_evidence(plan,row)
    report["different_midi_same_scores"]=[
        [dict(index=r["index"],midi_sha256=r["scores"]["midi_sha256"],
              scopes=[dict(lane=s["lane"],section=s["section"],before=s["before"],after=s["after"])
                      for s in r["evidence"] if s["events"] or s.get("omissions")],
              motion=r["motion"],semitones=r.get("semitones")) for r in rows]
        for rows in pairs.values() if len({r["scores"]["midi_sha256"] for r in rows})>1]

def compact(report):
    result={k:report[k] for k in ("progress","lead_before","velocity_before","requested_work_complete","lead","lead_track","ranking","decision","protected_scopes",
              "global_locks","identical_exports","different_midi_same_scores","history_record","worker_seconds",
              "primary_complete","attribution_complete","timed_out","checkpoint","seconds") if k in report}
    result["rows"]=[{k:r[k] for k in ("index","outcome","status","reason","inspection","threshold",
                    "lead_after","lead_diff","velocity_after","metric_delta","motion","patch_check","semitones","known_metrics","coverage_changes","clears_required_threshold") if k in r}
                    for r in report["results"]]
    return result


def meter_evidence(plan, row):
    # Meter activity belongs to a track and time window, never an individual note.
    by_track=defaultdict(list)
    for reading in plan.get("track_activity",[]):
        if reading["midi_sha256"]==row["scores"]["midi_sha256"]:
            by_track[reading["track"]].append(reading)
    limits=plan.get("lane_ranges",{})
    for scope in row.get("evidence",[]):
        track=scope["track"]
        identity=plan.get("kit",{}).get(scope["lane"],{})
        readings=[r for r in by_track[track] if r["kit"]==identity.get("kit") and r["mix"]==identity.get("mix")]
        scope["track_activity"]=readings
        for event in scope["patch_evidence"]:
            event["note_audibility"]="unknown"
            event["written_range"]=limits.get(track)
            event["written_outside_range"]=not limits[track][0]<=event["written"]<=limits[track][1] if track in limits else None
            event["track_windows"]=[i for i,r in enumerate(readings)
                                    if r["start_seconds"]<=event["attack_seconds"]<r["end_seconds"]]


def explanation_lines(expl):
    """F16 (MG-3623): plain lines for one term explanation, strongest loss first."""
    lines=[]
    melody=expl.get("melody") or {}
    if melody:
        lines.append("MIDI melody terms read %s; other melody-line metrics read %s (%s)"%(
            melody.get("weighted_terms_track"),", ".join(melody.get("melody_source_tracks",[])) or "nothing",
            melody.get("melody_source")))
    for side,info in expl["sides"].items():
        lines.append("%s %+.9f points%s"%(side.upper(),100*info["delta"]," (tie)" if info["tie"] else ""))
        for row in info["terms"]:
            if abs(row["points"])>1e-7 or "unknown_reason" in row:
                why=" unknown: "+row["unknown_reason"] if "unknown_reason" in row else ""
                lines.append("  %-32s %+.9f points%s"%(row["metric"],row["points"],why))
    for reason in expl["refusals"]:
        lines.append("REFUSED: "+reason)
    if "velocity" in expl:
        v=expl["velocity"]
        lines.append("velocity span %d -> %d (%+d units, %.8f chart points each)"%(*v["span"],v["units"],v["chart_points_per_unit"]))
    if "timing" in expl and "moved" in expl["timing"]:
        t=expl["timing"]
        lines.append("timing: %d onsets moved, %d by one tick, %.9f chart points from timing terms"%(t["moved"],t["one_tick"],t["timing_chart_points"]))
    return lines
