"""Optional local stdio adapter for a single inline performance review. No client paths."""
from pathlib import Path
import json
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from morph import morph, STRATEGIES

BIN_DIR = Path(__file__).resolve().parent
from chart_review import BudgetExpired, unique

PARAMS = {
    "source":{"type":"string","maxLength":262144},
    "sha256":{"type":"string","minLength":64,"maxLength":64},
    "dialect":{"type":"string","enum":["funk","industrial"]},
    "weights":{"type":"string","maxLength":64},
    "lane":{"type":"string","maxLength":32},
    "lead":{"type":"string","maxLength":32},
    "section":{"type":"integer","minimum":1},
    "lead_section":{"type":"integer","minimum":1},
    "strategy":{"type":"string","enum":["both",*STRATEGIES]},
    "seconds":{"type":"number","exclusiveMinimum":0,"maximum":30},
    "indices":{"type":"array","maxItems":4096,"items":{"type":"integer","minimum":1}},
}
NEEDED = ["source","sha256","dialect","weights","lane","lead","section"]
TOOL = dict(name="morph",description="Compare up to 50 velocity settings on a supplied MG Chart section. Returns the strongest eligible review or abstains.",
            inputSchema=dict(type="object",properties=PARAMS,required=NEEDED,additionalProperties=False),
            annotations=dict(readOnlyHint=True,openWorldHint=False))


def invoke(payload):
    if not isinstance(payload,dict) or set(payload)-PARAMS.keys() or set(NEEDED)-payload.keys():
        raise ValueError("Only the declared inline arguments are accepted")
    args = payload.copy()
    text = args.pop("source")
    if not isinstance(text,str) or not 0<len(text.encode())<=262144:
        raise ValueError("Invalid source size")
    for key in ("lane","lead","weights","dialect"):
        if not isinstance(args[key],str) or not args[key].replace("_","").isalnum() or len(args[key])>64:
            raise ValueError("Invalid selector")
    for key in ("section","lead_section"):
        if key in args and (type(args[key]) is not int or args[key] < 1):
            raise ValueError("Invalid section")
    if args["dialect"] not in ("funk","industrial"):
        raise ValueError("Invalid dialect")
    if "indices" in args and (not isinstance(args["indices"],list) or len(args["indices"])>4096):
        raise ValueError("Invalid selection")
    with tempfile.TemporaryDirectory(prefix="morph-inline-") as tmp:
        src = Path(tmp)/"supplied.mgchart"
        src.write_bytes(text.encode())
        return morph(src, bin_dir=BIN_DIR, **args)


def respond(req):
    reply = dict(jsonrpc="2.0",id=req.get("id"))
    method = req.get("method")
    params = req.get("params",{})
    if method == "initialize":
        versions = ("2024-11-05","2025-03-26","2025-06-18","2025-11-25")
        version = params.get("protocolVersion")
        reply["result"] = dict(protocolVersion=version if version in versions else versions[-1],
                               capabilities={"tools":{}},serverInfo={"name":"mgchart-review","version":"1.0"})
    elif method == "ping":
        reply["result"] = {}
    elif method == "tools/list":
        reply["result"] = {"tools":[TOOL]}
    elif method == "tools/call" and params.get("name")=="morph":
        try:
            result = invoke(params.get("arguments"))
            reply["result"] = dict(structuredContent=result,content=[dict(type="text",text=json.dumps(result,ensure_ascii=False))])
        except (ValueError,TypeError,RuntimeError,KeyError,AttributeError,OSError,IndexError,BudgetExpired) as error:
            reply["result"] = dict(isError=True,content=[dict(type="text",text=str(error)[:400] or "budget expired")])
    else:
        reply["error"] = dict(code=-32601,message="Unknown method or tool")
    return reply


if __name__ == "__main__":
    if len(sys.argv)>1:
        if len(sys.argv)!=3 or sys.argv[1]!="--bin-dir":
            raise SystemExit("usage: morph_stdio.py [--bin-dir DIR]")
        BIN_DIR=Path(sys.argv[2]).resolve()
    for line in sys.stdin.buffer:
        try:
            req=json.loads(line,object_pairs_hook=unique)
            if not isinstance(req,dict) or req.get("jsonrpc")!="2.0":
                raise ValueError("Invalid request")
            if "id" not in req:
                continue
            answer=respond(req)
        except (ValueError,AttributeError,TypeError,RecursionError):
            answer=dict(jsonrpc="2.0",id=None,error=dict(code=-32600,message="Invalid request"))
        print(json.dumps(answer,separators=(",",":")),flush=True)
