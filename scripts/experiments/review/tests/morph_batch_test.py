import json,subprocess,sys
from pathlib import Path
import os  # MG-3618 (F11): hashes come from mg_evidence review-serve in the binary folder
os.environ.setdefault("MG_BIN_DIR", str(Path(sys.argv[1]).resolve()))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from review_evidence import bytes_hash as _sha  # noqa: E402
folder=Path(sys.argv[1]).resolve()
src=Path("tests/fixtures/chart/funk-002.mgchart").resolve()
original=src.read_bytes()
cmd=[sys.executable,"-I","-B",folder/"morph.py" if (folder/"morph.py").exists() else (Path(__file__).resolve().parents[1]/"morph.py"),
     src,"--sha256",_sha(original),"--dialect","funk","--lane","BASS",
     "--section","3","--lead","GTL","--weights","funk","--bin-dir",folder]
def trial(*args):
    p=subprocess.run(cmd+list(args),capture_output=True,timeout=96)  # MG-3641: --seconds defaults to 90
    assert p.returncode==0, p.stderr[:300]
    result=json.loads(p.stdout)
    print({k:result.get(k) for k in ("proposed","scored","distinct","eligible","complete","decision","elapsed_seconds")})
    assert src.read_bytes()==original
    return result
expanded=trial("--strategy","all")
audit=expanded["catalogue"]
assert audit["registered"]>=292 and len(audit["direct"])>=60
assert set(audit["active"])|set(audit["skipped"])==set(audit["direct"])
print("all performance profiles",len(audit["direct"]),len(audit["active"]),flush=True)
assert expanded["complete"] and len({r["setting"]["strategy"] for r in expanded["decisions"]})>=3
limited=trial("--strategy","prime_degrees","--max-strength","0.08")
assert limited["scored"] and all(0<x["setting"]["strength"]<=.08 for x in limited["decisions"])
assert limited["catalogue"]["max_strength"]==.08 and limited["primary_complete"]
zero=trial("--strategy","prime_degrees","--max-strength","0.000001")
assert not zero["proposed"] and "strength cap" in zero["catalogue"]["skipped"]["prime_degrees"]
policy={"transpose":-1,"match":{"pitch":[0,127]}}
directed=trial("--strategy","prime_degrees","--max-strength","0.08","--policy",json.dumps(policy))
assert directed["scored"] and all(r["policy_targets"]==r["pitch_changes"]>0
    for r in directed["decisions"] if r.get("chart") is not None)
part=json.loads(subprocess.check_output([folder/"midigenesis.exe","chart-extract",src,"--dialect","funk",
    "--lane","BASS","--section","3","--boundary-policy","preserve"]))
hit=part["request"]["notes"][0]
incoming={"transpose":-1,"silence":[[hit["start"],hit["start"]+hit["duration"]]]}
early=trial("--strategy","prime_degrees","--max-strength","0.08","--input-policy",json.dumps(incoming))
assert early["scored"] and all(r["omitted_count"]>0 and r["pitch_changes"]>0
    for r in early["decisions"] if r.get("chart") is not None)
a=trial()
assert len({r["midi_sha256"] for r in a["decisions"]})==50 and a["complete"]
assert 1<=a["unique_score_pairs"]<=50 and a["velocity_ceiling"]["maximum_joint_span"]>=a["baseline"]["velocity"]["span"]
assert len(a["decisions"])==a["scored"]==a["distinct"]==50
if a["eligible"]:
    best=max((r for r in a["decisions"] if r["status"]=="eligible"),
             key=lambda r:(min(r["delta"].values()),sum(r["delta"].values()),-r["index"]))
    assert best["index"]==a["recommendation"]["index"]
    assert _sha(a["recommendation"]["source"].encode())==best["source_sha256"]
else:
    assert a["recommendation"] is None
b=trial("--indices","1","--strategy","ex_accent_shaping")
assert not b["complete"] and b["recommendation"] is None
assert b["completion_reason"]=="finite_settings" and not b["timed_out"]
focus=["ex_articulation_contrast","ex_accent_shaping"]
pins=[dict(strategy=focus[0],strength=1/6)]
pinned=trial("--focus",",".join(focus),"--pins",json.dumps(pins))
assert pinned["pinned"][0]["index"]==1 and pinned["pinned"][0]["midi_sha256"]==pinned["decisions"][0]["midi_sha256"]
assert set(d["setting"]["strategy"] for d in pinned["decisions"])==set(focus)
assert pinned["decisions"][0]["setting"]==pins[0]
assert sum(r["requested"] for r in pinned["catalogue"]["coverage"].values())==50
assert sum(r["pending"] for r in pinned["catalogue"]["coverage"].values())==0
c=trial("--seconds","1.5")
assert not c["complete"] and c["recommendation"] is None and c["timed_out"]
print("distinct exports, winner or abstention, limited scope and timeout OK")

server=folder/"morph_stdio.py" if (folder/"morph_stdio.py").exists() else (Path(__file__).resolve().parents[1]/"morph_stdio.py")
args=dict(source=original.decode(),sha256=_sha(original),dialect="funk",lane="BASS",
          section=3,lead="GTL",weights="funk")
def request(i,method,**params):
    return json.dumps(dict(jsonrpc="2.0",id=i,method=method,params=params))
lines=[request(1,"initialize",protocolVersion="2025-11-25"),request(2,"tools/list"),
       request(3,"tools/call",name="morph",arguments=dict(args,bin_dir=".")),
       request(4,"tools/call",name="morph",arguments=args),
       request(5,"tools/call",name="morph",arguments=dict(args,strategy="all")),
       request(6,"tools/call",name="morph",arguments=dict(args,strategy="all",plan={"all_lanes":["start","velocity","duration"]})),
       request(7,"tools/call",name="morph",arguments=dict(args,focus=focus,pins=pins)),
       request(8,"tools/call",name="morph",arguments=dict(args,focus=["ex_accent_shaping"],pins=pins)),
       request(9,"tools/call",name="morph",arguments=dict(args,strategy="prime_degrees",max_strength=.08)),
       request(10,"tools/call",name="morph",arguments=dict(args,focus=focus,pins=pins,max_strength=.08)),
       request(11,"tools/call",name="morph",arguments=dict(args,strategy="prime_degrees",max_strength=.08,policy=policy)),
       request(12,"tools/call",name="morph",arguments=dict(args,strategy="prime_degrees",max_strength=.08,input_policy=incoming))]
r=subprocess.run([sys.executable,"-I","-B",server,"--bin-dir",folder],input=("\n".join(lines)+"\n").encode(),capture_output=True,timeout=115)
out=[json.loads(line)["result"] for line in r.stdout.splitlines()]
assert out[1]["tools"][0]["name"]=="morph" and out[2]["isError"]
assert not out[3].get("isError"),out[3].get("content")
assert out[4]["structuredContent"]["decisions"]==expanded["decisions"]
assert out[5]["structuredContent"]["proposed"]==0
assert out[6]["structuredContent"]["decisions"]==pinned["decisions"]
assert out[7]["isError"] and out[9]["isError"]
assert out[8]["structuredContent"]["decisions"]==limited["decisions"]
assert out[10]["structuredContent"]["decisions"]==directed["decisions"]
assert out[11]["structuredContent"]["decisions"]==early["decisions"]
comparison=out[3]["structuredContent"]
assert comparison["decisions"]==a["decisions"] and comparison["complete"]
assert comparison["recommendation"]==a["recommendation"]
print("MCP and CLI 50/50 identical, paths refused",comparison["elapsed_seconds"])
