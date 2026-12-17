"""Inspect completed, digest-bound private calibration batches without taking a render lease."""
import argparse
from collections import Counter
import json
import math
from pathlib import Path
import sys
import wave

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from review_queue import binding, digest, load, require, safe, fingerprint


def inspect_batch(file,expected_setup,used):
    request=load(file)
    require(request["schema"]=="mg.calibration/1" and
            request["key"]==file.parent.name==fingerprint({k:v for k,v in request.items() if k!="key"}),
            "unexpected calibration request")
    response=safe(file.parent/"calibration-response.json")
    if not response.exists():
        return [],len(request["probes"])
    result=load(response)
    require(result["schema"]=="mg.calibration-evidence/1" and
            result["request_sha256"]==digest(file) and result["setup_sha256"]==expected_setup,
            "mismatched response or kit")
    measured=[]
    for probe,item in zip(request["probes"],result["results"],strict=True):
        require(probe["id"]==item["id"] and item["id"] not in used,"event mismatch")
        used.add(item["id"])
        detail=dict(id=probe["id"],title=probe["title"],track=probe["track"],
                    trigger=probe["trigger"],written=probe["written"],velocity=probe["velocity"],
                    attack_seconds=probe["attack"],tick=probe["tick"],controllers=probe["controllers"],duration=probe["duration"],
                    mix_sha256=probe["mix_sha256"],midi_sha256=probe["midi"]["sha256"])
        if item["status"]=="unavailable":
            measured.append(dict(detail,status="unavailable",reason=item["reason"]))
            continue
        require(item["status"]=="measured" and item["trigger"]==probe["trigger"],"unexpected trigger")
        sound=safe(item["wav"])
        require(sound.is_relative_to(file.parent) and sound.suffix.lower()==".wav" and
                sound not in used and sound.stat().st_nlink==1 and digest(sound)==item["sha256"],
                "missing, reused or changed waveform")
        used.add(sound)
        with wave.open(str(sound),"rb") as stream:
            rate=stream.getframerate()
            require(stream.getnchannels()==2 and stream.getsampwidth()==3 and rate==44100,
                    "expected the registered 24-bit stereo 44.1 kHz setup")
            start=round((probe["attack"]-item["origin"])*rate)
            count=round(rate*.5)
            require(0<=start and start+count<=stream.getnframes()<=rate*3,"out-of-bounds probe")
            stream.setpos(start)
            raw=stream.readframes(count)
            require(len(raw)==count*6,"short PCM")
            peak=max(abs(int.from_bytes(raw[i:i+3],"little",signed=True)) for i in range(0,len(raw),3))
        db=20*math.log10(max(peak/(1<<23),1e-9))
        status="clipping risk" if peak>=8388607 else "low" if db<=-60 else "response"
        measured.append(dict(detail,status=status,peak_dbfs=db,wav_sha256=item["sha256"],
                             route=item.get("route"),emitted_control=item.get("emitted_control")))
    return measured,0


def inspect(path,expected,setup):
    path=safe(path)
    require(digest(path)==expected,"set digest changed")
    group=load(path)
    require(group["schema"]=="mg.calibration-set/1","expected a calibration set")
    observations=[]
    pending=finished=0
    failures=[]
    used=set()
    for n,ref in enumerate(group["requests"],1):
        try:
            require(safe(ref["path"]).is_relative_to(path.parent),"wrong request directory")
            file=binding(path.parent,ref,8<<20)
            rows,left=inspect_batch(file,setup,used)
            pending+=left
            finished+=int(left==0)
            observations.extend(rows)
        except (ValueError,TypeError,KeyError,EOFError,OSError,wave.Error) as error:
            failures.append(dict(batch=n,error=str(error)))
    return dict(set_sha256=expected,setup=setup,completed_batches=finished,
                total_batches=len(group["requests"]),returned=len(observations),pending=pending,
                invalid=failures,counts=dict(Counter(x["status"] for x in observations)),
                events=observations)


def expression_window(track,event,seconds):
    """Describe MIDI expression over the measured half second and the remaining gate."""
    tick=event["tick"]
    start=seconds(tick)
    end=seconds(tick+event["duration"])
    changes=[(seconds(t)-start,v) for t,n,v in track["controls"]
             if n==11 and tick<t<tick+event["duration"]]
    attack=event["controllers"].get("11")
    emitted=(event.get("emitted_control") or {}).get("11")
    values=[] if attack is None else [attack]
    values.extend(v for dt,v in changes if dt<=.5)
    first=changes[0] if changes else None
    # Do not infer the patch's response or later peak from an unrendered sustain.
    rising=bool(values and min(values)<=32 and max(values)>values[0] and end-start>.5)
    return dict(at_attack=attack,emitted_at_attack=emitted,
                next_ms=None if first is None else first[0]*1000,
                next_value=None if first is None else first[1],
                minimum=min(values,default=None),maximum=max(values,default=None),
                gate_seconds=end-start,opening_swell=rising,
                plateau="unmeasured" if end-start>.5 else "within measured interval")


def evidence_index(registry,observations):
    from review_evidence import midi_events,state,event_times
    records={row["id"]:row for row in registry["titles"]}
    require(len(records)==200 and len(records)==len(registry["titles"]),"bad title inventory")
    grouped={}
    for event in observations:
        grouped.setdefault(event["title"],[]).append(event)
    require(grouped.keys()<=records.keys(),"unknown source title")
    for ident,events in grouped.items():
        record=load(binding(Path.cwd(),records[ident]["record"],8<<20))
        info=record["reference"]
        require(info["id"]==ident and info["setup"]==fingerprint(registry["settings"]),
                "source routing drift")
        for item in info["mix_files"].values():
            binding(Path.cwd(),item,32<<20)
        binding(Path.cwd(),info["source"],262144)
        midi=binding(Path.cwd(),info["midi"],32<<20)
        tracks=midi_events(midi.read_bytes())
        seconds=event_times(tracks["conductor"])
        lanes={lane["track"]:lane for lane in info["lanes"]}
        for event in events:
            lane=lanes[event["track"]]
            track=tracks[event["track"]]
            key=event["written"]
            tick=event["tick"]
            note=(tick,event["duration"],key,event["velocity"])
            require(sum(n[:4]==note for n in track["notes"])==1 and
                    abs(event["attack_seconds"]-seconds(tick))<1e-7 and
                    key+lane["shift"]==event["trigger"] and
                    state(track,tick)["values"]==event["controllers"] and
                    info["midi"]["sha256"]==event["midi_sha256"] and
                    info["mix"]==event["mix_sha256"],"probe does not match registered source "+ident)
            event["expression"]=expression_window(track,event,seconds)
            if event["status"]=="low" and event["expression"]["opening_swell"]:
                event["caution"]="quiet opening of expression swell, later response unknown"
    return records


def reconcile(path,result,receipt):
    """Cross-check the renderer and verifier using actual PCM rather than status counts."""
    detail=load(safe(receipt),128<<20)
    if "session" in detail.get("summary",{}):
        require(detail["summary"]["session"]["sha256"]==result["set_sha256"],"unrelated session")
    else:
        require(not detail["summary"]["host_error"] and not detail["summary"]["failed"],
                "unresolved renderer failure")
    observations={e["id"]:e for e in result["events"]}
    batches=load(path)["requests"]
    require(not result["invalid"] and not result["pending"] and len(observations)==result["returned"]
            and len(batches)==len(detail["batches"]),"missing or repeated observations")
    verified=set()
    for expected,item in zip(batches,detail["batches"]):
        require(item["request"]==expected,"wrong batch order or digest")
        for row in item.get("measurements",item.get("results",[])):
            event=observations[row["id"]]
            require(row["id"] not in verified,"duplicate receipt event")
            verified.add(row["id"])
            if row["status"]=="unavailable":
                event.update(final="unavailable",reason=row["reason"])
                continue
            require(row["event"]["id"]==event["id"] and row["wav"]["sha256"]==event["wav_sha256"]
                    and row["setup"]==result["setup"] and
                    abs(event["peak_dbfs"]-row["peak_dbfs"])<=1e-6,
                    "measurement or sample identity drift")
            require(row["status"] in ("measured","low","clipping risk"),"unknown measurement")
            if row["status"]=="measured":
                require(event["status"]=="response" and row["true_peak_dbtp"]<0
                        and row["rail_samples"]==0,"invalid response")
            event.update(final=row["status"],true_peak_dbtp=row["true_peak_dbtp"])
    require(verified==observations.keys(),"receipt omits events")
    result["reconciled"]=dict(sha256=digest(receipt),verified=len(verified),
                              outcomes=dict(Counter(x["final"] for x in observations.values())))


def export(result,directory):
    import csv
    import tempfile
    from review_queue import atomic
    output=safe(directory)
    require(not output.exists(),"choose a new evidence directory")
    require(result.get("reconciled") and result.get("coverage"),"need coverage and reconciled receipts")
    with tempfile.TemporaryDirectory(dir=output.parent,prefix="calibration-") as staging:
        folder=Path(staging)
        atomic(folder/"evidence.json",result)
        with (folder/"titles.tsv").open("x",encoding="utf8",newline="") as stream:
            writer=csv.writer(stream,delimiter="\t")
            writer.writerow(["title","attacks","missing_or_low_keys","tested_here","same_key_elsewhere",
                             "low_or_uncertain_here","unresolved_keys"])
            for title in result["coverage"]["titles"]:
                counts=title["observations"]
                writer.writerow([title["id"],title["attacks"],title["missing_or_low"],
                                 title["event_count"],sum(v for k,v in counts.items() if k.startswith("other_title_")),
                                 title["exceptions"],counts.get("pending_or_unavailable",0)])
        with (folder/"events.tsv").open("x",encoding="utf8",newline="") as stream:
            fields=("title","track","tick","attack_seconds","duration","written","trigger","velocity",
                    "controllers","route","peak_dbfs","true_peak_dbtp","final","caution","at_attack",
                    "next_ms","next_value","minimum","maximum","gate_seconds","opening_swell",
                    "plateau","id","wav_sha256")
            writer=csv.writer(stream,delimiter="\t")
            writer.writerow(fields)
            for event in result["events"]:
                row=dict(event,**event.get("expression",{}))
                writer.writerow([row.get(k) for k in fields])
        atomic(folder/"checksums.json",{f:digest(folder/f) for f in ("evidence.json","titles.tsv","events.tsv")})
        require(not output.exists(),"directory appeared during export")
        folder.rename(output)


def coverage(path,result):
    """A key match elsewhere never certifies a different performance."""
    first=load(binding(path.parent,load(path)["requests"][0],8<<20))
    registry=load(binding(path.parent,first["references"],32<<20),32<<20)
    evidence_index(registry,result["events"])
    matched={(x["track"],x["trigger"]):x for x in result["events"]}
    titles=[]
    for row in registry["titles"]:
        missing={tuple(v) for k in ("low","missing") for v in row[k]}
        keys=Counter()
        for key in missing:
            observation=matched.get(key)
            if not observation:
                keys["pending_or_unavailable"]+=1
            elif observation["title"]==row["id"]:
                keys["source_event_"+observation["status"]]+=1
            else:
                keys["other_title_"+observation["status"]]+=1
        direct=[x for x in result["events"] if x["title"]==row["id"]]
        titles.append(dict(id=row["id"],missing_or_low=len(missing),observations=dict(keys),
                           event_count=len(direct),attacks=row["attacks"],
                           exceptions=sum(x.get("final",x["status"]) not in ("measured","response") for x in direct)))
    return dict(titles=titles,scope="Only the source event is measured. Check other states separately.")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path",type=Path)
    parser.add_argument("--sha256",required=True)
    parser.add_argument("--setup-sha256",required=True)
    parser.add_argument("--coverage",action="store_true")
    parser.add_argument("--detail",action="store_true")
    parser.add_argument("--receipt",type=Path)
    parser.add_argument("--export",type=Path)
    args=parser.parse_args()
    result=inspect(args.path,args.sha256,args.setup_sha256)
    if args.receipt:
        reconcile(safe(args.path),result,safe(args.receipt))
    if args.coverage or args.export:
        result["coverage"]=coverage(safe(args.path),result)
    if args.export:
        export(result,args.export)
        if not args.coverage:
            del result["coverage"]
    if not args.detail:
        del result["events"]
    print(json.dumps(result,allow_nan=False))
    sys.exit(2 if result["invalid"] else 3 if result["pending"] else 0)
