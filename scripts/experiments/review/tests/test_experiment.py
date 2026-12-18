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
        denied=OSError(13,"access denied","stage",None,"output")
        denied.winerror=5
        for failure in (PermissionError("denied"),transient,denied):
            source.rename.reset_mock()
            source.rename.side_effect=failure
            try:
                delivery.publish_directory(source,dest)
            except OSError as error:
                assert error is failure
            else:
                raise AssertionError("failed rename reported success")
            assert source.rename.call_count==(1 if failure.__class__ is PermissionError and getattr(failure,"winerror",None) is None else 9)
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
    f18(ex)


def f18(ex):
    """F18 (MG-3625): unresolved conditions, linked groups and the two 10A records."""
    done=dict(state="completed",scores={},dual=True,strict=False,delta=dict(chart=.01,midi=.01),status="eligible",
              eligible=True,coverage={})
    rows=dict(A=dict(done),B=dict(state="invalid"),C=dict(state="pending"),D=dict(state="skipped"),E=dict(state="alias",alias="A"))
    assert ex.conditions(dict(when=dict(A="dual")),rows)==([],[])
    assert ex.conditions(dict(when=dict(A="loss")),rows)==(["A did not satisfy loss"],[])
    assert ex.conditions(dict(when=dict(B="refused")),rows)==([],["B is invalid"])   # never a silent skip
    assert ex.conditions(dict(when=dict(C="dual")),rows)==([],["C is pending"])
    assert ex.conditions(dict(when=dict(D="dual")),rows)[0]==["D did not satisfy dual"]
    assert ex.conditions(dict(when=dict(E="dual")),rows)==([],[])
    ids={"P","S1","S2"}
    ex.check_groups([dict(id="g",primary="P",members=["S1","S2"],required=["S1"])],ids)
    for bad in ([dict(id="g",primary="X",members=[])],[dict(id="g",primary="P",members=["P"])],
                [dict(id="g",primary="P",members=["S1"],required=["S2"])],[dict(id="g",primary="P",extra=1)]):
        try:
            ex.check_groups(bad,ids)
        except ValueError:
            continue
        raise AssertionError("bad group accepted")
    loss=dict(done,delta=dict(chart=-.01,midi=-.01))
    g=[dict(id="g",primary="P",members=["S1","S2"],required=["S1"])]
    res=ex.group_results(g,dict(P=dict(done,strict=True),S1=loss,S2=dict(state="failed")))[0]
    assert res["qualified"] and res["attribution"]=="unknown"          # losing arm never vetoes; optional open
    res=ex.group_results(g,dict(P=dict(done),S1=dict(state="pending"),S2=dict(done)))[0]
    assert not res["qualified"] and res["unresolved_required"]==["S1"] and res["attribution"]=="unresolved"
    # 10A synthetic numbers: O=(0.890,0.840), S=(0.899,0.845).
    def final(chart,midi,src="f"):
        return dict(source_sha256=src,scores=dict(chart=chart,midi=midi,midi_sha256="m",hard_gate=True),
                    terms=["t"],lead_track="L",comparable=True,strict=True,
                    delta=dict(chart=chart-.899,midi=midi-.845))
    O=dict(scores=dict(chart=.890,midi=.840),terms=["t"],track="L",role="original")
    def ten_a(row,floor=1e-9):
        rec_s=ex.record(row,None,floor)
        rec_s["strict"]=rec_s["strict"] and all(v>floor for v in row["delta"].values())
        return ex.link_records(ex.record(row,O,floor),rec_s)
    assert not ten_a(final(.901,.843))["pass"]                            # beats O, loses MIDI against S
    assert ten_a(final(.901,.846))["pass"]
    assert not ex.link_records(ex.record(final(.901,.846),O,1e-9),ex.record(final(.901,.846,"g"),None,1e-9))["pass"]
    assert not ex.record(final(.901,.846),dict(O,track="X"),1e-9)["strict"]   # mismatched lead
    assert not ex.record(final(.90,.846),O,1e-9)["strict"]                     # equal threshold fails
    # Refusals: a lost known metric (coverage unchanged) and a source that does not match its pinned hash.
    lost=dict(status="eligible",comparable=True,coverage_changes=dict(chart=dict(lost=["melody.leap_recovery"],gained=[])),
              scores=dict(chart=.95,midi=.95,midi_sha256="after",hard_gate=True))
    assert not ex.q.eligible(lost,dict(chart=.70,midi=.70,midi_sha256="before"))
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp)/"a.mgchart").write_bytes(b"x")
        try:
            ex.binding(Path(tmp),dict(path="a.mgchart",sha256="0"*64),10)
        except ValueError as error:
            assert "stale" in str(error)
        else:
            raise AssertionError("source mismatch accepted")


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
