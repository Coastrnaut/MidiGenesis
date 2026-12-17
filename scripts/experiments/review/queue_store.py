"""Workspace-private selection with compare-and-swap recovery under the workspace lease."""
import os
from pathlib import Path
import shutil
import uuid

from review_queue import atomic, digest, fingerprint, load, require, safe


def validate_files(files):
    for name,sha in files.items():
        path=safe(name)
        require(path.is_file() and digest(path)==sha,"evidence drift: "+path.name)


def location(root,title):
    store=safe(root/("title-"+fingerprint(title)))
    store.mkdir(exist_ok=True)
    return store


def verify_pointer(store,pointer):
    if pointer is None:
        return
    folder=safe(store/pointer["generation"])
    require(folder.parent==store and digest(safe(folder/"receipt.json"))==pointer["receipt"],
            "private receipt changed")
    receipt=load(folder/"receipt.json")
    require(receipt["hashes"]==pointer["hashes"],"private pair mismatch")
    validate_files({folder/name:sha for name,sha in pointer["hashes"].items()})
    return receipt


def recover(store):
    current=store/"current.json"
    journal=store/"switch.json"
    state=load(current) if current.exists() else None
    if journal.exists():
        entry=load(journal)
        require(state in (entry["before"],entry["after"]),"unexpected pointer during recovery")
        if entry["state"]=="pending":
            verify_pointer(store,entry["before"])
            if state==entry["after"]:
                atomic(current,entry["before"])
                state=entry["before"]
            atomic(journal,dict(entry,state="rolled_back"))
        elif entry["state"]=="verified" and state==entry["after"]:
            try:
                verify_pointer(store,state)
            except (ValueError,OSError,KeyError,TypeError):
                verify_pointer(store,entry["before"])
                atomic(current,entry["before"])
                atomic(journal,dict(entry,state="rolled_back"))
                raise ValueError("private selection damaged, prior pointer restored")
        else:
            require(entry["state"]=="rolled_back" and state==entry["before"],"stale switch")
    verify_pointer(store,state)
    return state


def publish(store,key,parent,paths,hashes,files,summary,precheck):
    before=recover(store)
    previous=verify_pointer(store,before)
    if previous and previous["key"]==key:
        require(before["hashes"]==hashes and previous["summary"]==summary,"decision drift")
        validate_files(files)
        precheck()
        return False
    require(before is None or before["hashes"]==parent,"stale private parent")
    require(set(paths)==set(hashes)=={"take.mgchart","take.mid"},"bad pair")
    folder=store/uuid.uuid4().hex
    folder.mkdir()
    validate_files(files)
    for name,source in paths.items():
        with safe(source).open("rb") as src,(folder/name).open("xb") as dest:
            shutil.copyfileobj(src,dest)
            dest.flush()
            os.fsync(dest.fileno())
    receipt=folder/"receipt.json"
    atomic(receipt,dict(key=key,parent=parent,hashes=hashes,summary=summary,prior=before,
                        evidence={str(k):v for k,v in files.items()}))
    after=dict(generation=folder.name,hashes=hashes,receipt=digest(receipt))
    verify_pointer(store,after)
    current=store/"current.json"
    journal=store/"switch.json"
    switch=dict(before=before,after=after,state="pending")
    precheck()
    require((load(current) if current.exists() else None)==before,"parent moved")
    atomic(journal,switch)
    try:
        atomic(current,after)
        require(load(current)==after,"switch readback failed")
        verify_pointer(store,after)
        validate_files(files)
        precheck()
        atomic(journal,dict(switch,state="verified"))
    except Exception:
        recover(store)
        raise
    return True
