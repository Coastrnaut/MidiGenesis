"""One offline call to compare 50 dynamics settings on an existing MG Chart performance."""
import argparse
import json
from pathlib import Path
import sys
import tempfile
import time
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parent))
import chart_review as cr
import review_evidence as ev

STRATEGIES = ("ex_accent_shaping", "ex_phrase_crescendo")
COUNT = 50


def settings(notes, profiles, indices):
    """Scan the blend from original velocities to the requested catalogue profiles."""
    seen = {tuple(n["velocity"] for n in notes)}
    edits, knobs = [], []
    # Cover the whole strength range before refining around quantized duplicates.
    for steps in (25, 50, 100, 200, 400):
        for i in range(1, steps+1):
            if steps > 25 and i % 2 == 0:
                continue
            for name, target in profiles.items():
                velocities = tuple(round(n["velocity"]+(v-n["velocity"])*i/steps)
                                   if j in indices else n["velocity"]
                                   for j,(n,v) in enumerate(zip(notes,target),1))
                if velocities in seen:
                    continue
                seen.add(velocities)
                edits.append({"morph":{"changes":[{"index":j,"velocity":v}
                             for j,v in enumerate(velocities,1) if v!=notes[j-1]["velocity"]]}})
                knobs.append(dict(strategy=name,strength=i/steps))
                if len(edits)==COUNT:
                    return edits,knobs
    return edits,knobs


def morph(source, sha256, dialect, lane, section, lead, weights, strategy="both", seconds=30,
          indices=None, lead_section=None, credit=None, plan=None, patch_check=None, history=None,
          bin_dir=None, replay=None, resume=None):
    start = time.monotonic()
    cr.require(type(seconds) in (int,float) and 0 < seconds <= 30, "seconds must be in (0,30]")
    cr.require(strategy=="both" or strategy in STRATEGIES, "select an existing-part dynamics strategy")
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
        profiles = {}
        for name in STRATEGIES if strategy=="both" else [strategy]:
            cr.require(name in enabled,"disabled or incompatible catalogue entry")
            req = work/"shape.json"
            req.write_text(json.dumps(dict(part["request"],morph={"strategy":name,"seed":0})),encoding="utf-8")
            proposal = runner.call(runner.cli,"chart-morph",req,"--base",base)
            target = [n["velocity"] for n in notes]
            for item in proposal["event_changes"]:
                j = item["index"]-1
                cr.require(all(notes[j][k]==item[k] for k in ("start","pitch","duration")),
                           "dynamics strategy altered note content")
                target[j] = item["velocity"]
            profiles[name] = target
        edits,knobs = settings(notes,profiles,selected)
        if not edits:
            return dict(requested=COUNT,proposed=0,scored=0,distinct=0,eligible=0,complete=False,
                        decision="retain original: no distinct dynamics settings",recommendation=None)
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
        if not complete:
            top=None
        decisions = [dict(index=r["index"],setting=knobs[r["index"]-1],status=r["status"],
                          velocity=r.get("scores",{}).get("velocity"),coverage_changes=r.get("coverage_changes"),range_policy=r.get("range_policy"),
                          reason=r.get("reason"),chart=r.get("scores",{}).get("chart"),
                          midi=r.get("scores",{}).get("midi"),midi_sha256=r.get("scores",{}).get("midi_sha256"),
                          source_sha256=r.get("source_sha256"),delta=r.get("delta")) for r in rows]
        return dict(requested=COUNT,proposed=len(edits),scored=report["counts"]["evaluated"],
                    distinct=distinct,complete=complete,primary_complete=report["primary_complete"],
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
    parser.add_argument("--strategy",choices=["both",*STRATEGIES],default="both")
    parser.add_argument("--seconds",type=float,default=30)
    parser.add_argument("--lead-section",type=int)
    parser.add_argument("--indices",type=lambda text:[int(x) for x in text.split(",")])
    parser.add_argument("--credit")
    for name in ("plan","patch-check","history","bin-dir","resume","replay"):
        parser.add_argument("--"+name,type=Path)
    try:
        result=morph(**vars(parser.parse_args()))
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
