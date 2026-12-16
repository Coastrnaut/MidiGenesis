"""Build bounded calibration work from actual supplied MIDI events, then verify isolated evidence."""
import argparse
from collections import Counter
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from review_queue import atomic,binding,digest,exclusive,fingerprint,load,require,safe
from register_queue import pin
from queue_render import capacity,lease,configuration
from review_evidence import midi_events,event_times,state
from queue_evidence import Budget
import review_audio


def checked(ref,maximum=32<<20):
    return binding(Path.cwd(),ref,maximum)


def requests(ref,all_keys=False):
    data=load(checked(ref),32<<20)
    require(data["schema"]=="mg.references/1" and data["summary"]["registered"]==200,
            "need complete 200-title reference registration")
    settings=data["settings"]
    for item in settings.values():
        checked(item,2<<30)
    pool={}
    titles={}
    for item in data["titles"]:
        info=load(checked(item["record"]))["reference"]
        require(info["id"]==item["id"] and info["setup"]==fingerprint(settings),"wrong registration")
        checked(info["source"])
        for file in info["mix_files"].values():
            checked(file)
        tracks=midi_events(checked(info["midi"]).read_bytes())
        seconds=event_times(tracks["conductor"])
        missing=set()
        for lane in info["lanes"]:
            name=lane["track"]
            targets=(set(map(int,lane["keys"])) if all_keys else
                     set(lane["unmeasured"]+lane["low_probe"]))
            if not targets:
                continue
            track=tracks[name]
            missing.update((name,key) for key in targets)
            for tick,duration,pitch,velocity,channel in track["notes"]:
                trigger=pitch+lane["shift"]
                if trigger not in targets:
                    continue
                require(0<=trigger<=127,"invalid trigger")
                k=(name,trigger)
                # Select a real, moderate-velocity example deterministically.
                order=(abs(velocity-88),-duration,item["id"],tick)
                if k not in pool or order<pool[k][0]:
                    pool[k]=(order,dict(title=info["id"],midi=info["midi"],track=name,
                        tick=tick,duration=duration,written=pitch,velocity=velocity,trigger=trigger,
                        controllers=state(track,tick)["values"],attack=seconds(tick),
                        mix_files=info["mix_files"],mix_sha256=info["mix"]))
        titles[info["id"]]=sorted(missing)
    entries=[]
    for k,(_,event) in sorted(pool.items()):
        event["id"]=fingerprint([event,settings["kit"],settings["fx"]])
        entries.append(event)
    require(set(pool)==set().union(*map(set,titles.values())),"missing source event")
    for i in range(0,len(entries),8):
        batch=dict(schema="mg.calibration/1",kit=settings["kit"]["sha256"],
                   mix=settings["fx"]["sha256"],settings=settings["inventory"],
                   references=ref,probes=entries[i:i+8])
        yield dict(batch,key=fingerprint(batch)),titles


def invoke(request,adapter,dry,grouped=False):
    cfg,host=adapter
    pin_hash=digest(request)
    flag="--validate-calibration" if dry else "--calibrate"
    if grouped:
        flag+="-set"
    with lease(safe(cfg["lock"])):
        for turn in range(2):
            capacity(request.parent)
            require(digest(request)==pin_hash and digest(host)==cfg["host"]["sha256"],"drift before dispatch")
            try:
                with tempfile.TemporaryDirectory(dir=request.parent,prefix="host-work-") as temp:
                    child=subprocess.run([sys.executable,"-I","-B",str(host),flag,str(request)],
                        stdin=subprocess.DEVNULL,capture_output=True,timeout=cfg["seconds"],cwd=temp,
                        env=dict(os.environ,TMP=temp,TEMP=temp),creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0))
            except subprocess.TimeoutExpired:
                if turn or grouped or (request.parent/"calibration-response.json").exists():
                    raise
                continue
            if child.returncode==75 and not grouped and not turn and not (request.parent/"calibration-response.json").exists():
                continue
            if child.returncode:
                error=child.stderr.decode("utf8","replace").strip()
                diagnostic=dict(exit_code=child.returncode,host=cfg["host"]["sha256"],request=pin_hash,
                                mode=flag,stderr=error[-4096:])
                marker=request.parent/("failure-"+fingerprint(diagnostic)+".json")
                if not marker.exists():
                    atomic(marker,diagnostic)
                raise RuntimeError(f"host exit {child.returncode}: {error[-600:]} ({marker.name})")
            require(digest(request)==pin_hash and digest(host)==cfg["host"]["sha256"],
                    "host or request changed")
            if dry:
                response=json.loads(child.stdout)
                require(response.get("no_launch") is True and response.get("wav_count")==0 and
                        response.get("request")==pin_hash,"invalid validation receipt")
                atomic(request.with_suffix(".dry.json"),response)
            return


def evaluate(request,response,adapter):
    job=load(request)
    receipt=load(response)
    require(receipt["schema"]=="mg.calibration-evidence/1" and receipt["request_sha256"]==digest(request)
            and receipt["setup_sha256"]==adapter[0]["setup_sha256"],"unbound calibration evidence")
    results=[]
    files=set()
    for event,out in zip(job["probes"],receipt["results"],strict=True):
        require(out["id"]==event["id"],"probe identity drift")
        if out["status"]=="unavailable":
            results.append(dict(id=event["id"],status="unavailable",reason=out["reason"]))
            continue
        require(out["status"]=="measured" and event["trigger"]==out["trigger"],"wrong trigger")
        path=safe(out["wav"])
        require(path.is_relative_to(request.parent) and path not in files and path.stat().st_nlink==1,
                "probe outside private job or duplicate")
        files.add(path)
        with wave.open(str(path),"rb") as wav:
            require(wav.getframerate()==adapter[0]["rate"] and wav.getnchannels()==2 and
                    wav.getsampwidth()==3 and wav.getnframes()<=2*wav.getframerate(),"probe format drift")
        checked(event["midi"])
        for ref in event["mix_files"].values():
            checked(ref)
        binding=dict(out,midi_sha256=event["midi"]["sha256"])
        require(digest(path)==out["sha256"],"changed probe WAV")
        summary=dict(id=event["id"],event=event,wav=pin(path),route=out.get("route"),
                     emitted_control=out.get("emitted_control"),setup=receipt["setup_sha256"])
        try:
            m=review_audio.window(binding,event["midi"]["sha256"],event["attack"],.5,Budget(30).remaining,{})
            status="measured" if m["peak_dbfs"]>-60 else "low"
            if m["rail_samples"] or m["true_peak_dbtp"]>=0:
                status="clipping risk"
            results.append(dict(summary,status=status,peak_dbfs=m["peak_dbfs"],
                                true_peak_dbtp=m["true_peak_dbtp"],rail_samples=m["rail_samples"]))
        except (ValueError,TimeoutError,subprocess.TimeoutExpired) as exc:
            results.append(dict(summary,status="unavailable",reason=str(exc)))
    return results


def dispatch_set(root,requests,adapter,dry):
    descriptor=dict(schema="mg.calibration-set/1",requests=requests)
    folder=safe(root/("set-"+fingerprint(descriptor)))
    folder.mkdir(exist_ok=True)
    path=safe(root/("calibration-set-"+fingerprint(descriptor)+".json"))
    if not path.exists():
        atomic(path,descriptor)
    require(load(path)==descriptor,"calibration set drift")
    if adapter:
        for r in requests:
            checked(r)
        if not dry:
            # A failure after any output needs a fresh set of the remaining jobs.
            require(not (folder/"started.json").exists(),"incomplete previous session")
            atomic(folder/"started.json",dict(runtime=adapter[0]["host"]["sha256"]))
        invoke(path,adapter,dry,grouped=True)
    return pin(path)


def main(args):
    root=safe(args.workspace)
    require(bool(args.renderer)==bool(args.renderer_sha256),"supply renderer with its digest")
    adapter=configuration(args.renderer,args.renderer_sha256) if args.renderer else None
    require(adapter or not args.batch_budget,"pin a calibration host before dispatch")
    require(0<=args.batch_budget<=200,"invalid batch budget")
    root.mkdir(exist_ok=True)
    require(not root.is_relative_to(HERE),"use a private workspace outside the tool directory")
    ref=pin(args.references)
    require(ref["sha256"]==args.references_sha256,"wrong registration digest")
    mode=dict(references=ref,all_keys=args.all_keys,tool=digest(Path(__file__)))
    marker=safe(root/"calibration.json")
    if not marker.exists():
        require(not any(root.iterdir()),"use a fresh calibration workspace")
        atomic(marker,mode)
    require(load(marker)==mode,"different calibration job")
    with exclusive(root):
        capacity(root)
        records=[]
        titles={}
        remaining=args.batch_budget
        pending=[]
        failures=[]
        group=None
        for job,titles in requests(ref,args.all_keys):
            d=safe(root/job["key"])
            d.mkdir(exist_ok=True)
            req=safe(d/"calibration-request.json")
            if not req.exists():
                atomic(req,job)
            require(load(req)==job,"request changed")
            response=safe(d/"calibration-response.json")
            row=dict(request=pin(req),count=len(job["probes"]),status="pending")
            try:
                if args.session and not response.exists() and (remaining or not adapter):
                    require(not (d/"dispatch.json").exists(),"prior dispatch incomplete")
                    pending.append(pin(req))
                    remaining-=1
                elif remaining and not response.exists():
                    stamp=d/"dispatch.json"
                    require(not stamp.exists(),"prior dispatch incomplete")
                    if not args.validate_only:
                        atomic(stamp,dict(request=digest(req),host=adapter[0]["host"]["sha256"]))
                    remaining-=1
                    invoke(req,adapter,args.validate_only)
                    if args.validate_only:
                        row["status"]="staged"
                if response.exists():
                    require(adapter,"need original pinned host for measurement")
                    results=evaluate(req,response,adapter)
                    row.update(status="returned",results=results,receipt=pin(response))
                elif row["status"]!="staged" and (d/"dispatch.json").exists():
                    raise ValueError("missing calibration response")
            except Exception as exc:
                row.update(status="unavailable",reason=str(exc)[:200])
            records.append(row)
        if pending:
            try:
                group=dispatch_set(root,pending,adapter,args.validate_only)
            except Exception as e:
                failures.append(str(e)[:300])
            for row in records:
                if row["request"] not in pending:
                    continue
                req=checked(row["request"])
                response=safe(req.parent/"calibration-response.json")
                try:
                    if response.exists() and adapter:
                        results=evaluate(req,response,adapter)
                        row.update(status="returned",results=results,receipt=pin(response))
                    elif adapter and args.validate_only and not failures:
                        row["status"]="staged"
                    elif adapter:
                        row.update(status="unavailable",reason="incomplete calibration session")
                except Exception as e:
                    row.update(status="unavailable",reason=str(e)[:200])
        summary=dict(session=group,errors=failures,titles=len(titles),selected_keys=sum(r["count"] for r in records),
                     batches=len(records),states=dict(Counter(r["status"] for r in records)),
                     evidence=dict(Counter(x["status"] for r in records for x in r.get("results",[]))))
        atomic(root/"report.json",dict(summary=summary,batches=records,keys_by_title=titles,
            scope="Measurements apply only to the exact supplied event, plugin state and mix."))
        print(json.dumps(summary))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace",type=Path,required=True)
    parser.add_argument("--references",type=Path,required=True)
    parser.add_argument("--references-sha256",required=True)
    parser.add_argument("--all-keys",action="store_true")
    parser.add_argument("--renderer",type=Path)
    parser.add_argument("--renderer-sha256")
    parser.add_argument("--session",action="store_true")
    parser.add_argument("--validate-only",action="store_true")
    parser.add_argument("--batch-budget",type=int,default=0)
    main(parser.parse_args())
