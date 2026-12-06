#!/usr/bin/env python3
"""Stored Round 5 critique subset (MG-672, R6-160). Standard library only; run with `python -I`.

Selects, through the R6-220 corpus loader (scripts/experiments/corpus.py, the single reader of recorded LLM data), every
stored critique text that has the fact list it was given, and freezes it as manifest.json beside this file. It opens
only paths the loader hands out (record `file` values and its metadata file list), contacts no provider, spends
0 USD and copies no reply text, prompt text, request id or credential: each item is referenced by source path, a
pointer into the source and the sha256 of the pointed object. Only the offline-measured guard facts are copied.

Library: build(corpus) -> dict; validate(manifest, corpus) -> [problem]; item_object(item, corpus) -> dict (the
pointed finding or change, hash-verified; this is how E48 / R6-164 reads item text); network_uses(path) -> [module].
CLI (contract: specs/672-mg-672-stored-round-5-critique-subset-read-through-the/contracts/stored-subset.md):
  write | check     exit 0 ok, 1 differs or invalid, 2 refused.
"""
import ast
import hashlib
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import corpus as L  # noqa: E402

MANIFEST = REPO / "tests" / "r6" / "critique" / "stored" / "manifest.json"  # data stays there (MG-866 moved the code)
SCHEMA = "midigenesis.r6.critique_stored.v1"
MAX_FACTS = 12  # the MG-642 runner's factsFromS4 bound (tests/tools/real_validation.cpp)

# Selected critique stages: key -> (kind, list field inside the parsed source, string field holding JSON or None)
CRITIQUE_STAGES = {
    "S5a": ("critique", "findings", "text"),
    "S5b": ("critic_diff", "changes", None),
}
CITE_FIELD = {"critique": "facts", "critic_diff": "evidence"}
FACT_STAGE = "S4"

STAGE_REASONS = {
    "S0": "brief to song spec: no critique of a plan against facts",
    "S1": "plan (MGL text): not a critique",
    "S1.5": "offline plan lint: no LLM text",
    "S2": "alternative plan (MGL): not a critique",
    "S3": "offline compile: no LLM text",
    "S4": "offline guard measurement: it is the fact list of S5a and S5b, not a critique",
    "S6": "offline apply-and-rank: no LLM text",
    "S7a": "judge verdict: one decisive_fact sentence against a candidate pair summary built at request time; no "
           "stored id'd fact list, so not a critique with the fact list it was given",
    "S7b": "judge verdict: one decisive_fact sentence against a candidate pair summary built at request time; no "
           "stored id'd fact list, so not a critique with the fact list it was given",
    "S8": "offline export: no LLM text",
    "AB": "album bible: not a critique",
}
SOURCE_REASONS = {
    "mg286_run": "MG-286 plan cells and call usage records: plans and counts, no stored critique text",
    "mg286_report": "MG-286 comparative report: cell summaries and metrics, no stored critique text",
    "wire_tree": "MG-375 call usage records (dispatch/result events without reply text); its result files hold stage "
                 "counters, metrics and a critique_stop code only, no stored critique text",
    "client_session": "MG-201 client session: session usage and status only, no stored critique text",
    "run_meta": "run metadata or comparison summary: counts and metrics, no stored critique text",
}
NETWORK_MODULES = ("socket", "http", "urllib", "ssl", "requests", "httpx", "aiohttp", "asyncio", "subprocess",
                   "ftplib", "smtplib", "websocket", "websockets", "anthropic", "openai")

REDACTION_NOTE = ("stored by MG-642 as the model's reply body only (no request id, credential or prompt); this "
                  "manifest copies no reply text: the item is referenced by source path, pointer and item_sha256")


def sha256_bytes(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def canonical(obj) -> bytes:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode("utf-8")


def dumps(obj) -> str:
    return L.dumps(obj)


def resolve(doc, pointer: str):
    """JSON pointer into doc; '#' parses the string reached so far as JSON and continues."""
    cur = doc
    for i, part in enumerate(pointer.split("#")):
        if i > 0:
            cur = json.loads(cur)
        for tok in [t for t in part.split("/") if t != ""]:
            tok = tok.replace("~1", "/").replace("~0", "~")
            cur = cur[int(tok)] if isinstance(cur, list) else cur[tok]
    return cur


def _stage_parts(rec: dict):
    # record id: stage:MG-642:<campaign>:<stem>
    _, feature, campaign, stem = rec["id"].split(":", 3)
    return feature, campaign, stem


def _file_hash(corpus, rec: dict) -> str:
    return (corpus.files.get(rec["source"]) or {}).get(rec["file"])


def _stage_titles(corpus, stage_file: str) -> dict:
    run = Path(stage_file).parent.parent.as_posix()
    pre = run + "/preflight.json"
    if pre not in corpus.metadata:
        return {}
    doc = json.loads((corpus.root / pre).read_text(encoding="utf-8"))
    return {s["key"]: s.get("title") for s in doc.get("stages") or []}


def build(corpus) -> dict:
    stages = list(corpus.iter_records("stage"))
    by_campaign = {}
    for r in stages:
        _, campaign, stem = _stage_parts(r)
        by_campaign.setdefault(campaign, {})[stem] = r
    items, not_selected, texts = [], [], set()
    for r in stages:
        feature, campaign, stem = _stage_parts(r)
        key = stem.split(".turn")[0]
        spec = CRITIQUE_STAGES.get(stem)
        if spec is None or r["grade"] != "bindable":
            reason = STAGE_REASONS.get(key, "not a critique stage")
            if r["grade"] != "bindable":
                reason = f"{r['status']} stage (loader reason {r['reason']}): no usable text"
            not_selected.append({"level": "record", "id": r["id"], "reason": reason})
            continue
        kind, list_field, json_field = spec
        s4 = by_campaign[campaign].get(FACT_STAGE)
        facts, fsrc, fsha = [], None, None
        if s4 is not None:
            fsrc, fsha = s4["file"], _file_hash(corpus, s4)
            fdoc = json.loads((corpus.root / s4["file"]).read_text(encoding="utf-8"))
            for x in (fdoc.get("facts") or [])[:MAX_FACTS]:
                facts.append({"id": f"F{len(facts) + 1}", "text": x["text"], "flagged": bool(x["flagged"])})
        doc = json.loads((corpus.root / r["file"]).read_text(encoding="utf-8"))
        base = "/" + json_field + "#" if json_field else ""
        entries = resolve(doc, base + "/" + list_field)
        title = _stage_titles(corpus, r["file"]).get(key)
        fact_ids = {f["id"] for f in facts}
        for i, entry in enumerate(entries):
            pointer = f"{base}/{list_field}/{i}"
            cited = list(entry.get(CITE_FIELD[kind]) or [])
            items.append({
                "id": f"{feature}:{campaign}:{stem}:{i}",
                "census_row": {"record_id": r["id"], "source": r["source"]},
                "stage": stem, "stage_title": title, "kind": kind, "index": i,
                "source_path": r["file"], "source_sha256": _file_hash(corpus, r),
                "pointer": pointer, "item_sha256": sha256_bytes(canonical(resolve(doc, pointer))),
                "facts": facts, "facts_source_path": fsrc, "facts_source_sha256": fsha,
                "cited_fact_ids": cited, "unmatched_fact_ids": sorted(set(cited) - fact_ids),
                "label": r["label"], "provider": r["provider"], "model": r["model"],
                "redaction_note": REDACTION_NOTE,
            })
            texts.add(r["id"])
    census = json.loads((corpus.root / L.CENSUS_FILE).read_text(encoding="utf-8"))
    sel_sources = {i["census_row"]["source"] for i in items}
    for sid, src in sorted(census["sources"].items()):
        if sid in sel_sources:
            continue
        not_selected.append({"level": "source", "id": sid,
                             "reason": SOURCE_REASONS.get(src["kind"], f"source kind {src['kind']}: no stored critique text")})
    items.sort(key=lambda i: i["id"])
    not_selected.sort(key=lambda n: (n["level"], n["id"]))
    return {
        "schema": SCHEMA, "feature": "MG-672", "r6_id": "R6-160",
        "loader_version": L.LOADER_VERSION,
        "census_file": L.CENSUS_FILE, "census_sha256_lf": L.sha256_lf(corpus.root / L.CENSUS_FILE),
        "basis": "recorded data only, read through the R6-220 corpus loader; 0 USD; no provider call; counts and "
                 "references, not judgements",
        "provider_calls": 0, "usd": 0,
        "n_items": len(items), "n_critique_texts": len(texts),
        "small_n_note": (f"n = {len(items)} items from {len(texts)} stored critique texts of one MG-642 campaign; "
                         "reported as is, never padded or synthesised; E48 describes this arm only"),
        "labels_note": "no hand labels; statements are labelled only at run time by the E48 checker",
        "redaction_note": REDACTION_NOTE,
        "selection_rule": {"critique_stages": {k: v[0] for k, v in sorted(CRITIQUE_STAGES.items())},
                           "fact_stage": FACT_STAGE, "fact_ids": "F1..Fn in S4 order, at most 12"},
        "items": items,
        "not_selected": not_selected,
    }


def _disk_sha(corpus, rel) -> str:
    p = corpus.root / rel if rel else None
    return sha256_bytes(p.read_bytes()) if p is not None and p.is_file() else None


def validate(manifest: dict, corpus) -> list:
    probs = []
    ids = {r["id"]: r for r in corpus.records}
    census = json.loads((corpus.root / L.CENSUS_FILE).read_text(encoding="utf-8"))
    if manifest.get("census_sha256_lf") != L.sha256_lf(corpus.root / L.CENSUS_FILE):
        probs.append("census_sha256_lf differs from the committed census")
    items = manifest.get("items") or []
    if manifest.get("n_items") != len(items):
        probs.append(f"n_items {manifest.get('n_items')} != {len(items)} items")
    if manifest.get("provider_calls") != 0 or manifest.get("usd") != 0:
        probs.append("provider_calls and usd must be 0")
    for it in items:
        iid = it.get("id")
        if not it.get("facts"):
            probs.append(f"{iid}: empty fact list")
        row = it.get("census_row") or {}
        rec = ids.get(row.get("record_id"))
        if rec is None:
            probs.append(f"{iid}: record {row.get('record_id')} is not in the R6-220 census (loader records)")
        if row.get("source") not in census["sources"]:
            probs.append(f"{iid}: source {row.get('source')} is not in the R6-220 census")
        if rec is not None and rec.get("file") != it.get("source_path"):
            probs.append(f"{iid}: source_path differs from the census record's file")
        disk = _disk_sha(corpus, it.get("source_path"))
        if not it.get("source_sha256"):
            probs.append(f"{iid}: source_sha256 missing")
        elif it["source_sha256"] != disk or (rec is not None and it["source_sha256"] != _file_hash(corpus, rec)):
            probs.append(f"{iid}: source_sha256 differs from the file on disk")
        if not it.get("facts_source_sha256") or it["facts_source_sha256"] != _disk_sha(corpus, it.get("facts_source_path")):
            probs.append(f"{iid}: facts_source_sha256 missing or differs")
        if not it.get("item_sha256"):
            probs.append(f"{iid}: item_sha256 missing")
        elif disk is not None:
            try:
                doc = json.loads((corpus.root / it["source_path"]).read_text(encoding="utf-8"))
                if sha256_bytes(canonical(resolve(doc, it["pointer"]))) != it["item_sha256"]:
                    probs.append(f"{iid}: item_sha256 differs from the pointed object")
            except (KeyError, IndexError, ValueError, TypeError):
                probs.append(f"{iid}: pointer {it.get('pointer')} does not resolve")
        fids = {f.get("id") for f in it.get("facts") or []}
        if sorted(set(it.get("cited_fact_ids") or []) - fids) != (it.get("unmatched_fact_ids") or []):
            probs.append(f"{iid}: unmatched_fact_ids does not equal the cited ids absent from the fact list")
    selected = {(i.get("census_row") or {}).get("record_id") for i in items}
    listed = {(n.get("level"), n.get("id")) for n in manifest.get("not_selected") or [] if (n.get("reason") or "").strip()}
    for r in corpus.iter_records("stage"):
        if r["id"] not in selected and ("record", r["id"]) not in listed:
            probs.append(f"stage record {r['id']} neither selected nor listed with a reason")
    sel_sources = {(i.get("census_row") or {}).get("source") for i in items}
    for sid in census["sources"]:
        if sid not in sel_sources and ("source", sid) not in listed:
            probs.append(f"census source {sid} neither selected nor listed with a reason")
    return probs


def item_object(item: dict, corpus) -> dict:
    """The pointed finding or change of an item, read from the loader-given path after verifying both hashes."""
    ids = {r["id"]: r for r in corpus.records}
    rec = ids.get(item["census_row"]["record_id"])
    if rec is None or rec["file"] != item["source_path"]:
        raise ValueError(f"{item['id']}: not a census record of this corpus")
    raw = (corpus.root / rec["file"]).read_bytes()
    if sha256_bytes(raw) != item["source_sha256"]:
        raise ValueError(f"{item['id']}: source_sha256 differs")
    obj = resolve(json.loads(raw.decode("utf-8")), item["pointer"])
    if sha256_bytes(canonical(obj)) != item["item_sha256"]:
        raise ValueError(f"{item['id']}: item_sha256 differs")
    return obj


def network_uses(path: Path) -> list:
    tree = ast.parse(Path(path).read_text(encoding="utf-8"))
    out = []
    for node in ast.walk(tree):
        names = []
        if isinstance(node, ast.Import):
            names = [a.name for a in node.names]
        elif isinstance(node, ast.ImportFrom) and node.module:
            names = [node.module]
        out += [n for n in names if n.split(".")[0] in NETWORK_MODULES]
    return sorted(set(out))


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if len(argv) != 1 or argv[0] not in ("write", "check"):
        print("usage: stored_subset.py write|check", file=sys.stderr)
        return 2
    try:
        corpus = L.load()
    except L.LoaderError as e:
        print(f"critique stored subset: refused: {e}", file=sys.stderr)
        return 2
    text = dumps(build(corpus))
    if argv[0] == "write":
        MANIFEST.write_bytes(text.encode("utf-8"))
        m = json.loads(text)
        print(f"critique stored subset: wrote {MANIFEST.name} ({m['n_items']} items from {m['n_critique_texts']} texts)")
        return 0
    if not MANIFEST.is_file():
        print("critique stored subset: manifest missing")
        return 1
    old = MANIFEST.read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
    probs = validate(json.loads(old), corpus)
    if old != text:
        probs.insert(0, "manifest differs from its regeneration")
    if probs:
        print("critique stored subset: " + "; ".join(probs))
        return 1
    print("critique stored subset: equal")
    return 0


if __name__ == "__main__":
    sys.exit(main())
