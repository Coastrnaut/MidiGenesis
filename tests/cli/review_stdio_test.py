"""Real stdio transport with no model calls. Verify metadata for every registered ID."""
import json,subprocess,sys,tempfile,hashlib,base64
from pathlib import Path
folder=Path(sys.argv[1]).resolve()
script=folder/"morph_stdio.py" if (folder/"morph_stdio.py").exists() else Path("scripts/morph_stdio.py").resolve()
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
    supported=call("engines.search",accepts_shape_notes=True,limit=100)["items"]
    assert len(supported)==6
    for name in ids:
        result=call("generator.describe",strategy=name)
        assert result["id"]==name and "params" in result and "method_origin" in result
        assert all(set(p)>={"name","min","max","default"} for p in result["params"])
    print("paged and described",len(ids),"metadata records without probes",flush=True)

def fixture(d):
    src=Path("tests/fixtures/chart/funk-002.mgchart")
    raw=src.read_bytes()
    baseline=dict(source=raw.decode(),sha256=hashlib.sha256(raw).hexdigest(),dialect="funk",lead="GTL")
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
              midi_sha256=hashlib.sha256(mid.read_bytes()).hexdigest(),
              edits=[{"bundle":[dict(index=1,section=3,velocity=110,start=1,duration=106)]}])
    got=call("chart.review",**args)
    assert got["summary"]["selected"]==1 and "path" not in got["summary"]
    refused=send("tools/call",name="chart.review",arguments=dict(args,plan={"profiles":{"BASS":"outside"}}))
    assert refused["isError"]
    print("scoped event filtering, comparison and path refusal OK",flush=True)

with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    with subprocess.Popen([sys.executable,"-I","-B",script,"--bin-dir",folder,"--handoff-root",d],
                          stdin=subprocess.PIPE,stdout=subprocess.PIPE) as child:
        try:
            discover()
            fixture(d)
        finally:
            child.stdin.close()
