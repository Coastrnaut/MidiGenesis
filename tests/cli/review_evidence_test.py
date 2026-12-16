"""Integration checks for supplied-edit review. No model, playback or project writes."""
import hashlib
import json
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile
import wave

ROOT = Path(__file__).resolve().parents[2]
BIN = Path(sys.argv[1]).resolve()
SCRIPT = BIN/"chart_review.py" if (BIN/"chart_review.py").exists() else ROOT/"scripts/chart_review.py"
SRC = ROOT/"tests/fixtures/chart/funk-002.mgchart"
SHA = hashlib.sha256(SRC.read_bytes()).hexdigest()


def run(edits, plan, *args):
    (tmp/"edits.json").write_text(json.dumps(edits))
    (tmp/"plan.json").write_text(json.dumps(plan))
    cmd = [sys.executable, "-I","-B",SCRIPT,SRC,"--sha256",SHA,"--lane","BASS","--section","3",
           "--lead","GTL","--dialect","funk","--weights","funk","--bin-dir",BIN,
           "--plan",tmp/"plan.json","--edits",tmp/"edits.json",*args]
    proc = subprocess.run(cmd,capture_output=True,timeout=36)
    assert proc.returncode == 0, proc.stderr[:500]
    assert SHA == hashlib.sha256(SRC.read_bytes()).hexdigest()
    return json.loads(proc.stdout)


def check():
    a = dict(section=3,index=1,velocity=110,group="A")
    b = dict(section=2,lane="CLAV",index=2,velocity=75,group="B")
    edits = [dict(bundle=[a,b])]
    plan = dict(goal=.9, hypothesis="linked hand edits",repeat=True,
                windows=[dict(lane="BASS",section=3,label="A"),dict(lane="CLAV",section=2,label="B")])
    preview = run(edits, plan, "--scope-only")
    assert len(preview["scopes"]) == 2
    event_id = preview["scopes"][0]["events"][0]["id"]
    lock = dict(lane="BASS",section=3,id=event_id,fields=["velocity"])
    denied = run(edits,dict(plan, locks=[lock]))
    assert denied["results"][0]["status"]=="refused"
    plan["locks"] = [dict(lock,fields=["start","pitch","release"])]
    baseline = run(edits,plan,"--history",tmp/"history")
    row = baseline["results"][0]
    assert "scores" in row, row.get("reason")
    assert len(row["remove_one"])==2 and "interaction" in row
    assert baseline["control"]["repeated"] and baseline["control"]["noop_midi"]
    assert len(row["windows"]) == 2 and row["evidence"][0]["events"][0]["id"]==event_id
    assert len(row["evidence"])==2 and row["evidence"][0]["patch_evidence"][0]["attack"]
    saved=json.loads(subprocess.check_output([sys.executable,"-I","-B",SCRIPT.with_name("review_evidence.py"),
                                              baseline["history_record"]]))
    assert saved["source_sha256"]==SHA and saved["requested"]==1
    again=run(edits,plan,"--history",tmp/"history")
    assert again["cache"]["hits"]>0 and again["proof"]==baseline["proof"]
    resumed=run(edits,plan,"--resume",baseline["history_record"])
    assert resumed["resumed"]==1 and resumed["proof"]==baseline["proof"]
    replay=run(edits,plan,"--replay",baseline["history_record"])
    assert replay["replay"]["match"], replay["replay"]
    drift=run(edits,dict(plan,goal=.91),"--replay",baseline["history_record"])
    assert not drift["replay"]["match"] and drift["recommendation"] is None
    partial=run(edits*8,{}, "--seconds","1.4","--history",tmp/"partial")
    assert partial["timed_out"] and partial["pending"]>0
    continued=run(edits*8,{}, "--resume",partial["history_record"])
    assert continued["completed"]==8 and continued["resumed"]==partial["completed"]
    assert continued["attribution"]["pending"]==0
    print("linked lanes, per-field locks, contexts, omissions, repeat control, cache and drift OK")

    calibration=dict(kit="kit",plugin_state="state",articulation="normal",id="probe",date="2026-12-16",offset=12,gain_db=0)
    profile=tmp/"patch.json"
    profile.write_text(json.dumps(dict(dialect="funk",lane="BASS",patch="test",calibration=calibration,
                                      velocity_bands=[dict(key=45,low=110,high=110,db=-114.8)],floor_db=-80)))
    test = dict(kit=dict(BASS=calibration),profiles=dict(BASS=str(profile)))
    one = [dict(bundle=[dict(a,start=1,duration=106)])]
    quiet=run(one,test)["results"][0]
    assert quiet["status"]=="calibrated patch refusal",quiet["status"]
    probe=quiet["evidence"][0]["patch_evidence"][0]
    assert probe["trigger"]==45 and probe["written"]==33
    test["kit"]["BASS"]=dict(calibration,plugin_state="other")
    unknown=run(one,test)["results"][0]
    assert unknown["patch_check"]["status"]=="unverified" and unknown["status"]=="eligible"
    valid=run(one,{},"--history",tmp/"history")
    restored=run(one,{},"--resume",valid["history_record"])
    assert restored["recommendation"]==valid["recommendation"]
    assert valid["counts"]["distinct_eligible_midi"]==1 and valid["leader_changes"][0]["seconds"]>0
    file=tmp/"take.mgchart"
    file.write_bytes(valid["recommendation"]["source"].encode())
    supplied=dict(path=str(file),sha256=hashlib.sha256(file.read_bytes()).hexdigest(),changes=one[0]["bundle"])
    tested=run([dict(alternative=supplied)],{})
    assert tested["results"][0]["scores"]==valid["results"][0]["scores"]
    supplied["sha256"]="0"*64
    rejected=run([dict(alternative=supplied)],{})
    assert rejected["results"][0]["status"]=="refused"
    print("calibration offset, stale state and supplied TAKE proof OK")
    if shutil.which("ffmpeg"):
        # Nonmusical noise for a local metering control.
        noise=tmp/"control.wav"
        with wave.open(str(noise),"wb") as w:
            w.setparams((2,2,48000,0,"NONE",""))
            w.writeframes(random.Random(7).randbytes(48000*4))
        item=dict(wav=str(noise),sha256=hashlib.sha256(noise.read_bytes()).hexdigest(),kit="fixture",mix="fixture",
                  origin=0,midi_sha256=valid["baseline"]["midi_sha256"])
        stems=dict(item,target_stem=item,backing_stem=item)
        pair=dict(index=1,before=stems,after=stems,start=0,seconds=1,rests=[[.1,.2]],attacks=[[.3,.4]])
        audio=run([{"transpose":0}],dict(audio=[pair,dict(pair,after=dict(item,mix="different"))]))["audio"]
        assert "before" in audio[0],audio
        assert audio[0]["masking"]["before"]["mean_backing_minus_target_db"] == 0
        assert audio[0]["before"]==audio[0]["after"] and audio[1]["status"]=="inconclusive"
        print("nonmusical WAV control and mismatched mix rejection OK")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder)
        check()
