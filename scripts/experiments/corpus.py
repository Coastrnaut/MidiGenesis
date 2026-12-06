"""Recorded-plan corpus loader and source census (MG-664, R6-220); standard library only.

The single reader of recorded LLM data in Round 6. It reads only the sources listed in corpus_sources.json, yields one
deduplicated record per recorded cell, call, stage or session, checks every plan file against its cell's mgl_sha256,
grades each record bindable or unbindable and writes the source census. It also keeps the frozen prompt attribute
sidecars (rule r6-attr-1). It contacts no provider and copies no reply text, prompt text or request id.

  python -I scripts/experiments/corpus.py records [--kind K] | census --out PATH | census --check PATH
                                          | attributes --write | attributes --check     [--root DIR] [--sources FILE]
Exit 0 ok, 1 a check differs, 2 refused. Library: load(root, sources_path) -> Corpus (records, iter_records, census).

MG-776 (R6-235) holdout group, after the evidence build (MG-769) only; R6-061 exit classes (0 done, verdict in
`outcome`; 2 usage, 3 io, 5 validation, 7 refused), unlike the older commands above:
  python -I scripts/experiments/corpus.py holdout unseal --from SEALED_DIR [--midigenesis EXE] [--root DIR]
  python -I scripts/experiments/corpus.py holdout verify [--root DIR]

MG-739 (R6-172) MGL diagnostic taxonomy of the loader's records plus the P1 refusal rows (exit 0 done, 1 --check
differs, 2 refused: loader refusal, unredacted canary, missing source, registry or P1 file):
  python -I scripts/experiments/corpus.py taxonomy [--root DIR] [--sources FILE] [--registry FILE] [--p1 FILE|none]
                                                   [--json OUT] [--md OUT] [--check]
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the script directory off sys.path
import freeze  # noqa: E402,F401  (no Windows error dialogs for this process and its children)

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


MODE_STEPS = {"major": 0, "ionian": 0, "dorian": 2, "phrygian": 4, "lydian": 5, "mixolydian": 7, "minor": 9,
              "aeolian": 9, "locrian": 11}  # mode = the major scale started on this degree (semitones)


def scale_set(pc, mode):
    root = (pc - MODE_STEPS[mode]) % 12
    return frozenset((root + s) % 12 for s in (0, 2, 4, 5, 7, 9, 11))


def brief_targets(attrs: dict) -> dict:
    """A sidecar row as a `studio adherence --brief` file (brief_targets v1): stated tempo, metre and key with mode."""
    out = {"schema": "midigenesis.r6.brief_targets.v1", "brief_id": attrs["id"]}
    for field, name in (("tempo", "tempo_bpm"), ("metre", "metre")):
        if attrs.get(field):
            out[name] = {"value": attrs[field]["value"], "stated_in_text": attrs[field]["source"] == "text"}
    mode = (attrs.get("mode") or {}).get("value")
    if attrs.get("key_tonic") and mode:  # a bare tonic would read as major, so it stays out (key_met judges it)
        out["key"] = {"value": attrs["key_tonic"]["value"] + " " + mode, "stated_in_text": True}
    return out


def key_met(realised: str, attrs: dict):
    """A realised key such as 'F# minor' against the stated tonic (and mode where stated), as R6-007 judges a key:
    tonic and mode family for major/minor, the scale's pitch-class set for a church mode. None when no tonic is
    stated or the realised key does not parse."""
    tonic = attrs.get("key_tonic")
    m = re.fullmatch(r"([A-G])([#b]?)\s+(major|minor)", (realised or "").strip())
    if not tonic or not m:
        return None
    pc = (PITCH_CLASS[m.group(1)] + {"#": 1, "b": -1, "": 0}[m.group(2)]) % 12
    mode = ((attrs.get("mode") or {}).get("value") or "").lower()
    if mode in ("", "major", "ionian", "minor", "aeolian"):
        family = {"": None, "ionian": "major", "aeolian": "minor"}.get(mode, mode)
        return pc == tonic["pc"] and family in (None, m.group(3))
    return scale_set(pc, m.group(3)) == scale_set(tonic["pc"], mode)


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


# ---------------------------------------------------------------- MG-776 (R6-235) holdout unseal and verification
# The sealed holdout (R6-245) enters the repository only after the evidence build (MG-769) is recorded. The sealed
# folder has no default: it must be named with --from. Exit classes here are R6-061's (0, 2, 3, 5, 7); verdicts go in
# `outcome`.
HOLDOUT_DIR = "tests/fixtures/r6/holdout"
HOLDOUT_HASHES = HOLDOUT_DIR + "/sealed.sha256"
UNSEAL_RECORD = HOLDOUT_DIR + "/unseal.json"
EVIDENCE_BUILD = "docs/lab/engineering/rounds/round6/evidence-build.json"
HOLDOUT_USERS = ["E43", "E63"]
HOLDOUT_LINE = re.compile(r"^([0-9a-f]{64})  ((?:briefs|sidecars|songs)/[A-Za-z0-9._-]+)$")
HOLDOUT_SET = re.compile(r"^set ([0-9a-f]{64})$")
DIAGNOSTIC = re.compile(r"\berror (mgl\.[A-Za-z0-9_.]+)")


class HoldoutExit(Exception):
    def __init__(self, code, message):
        super().__init__(message)
        self.code = code


def holdout_hashes(root: Path):
    """(entries [(sha, path)], set hash) from sealed.sha256; exit 3 unreadable, 5 malformed."""
    try:
        text = (root / HOLDOUT_HASHES).read_bytes().decode("utf-8")
    except (OSError, UnicodeDecodeError) as e:
        raise HoldoutExit(3, f"cannot read {HOLDOUT_HASHES}: {e.__class__.__name__}")
    lines = text.split("\n")
    if "\r" in text or len(lines) < 3 or lines[-1] != "" or not HOLDOUT_SET.match(lines[-2]):
        raise HoldoutExit(5, f"{HOLDOUT_HASHES} malformed: expected '<sha256>  <path>' lines and a final 'set <sha256>'")
    body = lines[:-2]
    entries = []
    for n, line in enumerate(body, 1):
        m = HOLDOUT_LINE.match(line)
        if not m:
            raise HoldoutExit(5, f"{HOLDOUT_HASHES} line {n} malformed")
        entries.append((m.group(1), m.group(2)))
    paths = [p for _, p in entries]
    if paths != sorted(set(paths)):
        raise HoldoutExit(5, f"{HOLDOUT_HASHES} paths not sorted or duplicated")
    set_hash = HOLDOUT_SET.match(lines[-2]).group(1)
    if sha256_bytes("\n".join(body).encode("utf-8")) != set_hash:
        raise HoldoutExit(5, f"{HOLDOUT_HASHES} set hash does not recompute")
    return entries, set_hash


def holdout_compare(folder: Path, entries):
    """Raw-byte comparison of every listed file: (missing paths, mismatched paths)."""
    missing, mismatched = [], []
    for sha, rel in entries:
        p = folder / rel
        if not p.is_file():
            missing.append(rel)
        elif sha256_bytes(p.read_bytes()) != sha:
            mismatched.append(rel)
    return missing, mismatched


def holdout_extra(root: Path, entries) -> list:
    """Files in the holdout folder that are neither listed, the hash file nor the unseal record."""
    allowed = {HOLDOUT_HASHES, UNSEAL_RECORD} | {f"{HOLDOUT_DIR}/{p}" for _, p in entries}
    folder = root / HOLDOUT_DIR
    found = sorted(p.relative_to(root).as_posix() for p in folder.rglob("*") if p.is_file()) if folder.is_dir() else []
    return [p for p in found if p not in allowed]


def holdout_git(root: Path, *args):
    import subprocess
    return subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True, timeout=120)


def evidence_build(root: Path):
    """(record, sha256 of its file) or (None, None) before MG-769."""
    p = root / EVIDENCE_BUILD
    try:
        rec = json.loads(p.read_bytes().decode("utf-8"))
    except (OSError, ValueError):
        return None, None
    if not isinstance(rec, dict) or not rec.get("source_commit"):
        return None, None
    return rec, sha256_lf(p)


def holdout_summary(outcome, entries, set_hash, problems=(), **extra) -> dict:
    doc = {"schema": "midigenesis.r6.holdout_check.v1", "outcome": outcome, "files": len(entries),
           "set_sha256": set_hash, "problems": sorted(problems)}
    if outcome in ("holdout_hash_mismatch", "holdout_files_missing"):
        doc["not_estimable"] = outcome  # entries using the set record not_estimable with this reason (FR-002/003)
    doc.update(extra)
    return doc


def holdout_unseal(root: Path, source: Path, exe: Path) -> dict:
    rec, rec_sha = evidence_build(root)
    if rec is None:
        raise HoldoutExit(7, f"refused: no evidence-build record ({EVIDENCE_BUILD}); the holdout stays sealed until MG-769")
    entries, set_hash = holdout_hashes(root)
    present = [p for p in holdout_extra(root, []) if p != HOLDOUT_HASHES]
    present += [UNSEAL_RECORD] if (root / UNSEAL_RECORD).exists() else []
    if present:
        raise HoldoutExit(7, f"refused: {HOLDOUT_DIR} already holds {len(present)} file(s) besides sealed.sha256")
    if not source.is_dir():
        raise HoldoutExit(3, "sealed folder unreadable (give an existing --from folder)")
    if not exe.is_file():
        raise HoldoutExit(2, "give --midigenesis EXE (the shipped CLI that validates the MGL songs)")
    missing, mismatched = holdout_compare(source, entries)
    if missing:
        return holdout_summary("holdout_files_missing", entries, set_hash, missing)
    if mismatched:
        return holdout_summary("holdout_hash_mismatch", entries, set_hash, mismatched)
    import subprocess
    excluded, songs = [], [p for _, p in entries if p.startswith("songs/") and p.endswith(".mgl")]
    for rel in songs:  # FR-004: checked, never repaired; an invalid song is copied unchanged and listed
        r = subprocess.run([str(exe), "mgl", "validate", str(source / rel)], capture_output=True, text=True, timeout=120)
        if r.returncode != 0:
            m = DIAGNOSTIC.search(r.stdout + "\n" + r.stderr)
            excluded.append({"file": rel, "code": m.group(1) if m else f"exit_{r.returncode}"})
    for _, rel in entries:
        dst = root / HOLDOUT_DIR / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes((source / rel).read_bytes())
    record = {"schema": "midigenesis.r6.holdout_unseal.v1", "feature": "MG-776", "r6": "R6-235",
              "files": len(entries), "set_sha256": set_hash, "evidence_source_commit": rec["source_commit"],
              "evidence_build_sha256": rec_sha, "checks": ["sha256 per file", "set hash", "midigenesis mgl validate"],
              "songs_checked": len(songs), "excluded": excluded, "users": HOLDOUT_USERS,
              "tool": "scripts/experiments/corpus.py holdout unseal"}
    (root / UNSEAL_RECORD).write_bytes(dumps(record).encode("utf-8"))
    return holdout_summary("unsealed", entries, set_hash, excluded=excluded,
                           evidence_source_commit=rec["source_commit"], record=UNSEAL_RECORD)


def holdout_verify(root: Path) -> dict:
    entries, set_hash = holdout_hashes(root)
    extra = holdout_extra(root, entries)
    if not (root / UNSEAL_RECORD).is_file():
        listed = [p for p in holdout_extra(root, []) if p != HOLDOUT_HASHES]
        return holdout_summary("holdout_files_unexpected" if listed else "sealed", entries, set_hash, listed)
    try:
        record = json.loads((root / UNSEAL_RECORD).read_bytes().decode("utf-8"))
        if not isinstance(record, dict) or record.get("schema") != "midigenesis.r6.holdout_unseal.v1":
            raise ValueError("schema")
    except (OSError, ValueError):
        raise HoldoutExit(5, f"{UNSEAL_RECORD} malformed")
    missing, mismatched = holdout_compare(root / HOLDOUT_DIR, entries)
    if missing:
        return holdout_summary("holdout_files_missing", entries, set_hash, missing)
    if mismatched or record.get("set_sha256") != set_hash:
        return holdout_summary("holdout_hash_mismatch", entries, set_hash, mismatched or ["set_sha256 in unseal.json"])
    if extra:
        return holdout_summary("holdout_files_unexpected", entries, set_hash, extra)
    rec, _ = evidence_build(root)
    source = rec.get("source_commit") if rec else None
    if source is None or record.get("evidence_source_commit") != source:
        return holdout_summary("unseal_not_after_freeze", entries, set_hash,
                               ["evidence_source_commit differs from the evidence-build record"])
    added = holdout_git(root, "log", "--diff-filter=A", "--format=%H", "--", UNSEAL_RECORD).stdout.split()
    if not added or holdout_git(root, "status", "--porcelain", "--", UNSEAL_RECORD).stdout.strip():
        return holdout_summary("unseal_not_committed", entries, set_hash, [UNSEAL_RECORD])
    unseal_commit = added[0]
    after = (unseal_commit != source
             and holdout_git(root, "merge-base", "--is-ancestor", source, unseal_commit).returncode == 0)
    if not after:
        return holdout_summary("unseal_not_after_freeze", entries, set_hash,
                               [f"unseal commit {unseal_commit[:10]} does not descend from {source[:10]}"])
    return holdout_summary("verified", entries, set_hash, unseal_commit=unseal_commit, evidence_source_commit=source,
                           excluded=record.get("excluded", []))


def holdout_main(argv) -> int:
    ap = argparse.ArgumentParser(prog="corpus.py holdout", description="Holdout unseal and verification (MG-776)")
    ap.add_argument("action", choices=("unseal", "verify"))
    ap.add_argument("--from", dest="source")
    ap.add_argument("--root")
    ap.add_argument("--midigenesis")
    a = ap.parse_args(argv)  # usage errors exit 2
    root = Path(a.root).resolve() if a.root else REPO
    try:
        if a.action == "unseal":
            if not a.source:
                raise HoldoutExit(2, "unseal needs --from DIR (the sealed folder is never defaulted)")
            exe = Path(a.midigenesis) if a.midigenesis else root / "build/windows-msvc/Release/midigenesis.exe"
            doc = holdout_unseal(root, Path(a.source), exe)
        else:
            doc = holdout_verify(root)
    except HoldoutExit as e:
        print(f"corpus holdout: {e}", file=sys.stderr)
        return e.code
    sys.stdout.write(json.dumps(doc, sort_keys=True, indent=1) + "\n")
    return 0


# MGL diagnostic taxonomy of the recorded attempts (MG-739, R6-172) -------------------------------------------------
# Reads only the diagnostic fields of the loader's records (plus the P1 refusal rows the scope names) and writes codes,
# locators and counts; never message text, MGL text, prompt or reply text. A canary in a read field is a refusal.
TAXONOMY_SCHEMA = "midigenesis.r6.mgl_error_taxonomy.v1"
REGISTRY_FILE = "docs/mgl/grammar/diagnostics.json"
P1_FILE = "docs/lab/p1/RESULTS.md"
CANARIES = ("MG739-CANARY-UNREDACTED", "sk-ant-")
CODE = r"[a-z][a-z0-9_]*(?:\.[a-z0-9_]+)+"
LINT_RE = re.compile(r"^(" + CODE + r") \| (\d+):(\d+) \|")
COMPILER_RE = re.compile(r"(\d+):(\d+): (?:error|warning|note) (" + CODE + r"):")
P1_CODE_RE = re.compile(r"`(" + CODE + r")`(?: ×(\d+))?(?: \(lines? (\d+(?:-\d+)?)\))?")
STAGE_FIELDS = ("reasons", "reason", "errors", "warnings", "findings")
CLASSES = ("with_diagnostics", "without_diagnostics", "unreadable")


class Unredacted(LoaderError):
    """A read field holds a canary: refuse, name the record and field, never echo the text."""


def guard(text, rid, field):
    if isinstance(text, str) and any(c in text for c in CANARIES):
        raise Unredacted(f"record {rid} field {field} holds an unredacted canary string; nothing written")
    return text


def parse_line(text):
    """(code, locator) of one diagnostic string, or None. Wrapper prefixes and [bracketed] tags are never codes."""
    m = LINT_RE.match(text)
    if m:
        return m.group(1), f"{m.group(2)}:{m.group(3)}"
    m = COMPILER_RE.search(text)
    if m:
        return m.group(3), f"{m.group(1)}:{m.group(2)}"
    return None


def stage_strings(body, rid):
    """(field, value) pairs of the diagnostic fields of a stage file; rulesRun and rulesSkipped are rule names."""
    out = []
    for key in STAGE_FIELDS:
        v = body.get(key)
        for i, item in enumerate(v if isinstance(v, list) else [v] if v is not None else []):
            out.append((f"{key}[{i}]" if isinstance(v, list) else key, item))
    rev = body.get("revised")
    if isinstance(rev, dict) and rev.get("reason") is not None:
        out.append(("revised.reason", rev["reason"]))
    return out


def diagnostics_of(items, rid):
    """Diagnostics from (field, value) pairs: strings parsed, objects with a code used as they are."""
    diags, uncoded = [], 0
    for field, item in items:
        if isinstance(item, dict):
            for k in ("code", "message", "line", "column"):
                guard(item.get(k), rid, f"{field}.{k}")
            if isinstance(item.get("code"), str) and re.fullmatch(CODE, item["code"]):
                loc = f"{item['line']}:{item.get('column', 0)}" if isinstance(item.get("line"), int) else None
                diags.append({"code": item["code"], "locator": loc, "field": field.split("[")[0]})
            continue
        if not isinstance(item, str):
            continue
        guard(item, rid, field)
        parsed = parse_line(item)
        if parsed:
            diags.append({"code": parsed[0], "locator": parsed[1], "field": field.split("[")[0]})
        elif item.strip():
            uncoded += 1
    return diags, uncoded


def p1_records(path: Path, rid_prefix="p1"):
    """Run rows of the `| run | plan |` tables of the P1 results; provider from the section heading."""
    text = path.read_text(encoding="utf-8")
    date = (re.search(r"\d{4}-\d{2}-\d{2}", text) or [None])[0]
    out, heading, in_table = [], "", False
    for line in text.splitlines():
        if line.startswith("## "):
            heading, in_table = line[3:], False
        elif line.startswith("| run | plan |"):
            in_table = True
        elif in_table and line.startswith("|") and not line.startswith("|---"):
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            name, plan = cells[0], cells[1] if len(cells) > 1 else ""
            rid = f"{rid_prefix}:{name.split()[0]}"
            guard(plan, rid, "plan")
            word = heading.split()[0].lower() if heading else ""
            provider = {"qwen": "local", "claude": "claude"}.get(word, word or None)
            paren = re.search(r"\(([^,)]*)", heading)
            model = paren.group(1).strip() if paren and "/" in paren.group(1) else None
            hdate = (re.search(r"\d{4}-\d{2}-\d{2}", heading) or [None])[0] or date
            diags = []
            if plan.startswith("**refused**"):
                for m in P1_CODE_RE.finditer(plan):
                    diags += [{"code": m.group(1), "locator": f"lines {m.group(3)}" if m.group(3) else None,
                               "field": "plan"}] * int(m.group(2) or 1)
            rep = re.search(r"after (\d+) repair turns?", plan)
            out.append({"id": rid, "source": "p1-results", "kind": "p1_row", "provider": provider,
                        "label": f"recorded {model or 'unrecorded-model'} {hdate}", "grade": "bindable",
                        "turn": "repair" if rep and int(rep.group(1)) >= 1 else "first", "next": None,
                        "diagnostics": diags, "class": "with_diagnostics" if diags else "without_diagnostics",
                        "uncoded": 0})
        elif in_table and not line.startswith("|"):
            in_table = False
    return out


def attempts_of(corpus: Corpus):
    """One attempt per loader record, in record order; nothing is skipped."""
    by_file = {(r["source"], r["file"]): r for r in corpus.records if r["kind"] == "stage"}
    out = []
    for r in corpus.records:
        a = {"id": r["id"], "source": r["source"], "kind": r["kind"], "provider": r["provider"] or "unrecorded",
             "label": r["label"], "grade": "bindable" if r["grade"] == "bindable" else f"unbindable:{r['reason']}",
             "turn": "first", "next": None, "diagnostics": [], "class": "without_diagnostics", "uncoded": 0}
        if r["kind"] in ("cell", "call"):
            raw = corpus.raw.get(r["id"], (None, None))[0]
            if not isinstance(raw, dict):
                a["class"] = "unreadable"
            else:
                a["diagnostics"], a["uncoded"] = diagnostics_of([("error", raw.get("error"))], r["id"])
                a["turn"] = "repair" if isinstance(raw.get("repairs"), int) and raw["repairs"] >= 1 else "first"
        elif r["kind"] == "stage":
            p = corpus.root / r["file"]
            try:
                body = json.loads(p.read_text(encoding="utf-8"))
            except (OSError, ValueError):
                body = None
            if not isinstance(body, dict):
                a["class"] = "unreadable"
            else:
                items = stage_strings(body, r["id"])
                a["diagnostics"], a["uncoded"] = diagnostics_of(items, r["id"])
                stem = Path(r["file"]).name[:-len(".json")]
                m = re.fullmatch(r"(.+)\.turn(\d+)\.refused", stem)
                if m:
                    n = int(m.group(2))
                    a["turn"] = "first" if n == 1 else "repair"
                    folder = r["file"].rsplit("/", 1)[0]
                    for cand in (f"{m.group(1)}.turn{n + 1}.refused.json", f"{m.group(1)}.json"):
                        nxt = by_file.get((r["source"], f"{folder}/{cand}"))
                        if nxt is not None:
                            a["next"] = nxt["id"]
                            break
                if any(d["field"] == "revised.reason" for d in a["diagnostics"]):
                    a["turn"] = "repair"  # a revision of an accepted plan; its stage file is final
        if a["class"] != "unreadable" and a["diagnostics"]:
            a["class"] = "with_diagnostics"
        out.append(a)
    return out


def files_sha256(corpus: Corpus) -> dict:
    return {sid: {"path": src["path"], "files": len(corpus.files.get(sid, {})),
                  "files_sha256": sha256_bytes("".join(f"{p} {h}\n" for p, h in sorted(corpus.files.get(sid, {}).items()))
                                               .encode("utf-8"))}
            for sid, src in sorted(corpus.source_kinds.items())}


def shown(path: Path, root: Path) -> str:
    for base in (root, REPO):
        try:
            return path.resolve().relative_to(base.resolve()).as_posix()
        except ValueError:
            pass
    return path.name


def taxonomy(root: Path, sources=None, registry=None, p1=None) -> dict:
    """The taxonomy document (deterministic). Raises LoaderError on any refusal."""
    root = Path(root)
    sources = Path(sources) if sources else REPO / SOURCES_FILE  # the committed list, also for a --root copy
    if not sources.is_file():
        raise UnknownSource(f"source list {sources.name} not found")
    missing = missing_local_sources(root, sources)
    if missing:
        raise UnknownSource(f"{len(missing)} listed source(s) absent from {root}: first {missing[0]}")
    reg_path = Path(registry) if registry else REPO / REGISTRY_FILE
    if not reg_path.is_file():
        raise LoaderError(f"registry {reg_path.name} not found")
    reg = {c["code"]: c for c in read_json(reg_path)["codes"]}
    corpus = load(root, sources)
    attempts = attempts_of(corpus)
    p1_path = None if p1 == "none" else Path(p1) if p1 else REPO / P1_FILE
    if p1_path is not None:
        if not p1_path.is_file():
            raise LoaderError(f"P1 results {p1_path.name} not found")
        attempts += p1_records(p1_path)
    ids = {a["id"]: a for a in attempts}
    rows, uncoded = {}, 0
    for a in attempts:
        uncoded += a["uncoded"]
        nxt = ids.get(a["next"]) if a["next"] else None
        next_codes = {d["code"] for d in nxt["diagnostics"]} if nxt else set()
        for d in a["diagnostics"]:
            row = rows.setdefault(d["code"], {"code": d["code"], "first": {}, "repair": {}, "removed": 0, "kept": 0,
                                              "no_next_turn": 0, "attempts": set(), "locators": set()})
            row[a["turn"]][a["provider"]] = row[a["turn"]].get(a["provider"], 0) + 1
            row["no_next_turn" if nxt is None else "kept" if d["code"] in next_codes else "removed"] += 1
            row["attempts"].add(a["id"])
            if d["locator"]:
                row["locators"].add(d["locator"])
    codes, unregistered, families = [], [], {}
    for code in sorted(rows):
        row = rows[code]
        n = row["removed"] + row["kept"]
        out = {"code": code, "first": dict(sorted(row["first"].items())), "repair": dict(sorted(row["repair"].items())),
               "removed": row["removed"], "kept": row["kept"], "no_next_turn": row["no_next_turn"], "n_removal": n,
               "removal_rate": round(row["removed"] / n, 6) if n else None, "attempts": len(row["attempts"]),
               "occurrences": sum(row["first"].values()) + sum(row["repair"].values()),
               "locators": sorted(row["locators"])}
        entry = reg.get(code)
        if entry is None:
            unregistered.append(out)
            continue
        fam = code.rsplit(".", 1)[0]
        out.update(stage=entry.get("stage"), production=entry.get("rule"), severity=entry.get("severity"), family=fam)
        codes.append(out)
        f = families.setdefault(fam, {"codes": [], "occurrences": 0})
        f["codes"].append(code)
        f["occurrences"] += out["occurrences"]

    def by(key):
        t = {}
        for a in attempts:
            c = t.setdefault(a[key], {k: 0 for k in CLASSES})
            c[a["class"]] += 1
        return dict(sorted(t.items()))

    total = len(attempts)
    return {
        "schema": TAXONOMY_SCHEMA,
        "basis": "recorded data only (R6-220 loader records plus the P1 refusal rows); 0 USD; no provider contacted; "
                 "codes, locators and counts only; observational, feeds the fix ranking only, never a rate claim",
        "inputs": {"sources": files_sha256(corpus),
                   "registry": {"path": shown(reg_path, root), "sha256": sha256_lf(reg_path), "codes": len(reg)},
                   "p1": None if p1_path is None else {"path": shown(p1_path, root), "sha256": sha256_lf(p1_path)}},
        "records": {"total": total, "loader_records": len(corpus.records),
                    "by_class": {k: sum(1 for a in attempts if a["class"] == k) for k in CLASSES},
                    "by_source": by("source"), "by_grade": by("grade"), "by_provider": by("provider"),
                    "unreadable": sorted(a["id"] for a in attempts if a["class"] == "unreadable"),
                    "uncoded_error_strings": uncoded},
        "codes": codes,
        "unregistered": unregistered,
        "families": dict(sorted(families.items())),
        "turn_rules": "stage <S>.turn1.refused = first turn, turnN (N>1) = repair; its next turn is <S>.turn<N+1>.refused "
                      "or the accepted <S>.json (an accepted stage, MGL text included, carries no diagnostic, so a code is removed); revised.reason = repair, final; cell/call error = repair when the row "
                      "records repairs >= 1, else first, final; P1 refused row after N >= 1 repair turns = repair, final",
    }


def taxonomy_md(doc: dict) -> str:
    def prov(d):
        return ", ".join(f"{k} {v}" for k, v in d.items()) or "-"

    rec = doc["records"]
    lines = ["# MGL diagnostic taxonomy of the recorded Round 5 attempts (MG-739, R6-172)", "",
             "Generated by `python -I scripts/experiments/corpus.py taxonomy`; do not edit by hand.", "",
             f"Basis: {doc['basis']}.", "",
             "MG-286 cells store only the final error of an attempt, so their first-turn counts are a lower bound. "
             "Cells with small n are reported with their n.", "",
             "## Records", "",
             f"Total {rec['total']} ({rec['loader_records']} loader records plus P1 rows): "
             + ", ".join(f"{k.replace('_', ' ')} {v}" for k, v in rec["by_class"].items())
             + f"; error strings without a parsable code: {rec['uncoded_error_strings']}.", "",
             "| group | with diagnostics | without | unreadable |", "|---|---|---|---|"]
    for key in ("by_source", "by_grade", "by_provider"):
        for name, c in rec[key].items():
            lines.append(f"| {key[3:]}: {name} | {c['with_diagnostics']} | {c['without_diagnostics']} | {c['unreadable']} |")
    lines += ["", "Unreadable records: " + (", ".join(rec["unreadable"]) or "none") + ".", "",
              "## Codes (registered)", "",
              "| code | stage | production | family | first turn | repair turn | removed / kept / no next turn | removal rate (n) |",
              "|---|---|---|---|---|---|---|---|"]
    for c in doc["codes"]:
        rate = "-" if c["removal_rate"] is None else f"{c['removal_rate']:.3f}"
        lines.append(f"| `{c['code']}` | {c['stage']} | {c['production']} | {c['family']} | {prov(c['first'])} | "
                     f"{prov(c['repair'])} | {c['removed']} / {c['kept']} / {c['no_next_turn']} | {rate} ({c['n_removal']}) |")
    lines += ["", "## Rule families", "", "| family | codes | occurrences |", "|---|---|---|"]
    for fam, f in doc["families"].items():
        lines.append(f"| {fam} | {', '.join(f['codes'])} | {f['occurrences']} |")
    lines += ["", "## Unregistered codes", ""]
    if doc["unregistered"]:
        lines += ["| code | first turn | repair turn | removed / kept / no next turn |", "|---|---|---|---|"]
        lines += [f"| `{c['code']}` | {prov(c['first'])} | {prov(c['repair'])} | {c['removed']} / {c['kept']} / "
                  f"{c['no_next_turn']} |" for c in doc["unregistered"]]
    else:
        lines.append("None: every observed code has a registry entry.")
    inp = doc["inputs"]
    lines += ["", "## Inputs", "", f"Turn rules: {doc['turn_rules']}.", "",
              f"Registry `{inp['registry']['path']}` sha256 `{inp['registry']['sha256']}` ({inp['registry']['codes']} codes)."]
    if inp["p1"]:
        lines.append(f"P1 results `{inp['p1']['path']}` sha256 `{inp['p1']['sha256']}`.")
    lines += ["", "| source | path | files | files_sha256 |", "|---|---|---|---|"]
    lines += [f"| {sid} | {s['path']} | {s['files']} | `{s['files_sha256']}` |" for sid, s in inp["sources"].items()]
    return "\n".join(lines) + "\n"


def taxonomy_main(argv) -> int:
    ap = argparse.ArgumentParser(prog="corpus.py taxonomy", description="MGL diagnostic taxonomy (MG-739)")
    for opt in ("--root", "--sources", "--registry", "--p1", "--json", "--md"):
        ap.add_argument(opt)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args(argv)
    try:
        doc = taxonomy(Path(a.root) if a.root else REPO, a.sources, a.registry, a.p1)
    except LoaderError as e:
        print(f"taxonomy: refused: {e}", file=sys.stderr)
        return 2
    texts = {a.json: dumps(doc), a.md: taxonomy_md(doc)}
    if not a.json and not a.md:
        sys.stdout.write(dumps(doc))
        return 0
    if a.check:
        bad = [p for p, t in texts.items() if p and (not Path(p).is_file() or
               Path(p).read_bytes().replace(b"\r\n", b"\n").decode("utf-8") != t)]
        print("taxonomy: " + ("differs in " + ", ".join(bad) if bad else "equal"))
        return 1 if bad else 0
    for p, t in texts.items():
        if p:
            Path(p).parent.mkdir(parents=True, exist_ok=True)
            Path(p).write_bytes(t.encode("utf-8"))
    print(f"taxonomy: wrote {', '.join(p for p in texts if p)} ({doc['records']['total']} records, "
          f"{len(doc['codes'])} registered codes, {len(doc['unregistered'])} unregistered)")
    return 0


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if argv[:1] == ["holdout"]:
        return holdout_main(argv[1:])
    if argv[:1] == ["taxonomy"]:
        return taxonomy_main(argv[1:])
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
