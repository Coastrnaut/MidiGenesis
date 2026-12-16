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

def policy_checks(tmp):
    scope=part("BASS")
    orig=scope["request"]["notes"]
    first=orig[0]
    key=first["pitch"]
    base=["chart-morph",src,"--dialect","funk","--section","3","--lane","BASS"]
    def proposal(rule,indices=(1,),profile=None):
        op=dict(policy=rule)
        args=base+["--policy",json.dumps(rule)]
        if indices:
            args.extend(["--indices",",".join(map(str,indices))])
            op["indices"]=list(indices)
        if profile:
            args.extend(["--strategy",profile,"--seed","7"])
            op.update(strategy=profile,seed=7)
        out=cli(*args)
        assert out==call("chart.morph",**scope["request"],source=raw.decode(),morph=op)
        assert out["midi_tracks"]==28
        return out
    def refuse(*args):
        r=subprocess.run([folder/"midigenesis.exe",*args],capture_output=True)
        assert r.returncode and not r.stdout, args[-1]
    for policy,want in [({"transpose":-12},21),({"transpose_degrees":1},35),({"invert":key+1},key+2),
                        ({"clamp_range":[60,71]},69),({"map_keys":[[key,key+1]]},key+1),
                        ({"raise_below":key+1},key+12),({"lower_above":key-1},key-12)]:
        out=proposal(policy)
        assert len(out["event_changes"])==1 and out["event_changes"][0]==dict(first,index=1,pitch=want)
    rules=[{"drop_keys":[key]},{"keep_range":[key+1,127]},{"min_velocity":first["velocity"]+1},
           {"max_velocity":first["velocity"]-1},{"min_duration":first["duration"]+1},
           {"max_duration":first["duration"]-1},{"silence":[[first["start"],first["start"]+first["duration"]]]}]
    for rule in rules:
        out=proposal(rule)
        assert out["note_count"]==len(orig)-1 and out["omissions"][0]["index"]==1
        assert out["omissions"][0]["reason"]==next(iter(rule))
    assert not proposal({"min_velocity":first["velocity"],"min_duration":first["duration"]})["omissions"]
    # Duplicate one fixture event in memory and protect the unselected original.
    duplicate=dict(policy=dict(deduplicate=True),changes=[dict(first,index=2)],indices=[2])
    merged=call("chart.morph",**scope["request"],source=raw.decode(),morph=duplicate)
    assert merged["omissions"][0]["index"]==2 and merged["note_count"]==len(orig)-1
    for rule in ({"min_velocity":128},{"transpose":-48},{"drop_keys":[]},{"invert":60,"transpose":1},
                 {"silence":[[5,1]]},{"map_keys":[[key,1],[key,2]]},{"scope":"changed"},{"bogus":1}):
        refuse(*base,"--policy",json.dumps(rule))
    refuse(*base,"--policy",'{"keep_range":[127,127]}')
    refuse(*base,"--policy",'{"transpose":1}',"--source-sha256","0"*64)
    shifts={"transpose":-12}
    dest=Path(tmp)/"proposal.mgchart"
    args=base+["--policy",json.dumps(shifts),"--indices","1"]
    preview=cli(*args)
    refuse(*args,"--out",dest)
    refuse(*args,"--out",dest,"--approve-sha256","0"*64)
    assert not dest.exists()
    assert cli(*args,"--out",dest,"--approve-sha256",preview["source_sha256"])==preview
    refuse(*args,"--out",dest,"--approve-sha256",preview["source_sha256"])
    assert dest.read_bytes()==preview["source"].encode()
    # Compare identical source and shift, varying only the editor and its scope.
    rule_only=proposal({"transpose":-1},None)
    counts=[]
    for profile in ("prime_degrees","pell_rhythm","thue_morse_rhythm"):
        solo=cli(*base,"--strategy",profile,"--seed","7")
        both=proposal({"transpose":-1,"scope":"changed"},None,profile)
        default=proposal({"transpose":-1},None,profile)
        assert default["source_sha256"]==both["source_sha256"]
        uniform=proposal({"transpose":-1,"scope":"selection"},None,profile)
        changed={n["index"] for n in solo["event_changes"]}
        assert both["policy_target_count"]==len(changed)
        assert {n["index"] for n in both["event_changes"]}==changed
        assert all(n["pitch"]==orig[n["index"]-1]["pitch"]-1 for n in both["event_changes"])
        assert len(uniform["event_changes"])==len(rule_only["event_changes"])==len(orig)
        counts.append((profile,len(changed)))
    print("15 policies checked. Uniform targets",len(orig),"editor targets",counts,flush=True)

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
assert len(tested)>=62
counts={}
signatures={}
with tempfile.TemporaryDirectory() as tmp:
    policy_checks(tmp)
    for entry in tested:
        n=entry["id"]
        samples=[prove(entry,lane,Path(tmp)/"edit.json") for lane in ("BASS","CLAV")]
        counts[n]=sum(t[0] for t in samples)
        signatures.setdefault(tuple(t[1] for t in samples),[]).append(n)
print("Checked",len(counts),"changed",sum(v>0 for v in counts.values()),"distinct",len(signatures))
print("No change",[k for k,v in counts.items() if v==0],"shared",[a for a in signatures.values() if len(a)>1])
assert raw==src.read_bytes()
assert all(counts.values()) and len(signatures)==len(counts)
