"""Check protected chart and native readback on supplied fixtures. Never call the generation path."""
from collections import Counter
from functools import lru_cache
from pathlib import Path
import json
import subprocess
import sys
import tempfile

folder=Path(sys.argv[1]).resolve()
sys.path.insert(0,str(folder if (folder/"morph_stdio.py").is_file() else Path("scripts").resolve()))
import morph_stdio as mcp
mcp.BIN_DIR=folder
src=Path("tests/fixtures/chart/funk-002.mgchart")
raw=src.read_bytes()

def cli(*args):
    return json.loads(subprocess.check_output([folder/"midigenesis.exe",*args]))

def call(name,**params):
    response=mcp.native("tools/call",name=name,arguments=params)
    assert not response.get("isError"),(name,str(response.get("content"))[:180])
    return response["structuredContent"]

@lru_cache(None)
def part(lane):
    return cli("chart-extract",src,"--section","3","--dialect","funk","--lane",lane,"--boundary-policy","preserve")

def prove(editor, lane, path):
    section=part(lane)
    notes=section["request"]["notes"]
    request=dict(section["request"],morph=dict(strategy=editor["id"],seed=7))
    path.write_text(json.dumps(request),encoding="utf8")
    result=cli("chart-morph",path,"--base",src)
    assert result==call("chart.morph",source=raw.decode(),**request)
    assert result["midi_tracks"]==28
    changes=result["event_changes"]
    edited=[dict(n) for n in notes]
    for change in changes:
        i=change["index"]-1
        for field in ("start","pitch","duration","velocity"):
            if field not in editor["edit_fields"].split():
                assert change[field]==notes[i][field],(editor["id"],field)
            edited[i][field]=change[field]
        assert 0.75*notes[i]['duration']<=edited[i]["duration"]<=notes[i]["duration"]
    if editor["edit_constraint"].startswith("velocity ranks:"):
        assert Counter(n["velocity"] for n in notes)==Counter(n["velocity"] for n in edited)
    actual=call("generator.run",strategy=editor["id"],seed=7,bars=len(section["context"]["metres"]),shape_notes=notes)
    assert len(actual["notes"])==len(edited)
    for a,b in zip(actual["notes"],edited):
        assert all(a[k]==b[k] for k in ("start","pitch","duration","velocity")),(editor["id"],lane)
    return len(changes),result["source_sha256"]

entries=cli("chart-morph","--catalog")["catalog"]
tested=[e for e in entries if e["edit_constraint"].startswith(("velocity ranks:","two-bar contour","performance grid:","gate cap:"))]
assert len(tested)>=55
counts={}
signatures={}
with tempfile.TemporaryDirectory() as tmp:
    for entry in tested:
        n=entry["id"]
        samples=[prove(entry,lane,Path(tmp)/"edit.json") for lane in ("BASS","CLAV")]
        counts[n]=sum(t[0] for t in samples)
        signatures.setdefault(tuple(t[1] for t in samples),[]).append(n)
print("Checked",len(counts),"changed",sum(v>0 for v in counts.values()),"distinct",len(signatures))
print("No change",[k for k,v in counts.items() if v==0],"shared",[a for a in signatures.values() if len(a)>1])
assert raw==src.read_bytes()
assert all(counts.values()) and len(signatures)==len(counts)
