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
