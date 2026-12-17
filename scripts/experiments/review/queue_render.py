"""Opt-in, pinned, local isolated renderer bridge. Jobs cannot choose a command."""
from contextlib import contextmanager
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

from review_queue import binding, digest, load, paused, require, safe


def capacity(path):
    require(not paused(),"QUIET")
    require(shutil.disk_usage(path).free>=2*(1<<30),"low disk space")
    if os.name=="nt":
        import ctypes
        buf=(ctypes.c_ulonglong*8)()
        buf[0]=ctypes.sizeof(buf)
        require(ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(buf)) and
                buf[2]>=max(8*(1<<30),.15*buf[1]),"memory pressure")


@contextmanager
def lease(lock,timeout=300):
    require(lock.name=="one.lock" and lock.is_file(),"missing existing renderer lease")
    deadline=time.monotonic()+timeout
    with lock.open("r+b") as stream:
        while True:
            try:
                if os.name=="nt":
                    import msvcrt
                    stream.seek(0)
                    msvcrt.locking(stream.fileno(),msvcrt.LK_NBLCK,1)
                else:
                    import fcntl
                    fcntl.flock(stream,fcntl.LOCK_EX|fcntl.LOCK_NB)
                break
            except OSError:
                if time.monotonic()>=deadline:
                    raise TimeoutError("renderer busy")
                time.sleep(.25)
        require(not paused(),"QUIET")
        yield


def configuration(path,sha):
    path=safe(path)
    require(sha and digest(path)==sha,"renderer configuration changed")
    cfg=load(path)
    require(set(cfg)=={"host","setup_sha256","lock","seconds","rate"} and
            type(cfg["seconds"]) is int and 1<=cfg["seconds"]<=7200 and
            cfg["rate"] in (44100,48000,88200,96000),"invalid trusted renderer settings")
    host=binding(path.parent,cfg["host"],2<<20)
    require(host.name=="host.py" and Path(cfg["lock"]).is_absolute(),"wrong host or lease")
    return cfg,host


def dispatch(request,response,renderer):
    cfg,host=renderer
    pin=digest(request)
    data=load(request)
    require(cfg["setup_sha256"]==data["objective"]["setup_sha256"],"wrong frozen setup")
    with lease(safe(cfg["lock"])):
        for attempt in range(2):
            capacity(request.parent)
            require(digest(host)==cfg["host"]["sha256"] and pin==digest(request),"host/request drift")
            for take in [data["reference"],*data["candidates"]]:
                require(digest(safe(take["path"]))==take["sha256"],"render MIDI changed")
            if response.exists():
                return
            # All persistent WAVs and the atomic receipt belong beside the request.
            with tempfile.TemporaryDirectory(dir=request.parent,prefix="host-work-") as tmp:
                env=dict(os.environ,TMP=tmp,TEMP=tmp)
                try:
                    result=subprocess.run([sys.executable,"-I","-B",str(host),str(request)],
                        cwd=tmp,env=env,stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,
                        stderr=subprocess.PIPE,timeout=cfg["seconds"],
                        creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0))
                except subprocess.TimeoutExpired as exc:
                    # A host must own its children in a kill-on-close job.
                    if attempt or response.exists():
                        raise TimeoutError("isolated host timeout") from exc
                    continue
            if result.returncode==75 and not attempt and not response.exists():
                continue
            if result.returncode:
                raise RuntimeError(f"isolated host exit {result.returncode}: "+
                                   result.stderr.decode("utf8","replace").strip()[-600:])
            require(response.is_file(),"isolated host returned no receipt")
            require(digest(host)==cfg["host"]["sha256"] and digest(request)==pin,"host or request drift")
            return
        raise TimeoutError("host retries exhausted")


def cache_key(request,adapter):
    from review_queue import fingerprint
    cfg,_=adapter
    return fingerprint(dict(host=cfg["host"]["sha256"],setup=cfg["setup_sha256"],
                            rate=cfg["rate"],midi=request["reference"]["sha256"],
                            kit=request["kit"],mix=request["mix"],role="reference",
                            objective=request["objective"]))


def reference_cache(file,adapter,response=None):
    from queue_evidence import validate_binding
    from review_queue import atomic
    req=load(file)
    root=safe(file.parent.parent/"reference-cache")
    root.mkdir(exist_ok=True)
    cache=safe(root/(cache_key(req,adapter)+".json"))
    sha=req["reference"]["sha256"]
    if response is None:
        if not cache.exists() or "cached_reference" in req:
            return
        sides=load(cache)
    else:
        sides=load(response,32<<20)["takes"][sha]
        if "cached_reference" in req:
            require(sides==req["cached_reference"],"host replaced pinned reference")
    files={}
    require(len(sides)==2 and len({s["pass_id"] for s in sides})==2,"invalid reference repeats")
    for side in sides:
        fmt=validate_binding(side,req,sha,files)
        require(fmt[0]==adapter[0]["rate"],"cached sample rate differs")
    if response is None:
        atomic(file,dict(req,cached_reference=sides))
    elif not cache.exists():
        atomic(cache,sides)


def bounded(req):
    windows=req["objective"]["windows"]
    first=min(w["start"] for w in windows)
    last=max(w["start"]+w["seconds"] for w in windows)
    require(last-max(0,first-2)<=12,"test spans more than 12 seconds")
    require(sum(len(c["probes"]) for c in req["candidates"])<=8,"isolated probe budget exceeded")
    for c in req["candidates"]:
        require(c["changes"] and all(any(w["role"]=="changed" and w["start"]<=at<w["start"]+w["seconds"]
                    for w in windows) for at in c["changes"]),"objective misses supplied changes")
    return first,last


def preflight(request,adapter):
    """Exercise only a separately pinned host's no-launch validation entry."""
    import json
    cfg,host=adapter
    pin=digest(request)
    data=load(request)
    bounded(data)
    require(cfg["setup_sha256"]==data["objective"]["setup_sha256"],"wrong frozen setup")
    with lease(safe(cfg["lock"])):
        capacity(request.parent)
        require(digest(host)==cfg["host"]["sha256"],"host drift")
        with tempfile.TemporaryDirectory(dir=request.parent,prefix="validation-") as tmp:
            child=subprocess.run([sys.executable,"-I","-B",str(host),"--validate",str(request)],
                                 capture_output=True,stdin=subprocess.DEVNULL,timeout=min(120,cfg["seconds"]),
                                 cwd=tmp,env=dict(os.environ,TMP=tmp,TEMP=tmp),
                                 creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0))
        require(child.returncode==0,"private host rejected validation")
        result=json.loads(child.stdout)
        require(result["no_launch"] is True and result["wav_count"]==0 and result["staged_inputs_exact"]
                and result["request"]==pin==digest(request) and result["setup"]==cfg["setup_sha256"]
                and result["rate"]==cfg["rate"] and 0<result["end"]-result["origin"]<=12
                and digest(host)==cfg["host"]["sha256"],"invalid no-launch receipt")
        return result
