"""Recorded-plan corpus loader and source census (MG-664, R6-220); standard library only.

The single reader of recorded LLM data in Round 6. It reads only the sources listed in corpus_sources.json, yields one
deduplicated record per recorded cell, call, stage or session, checks every plan file against its cell's mgl_sha256,
grades each record bindable or unbindable and writes the source census. It also keeps the frozen prompt attribute
sidecars (rule r6-attr-1). It contacts no provider and copies no reply text, prompt text or request id.

  python -I scripts/experiments/corpus.py records [--kind K] | census --out PATH | census --check PATH
                                          | attributes --write | attributes --check     [--root DIR] [--sources FILE]
Exit 0 ok, 1 a check differs, 2 refused. Library: load(root, sources_path) -> Corpus (records, iter_records, census).
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
HERE = "scripts/experiments"
SOURCES_FILE = HERE + "/corpus_sources.json"
TUNING_SIDECAR = HERE + "/prompt_attributes.json"
HOLDOUT_SIDECAR = HERE + "/holdout_attributes.json"
TUNING_PROMPTS = "docs/lab/engineering/protocol/prompts/tuning.json"
HOLDOUT_PROMPTS = "docs/lab/engineering/protocol/prompts/holdout.json"
PREREG = "docs/lab/engineering/protocol/preregistration-v1.json"
CENSUS_FILE = "docs/lab/engineering/rounds/round6/results/corpus-census.json"
SOURCES_SCHEMA = "midigenesis.r6.corpus_sources.v1"
CENSUS_SCHEMA = "midigenesis.r6.corpus_census.v1"
SIDECAR_SCHEMA = "midigenesis.r6.prompt_attributes.v1"
LOADER_VERSION = "1"
RULE_VERSION = "r6-attr-1"
KINDS = ("mg286_run", "mg286_report", "run_meta", "wire_tree", "mg642_song", "client_session")
LLM_ARMS = ("claude-direct-mgl", "claude-tools", "local-llm", "local-llm-tools")
REASONS = ("plan_missing", "mgl_sha256_mismatch", "a4_refinement_not_replayable", "no_result", "stage_refused",
           "stage_unusable", "stage_file_mismatch")
CAP_STOPS = ("max_tokens", "length")
HOLDOUT_IDS = tuple(f"P{i:03d}" for i in range(31, 41))
RT_C12_1_THRESHOLD = 0.20


class LoaderError(Exception):
    """A refusal: nothing is yielded (exit 2)."""


class UnknownSource(LoaderError):
    pass


class ConflictingDuplicate(LoaderError):
    pass


def sha256_bytes(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def sha256_lf(path: Path) -> str:
    return sha256_bytes(path.read_bytes().replace(b"\r\n", b"\n"))


def dumps(obj) -> str:
    return json.dumps(obj, sort_keys=True, indent=1, ensure_ascii=False) + "\n"


def read_json(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def jsonl(path: Path):
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines() if line.strip()]


def blank(kind, rid, source, file) -> dict:
    return {"id": rid, "kind": kind, "source": source, "file": file, "provider": None, "model": None, "date": None,
            "label": None, "arm": None, "prompt": None, "seed": None, "status": None, "mgl_sha256": None,
            "midi_sha256": None, "plan_file": None, "plan_sha256_ok": None, "requests": None, "repairs": None,
            "input_tokens": None, "output_tokens": None, "reasoning_tokens": None, "millis": None, "stop_reasons": [],
            "max_tokens": None, "usd": None, "grade": "bindable", "reason": None, "shares_plan_with": None,
            "duplicate_files": []}


def unbindable(rec, reason, status=None):
    if status:
        rec["status"] = status
    rec["grade"], rec["reason"] = "unbindable", reason


def tally(values) -> dict:
    out = {}
    for v in values:
        out[v] = out.get(v, 0) + 1
    return out


class Corpus:
    def __init__(self, root: Path, cfg: dict):
        self.root, self.cfg = root, cfg
        self.by_id = {}          # identity -> record
        self.raw = {}            # identity -> (raw source dict, file), to compare duplicates
        self.dup_counts, self.uncertain = {}, {}
        self.files = {}          # source id -> {relpath: sha256}
        self.metadata = {}       # relpath -> sha256
        self.mismatches, self.offline_report_cells = [], []
        self.mg286_prompts, self.source_kinds = set(), {}

    def rel(self, p: Path) -> str:
        return p.resolve().relative_to(self.root.resolve()).as_posix()

    def hash(self, sid, p: Path) -> str:
        h = sha256_bytes(p.read_bytes())
        self.files.setdefault(sid, {})[self.rel(p)] = h
        return h

    def add(self, rec, raw, sid, file):
        if not self.duplicate(rec["id"], raw, sid, file):
            self.by_id[rec["id"]] = rec
            self.raw[rec["id"]] = (raw, file)

    def duplicate(self, rid, raw, sid, file) -> bool:
        """True when rid is known: an equal later copy is counted, a differing one refused."""
        if rid not in self.by_id:
            return False
        first, first_file = self.raw[rid]
        diff = sorted(k for k in set(first) & set(raw) if first[k] != raw[k])
        if diff:
            raise ConflictingDuplicate(f"conflicting duplicate {rid}: fields {', '.join(diff)} differ between "
                                       f"{first_file} and {file}")
        self.dup_counts[sid] = self.dup_counts.get(sid, 0) + 1
        if file not in self.by_id[rid]["duplicate_files"]:
            self.by_id[rid]["duplicate_files"].append(file)
        return True

    # one reader per source kind ----------------------------------------------------------------------------------
    def read_calls(self, sid, wire: Path, arm, default_provider=None):
        file = self.rel(wire)
        self.hash(sid, wire)
        dispatch, results = {}, {}
        for ev in jsonl(wire):
            if ev.get("event") == "dispatch":
                dispatch[ev["id"]] = ev
            elif ev.get("event") == "result":
                results[ev["id"]] = ev
            elif ev.get("event") == "uncertain_not_resent":
                self.uncertain[sid] = self.uncertain.get(sid, 0) + 1
        for cid in sorted(set(dispatch) | set(results)):
            d, r = dispatch.get(cid, {}), results.get(cid)
            rec = blank("call", "call:" + cid, sid, file)
            rec.update(provider=d.get("provider") or default_provider, model=(r or {}).get("response_model") or d.get("model"),
                       date=date_of(d.get("utc") or (r or {}).get("utc")), arm=arm, max_tokens=d.get("max_tokens"),
                       requests=1)
            if r is None:
                unbindable(rec, "no_result", "no_result")
                r = {"id": cid}
            else:
                rec.update(status="ok" if r.get("ok") else "failed", input_tokens=r.get("input_tokens"),
                           output_tokens=r.get("output_tokens"), reasoning_tokens=r.get("reasoning_tokens"),
                           millis=r.get("wall_ms"), usd=r.get("charged_usd"),
                           stop_reasons=[r.get("stop_reason")] if r.get("stop_reason") is not None else [])
            self.add(rec, r, sid, file)
        res = wire.parent / "result.json"
        if res.is_file():
            self.hash(sid, res)
            for r in (read_json(res).get("wire") or {}).get("results") or []:
                if not self.duplicate("call:" + r["id"], r, sid, self.rel(res)):
                    raise ConflictingDuplicate(f"{self.rel(res)} holds call {r['id']} that {file} does not record")

    def cell(self, sid, src, c, file, run_dir) -> dict:
        arm, prompt, seed = c.get("arm"), c.get("prompt"), c.get("seed")
        provider = src.get("provider") or (
            "claude" if arm.startswith("claude") or arm == "A4" else "local" if arm.startswith("local") else None)
        rec = blank("cell", f"cell:MG-286:{arm}:{prompt}:{seed}", sid, file)
        rec.update(provider=provider, model=c.get("model"), date=src.get("date"), arm=arm,
                   prompt=prompt, seed=seed, status=c.get("status"), mgl_sha256=c.get("mgl_sha256"),
                   midi_sha256=c.get("midi_sha256"), stop_reasons=list(c.get("stop_reasons") or []))
        for k in ("requests", "repairs", "input_tokens", "output_tokens", "reasoning_tokens", "millis", "usd"):
            rec[k] = c.get(k)
        if arm == "A4":
            unbindable(rec, "a4_refinement_not_replayable")
        elif arm in LLM_ARMS:
            plan = run_dir / "mgl" / f"{arm}_{prompt}_{seed}.mgl" if run_dir else None
            if plan is not None and plan.is_file():
                rec["plan_file"] = self.rel(plan)
                rec["plan_sha256_ok"] = self.hash(sid, plan) == c.get("mgl_sha256")
            if c.get("status") != "ok":
                unbindable(rec, f"status_{c.get('status')}")
            elif rec["plan_file"] is None:
                unbindable(rec, "plan_missing")
            elif not rec["plan_sha256_ok"]:
                unbindable(rec, "mgl_sha256_mismatch")
                self.mismatches.append(rec["plan_file"])
        return rec

    def read_mg286_run(self, sid, src, path: Path):
        cells = path / "cells.jsonl"
        self.hash(sid, cells)
        for c in jsonl(cells):
            self.mg286_prompts.add(c.get("prompt"))
            self.add(self.cell(sid, src, c, self.rel(cells), path), c, sid, self.rel(cells))
        if (path / "wire.jsonl").is_file():
            self.read_calls(sid, path / "wire.jsonl", None, src.get("provider"))

    def read_mg286_report(self, sid, src, path: Path):
        self.hash(sid, path)
        file = self.rel(path)
        for c in read_json(path).get("cells") or []:
            self.mg286_prompts.add(c.get("prompt"))
            if c.get("arm") not in LLM_ARMS and c.get("arm") != "A4":
                self.offline_report_cells.append(c.get("prompt"))
            elif not self.duplicate(f"cell:MG-286:{c.get('arm')}:{c.get('prompt')}:{c.get('seed')}", c, sid, file):
                self.add(self.cell(sid, src, c, file, None), c, sid, file)

    def read_wire_tree(self, sid, src, path: Path):
        for wire in sorted(path.rglob("wire.jsonl")):
            self.read_calls(sid, wire, wire.parent.relative_to(path).as_posix() or None, src.get("provider"))
        for meta in sorted(path.rglob("summary.json")):
            self.metadata[self.rel(meta)] = self.hash(sid, meta)

    def read_mg642_song(self, sid, src, path: Path):
        for wire in sorted(path.glob("wire-*.jsonl")):
            self.read_calls(sid, wire, wire.stem[len("wire-"):], None)
        for n in ("stages.json", "summary.json", "preflight.json", "campaign-view.json"):
            if (path / n).is_file():
                self.metadata[self.rel(path / n)] = self.hash(sid, path / n)
        pre = read_json(path / "preflight.json")
        lanes = {s["key"]: s["lane"] for s in pre.get("stages") or []}
        models = {"claude": pre.get("claude_model"), "qwen": pre.get("qwen_model")}
        campaign = read_json(path / "summary.json").get("campaign_id")
        for f in sorted((path / "stages").glob("*.json")):
            stem = f.name[:-len(".json")]
            lane = lanes.get(stem.split(".turn")[0])
            h = self.hash(sid, f)
            rec = blank("stage", f"stage:MG-642:{campaign}:{stem}", sid, self.rel(f))
            rec.update(arm=lane, provider={"claude": "claude", "qwen": "local"}.get(lane), model=models.get(lane),
                       date=src.get("date"))
            text = f.read_text(encoding="utf-8")
            try:
                body, rec["status"] = json.loads(text), "json"
            except ValueError:
                body, rec["status"] = None, "mgl_text" if text.startswith("MGL ") else "text"
            if ".refused" in stem:
                unbindable(rec, "stage_refused", "refused")
            elif isinstance(body, dict) and body.get("usable") is False:
                unbindable(rec, "stage_unusable", "unusable")
            elif isinstance(body, dict) and isinstance(body.get("files"), list):
                for entry in body["files"]:
                    target = path / entry["name"]
                    if not target.is_file() or self.hash(sid, target) != entry.get("sha256"):
                        unbindable(rec, "stage_file_mismatch")
                        self.mismatches.append(self.rel(target))
            self.add(rec, {"sha256": h}, sid, rec["file"])

    def read_client_session(self, sid, src, path: Path):
        self.hash(sid, path)
        doc = read_json(path)
        s = doc.get("session") or {}
        usage = s.get("usage") or {}
        models = sorted((s.get("modelUsage") or {}).keys())
        rec = blank("session", "session:" + str(s.get("session_id")), sid, self.rel(path))
        rec.update(provider=src.get("provider"), model=models[0] if models else None,
                   date=doc.get("recorded") or src.get("date"), arm="claude-code-mcp-client", status=s.get("subtype"),
                   input_tokens=usage.get("input_tokens"), output_tokens=usage.get("output_tokens"),
                   millis=s.get("duration_ms"), usd=s.get("total_cost_usd"), requests=s.get("num_turns"))
        if s.get("is_error"):
            unbindable(rec, f"status_{s.get('subtype')}")
        self.add(rec, {"session_id": s.get("session_id")}, sid, rec["file"])

    def read_run_meta(self, sid, src, path: Path):
        self.metadata[self.rel(path)] = self.hash(sid, path)

    # ------------------------------------------------------------------------------------------------------------
    def read(self) -> "Corpus":
        for src in self.cfg.get("sources") or []:
            sid, kind = src.get("id"), src.get("kind")
            if kind not in KINDS:
                raise UnknownSource(f"source {sid!r} has unknown kind {kind!r}")
            if sid in self.source_kinds:
                raise UnknownSource(f"source id {sid!r} is listed twice")
            path = self.root / src.get("path", "")
            if not src.get("path") or not path.exists():
                raise UnknownSource(f"source {sid!r} path {src.get('path')!r} does not exist")
            self.source_kinds[sid] = src
            getattr(self, "read_" + kind)(sid, src, path)
        for rec in self.by_id.values():
            if rec["model"] == "":
                rec["model"] = None  # an empty recorded model id is absent, never invented
            model = rec["model"] or ("offline" if rec["arm"] == "offline" else "unrecorded-model")
            rec["label"] = f"recorded {model} {rec['date']}"
            rec["duplicate_files"].sort()
        direct = {(r["prompt"], r["seed"]): r for r in self.by_id.values()
                  if r["kind"] == "cell" and r["arm"] == "claude-direct-mgl"}
        for r in self.by_id.values():
            d = direct.get((r["prompt"], r["seed"])) if r["kind"] == "cell" and r["arm"] == "A4" else None
            if d is not None and d["mgl_sha256"] == r["mgl_sha256"] and r["mgl_sha256"]:
                r["shares_plan_with"] = d["id"]
        self.records = [self.by_id[k] for k in sorted(self.by_id)]
        return self

    def iter_records(self, kind=None):
        return (r for r in self.records if kind is None or r["kind"] == kind)

    def output_caps(self) -> dict:
        """Per provider: share of calls stopped at or near the default output cap (red-team item RT-C12-1)."""
        out = {}
        caps = self.cfg.get("default_output_caps") or {}
        for prov in sorted(caps):
            cap = caps[prov]["tokens"]
            calls = [r for r in self.iter_records("call") if r["provider"] == prov]
            done = [r for r in calls if isinstance(r["output_tokens"], int)]
            stops = [r for r in done if set(r["stop_reasons"]) & set(CAP_STOPS)]
            at = sum(1 for r in done if r["output_tokens"] >= cap)
            cens = sum(1 for r in stops if r["output_tokens"] < cap and (r["max_tokens"] or 0) < cap)
            n = len(done)
            lo = round(at / n, 6) if n else 0.0
            hi = round((at + cens) / n, 6) if n else 0.0
            verdict = ("upheld" if lo > RT_C12_1_THRESHOLD else
                       "not_upheld" if hi <= RT_C12_1_THRESHOLD else "undetermined")
            out[prov] = {"default_cap": cap, "default_cap_source": caps[prov].get("source"), "calls": len(calls),
                         "calls_with_result": n, "cap_stops": len(stops), "at_or_above_default": at,
                         "censored_below_default": cens, "share_lower": lo, "share_upper": hi,
                         "recorded_max_tokens": tally(str(r["max_tokens"]) for r in calls),
                         "threshold": RT_C12_1_THRESHOLD, "verdict_rt_c12_1": verdict}
        return out

    def census(self) -> dict:
        def count(field, kind=None):
            return tally(str(r[field]) if r[field] is not None else "-" for r in self.iter_records(kind))

        by_src_kind = {}
        for r in self.records:
            by_src_kind.setdefault(r["source"], {}).setdefault(r["kind"], 0)
            by_src_kind[r["source"]][r["kind"]] += 1
        sources = {}
        for sid, src in self.source_kinds.items():
            files = self.files.get(sid, {})
            sources[sid] = {"kind": src["kind"], "path": src["path"], "date": src.get("date"), "files": len(files),
                            "files_sha256": sha256_bytes("".join(f"{p} {h}\n" for p, h in sorted(files.items()))
                                                         .encode("utf-8")),
                            "duplicates_collapsed": self.dup_counts.get(sid, 0),
                            "uncertain_not_resent_events": self.uncertain.get(sid, 0),
                            "records": by_src_kind.get(sid, {})}
        accepted = tally(r["arm"] for r in self.iter_records("cell") if r["arm"] in LLM_ARMS and r["grade"] == "bindable")
        a4 = [r for r in self.iter_records("cell") if r["arm"] == "A4"]
        mg286 = sorted(p for p in self.mg286_prompts if p)
        prompt_checks = {"mg286_prompts_used": mg286, "holdout_prompts_used_by_mg286": sorted(set(mg286) & set(HOLDOUT_IDS))}
        ps = self.cfg.get("prompt_sets")
        if ps:
            prompt_checks["holdout_sha256_lf"] = sha256_lf(self.root / ps["holdout"])
            prompt_checks["holdout_sha256_preregistered"] = read_json(self.root / ps["preregistration"])["holdout_sha256"]
            prompt_checks["holdout_hash_ok"] = prompt_checks["holdout_sha256_lf"] == prompt_checks["holdout_sha256_preregistered"]
            prompt_checks["holdout_note"] = "committed and visible prompts: new units, not sealed ones"
        sidecars = {}
        for name, pin in sorted((self.cfg.get("frozen") or {}).items()):
            p = self.root / HERE / name
            h = sha256_lf(p) if p.is_file() else None
            sidecars[name] = {"sha256_lf": h, "pin": pin, "pin_ok": h == pin}
        return {
            "schema": CENSUS_SCHEMA,
            "loader_version": LOADER_VERSION,
            "basis": "recorded data only; 0 USD; no provider contacted; counts, not judgements",
            "sources": sources,
            "metadata_files": dict(sorted(self.metadata.items())),
            "records": {"total": len(self.records), "by_kind": count("kind"), "by_provider": count("provider"),
                        "by_model": count("model"), "by_date": count("date"), "by_arm": count("arm"),
                        "by_prompt": count("prompt", "cell"), "by_seed": count("seed", "cell"), "by_source": by_src_kind},
            "accepted_plans": {"by_arm": dict(sorted(accepted.items())), "total": sum(accepted.values()),
                               "definition": "LLM-arm cell, status ok, plan file present and equal to its mgl_sha256 (X8)"},
            "hash_mismatches": sorted(set(self.mismatches)),
            "grades": {"bindable": sum(1 for r in self.records if r["grade"] == "bindable"),
                       "unbindable": dict(sorted(tally(r["reason"] for r in self.records
                                                       if r["grade"] == "unbindable").items()))},
            "a4": {"cells": len(a4), "sharing_mgl_sha256_with_claude_direct_mgl": sum(1 for r in a4 if r["shares_plan_with"]),
                   "not_sharing": sorted(r["id"] for r in a4 if not r["shares_plan_with"])},
            "report_offline_cells": {"count": len(self.offline_report_cells),
                                     "prompts": sorted(set(p for p in self.offline_report_cells if p))},
            "output_caps": self.output_caps(),
            "unlisted_recorded_dirs": self.unlisted(),
            "prompt_checks": prompt_checks,
            "sidecars": sidecars,
        }

    def unlisted(self) -> list:
        """`real-*` folders under the scan roots that no listed source covers."""
        listed = [(self.root / s["path"]).resolve() for s in self.source_kinds.values()]
        out = []
        for sr in self.cfg.get("scan_roots") or []:
            base = self.root / sr
            for d in sorted(base.iterdir()) if base.is_dir() else []:
                if d.is_dir() and d.name.startswith("real-"):
                    dr = d.resolve()
                    if not any(dr == l or l in dr.parents or dr in l.parents for l in listed):
                        out.append(self.rel(d))
        return out


def date_of(utc):
    return utc[:10] if isinstance(utc, str) and len(utc) >= 10 else None


def missing_local_sources(root=None, sources_path=None) -> list:
    """Owner 2026-12-05: .autonomy/evidence/ is local only (not in git). The recorded sources that are absent from this
    checkout (a fresh clone or CI has none); the corpus tests skip, saying so, when any is missing."""
    root = Path(root) if root else REPO
    sp = Path(sources_path) if sources_path else root / SOURCES_FILE
    return [s["path"] for s in read_json(sp).get("sources", []) if not (root / s["path"]).exists()]


def load(root=None, sources_path=None) -> Corpus:
    root = Path(root) if root else REPO
    sp = Path(sources_path) if sources_path else root / SOURCES_FILE
    cfg = read_json(sp)
    if cfg.get("schema") != SOURCES_SCHEMA:
        raise UnknownSource(f"{sp.name}: schema {cfg.get('schema')!r} is not {SOURCES_SCHEMA}")
    return Corpus(root, cfg).read()


# prompt attributes, rule r6-attr-1 ------------------------------------------------------------------------------
MODES = ("major", "minor", "ionian", "dorian", "phrygian", "lydian", "mixolydian", "aeolian", "locrian")
KEY_RE = re.compile(r"\bin ([A-G])(-sharp|-flat)?(?: (" + "|".join(MODES) + r"))?\b")
METRE_RE = re.compile(r"\b(\d{1,2}/\d{1,2})\b")
PITCH_CLASS = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
RULE_TEXT = ("Attributes come from the prompt text and hints only, never from a plan. key_tonic: first match of "
             "'in <A-G>[-sharp|-flat][ <mode>]' in the text (source text); mode: only when that match names one of "
             + ", ".join(MODES) + " (source text); metre: first 'N/M' in the text (source text); tempo and genre: the "
             "hint values, source text when the hint value occurs as a whole word in the text (case-insensitive), "
             "otherwise hint. Absent attributes are null.")
# The sidecars are frozen before any Round 6 scoring, so their text keeps the loader's path at the time of writing.
WRITTEN_BY = "scripts/r6/corpus/loader.py attributes --write (MG-664, R6-220), before any Round 6 scoring"


def prompt_attributes(p: dict) -> dict:
    text, hints = p["text"], p.get("hints") or {}
    out = {"id": p["id"], "tempo": None, "key_tonic": None, "mode": None, "metre": None, "genre": None}
    m = KEY_RE.search(text)
    if m:
        sign, shift = {"-sharp": ("#", 1), "-flat": ("b", -1)}.get(m.group(2), ("", 0))
        out["key_tonic"] = {"value": m.group(1) + sign, "pc": (PITCH_CLASS[m.group(1)] + shift) % 12, "source": "text"}
        if m.group(3):
            out["mode"] = {"value": m.group(3), "source": "text"}
    mm = METRE_RE.search(text)
    if mm:
        out["metre"] = {"value": mm.group(1), "source": "text"}
    for k in ("tempo", "genre"):
        if k in hints:
            in_text = re.search(r"\b" + re.escape(str(hints[k]).lower()) + r"\b", text.lower()) is not None
            out[k] = {"value": hints[k], "source": "text" if in_text else "hint"}
    return out


def holdout_hash_ok(root: Path) -> bool:
    return sha256_lf(root / HOLDOUT_PROMPTS) == read_json(root / PREREG).get("holdout_sha256")


def sidecar(root: Path, prompts_rel: str, set_name: str) -> dict:
    side = {"schema": SIDECAR_SCHEMA, "rule_version": RULE_VERSION, "rule": RULE_TEXT, "prompt_set": set_name,
            "source_file": prompts_rel, "source_sha256_lf": sha256_lf(root / prompts_rel), "written_by": WRITTEN_BY,
            "prompts": [prompt_attributes(p) for p in read_json(root / prompts_rel)["prompts"]]}
    if set_name == "holdout":
        side["holdout_hash_ok"] = holdout_hash_ok(root)
        side["note"] = ("P031..P040 are committed and visible: new units, not sealed ones; no MG-286 cell used them "
                        "(see the source census)")
    return side


def attributes(root: Path, sources, write: bool) -> int:
    texts = {TUNING_SIDECAR: dumps(sidecar(root, TUNING_PROMPTS, "tuning")),
             HOLDOUT_SIDECAR: dumps(sidecar(root, HOLDOUT_PROMPTS, "holdout"))}
    sp = Path(sources) if sources else root / SOURCES_FILE
    cfg = read_json(sp)
    if write:
        for rel, t in texts.items():
            (root / rel).write_bytes(t.encode("utf-8"))
        cfg["frozen"] = {Path(rel).name: sha256_bytes(t.encode("utf-8")) for rel, t in texts.items()}
        sp.write_bytes((json.dumps(cfg, indent=1, ensure_ascii=False) + "\n").encode("utf-8"))
        print("corpus attributes: wrote " + ", ".join(texts))
        return 0
    bad = []
    for rel, t in texts.items():
        p = root / rel
        cur = p.read_bytes().replace(b"\r\n", b"\n") if p.is_file() else b""
        if cur != t.encode("utf-8"):
            bad.append(f"{rel} differs from its regeneration by rule {RULE_VERSION}")
        if (cfg.get("frozen") or {}).get(Path(rel).name) != sha256_bytes(cur):
            bad.append(f"{rel} sha256 differs from its pin in {Path(SOURCES_FILE).name}")
    if bad:
        print("corpus attributes: " + "; ".join(bad))
        return 1
    print("corpus attributes: equal")
    return 0


# single-reader rule: no other experiments file names the recorded evidence -----------------------------------------
EVIDENCE_RE = re.compile(r"\.autonomy[\\/]+evidence|[\"']\.autonomy[\"']\s*,\s*[\"']evidence[\"']")
EXEMPT = (HERE + "/corpus.py", SOURCES_FILE)


def single_reader_violations(root: Path) -> list:
    base = Path(root) / HERE
    out = []
    for f in sorted(base.rglob("*")) if base.is_dir() else []:
        rel = f.relative_to(root).as_posix()
        if not f.is_file() or rel in EXEMPT or "__pycache__" in f.parts:
            continue
        try:
            if EVIDENCE_RE.search(f.read_text(encoding="utf-8")):
                out.append(rel)
        except (UnicodeDecodeError, OSError):
            pass
    return out


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="corpus.py", description="Recorded-plan corpus loader (MG-664)")
    ap.add_argument("command", choices=("records", "census", "attributes"))
    ap.add_argument("--root")
    ap.add_argument("--sources")
    ap.add_argument("--kind")
    ap.add_argument("--out")
    ap.add_argument("--check", nargs="?", const="")
    ap.add_argument("--write", action="store_true")
    a = ap.parse_args(argv)
    root = Path(a.root) if a.root else REPO
    try:
        if a.command == "attributes":
            return attributes(root, a.sources, a.write)
        corpus = load(root, a.sources)
    except LoaderError as e:
        print(f"corpus: refused: {e}", file=sys.stderr)
        return 2
    if a.command == "records":
        for r in corpus.iter_records(a.kind):
            sys.stdout.write(json.dumps(r, sort_keys=True) + "\n")
        return 0
    census = corpus.census()
    text = dumps(census)
    if a.check:
        old = Path(a.check).read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
        if old == text:
            print("corpus census: equal")
            return 0
        new_d, old_d = json.loads(text), json.loads(old)
        print("corpus census: differs in " + ", ".join(sorted(k for k in set(new_d) | set(old_d)
                                                             if new_d.get(k) != old_d.get(k))))
        return 1
    if a.out:
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        Path(a.out).write_bytes(text.encode("utf-8"))
        print(f"corpus census: wrote {a.out} ({census['records']['total']} records)")
        return 0
    print("census: give --out PATH or --check PATH", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main())
