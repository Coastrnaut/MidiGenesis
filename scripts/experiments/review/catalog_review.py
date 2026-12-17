"""Registry-wide read-only diagnostics for supplied chart scopes."""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import sys
import tempfile
import time

sys.path.insert(0,str(Path(__file__).resolve().parent))
import chart_review as cr
import review_evidence as ev
from review_evidence import require

# These labels select measurements. No catalogue strategy is executed here.
RULES = [
    ("accent", "accent", "velocity"),
    ("ghost", "ghost", "velocity"),
    ("articulation|breath|release|duration|staccato|phrase_expansion", "release", "duration"),
    ("ensemble_timing|correlated_timing|push_pull|phase_shift|laid_back", "synchrony", "start"),
    ("swing|rubato|ritardando|timing|metric_displacement|syncopated", "grid", "start duration"),
    ("common_tone|voice_led|shortest_path|assignment_motion|inversion", "common", "pitch duration"),
    ("guitar_voicing|spacing|register|divisi|piano_hands|octave_doubling", "spacing", "pitch"),
    ("foreground|interference", "foreground", "velocity duration pitch"),
    ("handoff|antiphonal|hocket|complementary", "handoff", "duration start"),
    ("response|answer|question|anticipation|pickup|delayed", "response", "duration pitch start"),
    ("crescendo|dynamics|climax|energy_ramp", "dynamics", "velocity"),
    ("rondo|recurrence|repetition|return|variation_set|development", "return", "duration pitch"),
    ("density|sparse|thinning|dropout|pedal|drone|texture|sustain", "occupancy", "duration"),
    ("rhythm|pulse|meter|fill|subdivision|beat|permutation|onset", "pulse", "start duration"),
    ("contrary|counterpoint|canon|two_voice|coupled", "parallel", "pitch duration"),
    ("chord|modulation|tonic|harmony|cadence|fifths|thirds", "harmony", "pitch"),
    ("interval|contour|leap|motif|melody|walk|sequence|pitch|phrase", "interval", "pitch"),
]
CATEGORIES = {
    "accompaniment":"harmony", "ambient":"occupancy", "arpeggio":"interval",
    "automata":"pulse","bass":"response","canon":"parallel","chaos":"interval",
    "counterpoint":"parallel","drums":"pulse","energy":"dynamics","expectation":"interval",
    "form":"return","fractal":"pulse","graph":"interval","groove":"grid",
    "idiom":"spacing","lsystem":"interval","math":"interval","melody":"interval",
    "minimalism":"return","motif":"interval","orchestration":"handoff","phrase":"release",
    "progression":"harmony","rhythm":"pulse","search":"interval","sequence":"interval",
    "serial":"interval","spectral":"spacing","stochastic":"interval","technique":"handoff",
    "texture":"occupancy","tonal":"harmony","transition":"handoff","voice_leading":"common"}
FIELDS = {"harmony":"pitch","interval":"pitch","pulse":"start duration","common":"pitch duration",
          "grid":"start","occupancy":"duration","return":"pitch duration","spacing":"pitch",
          "release":"duration","dynamics":"velocity","response":"pitch duration start",
          "parallel":"pitch duration","handoff":"duration start"}


def lens(entry):
    if entry.get("accepts_shape_notes") and entry.get("edit_fields"):
        return entry["edit_effect"],entry["edit_fields"].split()
    for keys,effect,fields in RULES:
        if any(word in entry["id"] for word in keys.split("|")):
            return effect,fields.split()
    effect=CATEGORIES.get(entry["category"])
    return effect,FIELDS.get(effect,"").split()


def make_events(part, scope, plan, primary):
    lane,sec=scope["lane"],scope["section"]
    role=scope.get("role")
    locks=defaultdict(set)
    for lock in plan.get("locks",[]):
        if lock["lane"]==lane and lock["section"]==sec:
            locks[ev.resolve(part,lock)].update(lock.get("fields",["start","duration","pitch","velocity"]))
    result=[]
    for index,n in enumerate(part["request"]["notes"],1):
        loc=ev.location(part,n)
        fixed=set(plan.get("all_lanes",[])) | locks[index]
        if "release" in fixed:
            fixed.update(("start","duration"))
        if part["context"]["channel"]==9:
            fixed.add("pitch")
        result.append(dict(id=ev.event_id(part,index),lane=lane,section=sec,index=index,role=role,
                           channel=part["context"]["channel"],lead=lane==primary,locked=sorted(fixed),**loc,**n))
    return result


def observations(scopes, link_roles=()):
    """Choose diagnostic examples, not alterations. Ties follow input order."""
    findings={}
    def record(kind, events, value, **details):
        if link_roles and not any(not e["role"] or e["role"] in link_roles for e in events):
            return
        if kind not in findings or value>findings[kind][0]:
            findings[kind]=(value,dict(measure=kind,events=[n["id"] for n in events],observed=details))
    by_section=defaultdict(list)
    by_lane=defaultdict(list)
    for line in scopes:
        by_section[line[0]["section"]].append(line)
        by_lane[line[0]["lane"]].append(line)
        a,b=min(line,key=lambda n:n["velocity"]),max(line,key=lambda n:n["velocity"])
        record("dynamics",[a,b],b["velocity"]-a["velocity"],velocity_span=b["velocity"]-a["velocity"])
        record("ghost",[a],-a["velocity"],quietest_velocity=a["velocity"])
        record("accent",[b],b["velocity"],peak_velocity=b["velocity"],beat=b["beat"])
        longest=max(line,key=lambda n:n["duration"])
        record("occupancy",[longest],longest["duration"],held_ticks=longest["duration"])
        for n in line:
            offset=(n["start"]+60)%120-60
            record("grid",[n],abs(offset),ticks_from_sixteenth=offset)
        for x,y in zip(line,line[1:]):
            distance=y["start"]-x["start"]
            gap=distance-x["duration"]
            pitch=y["pitch"]-x["pitch"]
            record("interval",[x,y],abs(pitch),semitones=pitch,attack_distance=distance)
            record("pulse",[x,y],distance,attack_distance=distance)
            record("release",[x,y],-gap,gap_ticks=gap,overlap_ticks=max(0,-gap))
            if gap<0:
                record("spacing",[x,y],abs(pitch),span_semitones=abs(pitch),overlap_ticks=-gap)
            if pitch%12==0:
                record("common",[x,y],-abs(gap),common_pitch_class=x["pitch"]%12,gap_ticks=gap)
    for lines in by_lane.values():
        ordered=sorted(lines,key=lambda line:line[0]["section"])
        for left,right in zip(ordered,ordered[1:]):
            for x,y in zip(left,right):
                d=y["pitch"]-x["pitch"]
                record("return",[x,y],abs(d),aligned_index=x["index"],pitch_difference=d,
                       attack_shift=y["start"]-x["start"],duration_shift=y["duration"]-x["duration"])
    for lines in by_section.values():
        for i,left in enumerate(lines):
            for right in lines[i+1:]:
                for a,b in ((left,right),(right,left)):
                    j=0
                    for k,x in enumerate(a):
                        while j+1<len(b) and b[j+1]["start"]<=x["start"]:
                            j+=1
                        for n in range(j,min(j+2,len(b))):
                            y=b[n]
                            d=y["start"]-x["start"]
                            gap=d-x["duration"]
                            pitch=y["pitch"]-x["pitch"]
                            if d>=0:
                                record("response",[x,y],-abs(gap),response_gap=gap,interval=pitch)
                                if gap>=0:
                                    record("handoff",[x,y],-gap,open_ticks=gap)
                            if abs(d)<=120:
                                record("synchrony",[x,y],abs(d),attack_offset=d)
                                if k and n:
                                    record("parallel",[a[k-1],x,b[n-1],y],-abs(d),
                                           motion=[x["pitch"]-a[k-1]["pitch"],y["pitch"]-b[n-1]["pitch"]])
                            overlap=min(x["duration"],d+y["duration"])-max(0,d)
                            if overlap>0:
                                record("spacing",[x,y],128-abs(pitch),span_semitones=abs(pitch),overlap_ticks=overlap)
                                record("harmony",[x,y],overlap,interval_class=abs(pitch)%12,overlap_ticks=overlap)
                                if pitch%12==0:
                                    record("common",[x,y],overlap,common_pitch_class=x["pitch"]%12,overlap_ticks=overlap)
                                if x["lead"]:
                                    record("foreground",[x,y],y["velocity"]-x["velocity"],
                                           competing_velocity_minus_lead=y["velocity"]-x["velocity"],
                                           overlap_ticks=overlap, audibility="not measured")
    return {k:v[1] for k,v in findings.items()}

def classify(registry, lines):
    table={n["id"]:n for line in lines for n in line}
    readings={}
    rows=[]
    examples={}
    for entry in registry:
        name=entry["id"]
        effect,fields=lens(entry)
        adapter=entry["accepts_shape_notes"] and bool(entry.get("edit_fields"))
        roles=set(entry["roles"])
        # The native existing-part adapters accept any permitted section performance.
        drums=adapter and (name.startswith(("pc_","drums_")) or name in ("tr_drum_fill","clave_son","euclid_drum_layers"))
        pitched=adapter and name.startswith(("arp_","bass_","comp_"))
        allowed=[i for i,line in enumerate(lines) if
                 (not drums or line[0].get("channel")==9) and (not pitched or line[0].get("channel")!=9) and
                 (adapter or not line[0]["role"] or line[0]["role"] in roles)]
        allowed.sort(key=lambda i:lines[i][0]["role"] is None)
        if effect in ("foreground","response","handoff","synchrony","harmony","parallel","spacing","common"):
            # Linked observations may include a partner of a different role.
            key=("linked",tuple(sorted(roles)) if not (adapter or name.startswith(("vl_","ot_"))) else ())
        else:
            key=tuple(allowed)
        if key not in readings:
            readings[key]=observations(lines,key[1]) if key[:1]==("linked",) else observations([lines[i] for i in allowed])
        finding=readings[key].get(effect)
        reason=None
        if not entry["enabled"]:
            reason="disabled in registry"
        elif adapter and (name.startswith(("pc_","drums_")) or name in ("tr_drum_fill","clave_son","euclid_drum_layers")) and not any(
                e.get("channel")==9 for e in table.values()):
            reason="requires existing GM percussion events"
        elif pitched and not allowed:
            reason="requires an existing pitched lane"
        elif not effect:
            reason="no diagnostic mapping for this family"
        elif not allowed and key[:1]!=("linked",):
            reason="no supplied role matches"
        elif not finding:
            reason="no matching evidence in selected scopes"
        elif (not adapter and not any(table[i]["role"] is None or table[i]["role"] in roles for i in finding["events"])
              and not (name.startswith(("vl_","ot_")) and len(lines)>1)):
            reason="observation is cross-role only"
        ids=finding["events"] if finding else []
        available={i:[f for f in fields if f not in table[i]["locked"]] for i in ids}
        if adapter:
            available={i:fs if len(fs)==len(fields) else [] for i,fs in available.items()}
        if not reason and not any(available.values()):
            reason="relevant fields are locked"
        if reason:
            mode="locked" if reason.endswith("locked") else "incompatible"
        elif adapter:
            mode="existing-part review"
        else:
            mode="analysis only"
        group=None
        if finding:
            group=ev.fingerprint(finding)[:16]
            examples[group]=finding
        mapping = ("direct existing-part profile" if adapter else
                   "ID-derived observation" if any(word in name for terms,_,_ in RULES for word in terms.split("|"))
                   else "category-level observation" if effect else "unmapped")
        rows.append(dict(id=name,category=entry["category"],roles=entry["roles"],mapping=mapping,mode=mode,
                         constraint=entry.get("edit_constraint"),rationale=entry.get("description",entry["category"]),effect=effect,
                         evidence=group,events=ids,fields=fields,available=available,reason=reason,
                         manual_review=bool(finding and not reason),existing_note_adapter=adapter,
                         operation="existing performance" if adapter else "observation only",
                         role_verified=bool(ids) and all(table[i]["role"] in roles for i in ids)))
    used={event for row in rows for event in row["events"]}
    return dict(entries=rows,reason_counts=dict(Counter(row["reason"] or row["mode"] for row in rows)),
                direct_ids=[row["id"] for row in rows if row["existing_note_adapter"]],
                direct_effects=sorted({row["effect"] for row in rows if row["mode"]=="existing-part review"}),
                counts=dict(Counter(row["mode"] for row in rows)),registered=len(rows),
                observed_groups=examples,distinct_reviews=len({r["evidence"] for r in rows if r["manual_review"]}),
                events={i:table[i] for i in sorted(used)},midi_exports=0,metric_vectors=0,score_pairs=0)


def inspect(source, sha256, dialect, lead, scopes, plan, folder, deadline=None, filters=None, *, linked=False):
    require(isinstance(source,str) and 0<len(source.encode())<=262144 and cr.digest(source.encode())==sha256,
            "supply original chart and exact SHA-256")
    require(dialect in ("funk","industrial") and isinstance(lead,str) and lead.isalnum(),"invalid dialect or lead")
    # The interactive inspector returns one small page. A review derives its
    # scopes from the bounded edit list and must compare across the entire union.
    require(isinstance(scopes,list) and scopes and (linked or len(scopes)<=12),
            "select 1..12 lane/section scopes")
    require(isinstance(plan,dict) and set(plan)<={"locks","stops","all_lanes","lane_ranges"},"use inline protections only")
    ev.plan_scopes(plan,[],lead,1)
    filters = {} if filters is None else filters
    require(isinstance(filters,dict) and set(filters)<={"ids","effects"},"unknown catalogue filter")
    for key,values in filters.items():
        require(isinstance(values,list) and values and all(isinstance(v,str) for v in values),"expected list of "+key)
    known=set()
    with tempfile.TemporaryDirectory(prefix="review-catalog-") as tmp:
        path=Path(tmp)/"source.mgchart"
        path.write_bytes(source.encode())
        runner=cr.Review(folder,deadline or time.monotonic()+30,Path(tmp),dialect,None,None)
        native=runner.call(runner.cli,"chart-morph","--catalog")
        registry=native["catalog"]
        roles={role for row in registry for role in row["roles"]}
        lines=[]
        scope_info=[]
        for scope in scopes:
            require(isinstance(scope,dict) and set(scope)<={"lane","role","section","scope_sha256","bars","event_ids"},"invalid scope")
            lane,section=scope["lane"],scope["section"]
            require(isinstance(lane,str) and lane.isalnum() and type(section) is int and section>0,"invalid scope reference")
            require((lane,section) not in known and (not scope.get("role") or scope["role"] in roles),
                    "duplicate scope or unknown role")
            known.add((lane,section))
            part=runner.extract(path,lane,section)
            require(scope.get("scope_sha256",part["request"]["scope_sha256"])==part["request"]["scope_sha256"],"stale scope")
            ev.scope_checks(plan,lane,section,part)
            line=make_events(part,scope,plan,lead)
            if "bars" in scope:
                bars=scope["bars"]
                require(isinstance(bars,list) and len(bars)==2 and all(type(n) is int for n in bars)
                        and 1<=bars[0]<=bars[1]<=len(part["context"]["metres"]), "invalid local bar range")
                line=[n for n in line if bars[0]<=n["bar"]<=bars[1]]
            if "event_ids" in scope:
                ids=scope["event_ids"]
                require(isinstance(ids,list) and ids and set(ids)<={e["id"] for e in line},"unresolved or stale event ID")
                line=[n for n in line if n["id"] in ids]
            require(line,"no interior attacks in requested passage")
            if not linked and len(line)>512:
                raise ValueError("choose a smaller scope (512 interior attacks maximum)")
            lines.append(line)
            scope_info.append(dict(lane=lane,section=section,scope_sha256=part["request"]["scope_sha256"],
                                   name=part["section_name"],track=part["track"],locked_crossings=len(part["request"]["locked_notes"])))
        require(all((x["lane"],x["section"]) in known for field in ("locks","stops") for x in plan.get(field,[])),
                "protection names an unselected scope")
        require(any(lane==lead for lane,_ in known),"include the pinned lead as a scope")
        if filters.get("ids"):
            require(set(filters["ids"])<={s["id"] for s in registry},"unknown strategy ID")
        selected=[s for s in registry if ("ids" not in filters or s["id"] in filters["ids"])
                  and ("effects" not in filters or lens(s)[0] in filters["effects"])]
        runner.remaining()
        out=classify(selected,lines)
        runner.remaining()
        out["manual_catalogue_editors"]={s["id"]:native["policy_editors"][s["id"]] for s in selected
                                          if s["enabled"] and s["id"] in native["policy_editors"]}
        out["registered"]=len(registry)
        out["selected"]=len(selected)
        out["passage_ids"]=[dict(lane=n["lane"],section=n["section"],bar=n["bar"],index=n["index"],id=n["id"])
                            for line in lines for n in line]
        for track,(low,high) in plan.get("lane_ranges",{}).items():
            require(any(s["track"]==track for s in scope_info),"range for unselected track")
            for event in out["events"].values():
                if any(s["track"]==track and s["lane"]==event["lane"] for s in scope_info):
                    event["in_range"]=low<=event["pitch"]<=high
        return dict(out,source_sha256=sha256,lead=lead,scopes=scope_info,protections=plan,
                    read_only=True,notice="Observations are grouped by measured effect, not generated music. No edit, adoption or score change.")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    parser.add_argument("--sha256",required=True)
    parser.add_argument("--dialect",required=True)
    parser.add_argument("--lead",required=True)
    parser.add_argument("--scopes",type=Path,required=True)
    parser.add_argument("--bin-dir",type=Path,default=Path(__file__).resolve().parent)
    args=parser.parse_args()
    try:
        request=json.loads(cr.bounded_file(ev.safe(args.scopes),131072),object_pairs_hook=cr.unique)
        require(set(request)<={"scopes","plan","filters"},"unknown request field")
        chart=cr.bounded_file(ev.safe(args.source),262144).decode()
        print(json.dumps(inspect(chart,args.sha256.lower(),args.dialect,args.lead,request["scopes"],
                                 request.get("plan",{}),ev.safe(args.bin_dir).resolve(),filters=request.get("filters"))))
    except (ValueError,KeyError,OSError,RuntimeError,IndexError,AttributeError,TypeError,cr.BudgetExpired) as error:
        print(json.dumps({"error":str(error) or "budget expired"}),file=sys.stderr)
        sys.exit(2)
