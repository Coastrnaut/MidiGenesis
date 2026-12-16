"""Register supplied credited pairs, bind kit inputs and index existing probe evidence."""
import argparse
import ast
import csv
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
import math
from pathlib import Path
import subprocess
import sys

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from review_queue import safe, require, digest, atomic, load, fingerprint, exclusive
from queue_render import capacity
from review_evidence import midi_events
from deliver_review import credit


def pin(path):
    p=safe(path)
    require(p.is_file(),"missing "+p.name)
    return dict(path=str(p),sha256=digest(p))


def table(path,key):
    with safe(path).open(encoding="utf-8-sig",newline="") as stream:
        rows=list(csv.DictReader(stream))
    data={row[key]:row for row in rows}
    require(len(data)==len(rows) and set(data)=={f"{i:03d}" for i in range(1,201)},
            "need exactly one row for each ID 001 through 200")
    return data


def offsets(path):
    # Parse literal lane metadata only. Never execute an installed kit module.
    parsed=ast.parse(safe(path).read_text(encoding="utf-8-sig"))
    definitions=[node.value for node in parsed.body if isinstance(node,ast.Assign)
                 and any(isinstance(t,ast.Name) and t.id=="SYNTHS" for t in node.targets)]
    require(len(definitions)==1 and isinstance(definitions[0],ast.List),"unknown kit layout")
    shifts={}
    for item in definitions[0].elts:
        name=ast.literal_eval(item.elts[0])
        offset=ast.literal_eval(item.elts[3])
        require(type(offset) is int and name not in shifts,"invalid kit offset")
        shifts[name]=offset
    return shifts


def scan(tracks,shifts,levels):
    summary=[]
    for name,track in list(tracks.items())[1:]:
        keys=Counter()
        unmatched=set()
        quiet=set()
        offset=shifts.get(name,0)
        for tick,duration,key,velocity,channel in track["notes"]:
            trigger=key+offset
            require(0<=trigger<=127,"trigger outside MIDI range")
            level=levels.get(name[:2],{}).get(str(trigger))
            keys[trigger]+=1
            if level is None:
                unmatched.add(trigger)
            elif level<=-60:
                quiet.add(trigger)
        summary.append(dict(track=name,attacks=len(track["notes"]),shift=offset,
                            routing="kit offset" if name in shifts else "requires percussion routing",
                            keys=dict(keys),unmeasured=sorted(unmatched),low_probe=sorted(quiet),
                            response="requires event-specific evidence"))
    return summary


def verify_title(row,assignment,settings,exe,shifts,levels,extra):
    ident=row["ID"]
    require(row["Version"] in ("V2","V3") and row["Lead"]==assignment["track"]
            and row["Tracks"]=="28" and row["Gate"]=="Pass","assignment mismatch")
    version=row["Version"].lower()
    folder=safe(assignment["v1"]).parent
    require(folder.name.startswith(ident+" "),"wrong title folder")
    source=safe(folder/("source-"+version+".txt"))
    midis=[f for f in folder.glob("* - "+version+".mid") if "holdout" not in f.name.lower()]
    require(len(midis)==1,"ambiguous installed MIDI")
    midi=safe(midis[0])
    source_ref,midi_ref=pin(source),pin(midi)
    require(source_ref["sha256"]==row["Source_SHA256"] and midi_ref["sha256"]==row["MIDI_SHA256"],
            "installed pair differs from baseline")
    raw=midi.read_bytes()
    require(raw[8:14]==bytes([0,1,0,28,1,224]) and credit(raw)==assignment["credit"],"SMF or credit changed")
    tracks=midi_events(raw)
    require(len(tracks)==28 and list(tracks)[0]=="conductor" and
            all(name.startswith(f"{i:02d} ") for i,name in enumerate(list(tracks)[1:],1)),
            "unexpected track order")
    args=[str(exe),"suggest",str(source),"--reference-midi",str(midi),"--lead",assignment["lead"],
          "--weights","funk","--dialect","funk","--source-sha256",source_ref["sha256"],
          "--midi-sha256",midi_ref["sha256"],"--json"]
    result=subprocess.run(args,stdin=subprocess.DEVNULL,capture_output=True,timeout=45)
    require(result.returncode==0,"native pair verification failed: "+result.stderr.decode(errors="replace")[:200])
    proof=json.loads(result.stdout)
    require(proof["verified"] and proof["hard_gate"] and proof["tracks"]==28
            and proof["reader"]["executable_sha256"]==settings["reader"]["sha256"] and
            proof["track"]==row["Lead"] and proof["lead"]==assignment["lead"],"lead, reader or gate drift")
    for side,key in (("chart","Chart"),("midi","MIDI")):
        require(math.isclose(100*proof[side]["score"],float(row[key]),abs_tol=1e-7),"score drift "+side)
    require(source_ref==pin(source) and midi_ref==pin(midi),"input changed during check")
    return dict(id=ident,version=version,source=source_ref,midi=midi_ref,lead=proof["lead"],
                track=proof["track"],reader=proof["reader"],credit=proof["credit"],
                kit=settings["kit"]["sha256"],mix=fingerprint(extra),mix_files=extra,
                setup=fingerprint(settings),terms={s:sorted(proof[s]["known"]) for s in ("chart","midi")},
                scores={s:proof[s]["score"] for s in ("chart","midi")},
                fixed_timing=proof.get("fixed_timing"),lanes=scan(tracks,shifts,levels),
                scope="reference only",render_authorized=False)


def run(args):
    root=safe(args.workspace)
    root.mkdir(exist_ok=True)
    capacity(root)
    kit=safe(args.reaper)
    exe=safe(HERE/"midigenesis.exe")
    settings={k:pin(v) for k,v in dict(reader=exe,code=Path(__file__),catalog=args.baselines,
        assignments=args.assignments,kit=kit/"kit/kit-funk2.RPP",fx=kit/"kit/fx-funk2.tsv",
        instruments=kit/"kit/kset.tsv",module=kit/"kit.py",ranges=kit/"kit/ranges.json").items()}
    require(settings["catalog"]["sha256"]==args.baselines_sha256 and
            settings["ranges"]["sha256"]==args.ranges_sha256,"baseline or probe digest changed")
    base=table(args.baselines,"ID")
    mapping=table(args.assignments,"id")
    shifts=offsets(kit/"kit.py")
    levels=load(kit/"kit/ranges.json")
    settings["inventory"]=pin(args.inventory)
    require(settings["inventory"]["sha256"]==args.inventory_sha256,"inventory drift")
    inventory=load(safe(args.inventory),32<<20)
    registered={r["id"]:r for r in inventory["titles"]}
    require(len(inventory["titles"])==200 and set(registered)==set(base),"incomplete inventory")
    def check(ident):
        try:
            capacity(root)
            record=registered[ident]
            require(record["lead"]==mapping[ident]["lead"] and record["track"]==base[ident]["Lead"] and
                    record["source"]["sha256"]==base[ident]["Source_SHA256"] and
                    record["midi"]["sha256"]==base[ident]["MIDI_SHA256"],"inventory mismatch")
            extra={"levels":pin(kit/"kit/levels.json")}
            for role,ref in record["mix_overrides"].items():
                extra[role]=pin(ref["path"])
                require(extra[role]["sha256"]==ref["sha256"],"mix drift: "+role)
            for name,item in record["written_lanes"].items():
                require(shifts.get(name,0)==item["offset"],"trigger shift drift")
            key=fingerprint([settings,ident,extra])
            path=safe(root/(key+".json"))
            if path.exists():
                cached=load(path)
                data=cached["reference"]
                require(cached["digest"]==fingerprint([key,data]) and data["id"]==ident,"bad cache")
                for name in ("source","midi"):
                    require(pin(data[name]["path"])==data[name],"stale registered input")
            else:
                data=verify_title(base[ident],mapping[ident],settings,exe,shifts,levels,extra)
                atomic(path,dict(reference=data,digest=fingerprint([key,data])))
            return dict(id=ident,record=pin(path),registered=True,
                        attacks=sum(l["attacks"] for l in data["lanes"]),
                        missing=[[l["track"],k] for l in data["lanes"] for k in l["unmeasured"]],
                        low=[[l["track"],k] for l in data["lanes"] for k in l["low_probe"]])
        except Exception as e:
            return dict(id=ident,registered=False,reason=str(e)[:300])
    with exclusive(root),ThreadPoolExecutor(max_workers=args.workers) as pool:
        rows=list(pool.map(check,sorted(base)))
        require(all(pin(v["path"])==v for v in settings.values()),"settings changed")
        good=[r for r in rows if r["registered"]]
        summary=dict(registered=len(good),failed=len(rows)-len(good),
            attacks=sum(r["attacks"] for r in good),probe_keys=sum(len(v) for v in levels.values()),
            probe_lanes=len(levels),missing_keys=len({tuple(t) for r in good for t in r["missing"]}),
            low_keys=len({tuple(t) for r in good for t in r["low"]}),renders=0)
        document=dict(schema="mg.references/1",summary=summary,settings=settings,titles=rows)
        file=root/("references-"+fingerprint(document)+".json")
        if not file.exists():
            atomic(file,document)
        require(load(file)==document,"reference report changed")
        print(json.dumps(dict(summary,manifest=pin(file))))
        return int(bool(summary["failed"]))


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    for name in ("baselines","assignments","reaper","workspace"):
        p.add_argument("--"+name,type=Path,required=True)
    p.add_argument("--inventory",type=Path,required=True)
    p.add_argument("--inventory-sha256",required=True)
    p.add_argument("--workers",type=int,choices=(1,2),default=1)
    p.add_argument("--baselines-sha256",required=True)
    p.add_argument("--ranges-sha256",required=True)
    sys.exit(run(p.parse_args()))
