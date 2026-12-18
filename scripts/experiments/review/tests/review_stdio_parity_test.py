"""MG-3698: the review stdio adapter's replies on 120 planted requests stay byte-identical to the recorded replies of
the adapter before its schemas and checks moved to `midigenesis review-stdio`. Usage: review_stdio_parity_test.py
REVIEW_DIR BIN_DIR. The five native tools of tools/list are compared with midigenesis_mcp's live listing."""
import json, subprocess, sys, tempfile
from pathlib import Path

review, bins = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
recorded = [json.loads(line) for line in (Path(__file__).parent/"review_stdio_parity.jsonl").read_text("utf8").splitlines()]
NATIVE = ("engines.search","generator.describe","chart.check","chart.extract","chart.analyze")

# The planted requests (the recording was made from exactly this list).
M = dict(source="x",sha256="a"*64,dialect="funk",weights="w",lane="BASS",lead="LEAD",section=1)
def w(**kw): return {**M, **kw}
def drop(d,*keys): return {k:v for k,v in d.items() if k not in keys}
R = dict(M,reference_base64="AAAA",midi_sha256="b"*64,edits=[{"bundle":{}}])
S = dict(source="x",sha256="a"*64,reference_base64="AAAA",midi_sha256="b"*64,dialect="funk",weights="w",lead="LEAD")
O = dict(source="x",sha256="a"*64,dialect="funk",lead="LEAD",scopes=[{}])
cases = [("morph",a) for a in [None,[],"s",3,{},drop(M,"section"),w(extra=1),w(source=5),w(source=""),w(source="y"*262145),
    w(source="\u00e9"*131073),w(lane=5),w(lane="a b"),w(lead="x"*65),w(weights="w-1"),w(dialect="fun k"),
    w(lane="\u00fc",dialect="xx"),w(lane="\u00b7"),w(lane="\u00b2",section=0),w(section=True),w(section=1.0),
    w(section=-5),w(lead_section=0),w(section=10**30,dialect="jazz"),w(dialect="industrial",indices=5),
    w(indices=list(range(4097))),w(plan=[]),w(plan={"locks":1,"audio":2}),w(lane="_",dialect="x"),
    w(source="a\ud800b"),w(source="\ud800\udbff"),w(source="\U0001F600\udc00\ud800z"),w(lane="\U0001F600"),
    {"edits":"x"},["edits"],"xxeditsxx",w(edits=list(range(51))),w(edits=[{"bundle":{}}],strategy="all")]]
cases += [("morph.opportunities",a) for a in [None,[1],dict(O,zzz=1),drop(O,"scopes"),drop(O,"source")]]
cases += [("chart.suggest",a) for a in [None,[],drop(S,"lead"),dict(S,x=1),dict(S,source=""),dict(S,sha256="a"*65),
    dict(S,dialect="d"*129),dict(S,bar=0),dict(S,bar=1.0),dict(S,bar=True),dict(S,bar=100001),dict(S,limit=4),
    dict(S,limit=2,bar=10**40),dict(S,require_above=float("nan")),dict(S,require_above=float("inf")),
    dict(S,require_above=1.5),dict(S,require_above=-0.0,plan=[]),dict(S,plan=5,lane=""),dict(S,lane="",plan=5),
    dict(S,prior=5,bar=-1),dict(S,reference_base64="!!"),dict(S,dialect="-f"),dict(S,weights="w\u00e9"*40),dict(S,lead=7)]]
for tool in ("chart.review","chart.deliver"):
    cases += [(tool,a) for a in [None,[],drop(R,"edits"),dict(R,strategy="x"),dict(R,edits=[]),
        dict(R,edits=[{"bundle":1,"morph":2}]),dict(R,edits=[{}]),dict(R,edits=[1]),dict(R,edits=[{"x":1}]*257),
        dict(R,weights=1),dict(R,lead="\u00b7"),dict(R,section=0),dict(R,lead_section=1.5),dict(R,plan={"audio":1}),
        dict(R,plan=[["profiles",1]]),dict(R,plan="ab")]]
cases += [("chart.experiment",a) for a in [None,[],{"x":1},{"action":"run","run_id":"a"},{"action":"start","run_id":5},
    {"action":"bogus"},{"action":5},{"action":["run"]},{"action":"status"},{"action":"status","run_id":"A"*32},
    {"action":"cancel","run_id":5},{"action":"resume","run_id":"0"*32,"plan":{}},
    {"action":"status","run_id":"0"*31+"\u00e9"},{},{"action":"run"},{"action":"run","plan":5}]]
cases += [("generator.describe",{"strategy":"x","seed":1}),("generator.describe",["strategy"])]
lines = ['{"jsonrpc":"2.0","id":"i","method":"initialize","params":{"protocolVersion":"2025-06-18"}}',
         json.dumps(dict(jsonrpc="2.0",id=0,method="tools/list"))]
lines += [json.dumps(dict(jsonrpc="2.0",id=i,method="tools/call",params=dict(name=t,arguments=a)))
          for i,(t,a) in enumerate(cases,1)]
lines.append(json.dumps(dict(jsonrpc="2.0",id=len(cases)+1,method="tools/call",params=dict(name="morph"))))
assert len(lines)*2 == len(recorded), (len(lines), len(recorded))

meta = {"io.modelcontextprotocol/protocolVersion":"2026-07-28","io.modelcontextprotocol/clientCapabilities":{}}
line = json.dumps(dict(jsonrpc="2.0",id=1,method="tools/list",params={"_meta":meta})).encode()+b"\n"
live = {t["name"]:t for t in json.loads(subprocess.run([bins/"midigenesis_mcp.exe"],input=line,capture_output=True,
                                                      timeout=60).stdout)["result"]["tools"]}
failures = 0
with tempfile.TemporaryDirectory() as root:
    for handoff in (False, True):
        expected = [r["reply"] for r in recorded if r["handoff"] == handoff]
        cmd = [sys.executable,"-I","-B",str(review/"morph_stdio.py"),"--bin-dir",str(bins)]
        cmd += ["--handoff-root",root] if handoff else []
        got = subprocess.run(cmd,input=("\n".join(lines)+"\n").encode(),capture_output=True,timeout=600).stdout.decode("utf8").splitlines()
        assert len(got) == len(expected), (handoff, len(got), len(expected))
        for request, old, new in zip(lines, expected, got):
            if json.loads(request).get("method") == "tools/list":
                tools = json.loads(old)["result"]["tools"]
                for i, tool in enumerate(tools):  # native entries from today's midigenesis_mcp, as the old adapter built them
                    if tool["name"] in NATIVE and tool["name"] != "generator.describe":
                        tools[i] = {k: live[tool["name"]][k] for k in ("name","description","inputSchema")}
                old = json.dumps(dict(jsonrpc="2.0",id=0,result=dict(tools=tools)),separators=(",",":"))
            if old != new:
                failures += 1
                print("DIFF handoff=%s request=%s\n  old=%s\n  new=%s" % (handoff, request[:160], old[:300], new[:300]))
print("review_stdio_parity: %d replies, %d differ" % (len(recorded), failures))
sys.exit(1 if failures else 0)
