"""Exercise native dual-mode paths exclusively with supplied events and exact chart readback."""
from collections import Counter
from functools import lru_cache
import json
from pathlib import Path
import subprocess
import sys
import tempfile

folder=Path(sys.argv[1]).resolve()
sys.path.insert(0,str(folder if (folder/"morph_stdio.py").exists() else Path(__file__).resolve().parents[1]))
import morph_stdio as server
server.BIN_DIR=folder
source=Path("tests/fixtures/chart/funk-002.mgchart")
before=source.read_bytes()

def cli(*args):
    return json.loads(subprocess.check_output([folder/"midigenesis.exe",*args]))

def call(tool,**params):
    reply=server.native("tools/call",name=tool,arguments=params)
    assert not reply.get("isError"),(tool,str(reply.get("content"))[:180])
    return reply["structuredContent"]

@lru_cache(None)
def extract(lane):
    return cli("chart-extract",source,"--dialect","funk","--section","3","--lane",lane,"--boundary-policy","preserve")

families={"arp_":["CLAV","GTL","GTR"],"drums_":["KICK","HATS","SNARE"],"bass_":["BASS"],"comp_":["CLAV","GTL","GTR"]}
catalog=cli("chart-morph","--catalog")["catalog"]
ids=[e["id"] for e in catalog if e["accepts_shape_notes"] and e["id"].startswith(tuple(families))]
assert len(ids)==25
changed=Counter()
aliases={}
with tempfile.TemporaryDirectory() as tmp:
    req=Path(tmp)/"edit.json"
    for name in ids:
        lanes=families[next(f for f in families if name.startswith(f))]
        signatures=[]
        for lane in lanes:
            scope=extract(lane)
            notes=scope["request"]["notes"]
            args=dict(strategy=name,seed=7,bars=len(scope["context"]["metres"]),shape_notes=notes)
            result=call("generator.run",**args)
            assert result["provenance"]["shaped_notes"]==len(notes)
            out=result["notes"]
            assert len(out)==len(notes)
            for existing,new in zip(notes,out):
                assert existing["pitch"]==new["pitch"] and existing["start"]==new["start"],name
                assert 0<new["duration"]<=existing["duration"] and 1<=new["velocity"]<=127
                if name.startswith("drums_"):
                    assert new["duration"]==existing["duration"]
            request=dict(scope["request"],morph=dict(strategy=name,seed=7))
            req.write_text(json.dumps(request),encoding="utf8")
            candidate=cli("chart-morph",req,"--base",source)
            match=call("chart.morph",**dict(request,source=before.decode()))
            assert match==candidate and candidate["midi_tracks"]==28
            diff=candidate["event_changes"]
            for item in diff:
                old=notes[item["index"]-1]
                assert item["pitch"]==old["pitch"] and item["start"]==old["start"]
                assert 0<item["duration"]<=old["duration"]
            changed[name]+=len(diff)
            signatures.append(candidate["source_sha256"])
        aliases.setdefault(tuple(signatures),[]).append(name)
    snare=extract("SNARE")
    counts=[]
    for tolerance in (0,15):
        options=dict(strategy="pc_brush_accents",seed=7,grid_tolerance_ticks=tolerance)
        request=dict(snare["request"],morph=options)
        req.write_text(json.dumps(request),encoding="utf8")
        edited=cli("chart-morph",req,"--base",source)
        assert edited==call("chart.morph",**dict(request,source=before.decode()))
        for item in edited["event_changes"]:
            original=snare["request"]["notes"][item["index"]-1]
            assert all(item[k]==original[k] for k in ("start","duration","pitch"))
        counts.append(len(edited["event_changes"]))
    print("exact and tolerant velocity matches",counts,flush=True)
    assert counts[1]>counts[0]
    assert source.read_bytes()==before
    assert changed["arp_up"] and changed["arp_down"]
    assert all(not {"arp_up","arp_down"}.issubset(names) for names in aliases.values())
    print("changed counts",dict(changed),flush=True)
    print("distinct fingerprints across matching lanes",len(aliases),"shared",[v for v in aliases.values() if len(v)>1])
    assert all(changed.values()),[name for name,n in changed.items() if not n]
