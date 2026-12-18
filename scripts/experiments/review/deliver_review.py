"""Single local handoff of verified, explicitly supplied MG Chart edits. No installation."""
import argparse
import json
from pathlib import Path
import sys
import tempfile
import time
from types import SimpleNamespace

sys.path.insert(0,str(Path(__file__).resolve().parent))
import catalog_review as catalog
import chart_review as cr
import review_evidence as ev
from review_evidence import require


def rename(source, target):
    """Folder rename inside the private stage. On Windows a scanner or indexer can hold a just-written file for a moment,
    so access denied (WinError 5) is retried a few times; any other error, or a lasting denial, still fails."""
    for attempt in range(8):
        try:
            return source.rename(target)
        except PermissionError as error:
            if getattr(error, "winerror", None) != 5 or attempt == 7:
                raise
            time.sleep(0.25 * (attempt + 1))


def load(path, limit=524288):
    return json.loads(cr.bounded_file(ev.safe(path),limit),object_pairs_hook=cr.unique)


def credit(raw):
    require(raw[:4]==b"MThd" and raw[14:18]==b"MTrk","invalid MIDI reference")
    texts=[text for tick,status,kind,text in ev.midi_events(raw)["conductor"]["other"]
           if tick==0 and status==255 and kind==1]
    # chart_smf.cpp writes the credit before other text such as mg:key.
    # The full baseline export must still match byte-for-byte.
    require(texts and texts[0],"missing original tick-zero MIDI credit")
    return texts[0].decode("utf8")


def write(path, content):
    with path.open("xb") as f:
        f.write(content)
    require(ev.file_hash(path)==cr.digest(content),"output digest changed")
    return cr.digest(content)


def emit(path, obj):
    return write(path,ev.canonical(obj,"pretty-unicode").encode("utf8"))


def kept_refusal(root, row):
    """The refusal record of a row that is not eligible (beside its candidate pair when it was built and scored)."""
    folder=root/f"ineligible-{row['index']:03d}"
    folder.mkdir(exist_ok=True)
    pair=(folder/"take.mgchart").is_file()
    record={k:row[k] for k in ("index","edit","status","outcome","reason","source_sha256","delta","comparable",
                                "coverage_changes","known_metrics") if k in row}
    if "scores" in row:
        record["scores"]={k:row["scores"][k] for k in ("chart","midi","midi_sha256","hard_gate") if k in row["scores"]}
    sha=emit(folder/"refusal.json",record)
    label=folder.name
    return dict(index=row["index"],status=row["status"],refusal=label+"/refusal.json",refusal_sha256=sha,
                chart=label+"/take.mgchart" if pair else None,midi=label+"/take.mid" if pair else None)


def match(catalogue, row):
    # Observation overlap is not evidence that a generator produced the supplied edit.
    ids={}
    for scope in row.get("evidence",[]):
        for e in scope["events"]:
            if e["index"] is None:
                continue
            ids[e["id"]]={k for k in ("start","duration","pitch","velocity") if e["before"][k]!=e["after"][k]}
    return sorted({item["evidence"] for item in catalogue["entries"] if item["manual_review"]
                   and any(ids.get(i,set()).intersection(keys) for i,keys in item["available"].items())})


def execute(args):
    started=time.monotonic()
    require(type(args.seconds) in (int,float) and 0<args.seconds<=90, "seconds must be positive and at most 90")
    require(args.require_above is None or 0<=args.require_above<=1,"threshold must use 0..1")
    dest=ev.safe(args.deliver).absolute()
    require(not dest.exists() and not dest.is_symlink() and dest.parent.is_dir(),
            "choose a new directory in an existing private folder")
    original=cr.bounded_file(ev.safe(args.source),262144)
    reference=cr.bounded_file(ev.safe(args.reference_midi),32*1024*1024)
    require(cr.digest(original)==args.sha256.lower() and cr.digest(reference)==args.midi_sha256.lower(),
            "reference chart or MIDI hash mismatch")
    text=credit(reference)
    edits=load(args.edits)
    require(isinstance(edits,list) and 1<=len(edits)<=256,"expected 1..256 hand-authored bundles")
    plan=load(args.plan,262144) if args.plan else {}
    roles=load(args.roles) if args.roles else {}
    require(isinstance(roles,dict),"expected lane-to-role map")
    pairs={(args.lane,args.section),(args.lead,args.lead_section or args.section)}
    for edit in edits:
        require(isinstance(edit,dict),"invalid request")
        if set(edit)=={"alternative"}:
            edit={"bundle":edit["alternative"]["changes"]}
        if set(edit)=={"replace"}:   # MG-3644: a pinned lane replace; chart_review checks its digest when applying it
            continue
        if set(edit)=={"bundle"}:
            pairs.update((lane,section) for lane,section,_ in cr.groups(edit,args.section,args.lane))
        else:
            require(set(edit)=={"morph"} and isinstance(edit["morph"],dict),"expected existing-note edit")
            op=edit["morph"]
            if "strategy" in op:
                require(set(op)-{"grid_tolerance_ticks","policy","input_policy","strength"}=={"strategy","seed","indices"} and isinstance(op["strategy"],str)
                        and type(op.get("grid_tolerance_ticks",0)) is int and 0<=op.get("grid_tolerance_ticks",0)<=30
                        and type(op["seed"]) is int and 0<=op["seed"]<=2147483647 and
                        isinstance(op["indices"],list) and 0<len(op["indices"])<=4096 and
                        all(type(i) is int and i>0 for i in op["indices"]) and len(set(op["indices"]))==len(op["indices"]),
                        "choose an existing performance control, seed and unique editable indices")
            else:
                require(set(op)=={"changes"} or ("policy" in op and set(op)<={"policy","indices","changes"}),
                        "expected supplied edits or a policy")
    for field in ("windows","locks","stops"):
        pairs.update((e["lane"],e["section"]) for e in plan.get(field,[]))
    for link in plan.get("timing_links",[]):
        pairs.update((link[k]["lane"],link[k]["section"]) for k in ("from","to"))
    scopes=[dict(lane=lane,section=section,role=roles.get(lane)) for lane,section in sorted(pairs)]
    guards={k:plan[k] for k in ("all_lanes","stops","locks","lane_ranges") if k in plan}
    observations=catalog.inspect(original.decode("utf8"),args.sha256.lower(),args.dialect,args.lead,
                                scopes,guards,ev.safe(args.bin_dir).resolve(),started+args.seconds,linked=True)
    controls={e["id"]:e["fields"] for e in observations["entries"] if e["existing_note_adapter"]}
    for edit in edits:
        op=edit.get("morph",{})
        require("strategy" not in op or op["strategy"] in controls,"unsupported existing-event editor")
    left=args.seconds-(time.monotonic()-started)
    require(left>0,"catalogue inspection consumed the budget")
    with tempfile.TemporaryDirectory(dir=dest.parent,prefix=".review-") as stage:
        root=Path(stage)
        captured={}
        def capture(row,data,midi):
            if row["status"]!="eligible":
                if getattr(args,"keep_ineligible",False):   # kept so the refusal can be checked independently
                    folder=root/f"ineligible-{row['index']:03d}"
                    folder.mkdir()
                    write(folder/"take.mgchart",data)
                    write(folder/"take.mid",midi)
                return
            if (not getattr(args,"keep_comparisons",False) and args.require_above is not None
                    and row["scores"]["chart"]<=args.require_above):
                return
            index=row["index"]
            require(cr.digest(data)==row["source_sha256"] and cr.digest(midi)==row["scores"]["midi_sha256"],
                    "candidate bytes differ from scored hashes")
            if getattr(args,"keep_comparisons",False):
                key=(row["source_sha256"],row["scores"]["midi_sha256"])
                if key in captured:
                    return
                captured[key]=index
            folder=root/f"take-{index:03d}"
            folder.mkdir()
            write(folder/"take.mgchart",data)
            write(folder/"take.mid",midi)

        options=SimpleNamespace(**vars(args),credit=text,resume=None,replay=None,history=None,scope_only=False,
                                tie_tolerance=.0001,capture=capture)
        options.seconds=left
        report=cr.review(options)
        require(report.get("baseline",{}).get("midi_sha256")==args.midi_sha256.lower(),"original export mismatch")
        require(report["primary_complete"],"primary comparisons incomplete; no handoff published")
        for filename,sha in ((args.source,args.sha256),(args.reference_midi,args.midi_sha256)):
            require(ev.file_hash(filename)==sha.lower(),"original changed")
        require(edits==load(args.edits) and (not args.plan or plan==load(args.plan,262144)),
                "review inputs changed")
        matched=set()
        for row in report["results"]:
            row["overlapping_observations"]=match(observations,row)
            op=edits[row["index"]-1].get("morph",{})
            if "strategy" in op and "scores" in row:
                allowed=set(controls[op["strategy"]])
                if set(op.get("input_policy",op.get("policy",{}))).intersection({"ax_register_exchange","transpose","transpose_degrees","clamp_range","invert","map_keys","raise_below","lower_above"}):
                    allowed.add("pitch")
                for scope in row["evidence"]:
                    for event in scope["events"]:
                        if event.get("index") is None:   # MG-3644: a note the generator added inside its scope
                            continue
                        require(event["index"] in op["indices"] and set(event["changed_fields"])<=allowed,
                                "performance control exceeded requested fields or scope")
            matched.update(row["overlapping_observations"])
            row["dual_gain"]=all(row.get("delta",{}).get(k,0)>1e-9 for k in ("chart","midi"))
            if "scores" in row:
                if args.require_above is not None:
                    row["threshold"].update(required_above=args.require_above,
                        required_margin_points=100*(row["scores"]["chart"]-args.require_above))
                row["above_goal"]=row["scores"]["chart"]>plan.get("goal",.9)
                row["clears_required_threshold"]=args.require_above is None or row["scores"]["chart"]>args.require_above
        observations["unmatched_observations"]=sorted(set(observations["observed_groups"])-matched)
        if getattr(args,"keep_ineligible",False):
            report["ineligible"]=[kept_refusal(root,row) for row in report["results"] if row["status"]!="eligible"]
        chosen=[i for i in report["ranking"] if report["results"][i-1]["clears_required_threshold"]]
        aliases={}
        physical={}
        if getattr(args,"keep_comparisons",False):
            canonical={}
            for i in report["ranking"]:
                row=report["results"][i-1]
                key=(row["source_sha256"],row["scores"]["midi_sha256"])
                owner=canonical.setdefault(key,i)
                physical[i]=captured[key]
                if owner!=i:
                    aliases.setdefault(owner,[]).append(i)
            chosen=[i for i in chosen if i in canonical.values()]
            report["comparisons"]=[]
            for i in report["ranking"]:
                if i in chosen or i not in canonical.values():
                    continue
                label=f"comparison-{i:03d}"
                rename(root/f"take-{physical[i]:03d}",root/label)
                report["comparisons"].append(dict(index=i,aliases=aliases.get(i,[]),minimum_reader=report["results"][i-1]["scores"]["minimum_reader"],
                                                  chart=label+"/take.mgchart",midi=label+"/take.mid"))
        handoff=[]
        for k,i in enumerate(chosen):
            row=report["results"][i-1]
            folder=root/f"take-{physical.get(i,i):03d}"
            require(ev.file_hash(folder/"take.mgchart")==row["source_sha256"] and
                    ev.file_hash(folder/"take.mid")==row["scores"]["midi_sha256"],"stored pair mismatch")
            label="recommended" if k==0 else f"alternative-{i:03d}"
            rename(folder,root/label)
            handoff.append(dict(index=i,aliases=aliases.get(i,[]),minimum_reader=row["scores"]["minimum_reader"],
                                ordered_lanes=row["scores"]["ordered_lanes"],chart=label+"/take.mgchart",midi=label+"/take.mid",
                                source_sha256=row["source_sha256"],midi_sha256=row["scores"]["midi_sha256"],
                                cues=[dict(section=c["section"],lane=c["lane"],start_seconds=p["attack_seconds"],
                                           end_seconds=p["isolated_until_seconds"]) for c in row["evidence"]
                                      for p in c["patch_evidence"]]))
        if not chosen:
            keep=root/"original"
            keep.mkdir()
            write(keep/"original.mgchart",original)
            write(keep/"original.mid",reference)
        for filename,sha in ((args.source,args.sha256),(args.reference_midi,args.midi_sha256)):
            require(ev.file_hash(filename)==sha.lower(),"original changed before publication")
        report.pop("recommendation",None)
        if report["ranking"]:
            top=report["results"][report["ranking"][0]-1]
            report["best_verified_gain"]=dict(index=top["index"],delta=top["delta"],
                chart=top["scores"]["chart"],midi=top["scores"]["midi"],
                deliverable=top["clears_required_threshold"])
        else:
            report["best_verified_gain"]=None
        report["decision"]="review" if chosen else "retain original"
        report["selection_reason"]=("both scores improved and selection constraints passed" if chosen else
            "no eligible candidate cleared the strict chart threshold" if report["ranking"] else
            "no completed proposal passed all guards and improved both scores")
        report["brief"]="Review only. No installation. Selection requires both gains and any requested strict chart threshold."
        delivered=handoff or [report["baseline"]]
        report["minimum_reader"]="Review34" if any(h["ordered_lanes"] for h in delivered) else None
        report["ordered_lanes"]=sorted({lane for h in delivered for lane in h["ordered_lanes"]})
        report.update(handoff=handoff,handoff_ranking=chosen,selected=chosen[0] if chosen else None,
                      require_above=args.require_above, catalogue_sha256=emit(root/"catalogue.json",observations),
                      runner_sha256=ev.file_hash(Path(__file__)),catalog_reader_sha256=ev.file_hash(Path(catalog.__file__)),
                      elapsed_with_inspection=time.monotonic()-started)
        if "profiles" in report.get("plan",{}):
            report["plan"]["profiles"]={k:{"sha256":ev.file_hash(ev.safe(v))} for k,v in plan["profiles"].items()}
        sha=emit(root/"manifest.json",report)
        # Publish only when all files and checks have completed. Never replace a prior path.
        require(not dest.exists() and not dest.is_symlink(),"output already exists")
        publish_directory(root,dest)
    return dict(path=str(dest),minimum_reader=report["minimum_reader"],ordered_lanes=report["ordered_lanes"],
                progress=report["progress"],manifest_sha256=sha,decision=report["decision"],selected=report["selected"],
                ordered_qualifiers=chosen,primary_complete=True,requested_work_complete=report["requested_work_complete"],
                attribution=report["attribution"],attribution_complete=report["attribution_complete"],
                registered=observations["registered"],elapsed_seconds=time.monotonic()-started,
                best_verified_gain=report["best_verified_gain"],distinct_eligible_midi=report["distinct_eligible_midi"],
                motion_rejections=report["motion_rejections"],raw_dual_gains=report["raw_dual_gains"],
                dual_gains_with_motion_flags=report["dual_gains_with_motion_flags"],
                excluded_only_by_motion=report["excluded_only_by_motion"],distinct_shortlist=report["distinct_shortlist"],
                decisions=[decision(r) for r in report["results"]])


def decision(row):
    result={k:row[k] for k in ("index","status","reason","interaction","delta","motion","clears_required_threshold","threshold") if k in row}
    if "lead_after" in row:
        result["qualifying_leaps"]=row["lead_after"]["qualifying_leaps"]
        result["last_lost_leap"]=row.get("lead_diff",{}).get("last_lost_leap")
    failure=row.get("inspection",{}).get("failure",{})
    if failure.get("kind") in ("overlap","protected MIDI"):
        result["first_conflict"]=failure
    for side,change in row.get("coverage_changes",{}).items():
        if change["lost"] or change["gained"]:
            result.setdefault("metric_changes",{})[side]=change
    return result


def publish_directory(source,destination):
    # Win32 rename refuses existing destinations. Retry only a sharing conflict (32) or a transient access denial (5),
    # which a scanner or indexer holding a just-written file inside the stage causes under load; the destination is
    # checked again before every try.
    delays=(0,.025,.05,.1,.2,.4,.8,1.6,2.4)
    for delay in delays:
        if delay:
            time.sleep(delay)
        require(not destination.exists() and not destination.is_symlink(),"output already exists")
        try:
            source.rename(destination)
            return
        except OSError as error:
            if getattr(error,"winerror",None) not in (5,32) or delay==delays[-1]:
                raise


def failure_text(error):
    if not isinstance(error,OSError):
        return str(error) or "budget expired"
    locations=[Path(path).name[:80] for path in (error.filename,error.filename2) if path]
    return "{} errno={} winerror={} {} {}".format(type(error).__name__,error.errno,
        getattr(error,"winerror",None)," -> ".join(locations),str(error.strerror or "")[:100])


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("source",type=Path)
    for arg in ("reference-midi","edits","deliver"):
        p.add_argument("--"+arg,type=Path,required=True)
    for arg in ("sha256","midi-sha256","lane","lead","weights","dialect"):
        p.add_argument("--"+arg,required=True)
    p.add_argument("--section",required=True,type=int)
    p.add_argument("--lead-section",type=int)
    cr.diagnostic_options(p)
    p.add_argument("--seconds",type=float,default=30)
    p.add_argument("--require-above",type=float)
    p.add_argument("--keep-comparisons",action="store_true")
    p.add_argument("--keep-ineligible",action="store_true",
                   help="keep each ineligible row's candidate pair and refusal record (ineligible-NNN/)")
    for arg in ("roles","plan","patch-check"):
        p.add_argument("--"+arg,type=Path)
    p.add_argument("--bin-dir",type=Path,default=Path(__file__).resolve().parent)
    try:
        print(json.dumps(execute(p.parse_args())))
    except (ValueError,RuntimeError,TypeError,IndexError,KeyError,AttributeError,OSError,cr.BudgetExpired) as e:
        print(json.dumps({"error":failure_text(e)}),file=sys.stderr)
        return 2
    return 0


if __name__=="__main__":
    sys.exit(main())
