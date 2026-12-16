"""Non-musical queue tests. No REAPER, network, workspace or user inputs."""
from pathlib import Path
import random
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch
import wave

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"scripts"))
import review_queue as queue
import queue_evidence as evidence
import queue_store as store
import queue_render as render


def objective():
    return dict(metric="attack_db",minimum_db=1,setup_sha256="a"*64,
                windows=[dict(start=i,seconds=1,role=role,attacks=[[.2,.3]],rests=[[.8,.9]])
                         for i,role in enumerate(["changed","pickup","control","decay","stop"])])


class TestQueue(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root=Path(tmp.name).resolve()
        self.o=objective()

    def readings(self):
        def side(x):
            return dict(attacks=[x],rests=[-50],true_peak_dbtp=-1,rail_samples=0)
        def m(x):
            return dict(before=side(-12),after=side(x),flags=[],status="measured",
                        possible_lost_attacks=[],increased_rest_leakage=[])
        return [[m(-9),m(-9.1)]]+[[m(-12),m(-12)] for _ in range(4)]

    def test_noise_clipping_and_ties(self):
        x=self.readings()
        result=evidence.judge(self.o,x)
        self.assertEqual(evidence.decide({2:result},1)[0],2)
        self.assertIsNone(evidence.decide({2:result,3:result},1)[0])
        x[0][1]["after"]["attacks"]=[-12]
        self.assertFalse(evidence.judge(self.o,x)["passes"])
        x[1][0]["flags"].append("clipping risk")
        with self.assertRaises(ValueError):
            evidence.judge(self.o,x)

    def test_bounds_and_cache(self):
        ref=[self.noise("a","ref1"),self.noise("a","ref2")]
        req=dict(kit="kit",mix="mix",reference=dict(sha256="a"),objective=self.o,
                 candidates=[dict(changes=[.2],probes=[])])
        adapter=(dict(setup_sha256="a"*64,host=dict(sha256="host"),rate=16000),None)
        render.bounded(req)
        sub=self.root/"session"
        sub.mkdir()
        f=sub/"request.json"
        r=sub/"response.json"
        queue.atomic(f,req)
        queue.atomic(r,dict(takes={"a":ref}))
        render.reference_cache(f,adapter,r)
        render.reference_cache(f,adapter)
        self.assertEqual(queue.load(f)["cached_reference"],ref)
        self.assertNotEqual(render.cache_key(req,adapter),render.cache_key(dict(req,kit="other"),adapter))
        Path(ref[0]["wav"]).write_bytes(b"stale")
        queue.atomic(f,req)
        with self.assertRaisesRegex(ValueError,"stale"):
            render.reference_cache(f,adapter)
        req["candidates"][0]["probes"]=[{}]*9
        with self.assertRaisesRegex(ValueError,"probe budget"):
            render.bounded(req)
        self.o["windows"][1]["start"]=50
        with self.assertRaisesRegex(ValueError,"12 seconds"):
            render.bounded(req)

    def test_preroll_release_and_mapping(self):
        req=dict(objective=self.o,candidates=[dict(probes=[],changes=[.1,.7])])
        req["candidates"][0]["changes"].append(1.1)
        with self.assertRaisesRegex(ValueError,"misses"):
            render.bounded(req)
        for w in self.o["windows"]:
            w["start"]+=10
        self.o["windows"][-1]["start"]=20
        with self.assertRaisesRegex(ValueError,"12 seconds"):
            render.bounded(req)
        event=dict(trigger=None,tick=42,controllers={"7":100})
        candidate=dict(sha256="x",probes=[event])
        receipt=dict(isolated={"x":[dict(event=event,trigger=30)]})
        with self.assertRaisesRegex(ValueError,"trusted trigger"):
            evidence.check_probes(candidate,receipt,{}, {},None)
        staged=iter([dict(event,trigger=31)])
        with self.assertRaisesRegex(ValueError,"mapping"):
            evidence.check_probes(candidate,receipt,{}, {},None,staged)

    def test_windows(self):
        evidence.objective(self.o)
        self.o["windows"][2]["start"]=0
        with self.assertRaises(ValueError):
            evidence.objective(self.o)

    @unittest.skipUnless(shutil.which("ffmpeg"),"needs local FFmpeg")
    def test_private_path_from_prepared_checkpoint(self):
        # Synthetic nonmusic only. Mock the native score reader, never the decision.
        def pin(name,content):
            path=self.root/name
            path.write_bytes(content)
            return dict(path=str(path),sha256=queue.digest(path))
        ref=pin("parent.mid",b"reference bytes")
        src=pin("parent.mgchart",b"source bytes")
        choices=[dict(bundle=[dict(index=1)])]
        edits=pin("edits.json",b'[{"bundle":[{"index":1}]}]')
        job=dict(id="mock",objective=self.o,plan={},kit="kit",mix="mix",weights="mock",dialect="mock",
                 lead="X",lane="X",section=1,lead_section=1,source=src,midi=ref,edits=edits)
        key=queue.fingerprint(dict(job=job,build={},threshold=.90))
        root=self.root/"private"
        root.mkdir()
        work=root/key
        work.mkdir()
        queue.atomic(work/"intent.json",job)
        folder=work/("f"*32)/"comparison"
        pair=folder/"recommended"
        pair.mkdir(parents=True)
        (pair/"take.mid").write_bytes(b"test output")
        (pair/"take.mgchart").write_bytes(b"test source")
        sha=queue.digest(pair/"take.mid")
        source_sha=queue.digest(pair/"take.mgchart")
        result=dict(status="eligible",comparable=True,index=1,edit=choices[0],source_sha256=source_sha,
                    scores=dict(midi_sha256=sha,hard_gate=True,chart=.91,midi=.85),
                    known_metrics={},coverage_changes=dict(chart=dict(lost=[],gained=[])),
                    evidence=[dict(lane="X",section=1,events=[dict(index=1,changed_fields=[],
                     motion=dict(start_ms=0,release_ms=0))],patch_evidence=[
                         dict(index=1,attack_seconds=.2,status="within measured band",response_changed=False)])])
        manifest=dict(baseline=dict(chart=.89,midi=.84,midi_sha256=ref["sha256"],hard_gate=True),
                      primary_complete=True,pending=0,timed_out=False,source_sha256=src["sha256"],
                      lead="X",lead_section=1,lead_track="X",weights="mock",dialect="mock",ranking=[1],
                      require_above=.9,dependencies=dict(build={}),results=[result],outcomes={},comparisons=[],
                      handoff=[dict(index=1,minimum_reader=None,midi="recommended/take.mid",
                                    chart="recommended/take.mgchart",source_sha256=source_sha,midi_sha256=sha)])
        queue.atomic(folder/"manifest.json",manifest)
        proof=queue.digest(folder/"manifest.json")
        queue.atomic(work/"primary.json",dict(key=key,attempt="f"*32,manifest_sha256=proof,context={}))
        for name in ("edits.json","plan.json"):
            queue.atomic(folder.parent/name,{})
        title=store.location(root,"mock")

        def run():
            row=queue.prepare(job,self.root,root,{},store.recover(title))
            return queue.finish(job,self.root,root,{},None,True,row)

        with patch.object(queue,"tool_hashes",return_value={}),patch.object(
                queue,"native_proof",return_value=dict(known_metrics={},track="X")):
            self.assertEqual(run()["decision"],"retain")
            self.assertIsNone(store.recover(title))
            req=work/"render-request.json"
            receipt=dict(schema="mg.evidence/1",request_sha256=queue.digest(req),
                         setup_sha256=self.o["setup_sha256"],
                         takes={h:[self.noise(h,f"pass{k}-{i}",k==1) for i in range(2)]
                                for k,h in enumerate([ref["sha256"],sha])})
            queue.atomic(work/"render-response.json",receipt)
            self.assertTrue(run()["switched"])
            saved=store.recover(title)
            self.assertEqual(saved["hashes"]["take.mid"],sha)
            self.assertFalse(run()["switched"])
            self.assertEqual(store.recover(title),saved)
            self.assertEqual(queue.digest(Path(ref["path"])),ref["sha256"])
            self.assertEqual(queue.digest(Path(src["path"])),src["sha256"])

    def test_recovery(self):
        files={name:self.root/name for name in ("take.mgchart","take.mid")}
        for p in files.values():
            p.write_bytes(b"not musical data")
        hashes={k:queue.digest(v) for k,v in files.items()}
        original={k:"parent" for k in hashes}
        loc=store.location(self.root,"one")
        args=[loc,"first",original,files,hashes,{},{"index":3},lambda:None]
        self.assertTrue(store.publish(*args))
        self.assertFalse(store.publish(*args))
        pointer=store.recover(loc)
        args[1]="second"
        with self.assertRaisesRegex(ValueError,"stale"):
            store.publish(*args)
        args[2]=hashes
        def interrupt():
            if queue.load(loc/"current.json")!=pointer:
                raise KeyboardInterrupt
        args[-1]=interrupt
        with self.assertRaises(KeyboardInterrupt):
            store.publish(*args)
        self.assertEqual(store.recover(loc),pointer)
        args[-1]=lambda:None
        self.assertTrue(store.publish(*args))
        (loc/store.recover(loc)["generation"]/"take.mid").write_bytes(b"bad")
        with self.assertRaisesRegex(ValueError,"restored"):
            store.recover(loc)
        self.assertEqual(store.recover(loc),pointer)
        self.assertEqual(queue.digest(files["take.mid"]),hashes["take.mid"])

    def test_host_retry_lease_and_cleanup(self):
        lock=self.root/"one.lock"
        lock.write_bytes(b"0")
        script=self.root/"host.py"
        script.write_text("# no executable host")
        cfg=dict(host=dict(path=str(script),sha256=queue.digest(script)),setup_sha256="a"*64,
                 rate=48000,seconds=1,lock=str(lock))
        f=self.root/"config.json"
        queue.atomic(f,cfg)
        adapter=render.configuration(f,queue.digest(f))
        req=self.root/"render-request.json"
        res=self.root/"render-response.json"
        queue.atomic(req,dict(objective=self.o,reference=cfg["host"],candidates=[]))
        with patch.object(render.subprocess,"run",side_effect=render.subprocess.TimeoutExpired("mock",1)) as fake:
            with self.assertRaises(TimeoutError):
                render.dispatch(req,res,adapter)
            self.assertEqual(fake.call_count,2)
            self.assertFalse(Path(fake.call_args.kwargs["cwd"]).exists())
        self.assertTrue(lock.exists())
        script.write_text("# changed")
        with self.assertRaisesRegex(ValueError,"drift"):
            render.dispatch(req,res,adapter)

    def test_coverage(self):
        r=dict(status="eligible",comparable=True,scores=dict(chart=.91,midi=.85,hard_gate=True,
               midi_sha256="x"),coverage_changes=dict(chart=dict(lost=[],gained=[])))
        baseline=dict(chart=.89,midi=.83,midi_sha256="different")
        self.assertTrue(queue.eligible(r,baseline))
        r["scores"]["chart"]=.90
        self.assertFalse(queue.eligible(r,baseline))
        r["scores"]["chart"]=.91
        r["coverage_changes"]["chart"]["lost"]=["melody.leap_recovery"]
        self.assertFalse(queue.eligible(r,baseline))

    @unittest.skipUnless(shutil.which("ffmpeg"),"needs local FFmpeg")
    def test_aligned_stems(self):
        req=dict(objective=self.o,kit="kit",mix="mix")
        self.o["metric"]="stem_margin_db"
        side=self.noise("x","mix")
        for role in ("target_stem","backing_stem"):
            side[role]=dict(self.noise("x",role,role=="target_stem"),pass_id="mix")
        evidence.validate_binding(side,req,"x",{})
        stats=evidence.audio.masking(side,0,1,evidence.Budget(20).remaining,{})
        self.assertEqual(stats["band_hz"],[1000,4000])
        self.assertGreater(stats["active_frames"],0)
        self.assertLess(stats["mean_backing_minus_target_db"],0)
        side["target_stem"]["origin"]=.01
        with self.assertRaisesRegex(ValueError,"unaligned"):
            evidence.validate_binding(side,req,"x",{})

    def test_missing_stem_or_probe(self):
        req=dict(objective=self.o,kit="kit",mix="mix")
        self.o["metric"]="stem_margin_db"
        side=self.noise("x","trial")
        with self.assertRaisesRegex(ValueError,"stem"):
            evidence.validate_binding(side,req,"x",{})
        with self.assertRaisesRegex(ValueError,"binding"):
            evidence.validate_binding(dict(side,kit="wrong"),req,"x",{})
        with self.assertRaisesRegex(ValueError,"isolated"):
            evidence.check_probes(dict(sha256="x",probes=[{}]),{},req,{},None)

    def noise(self,sha,run,boost=False):
        path=self.root/(run+".wav")
        rng=random.Random(1)
        with wave.open(str(path),"wb") as out:
            out.setparams((2,3,16000,0,"NONE",""))
            buf=bytearray()
            for i in range(80000):
                v=rng.randrange(-1000000,1000001)
                if boost and 3200<=i<4800:
                    v*=2
                buf+=v.to_bytes(3,"little",signed=True)*2
            out.writeframes(buf)
        return dict(wav=str(path),sha256=queue.digest(path),kit="kit",mix="mix",pass_id=run,
                    origin=0,midi_sha256=sha,setup_sha256=self.o["setup_sha256"])

    @unittest.skipUnless(shutil.which("ffmpeg"),"needs local FFmpeg")
    def test_measured_nonmusical_pcm(self):
        request=self.root/"render-request.json"
        response=self.root/"render-response.json"
        queue.atomic(request,dict(kit="kit",mix="mix",objective=self.o,reference=dict(sha256="x"),
                                candidates=[dict(sha256="y",index=2,probes=[])]))
        receipt=dict(schema="mg.evidence/1",request_sha256=queue.digest(request),
                     setup_sha256=self.o["setup_sha256"],
                     takes={k:[self.noise(k,k+str(i),k=="y") for i in range(2)] for k in ("x","y")})
        queue.atomic(response,receipt)
        win,reason,metrics,files=evidence.evaluate(request,response,self.root)
        self.assertEqual(win,2,reason)
        self.assertGreater(metrics[2]["worst_db"],1)
        store.validate_files(files)
        Path(receipt["takes"]["x"][0]["wav"]).write_bytes(b"stale")
        with self.assertRaisesRegex(ValueError,"stale"):
            evidence.evaluate(request,response,self.root)


if __name__=="__main__":
    unittest.main()
