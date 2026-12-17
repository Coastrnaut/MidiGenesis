"""Checks against existing notes only, plus synthetic measurement records."""
from pathlib import Path
import json,sys,subprocess,tempfile
import os  # MG-3618 (F11): hashes come from mg_evidence review-serve in the binary folder
os.environ.setdefault("MG_BIN_DIR", str(Path(sys.argv[1]).resolve()))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from review_evidence import bytes_hash as _sha  # noqa: E402
folder=Path(sys.argv[1]).resolve()
scripts=folder if (folder/"catalog_review.py").is_file() else Path(__file__).resolve().parents[1]
source=Path("tests/fixtures/chart/funk-002.mgchart")
raw=source.read_bytes()
sha=_sha(raw)
sys.path.insert(0,str(scripts))
import catalog_review as cat
scopes=[dict(lane="BASS",section=3,role="bass"),dict(lane="CLAV",section=2,role="piano"),
        dict(lane="BASS",section=2,role="bass")]
plan=dict(all_lanes=["start","velocity"])
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)/"scopes.json"
    p.write_text(json.dumps(dict(scopes=scopes,plan=plan)))
    result=json.loads(subprocess.check_output([sys.executable,"-I","-B",scripts/"catalog_review.py",source,
            "--sha256",sha,"--dialect","funk","--lead","BASS","--scopes",p,"--bin-dir",folder]))
    assert result["registered"]==len({x["id"] for x in result["entries"]})>=292
    assert result["midi_exports"]==0 and sum(result["counts"].values())==result["registered"]
    for x in result["entries"]:
        assert x["reason"] or x["events"]
        assert all(not set(fields).intersection(plan["all_lanes"]) for fields in x["available"].values())
    print("live registry:",result["counts"],"distinct",result["distinct_reviews"])
    rpc=dict(jsonrpc="2.0",id=1,method="tools/call",params=dict(name="morph.opportunities",
        arguments=dict(source=raw.decode(),sha256=sha,dialect="funk",lead="BASS",scopes=scopes,plan=plan)))
    m=json.loads(subprocess.check_output([sys.executable,"-I","-B",scripts/"morph_stdio.py","--bin-dir",folder],
        input=json.dumps(rpc).encode()+b"\n"))
    assert m["result"]["structuredContent"]==result
    assert source.read_bytes()==raw
    # Role-labelled measurement records only. Never write or generate music.
    lines=[]
    for lane,role in [("SOLO","winds"),("SAX","winds"),("BASS","bass")]:
        events=[dict(e,lane=lane,role=role,section=3,id=lane+e["id"],lead=lane=="SOLO")
                for e in result["events"].values() if e["lane"]=="BASS" and e["section"]==3]
        lines.append(sorted(events,key=lambda e:e["start"]))
    registry=json.loads(subprocess.check_output([folder/"midigenesis.exe","chart-morph","--catalog"]))["catalog"]
    out=cat.classify(registry,lines)
    assert all(any(r["manual_review"] and r["effect"]==k for r in out["entries"])
               for k in ("release","spacing","response"))
    print("MCP equals CLI, linked wind/bass diagnostics, locks and source integrity OK")
    original=Path(tmp)/"original.mid"
    subprocess.run([folder/"midigenesis.exe","midi-export",source,"--dialect","funk","--out",original,
                    "--credit","local fixture"],check=True,capture_output=True)
    edits=Path(tmp)/"edits.json"
    edits.write_text(json.dumps([{"bundle":[dict(section=3,index=1,start=1,duration=106,velocity=110)]}]))
    expected=_sha(original.read_bytes())
    for strict in (False, True):
        dest=Path(tmp)/("strict" if strict else "ordinary")
        command=[sys.executable,"-I","-B",scripts/"deliver_review.py",source,"--sha256",sha,
                 "--midi-sha256",expected,"--reference-midi",original,"--edits",edits,
                 "--lane","BASS","--lead","GTL","--section","3","--dialect","funk","--weights","funk",
                 "--bin-dir",folder,"--deliver",dest]
        if strict:
            command.extend(["--require-above","1"])
        proof=json.loads(subprocess.check_output(command))
        manifest=dest/"manifest.json"
        contents=manifest.read_bytes()
        assert _sha(contents)==proof["manifest_sha256"]
        r=json.loads(contents)
        assert r["ranking"]==[1]
        if strict:
            assert not r["handoff"] and (dest/"original/original.mid").read_bytes()==original.read_bytes()
        else:
            assert r["selected"]==1
            for key,sha_key in [("chart","source_sha256"),("midi","midi_sha256")]:
                assert _sha((dest/r["handoff"][0][key]).read_bytes())==r["handoff"][0][sha_key]
        assert subprocess.run(command,capture_output=True).returncode!=0 and manifest.read_bytes()==contents
    assert source.read_bytes()==raw
    print("verified pairs, strict abstention and prior folder refusal OK")
