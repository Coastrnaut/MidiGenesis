"""Optional local stdio adapter for a single inline performance review. No client paths."""
from pathlib import Path
import json
import argparse
import os
import base64
import functools
import subprocess
import uuid
from types import SimpleNamespace
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import deliver_review
from morph import morph
from catalog_review import inspect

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
    "strategy":{"type":"string","description":"both, all, or registry ID. Only existing performance controls edit. Other IDs inspect."},
    "seconds":{"type":"number","exclusiveMinimum":0,"maximum":90},
    "headroom_only":{"type":"boolean"},
    "input_policy":{"type":"object","description":"Filter or adjust supplied notes before running the performance editor."},
    "policy":{"type":"object","description":"Fixed pitch and cleanup rules. Scope selection or changed."},
    "max_strength":{"type":"number","exclusiveMinimum":0,"maximum":1},
    "grid_tolerance_ticks":{"type":"integer","minimum":0,"maximum":30},
    "focus":{"type":"array","items":{"type":"string"},"minItems":1,"maxItems":50},
    "pins":{"type":"array","items":{"type":"object","required":["strategy","strength"],
            "properties":{"strategy":{"type":"string"},"strength":{"type":"number","exclusiveMinimum":0,"maximum":1}},
            "additionalProperties":False},"maxItems":50},
    "plan":{"type":"object"},"credit":{"type":"string","maxLength":4096},
    "indices":{"type":"array","maxItems":4096,"items":{"type":"integer","minimum":1}},
}
NEEDED = ["source","sha256","dialect","weights","lane","lead","section"]
TOOL = dict(name="morph",description="Compare up to 50 existing performance settings on a supplied MG Chart section. Returns the strongest eligible review or abstains.",
            inputSchema=dict(type="object",properties=PARAMS,required=NEEDED,additionalProperties=False),
            annotations=dict(readOnlyHint=True,openWorldHint=False))


CATALOG_FIELDS = {k:PARAMS[k] for k in ("source","sha256","dialect","lead")}
CATALOG_FIELDS.update(scopes={"type":"array","minItems":1,"maxItems":12,"items":{"type":"object"}},
                      plan={"type":"object"},filters={"type":"object"},compact={"type":"boolean"})
CATALOG_TOOL = dict(name="morph.opportunities",
                    description="Read-only analysis of supplied scopes. Reports all registry entries grouped by measured effect.",
                    inputSchema=dict(type="object",properties=CATALOG_FIELDS,
                                     required=["source","sha256","dialect","lead","scopes"],additionalProperties=False),
                    annotations=dict(readOnlyHint=True,openWorldHint=False))


def opportunities(args):
    if not isinstance(args,dict) or set(args)-CATALOG_FIELDS.keys():
        raise ValueError("Expected inline source, SHA, dialect, lead and scopes only")
    result=inspect(args["source"],args["sha256"],args["dialect"],args["lead"],
                   args["scopes"],args.get("plan",{}),BIN_DIR,filters=args.get("filters"))
    if args.get("compact"):
        groups={}
        for row in result.pop("entries"):
            key=(row["mode"],row["mapping"],row["reason"],row["effect"],row["evidence"])
            groups.setdefault(key,[]).append(row["id"])
        result["groups"]=[dict(mode=m,mapping=g,reason=r,effect=e,evidence=f,ids=ids)
                          for (m,g,r,e,f),ids in groups.items()]
        result.pop("passage_ids")
        result.pop("events")
    return result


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
        if "plan" in args:
            guard=args.pop("plan")
            if not isinstance(guard,dict) or set(guard)-{"locks","all_lanes","stops","goal","velocity_limits","lane_ranges","motion"}:
                raise ValueError("Use inline protections only")
            args["plan"]=Path(tmp)/"guards.json"
            args["plan"].write_text(json.dumps(guard,allow_nan=False),encoding="utf8")
        return morph(src, bin_dir=BIN_DIR, **args)



NATIVE = ("engines.search","generator.describe","chart.check","chart.extract","chart.analyze")
HANDOFF_ROOT=None


def native(method, **params):
    params["_meta"]={"io.modelcontextprotocol/protocolVersion":"2026-07-28",
                     "io.modelcontextprotocol/clientCapabilities":{}}
    line=json.dumps(dict(jsonrpc="2.0",id=1,method=method,params=params))+"\n"
    result=subprocess.run([BIN_DIR/"midigenesis_mcp.exe"],input=line.encode(),capture_output=True,timeout=20)
    reply=json.loads(result.stdout)
    if "error" in reply:
        raise ValueError(reply["error"].get("message","native tool error"))
    return reply["result"]


SUGGEST_REQUIRED=["source","sha256","reference_base64","midi_sha256","dialect","weights","lead"]
SUGGEST_FIELDS={k:PARAMS[k] for k in ("source","sha256","dialect","weights","lead","lane")}
SUGGEST_FIELDS.update(reference_base64={"type":"string","maxLength":44739244},
    midi_sha256={"type":"string","minLength":64,"maxLength":64},
    bar={"type":"integer","minimum":1},limit={"type":"integer","minimum":1,"maximum":3},
    prior={"type":"object"},plan={"type":"object"},require_above={"type":"number","minimum":0,"maximum":1})
SUGGEST=dict(name="chart.suggest",description="Read-only questions from a verified chart and credited MIDI, with conditional score limits. No writing or adoption.",
    annotations=dict(readOnlyHint=True,destructiveHint=False,openWorldHint=False),
    inputSchema=dict(type="object",properties=SUGGEST_FIELDS,required=SUGGEST_REQUIRED,additionalProperties=False))


def suggest_inline(values):
    if not isinstance(values,dict) or set(values)-SUGGEST_FIELDS.keys() or set(SUGGEST_REQUIRED)-values.keys():
        raise ValueError("Expected inline chart, reference MIDI, both hashes and selectors")
    for k,v in values.items():
        field=SUGGEST_FIELDS[k]
        kind=field["type"]
        if kind=="string" and (not isinstance(v,str) or not v or len(v)>field.get("maxLength",128)):
            raise ValueError("Invalid "+k)
        if kind in ("integer","number") and (type(v) not in (float,int) or
            (kind=="integer" and type(v)!=int) or not field["minimum"]<=v<=field.get("maximum",100000)):
            raise ValueError("Invalid "+k)
        if k=="plan" and not isinstance(v,dict):
            raise ValueError("Expected inline protections")
    with tempfile.TemporaryDirectory(prefix="mg-suggest-") as tmp:
        root=Path(tmp)
        source=root/"source.mgchart"
        mid=root/"reference.mid"
        source.write_bytes(values["source"].encode("utf8"))
        mid.write_bytes(base64.b64decode(values["reference_base64"],validate=True))
        cmd=[BIN_DIR/"midigenesis.exe","suggest",source,"--reference-midi",mid,"--json"]
        for k in ("dialect","lead","weights","sha256","midi_sha256","lane","bar","limit","require_above"):
            if k not in values:
                continue
            s=str(values[k])
            if s.startswith("-") or "\x00" in s:
                raise ValueError("Invalid selector")
            cmd.extend(["--source-sha256" if k=="sha256" else "--"+k.replace("_","-"),s])
        for field in ("plan","prior"):
            if field in values:
                data=root/(field+".json")
                data.write_text(json.dumps(values[field],allow_nan=False),encoding="utf8")
                cmd.extend(["--"+field,data])
        proc=subprocess.run(cmd,stdin=subprocess.DEVNULL,capture_output=True,cwd=root,timeout=60)
        if proc.returncode:
            raise ValueError(proc.stderr.decode("utf8","replace")[:400])
        return json.loads(proc.stdout)


@functools.lru_cache(maxsize=1)
def public_tools():
    native_tools={s["name"]:s for s in native("tools/list")["tools"] if s["name"] in NATIVE}
    if set(native_tools)!=set(NATIVE):
        raise ValueError("native tool discovery incomplete")
    native_tools["generator.describe"]["inputSchema"]={"type":"object","required":["strategy"],
        "additionalProperties":False,"properties":{"strategy":{"type":"string","maxLength":128}}}
    native_tools["generator.describe"]["description"]="Registry metadata only. No seed or musical probes."
    tools=[TOOL,CATALOG_TOOL,SUGGEST]
    for name in NATIVE:
        item=native_tools[name]
        tools.append({k:item[k] for k in ("name","description","inputSchema")})
    properties={k:PARAMS[k] for k in (*NEEDED,"lead_section","seconds")}
    properties.update(diagnostics={"type":"string","enum":["primary","groups","full"]},
                      diagnostic_rows={"type":"array","minItems":1,"uniqueItems":True,
                                       "items":{"type":"integer","minimum":1}},
                      compact={"type":"boolean"},reference_base64={"type":"string","description":"Base64 original credited MIDI"},
                      midi_sha256={"type":"string","maxLength":64},edits={"type":"array","items":{"type":"object"},
                      "minItems":1,"maxItems":256},plan={"type":"object","description":"Inline protections only. No paths."},
                      roles={"type":"object"},patches={"type":"object","description":"Inline profiles by lane"},
                      require_above={"type":"number","minimum":0,"maximum":1})
    tools[0]=dict(TOOL,inputSchema=dict(TOOL["inputSchema"],properties={**PARAMS,**properties}),
                  description="Inspect a baseline, compare performance profiles, or verify up to 50 supplied linked edits with original MIDI.")
    for name in (["chart.review","chart.deliver"] if HANDOFF_ROOT else ["chart.review"]):
        write=name=="chart.deliver"
        tools.append(dict(name=name,description=("Save a new verified pair handoff under the configured root."
                    if write else "Compare supplied edits or selected performance controls at a fixed lead. No files retained."),
                    annotations=dict(readOnlyHint=not write,destructiveHint=False,openWorldHint=False),
                    inputSchema=dict(type="object",properties=properties,additionalProperties=False,
                                     required=NEEDED+["reference_base64","midi_sha256","edits"])))
    if HANDOFF_ROOT is not None:
        tools.append(EXPERIMENT)
    return tools


def compare_inline(args, write):
    schema=next(t for t in public_tools() if t["name"]=="chart.review")["inputSchema"]
    if not isinstance(args,dict) or set(args)-schema["properties"].keys() or set(schema["required"])-args.keys():
        raise ValueError("Supply the listed inline fields only")
    if write and HANDOFF_ROOT is None:
        raise ValueError("No private delivery root configured")
    entries=args["edits"]
    if not isinstance(entries,list) or not 1<=len(entries)<=256 or any(not isinstance(x,dict) or
            set(x) not in ({"bundle"},{"morph"}) for x in entries):
        raise ValueError("Only inline bundles and selected existing-note controls are accepted")
    for key in ("weights","dialect","lane","lead"):
        if not isinstance(args[key],str) or not args[key].replace("_","").isalnum() or len(args[key])>64:
            raise ValueError("Invalid selector")
    for key in ("section","lead_section"):
        if key in args and (type(args[key]) is not int or args[key]<1):
            raise ValueError("Invalid section")
    plan=dict(args.get("plan",{}))
    if "audio" in plan or "profiles" in plan:
        raise ValueError("No client paths. Use inline patches.")
    with tempfile.TemporaryDirectory(prefix="private-review-") as tmp:
        d=Path(tmp)
        inp=d/"original.mgchart"
        mid=d/"original.mid"
        inp.write_bytes(args["source"].encode())
        mid.write_bytes(base64.b64decode(args["reference_base64"],validate=True))
        def put(name,data):
            f=d/name
            f.write_text(json.dumps(data,allow_nan=False),encoding="utf-8")
            return f
        if args.get("patches"):
            plan["profiles"]={code:str(put(f"patch-{i}.json",profile))
                              for i,(code,profile) in enumerate(args["patches"].items())}
        dest=HANDOFF_ROOT/("review-"+uuid.uuid4().hex) if write else d/"compare"
        options=SimpleNamespace(source=inp,reference_midi=mid,edits=put("edits.json",entries),deliver=dest,
            bin_dir=BIN_DIR,sha256=args["sha256"],midi_sha256=args["midi_sha256"],weights=args["weights"],
            dialect=args["dialect"],lead=args["lead"],lead_section=args.get("lead_section"),section=args["section"],
            diagnostics=args.get("diagnostics","full"),diagnostic_rows=args.get("diagnostic_rows"),
            lane=args["lane"],seconds=args.get("seconds",30),plan=put("plan.json",plan),
            roles=put("roles.json",args.get("roles",{})),patch_check=None,require_above=args.get("require_above"))
        status=deliver_review.execute(options)
        report=json.loads((dest/"manifest.json").read_bytes())
        if not write:
            status.pop("path")
            report.pop("handoff")
        report.pop("plan",None)
        if args.get("compact"):
            import review_summary
            return dict(summary=status,velocity_ceiling=report["velocity_ceiling"],inspection=review_summary.compact(report))
        return dict(summary=status,comparison=report)


EXPERIMENT=dict(name="chart.experiment",
    description="Offline comparison of inline supplied choices. Use action start for asynchronous work. No client paths or installation.",
    annotations=dict(readOnlyHint=False,destructiveHint=False,openWorldHint=False),
    inputSchema=dict(type="object",additionalProperties=False,properties={
        "action":{"enum":["run","start","status","cancel","resume"]},
        "run_id":{"type":"string","pattern":"^[0-9a-f]{32}$"},
        "plan":{"type":"object","description":"mg.experiment/1, omit reference when using inputs"},
        "inputs":{"type":"object","description":"Inline reference, sha256, reference_base64 and midi_sha256"},
        "budget":{"type":"object"}}))


CONTROLLER="mg.experiment.controller/1"


def lifecycle(*args):
    """Run `midigenesis experiment|lifecycle ...` and return its JSON answer; a refusal becomes a ValueError."""
    exe=BIN_DIR/("midigenesis.exe" if os.name=="nt" else "midigenesis")
    proc=subprocess.run([exe,*map(str,args)],stdin=subprocess.DEVNULL,capture_output=True,timeout=600)
    if proc.returncode not in (0,7):
        raise ValueError(proc.stderr.decode(errors="replace").strip().rsplit("error: ",1)[-1][:300])
    return json.loads(proc.stdout)


def experiment_call(args):
    import experiment as ex
    from concurrent.futures import ThreadPoolExecutor
    if HANDOFF_ROOT is None:
        raise ValueError("configure --handoff-root to use chart.experiment")
    if not isinstance(args,dict) or set(args)-{"action","run_id","plan","inputs","budget"}:
        raise ValueError("unsupported experiment arguments")
    action=args.get("action","run")
    if action in ("run","start"):
        if "run_id" in args:
            raise ValueError("new run needs no ID")
        plan=dict(args["plan"])
        if "inputs" in args:
            if "reference" in plan:
                raise ValueError("supply one inline reference")
            plan["reference"]=args["inputs"]
        if "budget" in args:
            if "budget" in plan:
                raise ValueError("supply one budget")
            plan["budget"]=args["budget"]
        if len(json.dumps(plan))>48*1024*1024:
            raise ValueError("oversized plan")
        controller=plan.get("schema")==CONTROLLER
        if controller:
            # MG-3629 lifecycle plans run in the C++ controller over inline observations {input_sha256: observation}.
            observations=plan.pop("reference",{}).get("observations",{})
            if not isinstance(observations,dict) or any(not ex.re.fullmatch("[0-9a-f]{64}",k) for k in observations):
                raise ValueError("observations are keyed by input sha256")
        else:
            ex.expand(plan,HANDOFF_ROOT,True)
            ex.budget_for(plan,None,None)
        token=uuid.uuid4().hex
        workspace=ex.safe(HANDOFF_ROOT/("experiment-"+token))
        workspace.mkdir()
        ex.atomic(workspace/("request.json" if controller else "plan.json"),plan)
        ex.atomic(workspace/"experiment.json",dict(run_id=token,plan=ex.fingerprint(plan)))
        if controller:
            (workspace/"observations").mkdir()
            for digest,observation in observations.items():
                ex.atomic(workspace/"observations"/(digest+".json"),observation)
    elif action in ("resume","status","cancel"):
        if set(args)!={"action","run_id"} or not ex.re.fullmatch("[0-9a-f]{32}",args["run_id"]):
            raise ValueError("supply only action and opaque run_id")
        token=args["run_id"]
        workspace=ex.safe(HANDOFF_ROOT/("experiment-"+token))
        identity=ex.load(workspace/"experiment.json")
        ex.require(identity["run_id"]==token,"unknown experiment")
        request=workspace/"request.json"  # a lifecycle run: the controller owns plan.json
        plan=ex.load(request if request.exists() else workspace/"plan.json",48<<20)
        ex.require(identity["plan"]==ex.fingerprint(plan),"plan changed")
        # MG-3634: status and cancel are the CLI's shared run monitor, for review and lifecycle runs alike.
        if action in ("status","cancel"):
            return lifecycle("experiment",action,workspace)
        controller=plan.get("schema")==CONTROLLER
    else:
        raise ValueError("invalid action")

    def execute():
        if controller:
            return lifecycle("lifecycle","run",workspace/"request.json","--workspace",workspace,
                             "--observations",workspace/"observations")
        try:
            return ex.run(plan,workspace,workspace,remote=True)
        except Exception as error:
            result=dict(run_id=token,stop="error",decision="retain",error=str(error)[:300])
            if not (workspace/"result.json").exists():
                ex.atomic(workspace/"result.json",result)
            raise

    if action=="start":
        if not hasattr(experiment_call,"pool"):
            experiment_call.pool=ThreadPoolExecutor(max_workers=1)
        experiment_call.pool.submit(execute)
        return dict(run_id=token,stop="queued")
    return execute()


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
        reply["result"] = {"tools":public_tools()}
    elif method == "tools/call" and params.get("name") in NATIVE:
        name=params["name"]
        args=params.get("arguments",{})
        if name=="generator.describe":
            if set(args)!={"strategy"}:
                raise ValueError("Only strategy may be supplied")
            args=dict(args,metadata_only=True)
        out=native("tools/call",name=name,arguments=args)
        reply["result"]={k:out[k] for k in ("content","structuredContent","isError") if k in out}
    elif method == "tools/call" and params.get("name") in ("morph","morph.opportunities","chart.suggest","chart.review","chart.deliver","chart.experiment"):
        try:
            if params["name"]=="chart.experiment":
                result=experiment_call(params.get("arguments",{}))
            elif params["name"]=="morph" and "edits" in params.get("arguments",{}):
                values=params["arguments"]
                if not isinstance(values["edits"],list) or len(values["edits"])>50:
                    raise ValueError("Use 1..50 supplied Morph alternatives")
                result=compare_inline(values,False)
            elif params["name"]=="chart.suggest":
                result=suggest_inline(params.get("arguments"))
            elif params["name"].startswith("chart."):
                result=compare_inline(params.get("arguments"),params["name"]=="chart.deliver")
            else:
                result = (invoke if params["name"]=="morph" else opportunities)(params.get("arguments"))
            reply["result"] = dict(structuredContent=result,content=[dict(type="text",text=json.dumps(result,ensure_ascii=False))])
        except BudgetExpired:
            status=dict(timed_out=True,completion_reason="timeout",complete=False,recommendation=None)
            reply["result"]=dict(isError=True,structuredContent=status,content=[dict(type="text",text="budget expired")])
        except (ValueError,TypeError,RuntimeError,KeyError,AttributeError,OSError,IndexError) as error:
            reply["result"] = dict(isError=True,content=[dict(type="text",text=str(error)[:400] or "budget expired")])
    else:
        reply["error"] = dict(code=-32601,message="Unknown method or tool")
    return reply


if __name__ == "__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--bin-dir",type=Path,default=BIN_DIR)
    parser.add_argument("--handoff-root",type=Path)
    config=parser.parse_args()
    BIN_DIR=config.bin_dir.resolve()
    if config.handoff_root:
        HANDOFF_ROOT=deliver_review.ev.safe(config.handoff_root).resolve(strict=True)
        if not HANDOFF_ROOT.is_dir():
            parser.error("choose an existing private output directory")
    for line in sys.stdin.buffer:
        try:
            req=json.loads(line,object_pairs_hook=unique)
            if not isinstance(req,dict) or req.get("jsonrpc")!="2.0":
                raise ValueError("Invalid request")
            if "id" not in req:
                continue
            answer=respond(req)
        except (ValueError,AttributeError,TypeError,RecursionError,KeyError,OSError,subprocess.TimeoutExpired):
            answer=dict(jsonrpc="2.0",id=None,error=dict(code=-32600,message="Invalid request"))
        print(json.dumps(answer,separators=(",",":")),flush=True)
