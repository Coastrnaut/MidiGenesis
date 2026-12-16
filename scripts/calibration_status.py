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
                    tick=probe["tick"],controllers=probe["controllers"],duration=probe["duration"],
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


def coverage(path,result):
    """A key match elsewhere never certifies a different performance."""
    first=load(binding(path.parent,load(path)["requests"][0],8<<20))
    registry=load(binding(path.parent,first["references"],32<<20),32<<20)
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
        titles.append(dict(id=row["id"],missing_or_low=len(missing),observations=dict(keys)))
    return dict(titles=titles,scope="Only the source event is measured. Check other states separately.")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path",type=Path)
    parser.add_argument("--sha256",required=True)
    parser.add_argument("--setup-sha256",required=True)
    parser.add_argument("--coverage",action="store_true")
    parser.add_argument("--detail",action="store_true")
    args=parser.parse_args()
    result=inspect(args.path,args.sha256,args.setup_sha256)
    if args.coverage:
        result["coverage"]=coverage(safe(args.path),result)
    if not args.detail:
        del result["events"]
    print(json.dumps(result,allow_nan=False))
    sys.exit(2 if result["invalid"] else 3 if result["pending"] else 0)
