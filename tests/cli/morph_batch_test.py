import hashlib,json,subprocess,sys
from pathlib import Path
folder=Path(sys.argv[1]).resolve()
src=Path("tests/fixtures/chart/funk-002.mgchart").resolve()
original=src.read_bytes()
cmd=[sys.executable,"-I","-B",folder/"morph.py" if (folder/"morph.py").exists() else Path("scripts/morph.py"),
     src,"--sha256",hashlib.sha256(original).hexdigest(),"--dialect","funk","--lane","BASS",
     "--section","3","--lead","GTL","--weights","funk","--bin-dir",folder]
def trial(*args):
    p=subprocess.run(cmd+list(args),capture_output=True,timeout=36)
    assert p.returncode==0, p.stderr[:300]
    result=json.loads(p.stdout)
    print({k:result.get(k) for k in ("proposed","scored","distinct","eligible","complete","decision","elapsed_seconds")})
    assert src.read_bytes()==original
    return result
a=trial()
assert len({r["midi_sha256"] for r in a["decisions"]})==50 and a["complete"]
assert 1<=a["unique_score_pairs"]<=50 and a["velocity_ceiling"]["maximum_joint_span"]>=a["baseline"]["velocity"]["span"]
assert len(a["decisions"])==a["scored"]==a["distinct"]==50
if a["eligible"]:
    best=max((r for r in a["decisions"] if r["status"]=="eligible"),
             key=lambda r:(min(r["delta"].values()),sum(r["delta"].values()),-r["index"]))
    assert best["index"]==a["recommendation"]["index"]
    assert hashlib.sha256(a["recommendation"]["source"].encode()).hexdigest()==best["source_sha256"]
else:
    assert a["recommendation"] is None
b=trial("--indices","1","--strategy","ex_accent_shaping")
assert not b["complete"] and b["recommendation"] is None
c=trial("--seconds","1.5")
assert not c["complete"] and c["recommendation"] is None
print("distinct exports, winner or abstention, limited scope and timeout OK")

server=folder/"morph_stdio.py" if (folder/"morph_stdio.py").exists() else Path("scripts/morph_stdio.py")
args=dict(source=original.decode(),sha256=hashlib.sha256(original).hexdigest(),dialect="funk",lane="BASS",
          section=3,lead="GTL",weights="funk")
def request(i,method,**params):
    return json.dumps(dict(jsonrpc="2.0",id=i,method=method,params=params))
lines=[request(1,"initialize",protocolVersion="2025-11-25"),request(2,"tools/list"),
       request(3,"tools/call",name="morph",arguments=dict(args,bin_dir=".")),
       request(4,"tools/call",name="morph",arguments=args)]
r=subprocess.run([sys.executable,"-I","-B",server,"--bin-dir",folder],input=("\n".join(lines)+"\n").encode(),capture_output=True,timeout=40)
out=[json.loads(line)["result"] for line in r.stdout.splitlines()]
assert out[1]["tools"][0]["name"]=="morph" and out[2]["isError"]
assert not out[3].get("isError"),out[3].get("content")
comparison=out[3]["structuredContent"]
assert comparison["decisions"]==a["decisions"] and comparison["complete"]
assert comparison["recommendation"]==a["recommendation"]
print("MCP and CLI 50/50 identical, paths refused",comparison["elapsed_seconds"])
