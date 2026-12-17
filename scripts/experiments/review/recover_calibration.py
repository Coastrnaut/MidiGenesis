"""Recover only a verified zero-output failure. Never reissue a completed batch."""
import argparse
from pathlib import Path
import sys
import json
import subprocess

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from review_queue import safe, digest, exclusive, load, require, atomic, fingerprint
from queue_render import configuration,lease,capacity
from calibrate_queue import checked, invoke, evaluate


def verify(request,sha,first_sha,adapter):
    root=request.parent
    require(digest(request)==sha,"different set")
    job=load(request)
    require(job["schema"]=="mg.calibration-set/1" and 1<=len(job["requests"])<=44,"bad calibration set")
    previous=safe(root/("session-"+sha+".json"))
    require(digest(previous)==first_sha,"first attempt identity changed")
    marker=load(previous)
    original=load(root/("set-"+fingerprint(job))/"started.json")
    require(marker["request"]==sha and marker["host"]==original["runtime"] and
            marker["host"]!=adapter[0]["host"]["sha256"],"need a separately pinned corrected host")
    previous_report=load(root/"report.json",32<<20)
    require(previous_report["summary"]["states"]=={"unavailable":len(job["requests"])} and
            previous_report["summary"]["errors"]==["calibration host refused or changed"],
            "earlier run is not a clean pre-launch failure")
    count=0
    for ref in job["requests"]:
        file=checked(ref)
        require(file.parent.parent==root and file.name=="calibration-request.json" and
                not (file.parent/"calibration-response.json").exists() and
                all(p==file for p in file.parent.iterdir()),"possible prior output, refusing repeat")
        count+=len(load(file)["probes"])
    return job,count


def run(args):
    req=safe(args.path)
    root=req.parent
    adapter=configuration(args.renderer,args.renderer_sha256)
    with exclusive(root):
        job,count=verify(req,args.sha256,args.first_marker_sha256,adapter)
        require(count==args.count,"unexpected event count")
        check=root/("corrected-"+adapter[0]["host"]["sha256"]+".json")
        if not check.exists():
            with lease(safe(adapter[0]["lock"])):
                capacity(root)
                require(digest(adapter[1])==adapter[0]["host"]["sha256"],"host drift")
                proof=subprocess.run([sys.executable,"-I","-B",str(adapter[1]),
                                      "--validate-calibration-set",str(req)],timeout=180,
                                     capture_output=True,stdin=subprocess.DEVNULL,check=True)
                atomic(check,json.loads(proof.stdout))
        dry=load(check)
        require(dry["request"]==args.sha256 and dry["no_launch"] and dry["wav_count"]==0
                and dry["host_sha256"]==adapter[0]["host"]["sha256"] and dry["supported"]==count
                and dry["setup_sha256"]==adapter[0]["setup_sha256"] and dry["unavailable"]==0,
                "corrected host needs a fresh dry check")
        receipt=dict(request=args.sha256,first=args.first_marker_sha256,host=adapter[0]["host"]["sha256"],
                     count=count,validation=digest(check))
        previous=safe(root/("recovery-"+args.sha256+".json"))
        attempt=args.sha256
        if args.after_empty_result:
            prior=load(previous)
            earlier=safe(root/("recovered-"+args.sha256+".json"))
            require(prior["request"]==args.sha256 and prior["first"]==args.first_marker_sha256 and
                    prior["host"]!=receipt["host"],"the previous host must be repaired")
            require(digest(earlier)==args.after_empty_result,"old recovery evidence mismatch")
            failed=load(earlier)
            require(failed["summary"]["returned"]==0 and failed["summary"]["failed"]==len(job["requests"])
                    and failed["summary"]["host_error"] and
                    [b["request"] for b in failed["batches"]]==job["requests"] and
                    all("measurements" not in b for b in failed["batches"]),"prior session has results")
            receipt["empty_result"]=args.after_empty_result
            attempt+="-"+args.after_empty_result
        marker=safe(root/("recovery-"+attempt+".json"))
        require(not marker.exists(),"recovery already attempted")
        if not args.authorize_retry:
            print(json.dumps(receipt))
            return
        with marker.open("xb") as f:
            f.write(json.dumps(receipt).encode())
        error=None
        try:
            invoke(req,adapter,False,grouped=True)
        except Exception as exc:
            error=str(exc)
        results=[]
        for ref in job["requests"]:
            path=checked(ref)
            f=path.parent/"calibration-response.json"
            try:
                results.append(dict(request=ref,measurements=evaluate(path,f,adapter)))
            except Exception as exc:
                results.append(dict(request=ref,reason=str(exc)))
        from collections import Counter
        summary=dict(evidence=dict(Counter(m["status"] for b in results for m in b.get("measurements",[]))),
                     failed=sum("reason" in row for row in results),batches=len(results),host_error=error,
                     returned=sum(len(row.get("measurements",[])) for row in results))
        atomic(root/("recovered-"+attempt+".json"),dict(summary=summary,batches=results))
        print(json.dumps(summary))
        return int(bool(error or summary["failed"] or summary["returned"]!=count))


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("path",type=Path)
    p.add_argument("--renderer",type=Path,required=True)
    for arg in ("renderer-sha256","sha256","first-marker-sha256"):
        p.add_argument("--"+arg,required=True)
    p.add_argument("--count",type=int,required=True)
    p.add_argument("--after-empty-result",help="verified digest of an earlier recovery with zero results")
    p.add_argument("--authorize-retry",action="store_true",
                   help="operator has verified no prior rendering and authorized the corrected session")
    sys.exit(run(p.parse_args()))
