"""Real stdio transport with no model calls. Verify metadata for every registered ID."""
import json,subprocess,sys,tempfile,base64
from pathlib import Path
import os  # MG-3618 (F11): hashes come from mg_evidence review-serve in the binary folder
os.environ.setdefault("MG_BIN_DIR", str(Path(sys.argv[1]).resolve()))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from review_evidence import bytes_hash as _sha  # noqa: E402
folder=Path(sys.argv[1]).resolve()
script=folder/"morph_stdio.py" if (folder/"morph_stdio.py").exists() else (Path(__file__).resolve().parents[1]/"morph_stdio.py")
counter=0

def send(method,**params):
    global counter
    counter+=1
    msg=dict(id=counter,jsonrpc="2.0",method=method,params=params)
    child.stdin.write((json.dumps(msg)+"\n").encode())
    child.stdin.flush()
    response=json.loads(child.stdout.readline())
    assert response.get("id")==counter and "result" in response,str(response)[:230]
    return response["result"]

def call(tool,**args):
    out=send("tools/call",name=tool,arguments=args)
    assert not out.get("isError"),(tool,str(out)[:200])
    return out["structuredContent"]

def get_editors():
    result=[]
    while True:
        page=call("engines.search",accepts_shape_notes=True,offset=len(result),limit=50)["items"]
        result.extend(page)
        if len(page)<50:
            return result

def discover():
    send("initialize",protocolVersion="2025-11-25",capabilities={},clientInfo={"name":"review-test","version":"1"})
    child.stdin.write(b'{"jsonrpc":"2.0","method":"notifications/initialized"}\n')
    names={t["name"] for t in send("tools/list")["tools"]}
    print("tools",sorted(names),flush=True)
    assert {"engines.search","generator.describe","chart.review","chart.deliver","morph.opportunities"}<=names
    ids=[]
    while True:
        page=call("engines.search",offset=len(ids),limit=50)
        ids.extend(i["id"] for i in page["items"])
        if len(page["items"])<50:break
    assert len(ids)==len(set(ids))>=292
    supported=get_editors()
    sys.path.insert(0,str(script.parent))
    import catalog_review as registry
    capabilities=json.loads(subprocess.check_output([folder/"midigenesis.exe","chart-morph","--catalog"]))
    catalog=capabilities["catalog"]
    manual=capabilities["policy_editors"]
    by_id={e["id"]:e for e in catalog}
    assert set(ids)==set(by_id) and len(catalog)==len(ids)
    assert {e["id"] for e in supported}=={e["id"] for e in catalog if e["edit_fields"]}
    audit=[]
    for name in ids:
        result=call("generator.describe",strategy=name)
        entry=by_id[name]
        direct=bool(entry["edit_fields"])
        assert result["accepts_shape_notes"]==entry["accepts_shape_notes"]==direct
        assert entry["enabled"]==result["enabled"]
        if direct:
            assert all(result[k]==entry[k] for k in ("edit_fields","edit_effect","edit_constraint"))
        effect,_=registry.lens(entry)
        evidence="ID" if any(w in name for k,_,_ in registry.RULES for w in k.split("|")) else "category" if effect else "none"
        audit.append([name,entry["category"],",".join(entry["roles"]),entry["enabled"],direct,
                      ",".join(entry["edit_fields"].split()),effect,"native editor" if direct else evidence,
                      entry["edit_constraint"] if direct else manual[name] if name in manual else
                      "can add attacks" if name=="gv_ghost_variation" else "no protected existing-note adapter",
                      entry["description"],name in manual])
        assert result["id"]==name and "params" in result and "method_origin" in result
        assert all(set(p)>={"name","min","max","default"} for p in result["params"])
    if len(sys.argv)>=3:
        import csv
        with Path(sys.argv[2]).open("x",encoding="utf8",newline="") as fh:
            writer=csv.writer(fh,delimiter="\t",lineterminator="\n")
            writer.writerow(["id","category","roles","enabled","direct_editor","editable_fields",
                             "observation","observation_basis","contract","description","manual_policy_editor"])
            writer.writerows(sorted(audit,key=lambda r:(not r[4],r[0])))
    print("paged and described",len(ids),"metadata records without probes",flush=True)

def fixture(d):
    src=Path("tests/fixtures/chart/funk-002.mgchart")
    raw=src.read_bytes()
    baseline=dict(source=raw.decode(),sha256=_sha(raw),dialect="funk",lead="GTL")
    scopes=[{"lane":"GTL","section":1,"bars":[1,2]},{"lane":"BASS","section":3}]
    preview=call("morph.opportunities",**baseline,scopes=scopes,filters={"ids":["ex_accent_shaping"]})
    assert preview["selected"]==1 and preview["passage_ids"][0]["bar"]<=2
    scopes[0]["event_ids"]=[preview["passage_ids"][0]["id"]]
    focused=call("morph.opportunities",**baseline,scopes=scopes,filters={"effects":["accent"]})
    assert sum(e["lane"]=="GTL" for e in focused["passage_ids"])==1
    mid=d/"source.mid"
    subprocess.run([folder/"midigenesis.exe","midi-export",src,"--out",mid,"--dialect","funk","--credit","local fixture"],check=True,capture_output=True)
    args=dict(baseline,lane="BASS",section=3,weights="funk",lead_section=1,
              reference_base64=base64.b64encode(mid.read_bytes()).decode(),
              midi_sha256=_sha(mid.read_bytes()),
              edits=[{"bundle":[dict(index=1,section=3,velocity=110,start=1,duration=106)]}])
    # One manual shift on the original fixture. Explicit indices must reproduce
    # the same readback as the whole-song arrival filter.
    probe=dict(args,lead="BASS",lead_section=3,diagnostics="primary")
    rule=dict(section=3,lane="BASS",select="lead_moves_over_two",policy={"transpose":-12})
    focused=call("chart.review",**dict(probe,edits=[dict(bundle=[rule])]))["comparison"]
    row=focused["results"][0]
    assert "scores" in row,row.get("reason")
    indices=[e["index"] for e in row["evidence"][0]["events"]]
    assert indices and row["lead_diff"]["affected"] and row["lead_after"]["matches_chart_observation"]
    explicit_rule=dict(section=3,lane="BASS",indices=indices,policy=rule["policy"])
    checked=call("morph",**dict(probe,edits=[dict(bundle=[explicit_rule])]))["comparison"]["results"][0]
    assert checked["scores"]==row["scores"] and checked["source_sha256"]==row["source_sha256"]
    locked=call("chart.review",**dict(probe,edits=[dict(bundle=[rule])],
                plan=dict(locks=[dict(lane="BASS",section=3,index=indices[0],fields=["pitch"])])))
    assert locked["comparison"]["results"][0]["status"]=="refused"
    print("Whole-song arrivals matched explicit edits and pitch locks",flush=True)
    # Keep the page limit on interactive reads, not linked comparisons.
    wide=[dict(lane=lane,section=sec) for sec in (2,3,4,5,8,9) for lane in ("BASS","CLAV")]
    wide.extend([dict(lane="GTL",section=sec) for sec in (1,3)])
    assert send("tools/call",name="morph.opportunities",arguments=dict(baseline,scopes=wide))["isError"]
    changes=[]
    for location in wide:
        scope=call("chart.extract",source=baseline["source"],dialect="funk",boundary_policy="preserve",**location)
        note=scope["request"]["notes"][0]
        changes.append(dict(location,index=1,velocity=note["velocity"]))
    choices=[dict(bundle=changes[:7]),dict(bundle=changes[7:])]
    union=call("morph",**dict(args,seconds=9,edits=choices))["comparison"]
    assert union["primary_complete"] and all(row["scores"]["midi_sha256"]==args["midi_sha256"] for row in union["results"])
    last=dict(wide[-1],index=1)
    blocked=dict(bundle=changes[:-1]+[dict(last,velocity=1 if changes[-1]["velocity"]!=1 else 2)])
    single=call("chart.review",**dict(args,seconds=9,edits=[dict(bundle=changes),blocked],plan={"locks":[last]}))["comparison"]
    ok,refused=single["results"]
    assert single["lead_before"]["matches_chart_observation"]
    assert ok["lead_after"]==single["lead_before"] and ok["lead_diff"]["affected"]==0
    assert not ok["lead_diff"]["affected_figures"] and "lead_after" not in refused
    assert single["primary_complete"] and len(ok["evidence"])==14 and ok["scores"]["midi_sha256"]==args["midi_sha256"]
    assert refused["status"]=="refused" and "protected fields changed" in refused["reason"].lower(),refused.get("reason")
    print("14 scopes together and across alternatives, final scope lock and exact credit OK",flush=True)
    # Check the full bundle limit across independent original scopes. Only
    # velocities change. A partial attribution run must still retain the scores.
    large=[]
    for section in (3,5,8,9):
        scope=call("chart.extract",source=baseline["source"],dialect="funk",section=section,
                   lane="GTL",boundary_policy="preserve")
        for index,note in enumerate(scope["request"]["notes"],1):
            if len(large)==512: break
            large.append(dict(lane="GTL",section=section,index=index,
                              velocity=note["velocity"]+(1 if note["velocity"]<127 else -1)))
    assert len(large)==512
    readback=call("chart.review",**dict(args,seconds=7,edits=[{"bundle":large}]))["comparison"]
    row=readback["results"][0]
    assert readback["primary_complete"] and row.get("scores",{}).get("midi_tracks")==28,row.get("reason")
    assert readback["attribution"]["requested"]>=512
    print("512 distinct original notes across four sections, protected readback OK",flush=True)
    assert readback["attribution"]["groups"]["completed"]+readback["attribution"]["events"]["completed"]==readback["attribution"]["completed"]
    got=call("chart.review",**args,seconds=90)
    assert got["summary"]["attribution"]==got["comparison"]["attribution"]
    compact=call("chart.review",**args,compact=True,require_above=.9)
    assert "comparison" not in compact and compact["inspection"]["progress"]["primary_complete"]
    item=compact["inspection"]["rows"][0]
    assert item["threshold"]["required_margin_points"]==100*(item["threshold"]["chart"]-.9)
    assert item["known_metrics"]["midi"] and item["inspection"]["changed"]==[["BASS",3]]
    assert send("tools/call",name="chart.review",arguments=dict(args,seconds=91))["isError"]
    assert got["summary"]["selected"]==1 and "path" not in got["summary"]
    part=call("chart.extract",source=baseline["source"],dialect="funk",section=3,lane="BASS",boundary_policy="preserve")
    first=part["request"]["notes"][0]
    policy=dict(silence=[[first["start"],first["start"]+first["duration"]]])
    cases=dict(args,edits=[dict(morph=dict(indices=[1],policy=policy)),
                           dict(morph=dict(strategy="ex_articulation_contrast",indices=[1],seed=7,policy={"transpose":-1}))])
    rows=call("morph",**cases)["comparison"]["results"]
    assert all("scores" in r for r in rows),[(r["status"],r.get("reason")) for r in rows]
    assert rows[0]["evidence"][0]["omissions"][0]["index"]==1
    assert rows[1]["evidence"][0]["events"][0]["after"]["pitch"]==first["pitch"]-1
    blocked=call("morph",**cases,plan={"locks":[dict(section=3,lane="BASS",index=1)]})
    assert all("scores" not in row for row in blocked["comparison"]["results"])
    blended=dict(changes=[dict(index=1,velocity=first["velocity"]-1)],indices=[1],policy={"transpose":-1})
    early=dict(strategy="prime_degrees",indices=[1,2,3],seed=7,input_policy=dict(transpose=-1,**policy))
    mixed=call("morph",**dict(args,edits=[dict(morph=blended),dict(morph=early)]))
    a,b=mixed["comparison"]["results"]
    assert "scores" in a and "scores" in b,[(r.get("reason"),r["status"]) for r in (a,b)]
    assert a["evidence"][0]["events"][0]["after"]["pitch"]==first["pitch"]-1
    assert b["evidence"][0]["omissions"][0]["index"]==1
    head=call("morph",**baseline,lane="BASS",section=3,lead_section=1,weights="funk",headroom_only=True,
              plan={"all_lanes":["velocity"]})
    assert head["proposed"]==0 and head["velocity_ceiling"]["eligible_attacks"]==0
    assert head["baseline"]["chart"]==got["comparison"]["baseline"]["chart"]
    constrained=call("morph",**args,plan={"motion":{"BASS":{"max_start_ms":0,"max_release_ms":0}}})
    assert constrained["summary"]["selected"] is None and constrained["summary"]["motion_rejections"]==1
    assert constrained["summary"]["decisions"][0]["status"]=="motion limit exceeded"
    first=got["comparison"]["results"][0]["evidence"][0]["events"][0]
    n=first["before"]
    explicit=dict(index=1,section=3,start_delta=1-n["start"],velocity_delta=110-n["velocity"],
                  release_delta=107-n["start"]-n["duration"])
    msedit=dict(explicit,start_delta_ms=0,release_delta_ms=0)
    del msedit["start_delta"],msedit["release_delta"]
    milliseconds=call("chart.review",**dict(args,edits=[dict(bundle=[msedit])],compact=True,
                         diagnostics="primary",plan=dict(keep_beat_slots=True,keep_control_order=True,
                                                        motion={"*":{"max_velocity_delta":127}})))["inspection"]
    assert milliseconds["rows"][0]["motion"]["max_start_ms"]==0 and "velocity_before" in milliseconds
    relative=[{"bundle":[explicit]},{"bundle":[dict(explicit,octaves=100)]}]
    same=call("morph",**dict(args,edits=relative))
    assert same["comparison"]["results"][0]["source_sha256"]==got["comparison"]["results"][0]["source_sha256"]
    assert same["summary"]["decisions"][1]["status"]=="refused"
    file=d/"supplied.json"
    file.write_text(json.dumps(relative))
    command=[sys.executable,"-I","-B",script.parent/"morph.py",src,
            "--sha256",args["sha256"],"--reference-midi",mid,"--midi-sha256",args["midi_sha256"],
            "--edits",file,"--lane","BASS","--lead","GTL","--lead-section","1","--section","3",
            "--dialect","funk","--weights","funk","--bin-dir",folder]
    saved=d/"verified-handoff"
    command+=["--diagnostics","primary","--deliver",saved]
    cli=json.loads(subprocess.check_output(command))
    assert cli["summary"]["primary_complete"] and cli["summary"]["selected"]==1
    pair=saved/"recommended"/"take.mid"
    expected=same["comparison"]["results"][0]["scores"]["midi_sha256"]
    assert _sha(pair.read_bytes())==expected
    assert subprocess.run(command,capture_output=True).returncode==2
    assert _sha(pair.read_bytes())==expected
    limited=json.loads(subprocess.check_output(command[:-1]+[d/"strict","--require-above","1"]))
    assert not limited["summary"]["selected"] and not limited["summary"]["best_verified_gain"]["deliverable"]
    assert (d/"strict"/"original"/"original.mid").read_bytes()==mid.read_bytes()
    assert cli["summary"]["decisions"]==same["summary"]["decisions"]
    # Whole-scope rules are resolved once per original, with one omission
    # comparison per rule. A locked removal must reject the entire choice.
    shift=dict(section=3,lane="BASS",scope_sha256=part["request"]["scope_sha256"],
               policy=dict(match=dict(catalogue="expect_repetition_avoidance"),transpose=-12))
    drop=dict(section=3,lane="CLAV",policy=dict(match=dict(voice="highest"),remove_matched=True))
    conditional=[dict(bundle=[shift,drop]),dict(bundle=[shift]),dict(bundle=[drop]),
                 dict(bundle=[dict(shift,scope_sha256="0"*64)])]
    scoped=call("morph",**dict(args,edits=conditional))["comparison"]
    both,left,right,stale=scoped["results"]
    assert all("scores" in item for item in (both,left,right)),[r.get("reason") for r in scoped["results"]]
    assert len(both["evidence"][0]["events"])==18 and len(both["evidence"][1]["omissions"])>1
    assert stale["status"]=="refused" and "stale policy" in stale["reason"]
    assert scoped["attribution_complete"] and all(x["scope"]=="policy" and x["events"]
                                                 for x in both["localized_effects"] if x["scope"]!="lane")
    for check,other in zip(both["remove_one"],(right,left)):
        assert all(check["scores"][k]==other["scores"][k] for k in ("chart","midi"))
    idx=both["evidence"][1]["omissions"][0]["index"]
    protected=call("morph",**dict(args,edits=conditional[:1],plan=dict(locks=[dict(lane="CLAV",section=3,index=idx)])))
    assert protected["comparison"]["results"][0]["status"]=="refused"
    file.write_text(json.dumps(conditional))
    verify=json.loads(subprocess.check_output([sys.executable,"-I","-B",script.parent/"morph.py",src,
            "--sha256",args["sha256"],"--reference-midi",mid,"--midi-sha256",args["midi_sha256"],
            "--edits",file,"--lane","BASS","--lead","GTL","--lead-section","1","--section","3",
            "--dialect","funk","--weights","funk","--bin-dir",folder]))["comparison"]
    assert verify["proof"]==scoped["proof"]
    print("Linked catalogue pitch and deletion policies, omissions, scope hashes, locks and CLI/MCP proof OK",flush=True)
    paired=[{"bundle":[dict(section=3,index=1,velocity=110,group="A"),
                       dict(section=2,lane="CLAV",index=2,velocity=74,group="B")]}]
    linked=call("morph",**dict(args,edits=paired))
    primary=call("morph",**dict(args,edits=paired,diagnostics="primary"))["comparison"]
    assert primary["requested_work_complete"] and not primary["attribution_complete"]
    assert primary["progress"]["deferred"]["events"]==2 and primary["ranking"]==linked["comparison"]["ranking"]
    check_groups=call("chart.review",**dict(args,edits=paired,diagnostics="groups",diagnostic_rows=[1]))["comparison"]
    assert check_groups["requested_work_complete"] and not check_groups["results"][0].get("remove_one")
    assert send("tools/call",name="chart.review",arguments=dict(args,edits=paired,diagnostic_rows=[2]))["isError"]
    combined=linked["comparison"]["results"][0]
    assert primary["results"][0]["scores"]==combined["scores"]==check_groups["results"][0]["scores"]
    assert "interaction" in combined and len(combined["remove_one"])==2
    assert {x["lane"] for x in combined["evidence"]}=={"BASS","CLAV"}
    brief=call("morph.opportunities",**baseline,scopes=scopes,compact=True)
    assert {"motif_fragmentation","tr_dropout","ax_register_exchange"}<=set(brief["manual_catalogue_editors"])
    cut=dict(section=3,lane="BASS",policy=dict(motif_fragmentation=[1,2],transpose=12))
    edited=call("morph",**dict(args,edits=[dict(bundle=[cut])],diagnostics="primary"))["comparison"]["results"][0]
    assert edited["evidence"][0]["omissions"] and edited["evidence"][0]["events"]
    target=edited["evidence"][0]["omissions"][0]["index"]
    protected=call("chart.review",**dict(args,edits=[dict(bundle=[cut])],diagnostics="primary",
                   plan={"locks":[dict(lane="BASS",section=3,index=target)]}))
    assert protected["comparison"]["results"][0]["status"]=="refused"
    assert sum(len(g["ids"]) for g in brief["groups"])==brief["registered"] and len(brief["direct_ids"])>=60
    controls=[{"morph":{"strategy":entry["id"],"seed":7,"indices":[2 if entry["id"]=="motif_metric_displacement" else 1]}} for entry in
              get_editors()]
    drum=[op for op in controls if op["morph"]["strategy"].startswith(("pc_","drums_")) or op["morph"]["strategy"] in ("tr_drum_fill","clave_son","euclid_drum_layers")]
    controls=[op for op in controls if op not in drum]
    wrong=call("chart.review",**dict(args,edits=drum))
    assert len(drum)==15 and all("chart.morph.role" in r["reason"] for r in wrong["summary"]["decisions"])
    assert len(controls)>=98
    for offset in range(0,len(controls),36):
        batch=controls[offset:offset+36]
        reviewed=call("chart.review",**dict(args,edits=batch))
        rows=reviewed["comparison"]["results"]
        print("performance readback",[(r["index"],r["status"]) for r in rows],flush=True)
        assert len(rows)==len(batch) and all("scores" in r for r in rows)
        assert all(e["index"] in r["edit"]["morph"]["indices"] and "pitch" not in e["changed_fields"] for r in rows for c in r["evidence"] for e in c["events"])
        locked=call("chart.review",**dict(args,edits=batch,compact=True,plan={"all_lanes":["velocity","duration","start"]}))
        assert all(r["status"] in ("refused","identical MIDI") for r in locked["summary"]["decisions"])
        assert locked["velocity_ceiling"]["eligible_attacks"]==0
    refused=send("tools/call",name="chart.review",arguments=dict(args,plan={"profiles":{"BASS":"outside"}}))
    assert refused["isError"]
    print("scoped event filtering, comparison and path refusal OK",flush=True)

with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    with subprocess.Popen([sys.executable,"-I","-B",script,"--bin-dir",folder,"--handoff-root",d],
                          stdin=subprocess.PIPE,stdout=subprocess.PIPE) as child:
        try:
            discover()
            if "--discovery-only" not in sys.argv[3:]:
                fixture(d)
        finally:
            child.stdin.close()
