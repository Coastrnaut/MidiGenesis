"""Check protected chart and native readback on supplied fixtures. Never call the generation path."""
from collections import Counter
from functools import lru_cache
from pathlib import Path
import json
import subprocess
import sys
import tempfile

folder=Path(sys.argv[1]).resolve()
sys.path.insert(0,str(folder if (folder/"morph_stdio.py").is_file() else Path(__file__).resolve().parents[1]))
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

def order_checks(tmp):
    original=part("BASS")["request"]["notes"]
    first=original[0]
    rule=dict(silence=[[first["start"],first["start"]+first["duration"]]],transpose=-1)
    args=["chart-morph",src,"--dialect","funk","--lane","BASS","--section","3","--strategy","prime_degrees","--seed","7"]
    bad=subprocess.run([folder/"midigenesis.exe",*args[:8],"--input-policy",json.dumps(rule)],capture_output=True)
    assert bad.returncode and b"--policy" in bad.stderr and b"requires a strategy" in bad.stderr,bad.stderr
    before=cli(*args,"--input-policy",json.dumps(rule))
    after=cli(*args,"--policy",json.dumps(dict(rule,scope="selection")))
    assert before["source_sha256"]!=after["source_sha256"]
    assert before["omissions"][0]["index"]==1 and len(before["omissions"])==1
    expected=[dict(n,pitch=n["pitch"]-1) for n in original[1:]]
    reference=call("generator.run",strategy="prime_degrees",seed=7,bars=len(part("BASS")["context"]["metres"]),shape_notes=expected)
    mapped={e["index"]:e for e in before["event_changes"]}
    fields=("start","duration","pitch","velocity")
    assert set(mapped)==set(range(2,len(original)+1))
    for i,n in enumerate(reference["notes"],2):
        assert all(mapped[i][k]==n[k] for k in fields)
    out=Path(tmp)/"input-approved.mgchart"
    save=[*args,"--input-policy",json.dumps(rule),"--out",out]
    assert subprocess.run([folder/"midigenesis.exe",*save],capture_output=True).returncode and not out.exists()
    cli(*save,"--approve-sha256",before["source_sha256"])
    assert out.read_bytes()==before["source"].encode()
    for bad in (dict(scope="changed",transpose=1),dict(transpose=-48),dict(silence=[[0,999999]])):
        p=subprocess.run([folder/"midigenesis.exe",*args,"--input-policy",json.dumps(bad)],capture_output=True)
        assert p.returncode and not p.stdout
    for change in (dict(input_policy=rule),dict(input_policy=rule,shape_notes=original,controls={"tempo_map":True})):
        response=mcp.native("tools/call",name="generator.run",arguments=dict(strategy="ex_accent_shaping",seed=7,**change))
        assert response["isError"]
    print("Input correction matched separate corrected-input execution on",len(expected),"survivors. Output-only correction differed.",flush=True)

def condition_checks():
    def proposal(lane,rule,subset=None):
        req=part(lane)["request"]
        args=["chart-morph",src,"--dialect","funk","--section","3","--lane",lane,
              "--policy",json.dumps(rule)]
        op=dict(policy=rule)
        if subset:
            op["indices"]=subset
            args+=["--indices",",".join(map(str,subset))]
        result=cli(*args)
        assert result==call("chart.morph",source=raw.decode(),**req,morph=op)
        assert result["midi_tracks"]==28
        return result
    bass=part("BASS")["request"]["notes"]
    target={i for i,n in enumerate(bass,1) if n["pitch"]%12==bass[0]["pitch"]%12}
    assert 1<len(target)<len(bass)
    rule={"match":{"pitch_class":bass[0]["pitch"]%12},"transpose":-12}
    result=proposal("BASS",rule)
    assert {e["index"] for e in result["event_changes"]}==target
    assert all(e["pitch"]==bass[e["index"]-1]["pitch"]-12 for e in result["event_changes"])
    assert result["policy_target_count"]==len(target)
    # Later attacks in the fixture overlap. Keep the crop strictly monophonic.
    first_six=list(range(1,7))
    fragment=proposal("BASS",dict(match=dict(fragment=[2,3]),transpose=-12),first_six)
    assert [e["index"] for e in fragment["event_changes"]]==[2,3,4]
    keep=proposal("BASS",dict(match=dict(outside_fragment=[2,3]),remove_matched=True),first_six)
    assert keep["note_count"]==len(bass)-3 and not keep["event_changes"]
    assert {e["index"] for e in keep["omissions"]}=={1,5,6}
    sparse=proposal("BASS",dict(match=dict(fragment=[2,2]),transpose=-12),[1,4,7,10])
    assert [e["index"] for e in sparse["event_changes"]]==[4,7]
    direct=call("generator.run",strategy="prime_degrees",bars=8,seed=7,shape_notes=bass[:6],
                input_policy=dict(match=dict(outside_fragment=[2,3]),remove_matched=True))
    assert direct["original_indices"]==[2,3,4]
    assert [e["start"] for e in direct["notes"]]==[n["start"] for n in bass[1:4]]
    sieve={i for i,n in enumerate(bass,1) if n["pitch"]%3==1 or n["pitch"]%4==2 or n["pitch"]%5==0}
    assert 0<len(sieve)<len(bass)
    for yes in (True,False):
        result=proposal("BASS",dict(match=dict(xenakis_sieve=yes),transpose=-12))
        assert {e["index"] for e in result["event_changes"]}==(sieve if yes else set(range(1,len(bass)+1))-sieve)
    for lane,test in (("CLAV",dict(fragment=[1,2])),("BASS",dict(fragment=[0,2])),
                      ("BASS",dict(fragment=[2,1],outside_fragment=[2,2])),
                      ("BASS",dict(fragment=[len(bass),2])),("KICK",dict(xenakis_sieve=True))):
        proc=subprocess.run([folder/"midigenesis.exe","chart-morph",src,"--section","3","--dialect","funk",
                             "--lane",lane,"--policy",json.dumps(dict(match=test,remove_matched=True))],capture_output=True)
        assert proc.returncode and not proc.stdout,test
    print("Fragment crop, original ticks, sparse indices and complementary sieve checks passed",flush=True)
    narrow=proposal("BASS",rule,[1])
    assert narrow["policy_target_count"]==1
    none=proposal("BASS",dict(match=dict(pitch=[127,127]),remove_matched=True))
    assert none["policy_target_count"]==0 and not none["omissions"]
    n=bass[0]
    where=dict(velocity=[1,n["velocity"]],duration=[1,n["duration"]],pitch=[0,n["pitch"]],
               window=[0,n["start"]+n["duration"]],voice="single")
    cut=proposal("BASS",dict(match=where,remove_matched=True))
    assert [x["index"] for x in cut["omissions"]]==[1] and not cut["event_changes"]
    where["window"][1]-=1
    assert not proposal("BASS",dict(match=where,remove_matched=True))["omissions"]
    clav=part("CLAV")["request"]["notes"]
    for voice in ("highest","lowest","inner"):
        indices=set()
        for i,n in enumerate(clav,1):
            keys={m["pitch"] for m in clav if m["start"]==n["start"]}
            if len(keys)<2: continue
            if {"highest":n["pitch"]==max(keys),"lowest":n["pitch"]==min(keys),
                "inner":min(keys)<n["pitch"]<max(keys)}[voice]:
                indices.add(i)
        out=proposal("CLAV",dict(match=dict(voice=voice),remove_matched=True))
        assert indices and {e["index"] for e in out["omissions"]}==indices
    # Static octave interval for a receiver-level test, no generator output or playback.
    pair=[dict(n,start=0,pitch=k,duration=480,velocity=75) for k in (48,60)]
    native=dict(strategy="ot_octave_doubling",bars=1,seed=7,shape_notes=pair)
    assert [n["velocity"] for n in call("generator.run",**native)["notes"]]==[80,96]
    for voice,keep in (("lower_octave",2),("upper_octave",1)):
        out=call("generator.run",**native,input_policy=dict(match=dict(voice=voice),remove_matched=True))
        assert out["original_indices"]==[keep]
    for bad in ({"remove_matched":True},{"match":{},"remove_matched":True},
                {"match":{"pitch":[77,65]},"transpose":-12},{"match":{"unknown":True},"transpose":1},
                {"match":{"voice":"inner"}},{"match":{"pitch_class":12},"remove_matched":True},
                {"match":{"velocity":[1,127]},"remove_matched":True},
                {"match":{"pitch_class":3},"remove_matched":True,"transpose":1}):
        proc=subprocess.run([folder/"midigenesis.exe","chart-morph",src,"--section","3","--dialect","funk",
                             "--lane","BASS","--policy",json.dumps(bad)],capture_output=True)
        assert proc.returncode and not proc.stdout,bad
    print("Matched pitch edits",len(target),"intersection, voice and removal checks passed",flush=True)

def catalogue_checks():
    req=part("BASS")["request"]
    before=req["notes"]
    def check_chart(rule,indices=None,source=raw.decode(),request=req):
        op=dict(policy=rule)
        if indices: op["indices"]=indices
        result=call("chart.morph",source=source,**request,morph=op)
        with tempfile.TemporaryDirectory() as temp:
            f=Path(temp)/"input.json"
            f.write_text(json.dumps(dict(request,source=source,morph=op)),encoding="utf8")
            assert cli("chart-morph",f)==result
        assert result["midi_tracks"]==28
        return result
    starts=sorted({n["start"] for n in before})
    assert len(starts)>4
    crop=check_chart(dict(motif_fragmentation=[2,len(starts)-2],transpose=12))
    retained={i for i,n in enumerate(before,1) if n["start"] in starts[1:-1]}
    assert {e["index"] for e in crop["event_changes"]}==retained
    assert all(e["pitch"]==before[e["index"]-1]["pitch"]+12 for e in crop["event_changes"])
    assert {e["index"] for e in crop["omissions"]}==set(range(1,len(before)+1))-retained
    drop=check_chart(dict(tr_dropout=[starts[-2],0]))
    assert not drop["event_changes"] and {e["index"] for e in drop["omissions"]}=={
        i for i,n in enumerate(before,1) if n["start"]>=starts[-2]}
    bottom=min(n["pitch"] for n in before)
    swap=check_chart(dict(ax_register_exchange=[bottom,bottom+12]))
    expected={i:n["pitch"]+(12 if n["pitch"]<bottom+12 else -12)
              for i,n in enumerate(before,1) if n["pitch"]<bottom+24}
    assert {e["index"]:e["pitch"] for e in swap["event_changes"]}==expected
    for bad in (dict(tr_dropout=[0,0]),dict(ax_register_exchange=[36,41]),
                dict(motif_fragmentation=[len(starts),2]),dict(tr_dropout=[0,64],transpose=12)):
        assert mcp.native("tools/call",name="chart.morph",arguments=dict(req,source=raw.decode(),
                          morph=dict(policy=bad)))["isError"]
    print("Register exchange, cropped pitch shift, dropout and negative controls passed",flush=True)
    canonical=call("chart.write",source=raw.decode(),**req)["source"]
    token="TAKE BASS preserve "
    assert token in canonical
    tagged=canonical.replace(token,token+"order 2 0 127 ",1)
    extracted=call("chart.extract",source=tagged,dialect="funk",lane="BASS",section=3,boundary_policy="preserve")
    assert call("chart.write",source=tagged,**extracted["request"])["source"]==tagged
    with tempfile.TemporaryDirectory() as scratch:
        f=Path(scratch)/"tagged.mgchart"
        f.write_bytes(tagged.encode())
        check=cli("midi-export",f,"--dialect","funk","--reader-check")
        assert check["minimum_reader"]=="Review34" and check["ordered_lanes"]==["BASS"]
    for invalid in ("order 2 1 1 ","order 1 128 ","order 0 "):
        assert mcp.native("tools/call",name="chart.extract",arguments=dict(
            source=canonical.replace(token,token+invalid,1),dialect="funk",lane="BASS",section=3,
            boundary_policy="preserve"))["isError"]
    repeat=dict(catalogue="expect_repetition_avoidance")
    keys=[n["pitch"] for n in before]
    repeated={i+1 for i,k in enumerate(keys) if k in keys[max(0,i-3):i]}
    assert 1<len(repeated)<len(keys)
    shift=check_chart(dict(match=repeat,transpose=-12))
    assert {e["index"] for e in shift["event_changes"]}==repeated
    assert all(e["pitch"]==keys[e["index"]-1]-12 for e in shift["event_changes"])
    cut=check_chart(dict(match=repeat,remove_matched=True))
    assert {e["index"] for e in cut["omissions"]}==repeated and not cut["event_changes"]
    limited=check_chart(dict(match=repeat,remove_matched=True),[min(repeated)])
    assert [e["index"] for e in limited["omissions"]]==[min(repeated)]
    # An interval contact test on the fixture's first three attacks.
    # Only join exact same-key and equal-level contacts. Never fill a gap.
    def joins(gap=0,level=0,selection=(1,2,3)):
        changes=[dict(index=i+1,pitch=keys[0],velocity=before[0]["velocity"]+(level if i==2 else 0),
                      duration=before[i+1]["start"]-before[i]["start"]-(gap if i==1 else 0))
                 for i in range(3)]
        original=call("chart.morph",source=raw.decode(),**req,morph=dict(changes=changes))
        scope=call("chart.extract",source=original["source"],dialect="funk",lane="BASS",section=3,boundary_policy="preserve")
        return check_chart(dict(match=dict(catalogue="vl_common_tone"),join_touching=True),
                           list(selection),original["source"],scope["request"])
    tied=joins()
    assert [x["index"] for x in tied["omissions"]]==[2,3]
    assert len(tied["event_changes"])==1 and tied["event_changes"][0]["duration"]==before[3]["start"]-before[0]["start"]
    for out in (joins(gap=1),joins(level=1),joins(selection=(1,2))):
        assert [x["index"] for x in out["omissions"]]==[2]
    assert not joins(selection=(1,3))["omissions"]
    # Static calibration pairs test relative register and rank boundaries.
    def matches(rule,frames):
        notes=[dict(start=i*480,pitch=k,duration=60,velocity=70) for i,frame in enumerate(frames) for k in frame]
        out=call("generator.run",strategy="prime_degrees",shape_notes=notes,seed=7,bars=3,
                 input_policy=dict(match=rule,remove_matched=True))
        assert out["original_indices"]==[i for i in range(1,len(notes)+1) if i not in {o["index"] for o in out["omissions"]}]
        return [o["index"] for o in out["omissions"]]
    for side,want in (("lower",[1]),("upper",[2])):
        assert matches(dict(catalogue="vl_register_aware",side=side),[[51,57],[52,58],[45,52]])==want
    assert matches(dict(catalogue="vl_spacing_targets",side="upper",span_target=12),
                   [[40,43,50,54],[40,43,50,55]])==[8]
    assert matches(dict(catalogue="vl_assignment_motion",motion_limit=3),
                   [[40,60],[43,64],[44,67]])==[4]
    assert matches(dict(catalogue="vl_contrary_outer",side="lower"),
                   [[40,60],[43,64],[44,63],[44,64]])==[3]
    budget=dict(catalogue="search_interval_budget",motion_limit=0)
    first_move=next(i for i in range(1,len(keys)) if keys[i]!=keys[i-1])+1
    for action,field in ((dict(transpose=-12),"event_changes"),(dict(remove_matched=True),"omissions")):
        result=check_chart(dict(match=budget,**action))
        assert [e["index"] for e in result[field]]==[first_move]
    assert matches(dict(catalogue="search_interval_budget",motion_limit=2),
                   [[50],[52],[50],[52],[50,52],[50],[53]])==[3,8]
    assert matches(dict(catalogue="ii_guitar_voicing",side="lower"),
                   [[40,45,50],[39,45,50]])==[4]
    assert matches(dict(catalogue="ii_guitar_voicing",side="upper"),
                   [[40,45,50],[39,45,50]])==[6]
    leap=dict(catalogue="expect_leap_compensation")
    assert matches(leap,[[50],[56],[53]])==[]
    assert matches(leap,[[50],[56],[54]])==[]
    assert matches(leap,[[50],[56],[54],[54]])==[2]
    assert matches(leap,[[50],[58],[57],[56],[55]])==[2]
    assert matches(dict(catalogue="expect_implication_realization"),[[50],[50],[50]])==[3]
    surprise=dict(catalogue="expect_controlled_surprise")
    assert matches(surprise,[[50],[51],[75]])==[]
    assert matches(surprise,[[50],[51],[75],[99]])==[3]
    assert matches(surprise,[[50],[51],[75],[74]])==[]
    for bad in (dict(catalogue="search_interval_budget"),dict(catalogue="ii_guitar_voicing"),
                dict(catalogue="expect_leap_compensation",side="upper"),
                dict(catalogue="vl_assignment_motion"),dict(catalogue="vl_register_aware"),
                dict(catalogue="vl_spacing_targets",span_target=22,side="upper"),
                dict(catalogue="missing"),dict(catalogue="vl_common_tone",side="upper")):
        r=mcp.native("tools/call",name="chart.morph",arguments=dict(req,source=raw.decode(),
                     morph=dict(policy=dict(match=bad,transpose=-12))))
        assert r["isError"],bad
    print("Catalogue matches: one rule reached",len(repeated),"events. Verified index, rank, contact and gap guards.",flush=True)

def window_checks():
    # Technical timing probes. The same repeated key at a fixed 4-tick
    # offset tests every planner. No content generation or playback.
    ids=["phrase_antecedent_expansion","phrase_contrasting_period","phrase_elision","phrase_rounded","phrase_sentence","phrase_sequence_to_cadence","phrase_truncation","af_rondo","af_sonata","pc_ostinato_development","pc_call_response","euclid_drum_layers","clave_son","rg_hocket","is_vdc_fill","is_stern_brocot_polyrhythm","fractal_subdivision_rhythm","ne_density_staging"]
    probe=[dict(start=t+4,duration=96,pitch=60,velocity=71) for t in range(0,8*1920,120)]
    def direct(name,notes,params=()):
        args=dict(strategy=name,seed=7,bars=8,shape_notes=notes,params=list(params))
        out=call("generator.run",**args)["notes"]
        assert len(out)==len(notes)
        assert all(x["pitch"]==y["pitch"] and abs(x["start"]-y["start"])<=15
                   for x,y in zip(notes,out)),name
        return tuple((n["start"],n["duration"],n["velocity"]) for n in out)
    assert not next(e for e in entries if e["id"]=="phrase_compound_period")["accepts_shape_notes"]
    signatures={}
    for name in ids:
        sample=probe
        if name in ("clave_son","euclid_drum_layers","pc_ostinato_development"):
            sample=[dict(n,pitch=75 if name=="clave_son" else 36) for n in probe]
        if name=="pc_call_response":
            sample=[dict(n,pitch=36 if n["start"]//1920%2==0 else 41) for n in probe]
        if name=="rg_hocket":
            sample=[dict(n,pitch=84 if n["start"]//240%2 else 48) for n in probe[::2]]
        sig=direct(name,sample)
        assert any(n["start"]!=e[0] for n,e in zip(sample,sig)),name
        if name.startswith("phrase_"):
            # A single eight-bar example cannot disambiguate plans with
            # later cadence points. Vary native plan length on the same input.
            sig=(sig,direct(name,sample,[dict(name="unit_bars",value=1)]))
        assert sig not in signatures,(name,signatures.get(sig))
        signatures[sig]=name
        miss=[dict(start=62,pitch=60,duration=35,velocity=73)]
        assert direct(name,miss)==((62,35,73),),name
    for name in ("pc_call_response","pc_ostinato_development","clave_son","euclid_drum_layers","rg_hocket"):
        assert direct(name,probe)==tuple((n["start"],n["duration"],n["velocity"]) for n in probe),name
    print(len(signatures),"different timing signatures, same-key and missing-input guards passed",flush=True)

def timing_checks():
    # Isolated receiver checks for sparse cases. No audio or file creation.
    def hit(t, key, duration=48, level=80):
        return dict(start=t, pitch=key, duration=duration, velocity=level)
    def apply(name,notes):
        result=call("generator.run",strategy=name,seed=7,bars=3,shape_notes=notes)["notes"]
        assert len(result)==len(notes)
        assert [e["pitch"] for e in result]==[e["pitch"] for e in notes]
        return [{k:n[k] for k in notes[0]} for n in result]
    kick="pc_breakbeat_variation"
    for notes in ([hit(0,36)],[hit(120,38)],[hit(1800,36)],
                  [hit(120,36),hit(244,36)],[hit(120,36,200),hit(360,36)]):
        assert apply(kick,notes)[0]==notes[0],notes
    assert apply(kick,[hit(125,36)])==[hit(245,36)]
    ghost="gv_ghost_variation"
    notes=[hit(364,72,80,36),hit(480,72)]
    assert apply(ghost,notes)==[hit(360,72,80,36),notes[1]]
    off=call("generator.run",strategy=ghost,seed=7,bars=3,shape_notes=notes,params=[dict(name="amount",value=0)])
    assert all(all(a[k]==b[k] for k in a) for a,b in zip(notes,off["notes"]))
    for wrong in ([notes[0]],[notes[0],hit(480,71)],[hit(364,72),notes[1]]):
        assert apply(ghost,wrong)==wrong
    pair=[hit(122,48,90),hit(122,60,90)]
    assert apply("ax_phase_shift",pair)==[hit(120,48,60),hit(120,60,60)]
    assert apply("ax_phase_shift",pair[:1])==pair[:1]
    probe=[hit(963,50),hit(1443,49),hit(1920,48)]
    assert apply("bi_chromatic_walk",probe)==[hit(960,50,51),hit(1440,49,51),probe[-1]]
    assert apply("bi_chromatic_walk",probe[:2])==probe[:2]
    for name in ("at_stride","at_sparse_comping_response","at_ragtime_alternating",
                 "at_waltz","bi_call_response","bi_syncopated_anticipation",
                 "mp_register_accumulation","mp_additive_process","tr_rhythmic_thinning"):
        unmatched=[hit(63,60)]
        assert apply(name,unmatched)==unmatched,name
    req=part("KICK")["request"]
    args=dict(strategy=kick,seed=7)
    all_hits=call("chart.morph",source=raw.decode(),**req,morph=args)["event_changes"]
    idx=all_hits[0]["index"]
    isolated=call("chart.morph",source=raw.decode(),**req,morph=dict(args,indices=[idx]))
    assert isolated["event_changes"]==[all_hits[0]] and isolated["midi_tracks"]==28
    print("Timing and collision probes passed. Kick scope reduced from",len(all_hits),"to one.",flush=True)

def passage_checks():
    # Prove each adapter works independently of the shared pitch and deletion policies.
    fixtures = {
        "pc_breakbeat_variation": ("KICK",3,7),
        "bi_syncopated_anticipation": ("BASS",3,7),
        "bi_call_response": ("BASS",3,7),
        "at_stride": ("GTL",3,7),
        "at_ragtime_alternating": ("GTL",3,7),
        "at_waltz": ("GTL",3,7),
        "at_sparse_comping_response": ("GTL",3,7),
        "mp_register_accumulation": ("CLAV",3,7),
        "mp_additive_process": ("BASS",3,7),
        "tr_rhythmic_thinning": ("BASS",3,7),
        "ii_brass_call_response": ("BASS",3,7),
        "ot_antiphonal": ("CLAV",3,7),
        "ot_sparse_to_dense": ("BASS",3,7),
        "rg_additive_grouping": ("BASS",3,7),
        "rg_alternating_density": ("BASS",3,7),
        "rg_complementary": ("BASS",3,7),
        "rg_cross_rhythm": ("BASS",3,7),
        "rg_hemiola": ("BASS",3,7),
        "ii_string_divisi": ("CLAV",3,7), "ii_piano_hands": ("CLAV",3,7),
        "ot_register_partition": ("BASS",3,7),
        "ii_wind_breath": ("BASS",3,7), "ot_melody_foreground": ("CLAV",3,7),
        "riser_build": ("BASS",3,7), "ornamented_phrase": ("ORGAN",3,2),
        "mp_rhythmic_permutation": ("BASS",2,7), "motif_augmentation_cycle": ("BASS",3,7),
        "rg_metric_displacement": ("BASS",3,3), "mp_phase_shift": ("BASS",3,7),
        "look_and_say_density": ("BASS",3,7), "polyrhythm_layers": ("BASS",3,7)
    }
    fields={e["id"]:set(e["edit_fields"].split()) for e in entries}
    counts={}
    for name,(lane,section,seed) in fixtures.items():
        args=[src,"--section",str(section),"--dialect","funk","--lane",lane,"--boundary-policy","preserve"]
        scope=cli("chart-extract",*args)
        req=scope["request"]
        before=req["notes"]
        with tempfile.TemporaryDirectory() as tmp:
            request=Path(tmp)/"request.json"
            request.write_text(json.dumps(dict(req,morph=dict(strategy=name,seed=seed))),encoding="utf8")
            result=cli("chart-morph",request,"--base",src)
        assert result==call("chart.morph",**req,source=raw.decode(),morph=dict(strategy=name,seed=seed))
        assert result["midi_tracks"]==28 and result["note_count"]==len(before)
        diff={e["index"]:e for e in result["event_changes"]}
        assert diff,name
        if name in ["pc_breakbeat_variation","bi_syncopated_anticipation","bi_call_response","at_stride","at_ragtime_alternating","at_waltz","at_sparse_comping_response","mp_register_accumulation","mp_additive_process","tr_rhythmic_thinning"]:
            assert any(n["start"]!=before[i-1]["start"] for i,n in diff.items()),name
        counts[name]=len(diff)
        actual=call("generator.run",strategy=name,seed=seed,bars=len(scope["context"]["metres"]),shape_notes=before)
        assert len(actual["notes"])==len(before)
        for i,(n,m) in enumerate(zip(before,actual["notes"]),1):
            changed={k for k in ("start","duration","velocity","pitch") if n[k]!=m[k]}
            assert changed<=fields[name] and ("pitch" not in changed)
            assert bool(changed)==(i in diff),(name,i)
            if changed:
                assert all(diff[i][k]==m[k] for k in ("start","duration","velocity","pitch"))
                if name=="ornamented_phrase":
                    assert m["start"]-n["start"]==n["duration"]-m["duration"]==120
                if name=="rg_metric_displacement":
                    assert m["start"]-n["start"] in (240,720,1200,1680) and n["start"]>=7680
                if name=="motif_augmentation_cycle":
                    assert n["duration"]<m["duration"]<=2*n["duration"]
        if name=="mp_rhythmic_permutation":
            assert Counter(n["duration"] for n in before)==Counter(n["duration"] for n in actual["notes"])
    print("Native passage changes without policies",counts,flush=True)

def input_edit_matrix():
    controls=[e for e in entries if e["accepts_shape_notes"] and e["enabled"]]
    counts=Counter()
    mismatches=[]
    for control in controls:
        name=control["id"]
        drums=name.startswith(("pc_","drums_")) or name in ("tr_drum_fill","clave_son","euclid_drum_layers")
        lane="KICK" if drums else "BASS"
        req=part(lane)["request"]
        notes=req["notes"]
        # First two original events, one retained. The displacement fixture
        # needs room on both sides, so keep the second event in that case.
        removed=1 if name=="motif_metric_displacement" else 2
        survivor=3-removed
        cut=notes[removed-1]
        policy=dict(silence=[[cut["start"],cut["start"]+cut["duration"]]])
        if not drums:
            policy["transpose"]=-12
        raw_args=dict(strategy=name,shape_notes=notes[:2],bars=len(part(lane)["context"]["metres"]),
                      seed=7,input_policy=policy)
        try:
            result=call("generator.run",**raw_args)
            assert result["original_indices"]==[survivor] and result["note_count"]==1
            assert result["omissions"][0]["index"]==removed
            assert result["notes"][0]["pitch"]==notes[survivor-1]["pitch"]+policy.get("transpose",0)
            counts["native"]+=1
            op=dict(strategy=name,seed=7,indices=[1,2],input_policy=policy)
            proposal=call("chart.morph",**req,source=raw.decode(),morph=op)
            assert proposal["midi_tracks"]==28 and proposal["note_count"]==len(notes)-1
            assert [n["index"] for n in proposal["omissions"]]==[removed]
            assert all(e["index"]==survivor for e in proposal["event_changes"])
            if not drums:
                assert proposal["event_changes"][0]["pitch"]==notes[survivor-1]["pitch"]-12
                counts["pitched"]+=1
            counts["chart"]+=1
        except (AssertionError,KeyError,IndexError) as err:
            mismatches.append((name,str(err)[:160]))
    print("Input editor matrix",len(controls),dict(counts),len(mismatches),flush=True)
    for item in mismatches[:15]:
        print(item,flush=True)
    assert not mismatches

entries=cli("chart-morph","--catalog")["catalog"]
catalogue_checks()
window_checks()
timing_checks()
condition_checks()
passage_checks()
input_edit_matrix()
tested=[e for e in entries if e["edit_constraint"].startswith(("velocity ranks:","two-bar contour","performance grid:","gate cap:"))]
assert len(tested)>=62
counts={}
signatures={}
with tempfile.TemporaryDirectory() as tmp:
    policy_checks(tmp)
    order_checks(tmp)
    for entry in tested:
        n=entry["id"]
        samples=[prove(entry,lane,Path(tmp)/"edit.json") for lane in ("BASS","CLAV")]
        counts[n]=sum(t[0] for t in samples)
        signatures.setdefault(tuple(t[1] for t in samples),[]).append(n)
print("Checked",len(counts),"changed",sum(v>0 for v in counts.values()),"distinct",len(signatures))
print("No change",[k for k,v in counts.items() if v==0],"shared",[a for a in signatures.values() if len(a)>1])
assert raw==src.read_bytes()
assert all(counts.values()) and len(signatures)==len(counts)
