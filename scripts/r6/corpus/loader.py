#!/usr/bin/env python3
"""Recorded-plan corpus loader and source census (MG-664, R6-220). Standard library only; run with `python -I`.

The single Round 6 reader of recorded LLM data. It reads only the sources named in sources.json (beside this file),
yields one deduplicated record per recorded cell, call, stage or session, verifies every plan file against the
mgl_sha256 of its cell, grades each record bindable or unbindable, writes the deterministic source census, and keeps
the frozen prompt attribute sidecars (rule r6-attr-1). It contacts no provider, opens no credential file and copies no
reply text, prompt text, request id or idempotency key into its outputs.

Library: load(root=None, sources_path=None) -> Corpus; Corpus.records, Corpus.iter_records(kind), Corpus.census().
CLI (contract: specs/664-mg-664-recorded-plan-corpus-loader-and-source-census/contracts/loader-cli.md):
  records [--kind K] | census --out PATH | census --check PATH | attributes --write | attributes --check
  common options --root DIR --sources FILE; exit 0 ok, 1 check differs, 2 refused.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
SOURCES_FILE = "scripts/r6/corpus/sources.json"
TUNING_SIDECAR = "scripts/r6/corpus/prompt_attributes.json"
HOLDOUT_SIDECAR = "scripts/r6/corpus/holdout_attributes.json"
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


def _jsonl(path: Path):
    for n, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if line.strip():
            yield n, json.loads(line)


def _provider_of_arm(arm: str):
    if arm.startswith("claude") or arm == "A4":
        return "claude"
    if arm.startswith("local"):
        return "local"
    return None


def _date(utc):
    return utc[:10] if isinstance(utc, str) and len(utc) >= 10 else None


def label_model(rec: dict) -> str:
    """Model token of the `recorded <model> <date>` label: the recorded model id; `offline` for an offline stage;
    `unrecorded-model` when the source recorded none."""
    if rec.get("model"):
        return rec["model"]
    return "offline" if rec.get("arm") == "offline" else "unrecorded-model"


def _blank(kind: str, rid: str, source: str, file: str) -> dict:
    return {"id": rid, "kind": kind, "source": source, "file": file, "provider": None, "model": None, "date": None,
            "label": None, "arm": None, "prompt": None, "seed": None, "status": None, "mgl_sha256": None,
            "midi_sha256": None, "plan_file": None, "plan_sha256_ok": None, "requests": None, "repairs": None,
            "input_tokens": None, "output_tokens": None, "reasoning_tokens": None, "millis": None, "stop_reasons": [],
            "max_tokens": None, "usd": None, "grade": "bindable", "reason": None, "shares_plan_with": None,
            "duplicate_files": []}


class Corpus:
    def __init__(self, root: Path, sources: dict):
        self.root = root
        self.cfg = sources
        self._by_id = {}     # identity -> record
        self._raw = {}       # identity -> (raw dict for duplicate comparison, file)
        self.dup_counts = {}
        self.files = {}      # source id -> {relpath: sha256}
        self.metadata = {}   # relpath -> sha256
        self.mismatches = []
        self.uncertain = {}
        self.offline_report_cells = []
        self.mg286_prompts = set()
        self.source_kinds = {}

    # ------------------------------------------------------------------ helpers
    def rel(self, p: Path) -> str:
        return p.resolve().relative_to(self.root.resolve()).as_posix()

    def _hash(self, sid: str, p: Path) -> str:
        h = sha256_bytes(p.read_bytes())
        self.files.setdefault(sid, {})[self.rel(p)] = h
        return h

    def _add(self, rec: dict, raw: dict, sid: str, file: str) -> None:
        rid = rec["id"]
        if rid in self._by_id:
            self._duplicate(rid, raw, sid, file)
            return
        self._by_id[rid] = rec
        self._raw[rid] = (raw, file)

    def _duplicate(self, rid: str, raw: dict, sid: str, file: str) -> bool:
        if rid not in self._by_id:
            return False
        prim, pfile = self._raw[rid]
        diff = sorted(k for k in set(prim) & set(raw) if prim[k] != raw[k])
        if diff:
            raise ConflictingDuplicate(f"conflicting duplicate {rid}: fields {', '.join(diff)} differ between {pfile} and {file}")
        self.dup_counts[sid] = self.dup_counts.get(sid, 0) + 1
        if file not in self._by_id[rid]["duplicate_files"]:
            self._by_id[rid]["duplicate_files"].append(file)
        return True

    # ------------------------------------------------------------------ readers
    def _read_calls(self, sid: str, wire: Path, arm, default_provider=None) -> None:
        file = self.rel(wire)
        self._hash(sid, wire)
        dispatch, results = {}, {}
        for _, ev in _jsonl(wire):
            e = ev.get("event")
            if e == "dispatch":
                dispatch[ev["id"]] = ev
            elif e == "result":
                results[ev["id"]] = ev
            elif e == "uncertain_not_resent":
                self.uncertain[sid] = self.uncertain.get(sid, 0) + 1
        for cid in sorted(set(dispatch) | set(results)):
            d, r = dispatch.get(cid, {}), results.get(cid)
            rec = _blank("call", "call:" + cid, sid, file)
            rec["provider"] = d.get("provider") or default_provider
            rec["model"] = (r or {}).get("response_model") or d.get("model")
            rec["date"] = _date(d.get("utc") or (r or {}).get("utc"))
            rec["arm"] = arm
            rec["max_tokens"] = d.get("max_tokens")
            rec["requests"] = 1
            if r is None:
                rec["status"], rec["grade"], rec["reason"] = "no_result", "unbindable", "no_result"
                raw = {"id": cid}
            else:
                rec["status"] = "ok" if r.get("ok") else "failed"
                for k in ("input_tokens", "output_tokens", "reasoning_tokens"):
                    rec[k] = r.get(k)
                rec["millis"] = r.get("wall_ms")
                rec["usd"] = r.get("charged_usd")
                rec["stop_reasons"] = [r.get("stop_reason")] if r.get("stop_reason") is not None else []
                raw = r
            self._add(rec, raw, sid, file)
        res = wire.parent / "result.json"
        if res.is_file():
            self._hash(sid, res)
            for r in (json.loads(res.read_text(encoding="utf-8")).get("wire") or {}).get("results") or []:
                rid = "call:" + r["id"]
                if not self._duplicate(rid, r, sid, self.rel(res)):
                    raise ConflictingDuplicate(f"{self.rel(res)} holds call {r['id']} that {file} does not record")

    def _cell_record(self, sid: str, src: dict, c: dict, file: str, run_dir) -> dict:
        arm, prompt, seed = c.get("arm"), c.get("prompt"), c.get("seed")
        rec = _blank("cell", f"cell:MG-286:{arm}:{prompt}:{seed}", sid, file)
        rec["provider"] = src.get("provider") or _provider_of_arm(arm)
        rec["model"] = c.get("model")
        rec["date"] = src.get("date")
        rec.update(arm=arm, prompt=prompt, seed=seed, status=c.get("status"), mgl_sha256=c.get("mgl_sha256"),
                   midi_sha256=c.get("midi_sha256"))
        for k in ("requests", "repairs", "input_tokens", "output_tokens", "reasoning_tokens", "millis", "usd"):
            rec[k] = c.get(k)
        rec["stop_reasons"] = list(c.get("stop_reasons") or [])
        if arm == "A4":
            rec["grade"], rec["reason"] = "unbindable", "a4_refinement_not_replayable"
        elif arm in LLM_ARMS:
            plan = run_dir / "mgl" / f"{arm}_{prompt}_{seed}.mgl" if run_dir else None
            if plan is not None and plan.is_file():
                rec["plan_file"] = self.rel(plan)
                rec["plan_sha256_ok"] = self._hash(sid, plan) == c.get("mgl_sha256")
            if c.get("status") != "ok":
                rec["grade"], rec["reason"] = "unbindable", f"status_{c.get('status')}"
            elif rec["plan_file"] is None:
                rec["grade"], rec["reason"] = "unbindable", "plan_missing"
            elif not rec["plan_sha256_ok"]:
                rec["grade"], rec["reason"] = "unbindable", "mgl_sha256_mismatch"
                self.mismatches.append(rec["plan_file"])
        return rec

    def _mg286_run(self, sid: str, src: dict, path: Path) -> None:
        cells = path / "cells.jsonl"
        self._hash(sid, cells)
        file = self.rel(cells)
        for _, c in _jsonl(cells):
            self.mg286_prompts.add(c.get("prompt"))
            self._add(self._cell_record(sid, src, c, file, path), c, sid, file)
        if (path / "wire.jsonl").is_file():
            self._read_calls(sid, path / "wire.jsonl", None, src.get("provider"))

    def _mg286_report(self, sid: str, src: dict, path: Path) -> None:
        self._hash(sid, path)
        file = self.rel(path)
        for c in json.loads(path.read_text(encoding="utf-8")).get("cells") or []:
            self.mg286_prompts.add(c.get("prompt"))
            arm = c.get("arm")
            if arm not in LLM_ARMS and arm != "A4":
                self.offline_report_cells.append(c.get("prompt"))
                continue
            rid = f"cell:MG-286:{arm}:{c.get('prompt')}:{c.get('seed')}"
            if not self._duplicate(rid, c, sid, file):
                self._add(self._cell_record(sid, src, c, file, None), c, sid, file)

    def _wire_tree(self, sid: str, src: dict, path: Path) -> None:
        for wire in sorted(path.rglob("wire.jsonl")):
            arm = wire.parent.relative_to(path).as_posix() or None
            self._read_calls(sid, wire, arm, src.get("provider"))
        for meta in sorted(path.rglob("summary.json")):
            self.metadata[self.rel(meta)] = self._hash(sid, meta)

    def _mg642_song(self, sid: str, src: dict, path: Path) -> None:
        for wire in sorted(path.glob("wire-*.jsonl")):
            self._read_calls(sid, wire, wire.stem[len("wire-"):], None)
        for n in ("stages.json", "summary.json", "preflight.json", "campaign-view.json"):
            if (path / n).is_file():
                self.metadata[self.rel(path / n)] = self._hash(sid, path / n)
        pre = json.loads((path / "preflight.json").read_text(encoding="utf-8"))
        lanes = {s["key"]: s["lane"] for s in pre.get("stages") or []}
        models = {"claude": pre.get("claude_model"), "qwen": pre.get("qwen_model")}
        provider = {"claude": "claude", "qwen": "local"}
        campaign = json.loads((path / "summary.json").read_text(encoding="utf-8")).get("campaign_id")
        for f in sorted((path / "stages").glob("*.json")):
            stem = f.name[:-len(".json")]
            key = stem.split(".turn")[0]
            h = self._hash(sid, f)
            rec = _blank("stage", f"stage:MG-642:{campaign}:{stem}", sid, self.rel(f))
            lane = lanes.get(key)
            rec.update(arm=lane, provider=provider.get(lane), model=models.get(lane), date=src.get("date"))
            text = f.read_text(encoding="utf-8")
            try:
                body = json.loads(text)
                rec["status"] = "json"
            except ValueError:
                body, rec["status"] = None, "mgl_text" if text.startswith("MGL ") else "text"
            if ".refused" in stem:
                rec["status"], rec["grade"], rec["reason"] = "refused", "unbindable", "stage_refused"
            elif isinstance(body, dict) and body.get("usable") is False:
                rec["status"], rec["grade"], rec["reason"] = "unusable", "unbindable", "stage_unusable"
            elif isinstance(body, dict) and isinstance(body.get("files"), list):
                for entry in body["files"]:
                    target = path / entry["name"]
                    if not target.is_file() or self._hash(sid, target) != entry.get("sha256"):
                        rec["grade"], rec["reason"] = "unbindable", "stage_file_mismatch"
                        self.mismatches.append(self.rel(target))
            self._add(rec, {"sha256": h}, sid, rec["file"])

    def _client_session(self, sid: str, src: dict, path: Path) -> None:
        self._hash(sid, path)
        doc = json.loads(path.read_text(encoding="utf-8"))
        s = doc.get("session") or {}
        usage = s.get("usage") or {}
        rec = _blank("session", "session:" + str(s.get("session_id")), sid, self.rel(path))
        models = sorted((s.get("modelUsage") or {}).keys())
        rec.update(provider=src.get("provider"), model=models[0] if models else None, date=doc.get("recorded") or src.get("date"),
                   arm="claude-code-mcp-client", status=s.get("subtype"), input_tokens=usage.get("input_tokens"),
                   output_tokens=usage.get("output_tokens"), millis=s.get("duration_ms"), usd=s.get("total_cost_usd"))
        rec["requests"] = s.get("num_turns")
        if s.get("is_error"):
            rec["grade"], rec["reason"] = "unbindable", f"status_{s.get('subtype')}"
        self._add(rec, {"session_id": s.get("session_id")}, sid, rec["file"])

    def _run_meta(self, sid: str, src: dict, path: Path) -> None:
        self.metadata[self.rel(path)] = self._hash(sid, path)

    # ------------------------------------------------------------------ public
    def read(self) -> "Corpus":
        seen = set()
        for src in self.cfg.get("sources") or []:
            sid, kind = src.get("id"), src.get("kind")
            if kind not in KINDS:
                raise UnknownSource(f"source {sid!r} has unknown kind {kind!r}")
            if sid in seen:
                raise UnknownSource(f"source id {sid!r} is listed twice")
            seen.add(sid)
            path = self.root / src.get("path", "")
            if not src.get("path") or not path.exists():
                raise UnknownSource(f"source {sid!r} path {src.get('path')!r} does not exist")
            self.source_kinds[sid] = src
            getattr(self, "_" + kind)(sid, src, path)
        for rec in self._by_id.values():
            if rec["model"] == "":
                rec["model"] = None  # an empty recorded model id is absent, never invented
            rec["label"] = f"recorded {label_model(rec)} {rec['date']}"
            rec["duplicate_files"].sort()
        direct = {(r["prompt"], r["seed"]): r for r in self._by_id.values() if r["kind"] == "cell" and r["arm"] == "claude-direct-mgl"}
        for r in self._by_id.values():
            if r["kind"] == "cell" and r["arm"] == "A4":
                d = direct.get((r["prompt"], r["seed"]))
                if d is not None and d["mgl_sha256"] == r["mgl_sha256"] and r["mgl_sha256"]:
                    r["shares_plan_with"] = d["id"]
        self.records = [self._by_id[k] for k in sorted(self._by_id)]
        return self

    def iter_records(self, kind=None):
        for r in self.records:
            if kind is None or r["kind"] == kind:
                yield r

    def _output_caps(self) -> dict:
        caps = self.cfg.get("default_output_caps") or {}
        out = {}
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
            verdict = "upheld" if lo > RT_C12_1_THRESHOLD else ("not_upheld" if hi <= RT_C12_1_THRESHOLD else "undetermined")
            hist = {}
            for r in calls:
                hist[str(r["max_tokens"])] = hist.get(str(r["max_tokens"]), 0) + 1
            out[prov] = {"default_cap": cap, "default_cap_source": caps[prov].get("source"), "calls": len(calls),
                         "calls_with_result": n, "cap_stops": len(stops), "at_or_above_default": at,
                         "censored_below_default": cens, "share_lower": lo, "share_upper": hi,
                         "recorded_max_tokens": hist, "threshold": RT_C12_1_THRESHOLD, "verdict_rt_c12_1": verdict}
        return out

    def census(self) -> dict:
        def count(field, kind=None):
            c = {}
            for r in self.iter_records(kind):
                k = str(r[field]) if r[field] is not None else "-"
                c[k] = c.get(k, 0) + 1
            return c

        sources = {}
        for sid, src in self.source_kinds.items():
            files = self.files.get(sid, {})
            agg = sha256_bytes("".join(f"{p} {h}\n" for p, h in sorted(files.items())).encode("utf-8"))
            sources[sid] = {"kind": src["kind"], "path": src["path"], "date": src.get("date"), "files": len(files),
                            "files_sha256": agg,
                            "duplicates_collapsed": self.dup_counts.get(sid, 0),
                            "uncertain_not_resent_events": self.uncertain.get(sid, 0)}
        accepted = {}
        for r in self.iter_records("cell"):
            if r["arm"] in LLM_ARMS and r["grade"] == "bindable":
                accepted[r["arm"]] = accepted.get(r["arm"], 0) + 1
        unb = {}
        for r in self.records:
            if r["grade"] == "unbindable":
                unb[r["reason"]] = unb.get(r["reason"], 0) + 1
        a4 = [r for r in self.iter_records("cell") if r["arm"] == "A4"]
        by_src_kind = {}
        for r in self.records:
            by_src_kind.setdefault(r["source"], {}).setdefault(r["kind"], 0)
            by_src_kind[r["source"]][r["kind"]] += 1
        for sid in sources:
            sources[sid]["records"] = by_src_kind.get(sid, {})
        cen = {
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
                       "unbindable": dict(sorted(unb.items()))},
            "a4": {"cells": len(a4), "sharing_mgl_sha256_with_claude_direct_mgl": sum(1 for r in a4 if r["shares_plan_with"]),
                   "not_sharing": sorted(r["id"] for r in a4 if not r["shares_plan_with"])},
            "report_offline_cells": {"count": len(self.offline_report_cells),
                                     "prompts": sorted(set(p for p in self.offline_report_cells if p))},
            "output_caps": self._output_caps(),
            "unlisted_recorded_dirs": self._unlisted(),
        }
        mg286 = sorted(p for p in self.mg286_prompts if p)
        pc = {"mg286_prompts_used": mg286, "holdout_prompts_used_by_mg286": sorted(set(mg286) & set(HOLDOUT_IDS))}
        if self.cfg.get("prompt_sets"):
            ps = self.cfg["prompt_sets"]
            pc["holdout_sha256_lf"] = sha256_lf(self.root / ps["holdout"])
            pc["holdout_sha256_preregistered"] = json.loads((self.root / ps["preregistration"]).read_text(encoding="utf-8"))["holdout_sha256"]
            pc["holdout_hash_ok"] = pc["holdout_sha256_lf"] == pc["holdout_sha256_preregistered"]
            pc["holdout_note"] = "committed and visible prompts: new units, not sealed ones"
        cen["prompt_checks"] = pc
        side = {}
        for name, pin in sorted((self.cfg.get("frozen") or {}).items()):
            p = self.root / "scripts/r6/corpus" / name
            h = sha256_lf(p) if p.is_file() else None
            side[name] = {"sha256_lf": h, "pin": pin, "pin_ok": h == pin}
        cen["sidecars"] = side
        return cen

    def _unlisted(self) -> list:
        listed = [self.root / s["path"] for s in self.source_kinds.values()]
        out = []
        for sr in self.cfg.get("scan_roots") or []:
            base = self.root / sr
            if not base.is_dir():
                continue
            for d in sorted(base.iterdir()):
                if d.is_dir() and d.name.startswith("real-"):
                    dr = d.resolve()
                    covered = any(dr == l.resolve() or l.resolve() in dr.parents or dr in l.resolve().parents for l in listed)
                    if not covered:
                        out.append(self.rel(d))
        return out


def load(root=None, sources_path=None) -> Corpus:
    root = Path(root) if root else REPO
    sp = Path(sources_path) if sources_path else root / SOURCES_FILE
    cfg = json.loads(sp.read_text(encoding="utf-8"))
    if cfg.get("schema") != SOURCES_SCHEMA:
        raise UnknownSource(f"{sp.name}: schema {cfg.get('schema')!r} is not {SOURCES_SCHEMA}")
    return Corpus(root, cfg).read()


# ---------------------------------------------------------------------- attribute rule r6-attr-1
MODES = ("major", "minor", "ionian", "dorian", "phrygian", "lydian", "mixolydian", "aeolian", "locrian")
KEY_RE = re.compile(r"\bin ([A-G])(-sharp|-flat)?(?: (" + "|".join(MODES) + r"))?\b")
METRE_RE = re.compile(r"\b(\d{1,2}/\d{1,2})\b")
PC = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
RULE_TEXT = ("Attributes come from the prompt text and hints only, never from a plan. key_tonic: first match of "
             "'in <A-G>[-sharp|-flat][ <mode>]' in the text (source text); mode: only when that match names one of "
             + ", ".join(MODES) + " (source text); metre: first 'N/M' in the text (source text); tempo and genre: the "
             "hint values, source text when the hint value occurs as a whole word in the text (case-insensitive), "
             "otherwise hint. Absent attributes are null.")


def _word_in(value, text: str) -> bool:
    return re.search(r"\b" + re.escape(str(value).lower()) + r"\b", text.lower()) is not None


def prompt_attributes(p: dict) -> dict:
    text, hints = p["text"], p.get("hints") or {}
    out = {"id": p["id"], "tempo": None, "key_tonic": None, "mode": None, "metre": None, "genre": None}
    m = KEY_RE.search(text)
    if m:
        acc = {"-sharp": ("#", 1), "-flat": ("b", -1)}.get(m.group(2), ("", 0))
        out["key_tonic"] = {"value": m.group(1) + acc[0], "pc": (PC[m.group(1)] + acc[1]) % 12, "source": "text"}
        if m.group(3):
            out["mode"] = {"value": m.group(3), "source": "text"}
    mm = METRE_RE.search(text)
    if mm:
        out["metre"] = {"value": mm.group(1), "source": "text"}
    for k in ("tempo", "genre"):
        if k in hints:
            out[k] = {"value": hints[k], "source": "text" if _word_in(hints[k], text) else "hint"}
    return out


def holdout_hash_ok(root: Path) -> bool:
    pre = json.loads((root / PREREG).read_text(encoding="utf-8"))
    return sha256_lf(root / HOLDOUT_PROMPTS) == pre.get("holdout_sha256")


def sidecar(root: Path, prompts_rel: str, set_name: str) -> dict:
    doc = json.loads((root / prompts_rel).read_text(encoding="utf-8"))
    side = {"schema": SIDECAR_SCHEMA, "rule_version": RULE_VERSION, "rule": RULE_TEXT, "prompt_set": set_name,
            "source_file": prompts_rel, "source_sha256_lf": sha256_lf(root / prompts_rel),
            "written_by": "scripts/r6/corpus/loader.py attributes --write (MG-664, R6-220), before any Round 6 scoring",
            "prompts": [prompt_attributes(p) for p in doc["prompts"]]}
    if set_name == "holdout":
        side["holdout_hash_ok"] = holdout_hash_ok(root)
        side["note"] = ("P031..P040 are committed and visible: new units, not sealed ones; no MG-286 cell used them "
                        "(see the source census)")
    return side


def _sidecars(root: Path) -> dict:
    return {TUNING_SIDECAR: dumps(sidecar(root, TUNING_PROMPTS, "tuning")),
            HOLDOUT_SIDECAR: dumps(sidecar(root, HOLDOUT_PROMPTS, "holdout"))}


# ---------------------------------------------------------------------- single-reader rule
EVIDENCE_RE = re.compile(r"\.autonomy[\\/]+evidence|[\"']\.autonomy[\"']\s*,\s*[\"']evidence[\"']")
EXEMPT = ("scripts/r6/corpus/loader.py", "scripts/r6/corpus/sources.json")


def single_reader_violations(root: Path) -> list:
    base = Path(root) / "scripts" / "r6"
    out = []
    if not base.is_dir():
        return out
    for f in sorted(base.rglob("*")):
        rel = f.relative_to(root).as_posix()
        if not f.is_file() or rel in EXEMPT or "__pycache__" in f.parts:
            continue
        try:
            text = f.read_text(encoding="utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        if EVIDENCE_RE.search(text):
            out.append(rel)
    return out


# ---------------------------------------------------------------------- CLI
def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="loader.py", description="Recorded-plan corpus loader (MG-664)")
    ap.add_argument("command", choices=("records", "census", "attributes"))
    ap.add_argument("--root", default=None)
    ap.add_argument("--sources", default=None)
    ap.add_argument("--kind", default=None)
    ap.add_argument("--out", default=None)
    ap.add_argument("--check", default=None, nargs="?", const="")
    ap.add_argument("--write", action="store_true")
    a = ap.parse_args(argv)
    root = Path(a.root) if a.root else REPO
    try:
        if a.command == "attributes":
            return _attributes(root, a)
        corpus = load(root, a.sources)
    except LoaderError as e:
        print(f"corpus: refused: {e}", file=sys.stderr)
        return 2
    if a.command == "records":
        for r in corpus.iter_records(a.kind):
            sys.stdout.write(json.dumps(r, sort_keys=True) + "\n")
        return 0
    text = dumps(corpus.census())
    if a.check:
        old = Path(a.check).read_bytes().replace(b"\r\n", b"\n").decode("utf-8")
        if old == text:
            print("corpus census: equal")
            return 0
        new_d, old_d = json.loads(text), json.loads(old)
        diff = sorted(k for k in set(new_d) | set(old_d) if new_d.get(k) != old_d.get(k))
        print("corpus census: differs in " + ", ".join(diff))
        return 1
    if a.out:
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        Path(a.out).write_bytes(text.encode("utf-8"))
        print(f"corpus census: wrote {a.out} ({corpus.census()['records']['total']} records)")
        return 0
    print("census: give --out PATH or --check PATH", file=sys.stderr)
    return 2


def _attributes(root: Path, a) -> int:
    texts = _sidecars(root)
    sp = Path(a.sources) if a.sources else root / SOURCES_FILE
    cfg = json.loads(sp.read_text(encoding="utf-8"))
    if a.write:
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
            bad.append(f"{rel} sha256 differs from its pin in sources.json")
    if bad:
        print("corpus attributes: " + "; ".join(bad))
        return 1
    print("corpus attributes: equal")
    return 0


if __name__ == "__main__":
    sys.exit(main())
