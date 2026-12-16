"""Check the offline experiment protocol using supplied private plans only."""
import base64
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def cli(folder,plan,workspace,*flags):
    args=[str(folder/"midigenesis.exe"),"experiment"]
    if plan:
        args.append(str(plan))
    p=subprocess.run([*args,"--workspace",str(workspace),*flags],capture_output=True,timeout=120)
    assert p.returncode in (0,3),p.stderr[-500:]
    return json.loads(p.stdout)


def signature(result):
    return [(row["id"],row["state"],row.get("alias"),row.get("status"),row.get("scores"),
             row.get("source_sha256"),row.get("coverage")) for row in result["decisions"]]


def contract(folder):
    sys.path.insert(0,str(folder))
    import experiment as ex
    from unittest.mock import Mock,patch
    import deliver_review as delivery
    transient=OSError(13,"sharing violation","x"*600+"/input",None,"output")
    transient.winerror=32
    assert "winerror=32 input -> output" in delivery.failure_text(transient)
    source=Mock()
    with tempfile.TemporaryDirectory() as tmp,patch.object(delivery.time,"sleep"):
        dest=Path(tmp)/"publish"
        source.rename.side_effect=[transient,None]
        delivery.publish_directory(source,dest)
        assert source.rename.call_count==2
        for failure in (PermissionError("denied"),transient):
            source.rename.reset_mock()
            source.rename.side_effect=failure
            try:
                delivery.publish_directory(source,dest)
            except OSError as error:
                assert error is failure
            else:
                raise AssertionError("failed rename reported success")
            assert source.rename.call_count==(5 if failure is transient else 1)
        dest.mkdir()
        try:
            delivery.publish_directory(source,dest)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted occupied destination")
    ref=dict(lane="L",section=1)
    batch=dict(id="A",section=2,edits=[dict(morph=dict(changes=[dict(index=i+1)])) for i in range(50)])
    plan=dict(reference=ref,morph_batches=[dict(batch,id=v) for v in "ABCD"])
    rows=ex.expand(plan,folder,True)
    assert len(rows)==200 and rows[-1]["id"]=="D-50"
    assert rows[0]["bundle"]==[dict(index=1,lane="L",section=2)]
    for bad in (dict(batch,file={}),dict(batch,edits=batch["edits"]*2),
                dict(batch,edits=[dict(morph=dict(strategy="invalid"))])):
        try:
            ex.expand(dict(plan,morph_batches=[bad]),folder,True)
        except ValueError:
            continue
        raise AssertionError("unsafe batch accepted")
    r=dict(state="completed",scores={},dual=False,strict=False,delta=dict(chart=0,midi=0),
           status="both scores must improve",eligible=False,coverage={})
    assert ex.observed(r)=={"tie","scored","no_gain"}
    assert ex.observed(dict(state="completed"))=={"refused"}
    baseline=dict(chart=.70,midi=.70,midi_sha256="before")
    row=dict(status="eligible",comparable=True,coverage_changes={},
             scores=dict(chart=.90,midi=.80,midi_sha256="after",hard_gate=True))
    assert not ex.q.eligible(row,baseline)
    row["scores"]["chart"]+=1e-12
    assert ex.q.eligible(row,baseline)


def exercise(b,p,out):
    contract(b)
    primary=cli(b,p,out/"serial","--workers","1")
    parallel=cli(b,p,out/"parallel")
    warm=cli(b,p,out/"parallel")
    assert signature(primary)==signature(parallel)==signature(warm)
    assert primary["primary_complete"] and primary["best_verified_gain"]=="choice3"
    assert not primary["recommendation"] and primary["counts"]["aliases"]==1
    assert warm["counts"]["cache_hits"]==3
    assert [round(x["scores"]["chart"]*100,3) for x in primary["decisions"][:3]]==[79.768,79.768,81.515]
    print("linked loss -> gain",primary["elapsed"],parallel["elapsed"],warm["elapsed"],flush=True)
    server=subprocess.Popen([sys.executable,"-I","-B",str(b/"morph_stdio.py"),"--bin-dir",str(b),
                             "--handoff-root",str(out)],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    def rpc(name,args):
        request=dict(jsonrpc="2.0",id=1,method=name,params=args)
        server.stdin.write(json.dumps(request).encode()+b"\n")
        server.stdin.flush()
        result=json.loads(server.stdout.readline())
        assert "result" in result,str(result)[:300]
        return result["result"]
    def call(**kw):
        x=rpc("tools/call",dict(name="chart.experiment",arguments=kw))
        assert "structuredContent" in x,str(x)[:400]
        return x["structuredContent"]
    try:
        assert "chart.experiment" in {x["name"] for x in rpc("tools/list",{})["tools"]}
        plan=json.loads(p.read_bytes())
        ref=plan.pop("reference")
        for name in ("source","midi"):
            item=ref.pop(name)
            data=(p.parent/item["path"]).read_bytes()
            if name=="source":
                ref.update(source=data.decode(),sha256=item["sha256"])
            else:
                ref.update(reference_base64=base64.b64encode(data).decode(),midi_sha256=item["sha256"])
        m=call(plan=plan,inputs=ref)
        assert signature(m)==signature(primary),str(m)[:500]
        status=call(action="status",run_id=m["run_id"])
        assert status["stop"]==m["stop"]
        print("stdio parity",m["elapsed"],flush=True)
        batches=copy.deepcopy(plan)
        raw=batches.pop("choices")
        batches["morph_batches"]=[dict(id="linked",edits=[dict(bundle=c["bundle"]) for c in raw])]
        multi=call(plan=batches,inputs=ref,budget={"deep":True,"workers":1})
        assert multi["batches"]["linked"]["aliases"]==1 and multi["limit"]==200
        assert multi["best_comparisons"]==["linked-03"]
        assert [s[1:] for s in signature(multi)[:3]]==[s[1:] for s in signature(primary)[:3]]
        mixed=copy.deepcopy(plan)
        mixed["choices"]=[dict(bundle=raw[2]["bundle"],id="A",control=True),dict(raw[2],id="B",round=2,when={"A":"dual"})]
        shared=call(plan=mixed,inputs=ref)
        assert shared["counts"]["scored"]==1 and shared["ranking"]==["B"]
        assert shared["verified"][0]["id"]=="B" and shared["decisions"][1]["alias"]=="A"
        assert shared["verified_controls"][0]["id"]=="A" and shared["controls_complete"]
        queued=call(action="start",plan=plan,inputs=ref)
        call(action="cancel",run_id=queued["run_id"])
        for _ in range(300):
            s=call(action="status",run_id=queued["run_id"])
            if s.get("stop") not in ("running","round complete","queued"):
                break
            time.sleep(.05)
        assert s["stop"]=="cancelled" and s["recommendation"] is None,str(s)[:500]
        assert signature(call(action="resume",run_id=queued["run_id"]))==signature(primary)
        print("cancel and resume",flush=True)
    finally:
        server.stdin.close()
        server.wait(timeout=30)
    for name in ("006-EvidenceTie","147-EvidenceLeap","058-EvidenceOrder","001"):
        result=cli(b,p.parent/("exp-"+name+".json"),out/name)
        assert result["primary_complete"],str(result)[:400]
        if name=="001":
            assert result["shortlist"]==["choice3","choice4"] and len(result["verified"])==2
        if name=="006-EvidenceTie":
            assert result["counts"]["distinct_scores"]==1 and result["counts"]["distinct_midi"]==2
            assert [x["contacts"] for x in result["decisions"]]==[17,0]
        if name=="147-EvidenceLeap":
            assert result["decisions"][0]["coverage"]["chart"]["lost"]==["melody.leap_recovery"]
        if name=="058-EvidenceOrder":
            assert result["verified"][0]["reader"]=="Review34"
        print(name,result["stop"],flush=True)


if __name__=="__main__":
    if len(sys.argv)==2:
        contract(Path(sys.argv[1]).resolve())
        sys.exit(0)
    with tempfile.TemporaryDirectory(prefix="mg-experiment-") as tmp:
        exercise(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),Path(tmp))
