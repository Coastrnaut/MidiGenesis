# Equivalence log: `studio corpus census|read|attributes|taxonomy|holdout-verify` (MG-913)

Research equivalence-checklist section 1 (D/S/P inputs only), condition 9 (real-shaped inputs) and condition 10
(emitter-cited required versus optional keys). The Python the commands replace (scripts/experiments/corpus.py) is
unchanged in this branch (`git diff main -- scripts/experiments` touches only the generated client api block of studio.py, rewritten by the catalogs class of cmake/goldens_update.cmake). The oracle scripts below imported or ran it
once, on 2026-12-07, with Python 3.12.10 (`python -I`); their outputs are committed under
tests/fixtures/r7/corpus/expected/ (oracle_runs.json keeps every exit code and message). CTest never runs Python.

## Inputs by class

| class | inputs | used for |
|---|---|---|
| S | tests/fixtures/r7/corpus/planted/: all six source kinds (an MG-286 Claude run with cells, plans, wire and result.json; the MG-739 taxonomy fixture shape: MG-286 Qwen run, MG-642 song folder with stages, MG-201 client session; a report, run meta, a wire tree), with an identical duplicate, a plan hash mismatch, an A4 cell sharing a plan, a call without result, an unlisted `real-*` folder, prompt sets and default output caps | census, read, taxonomy |
| P | conflict/ (a conflicting duplicate), badsource/ (unknown kind), canary/ (a stage field holding the canary string), a planted edit of a prompt sidecar copy | refusals, attributes |
| S | standin/: a synthetic seal stand-in (3 briefs, 3 sidecars, 2 songs, sealed.sha256 with its set line) walked through every state in a planted git repository | holdout-verify |
| D | the repository's committed prompt attribute sidecars (scripts/experiments prompt sets and corpus_sources.json pins) | attributes (equal) |

None of these is out/r6-holdout, its backup, an R6-004 song or any registered entry input. The recorded development
sources (.autonomy/evidence) are absent from both this slot and the main checkout on this machine, so the
I-intermediate recorded census (`census --check` against docs/lab/engineering/rounds/round6/results/corpus-census.json)
could not run here; cli.r7_corpus prints `SKIP P7` with the first absent path and runs it where the sources exist
(SC-006 timing then checked under 60 s). Running the C++ census on the main checkout gave exit 5 naming the first
missing source, as corpus.py does.

## Oracle scripts (scratch, run once)

`build_corpus_fixtures.py` (planted roots and the corpus.py census, records, taxonomy and refusal runs):

```python
"""Scratch (not committed): build the MG-913 planted corpus roots and run corpus.py once as the oracle."""
import hashlib, json, shutil, subprocess, sys
from pathlib import Path

SLOT = Path(sys.argv[1]).resolve()
OUT = SLOT / "tests/fixtures/r7/corpus"
sys.path.insert(0, str(SLOT / "scripts/experiments"))
sys.path.insert(0, str(SLOT / "tests/r6/mgl/taxonomy"))
import corpus  # noqa
import fixture as tax  # noqa


def sha(b): return hashlib.sha256(b).hexdigest()
def write(p, text):
    p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(text.encode("utf-8"))
def jl(rows): return "".join(json.dumps(r, sort_keys=True) + "\n" for r in rows)


def planted(root: Path):
    tax.make_root(root)  # MG-286 qwen run, MG-642 song, MG-201 session, registry.json, RESULTS.md, sources.json
    # an MG-286 claude run with A4 sharing, a plan mismatch, an identical duplicate view and a call without result
    run = root / "ev/MG-286/real-claude-20261201T2103Z"
    pa, pb = "MGL 1\nCOMPOSITION \"A\"\nKEY D_MINOR\nTEMPO 66\n", "MGL 1\nCOMPOSITION \"B\"\nKEY G_MAJOR\nTEMPO 112\n"
    write(run / "mgl/claude-direct-mgl_P001_2026.mgl", pa)
    write(run / "mgl/claude-tools_P001_2026.mgl", pb)
    write(run / "mgl/claude-tools_P003_2026.mgl", "MGL 1\nCOMPOSITION \"edited\"\n")
    base = {"model": "claude-opus-5-5", "real": True, "requests": 2, "repairs": 1, "input_tokens": 100,
            "output_tokens": 50, "reasoning_tokens": 0, "millis": 1000.0, "stop_reasons": ["end_turn", "end_turn"],
            "midi_sha256": "ab" * 32, "usd": 0.01}
    cells = [dict(base, arm="claude-direct-mgl", prompt="P001", seed=2026, status="ok", mgl_sha256=sha(pa.encode())),
             dict(base, arm="A4", prompt="P001", seed=2026, status="ok", mgl_sha256=sha(pa.encode()), requests=0),
             dict(base, arm="claude-tools", prompt="P001", seed=2026, status="ok", mgl_sha256=sha(pb.encode())),
             dict(base, arm="claude-tools", prompt="P002", seed=2026, status="failed", mgl_sha256=None),
             dict(base, arm="claude-tools", prompt="P003", seed=2026, status="ok", mgl_sha256=sha(pb.encode())),
             dict(base, arm="claude-tools", prompt="P004", seed=2026, status="ok", mgl_sha256="cd" * 32),
             dict(base, arm="offline", prompt="P031", seed=2026, status="ok", model="")]
    write(run / "cells.jsonl", jl(cells + [cells[0]]))
    d1 = {"event": "dispatch", "id": "T/claude#1@2026-12-01T21:00:00.000Z", "max_tokens": 8192, "model": "claude-opus-5-5",
          "provider": "claude", "utc": "2026-12-01T21:00:00.000Z"}
    r1 = {"event": "result", "id": d1["id"], "input_tokens": 10, "output_tokens": 9000, "ok": True, "reasoning_tokens": 0,
          "response_model": "claude-opus-5-5", "stop_reason": "max_tokens", "utc": "2026-12-01T21:00:09.000Z",
          "wall_ms": 9000, "charged_usd": 0.1}
    d2 = dict(d1, id="T/claude#2@2026-12-01T21:01:00.000Z", utc="2026-12-01T21:01:00.000Z", max_tokens=4096)
    r2 = dict(r1, id=d2["id"], output_tokens=4096)
    d3 = dict(d1, id="T/claude#3@2026-12-01T21:02:00.000Z", utc="2026-12-01T21:02:00.000Z")
    write(run / "wire.jsonl", jl([d1, r1, d2, r2, d3, {"event": "uncertain_not_resent", "id": "x"}]))
    write(run / "result.json", json.dumps({"wire": {"results": [r1]}}))
    # a report (one cell already owned by the run, one offline cell, one new LLM cell), run meta, a wire tree
    write(root / "ev/MG-286/real-comparative-report.json", json.dumps({"cells": [
        dict(cells[0]), {"arm": "A1", "prompt": "P005", "seed": 1}, {"arm": "local-llm", "prompt": "P006", "seed": 7,
                                                                    "status": "ok", "mgl_sha256": "ef" * 32, "model": "q"}]}))
    write(root / "ev/MG-286/real-run-meta.json", json.dumps({"note": "meta"}))
    tree = root / "ev/MG-375/real-claude-1630"
    write(tree / "armA/wire.jsonl", jl([dict(d1, id="W#1", utc="2026-12-01T16:30:00Z"),
                                        dict(r1, id="W#1", output_tokens=100, stop_reason="end_turn")]))
    write(tree / "armA/summary.json", json.dumps({"s": 1}))
    write(tree / "wire.jsonl", jl([dict(d1, id="W#2", provider="local", model="q", max_tokens=16384)]))
    (root / "ev/MG-286/real-unlisted").mkdir(parents=True, exist_ok=True)
    write(root / "ev/MG-286/real-unlisted/x.txt", "x")
    # prompt sets, preregistration and one present sidecar pin
    hold = '{"prompts": []}\n'
    write(root / "prompts/holdout.json", hold)
    write(root / "prompts/tuning.json", hold)
    write(root / "prereg.json", json.dumps({"holdout_sha256": sha(hold.encode())}))
    write(root / "scripts/experiments/prompt_attributes.json", "{}\n")
    cfg = json.loads((root / "sources.json").read_text())
    cfg["sources"] = [
        {"id": "mg286-claude", "kind": "mg286_run", "path": "ev/MG-286/real-claude-20261201T2103Z", "provider": "claude", "date": "2026-12-01"},
        *cfg["sources"],
        {"id": "mg286-report", "kind": "mg286_report", "path": "ev/MG-286/real-comparative-report.json", "date": "2026-12-02"},
        {"id": "mg286-meta", "kind": "run_meta", "path": "ev/MG-286/real-run-meta.json", "date": "2026-12-01"},
        {"id": "mg375-tree", "kind": "wire_tree", "path": "ev/MG-375/real-claude-1630", "provider": "claude", "date": "2026-12-01"}]
    cfg["scan_roots"] = ["ev/MG-286", "ev/MG-375", "ev/none"]
    cfg["default_output_caps"] = {"claude": {"tokens": 8192, "source": "fixture"}, "local": {"tokens": 16384, "source": "fixture"}}
    cfg["prompt_sets"] = {"tuning": "prompts/tuning.json", "holdout": "prompts/holdout.json", "preregistration": "prereg.json"}
    cfg["frozen"] = {"prompt_attributes.json": sha(b"{}\n"), "holdout_attributes.json": "00" * 32}
    write(root / "scripts/experiments/corpus_sources.json", json.dumps(cfg, indent=1))
    (root / "sources.json").unlink()


def run(args, root):
    r = subprocess.run([sys.executable, "-I", str(SLOT / "scripts/experiments/corpus.py"), *args, "--root", str(root)],
                       capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


if OUT.exists():
    shutil.rmtree(OUT)
exp = OUT / "expected"
exp.mkdir(parents=True)
P = OUT / "planted"
planted(P)
# conflict: the result.json copy of call 1 differs; badsource: unknown kind; canary variants for the taxonomy
for name in ("conflict", "badsource", "canary"):
    shutil.copytree(P, OUT / name)
c = OUT / "conflict/ev/MG-286/real-claude-20261201T2103Z/result.json"
c.write_bytes(json.dumps({"wire": {"results": [{"id": "T/claude#1@2026-12-01T21:00:00.000Z", "output_tokens": 1}]}}).encode())
bs = OUT / "badsource/scripts/experiments/corpus_sources.json"
cfg = json.loads(bs.read_text()); cfg["sources"][0]["kind"] = "mystery"; bs.write_bytes(json.dumps(cfg, indent=1).encode())
st = OUT / "canary/ev/MG-642/real-song/stages/S1.turn1.refused.json"
d = json.loads(st.read_text()); d["reasons"][0] += " " + tax.CANARY; st.write_bytes(json.dumps(d).encode())

results = {}
rc, o, e = run(["census", "--out", str(exp / "census.txt")], P); results["census"] = (rc, o, e)
rc, o, e = run(["records"], P); (exp / "records.jsonl").write_bytes(o.encode()); results["records"] = (rc, "", e)
for name in ("conflict", "badsource"):
    results[name] = run(["census", "--out", str(OUT / "unused.txt")], OUT / name)
tx = ["taxonomy", "--sources", str(P / "scripts/experiments/corpus_sources.json"), "--registry", str(P / "registry.json"),
      "--p1", str(P / "RESULTS.md"), "--json", str(exp / "taxonomy.json"), "--md", str(exp / "taxonomy.md")]
results["taxonomy"] = run(tx, P)
txc = ["taxonomy", "--sources", str(OUT / "canary/scripts/experiments/corpus_sources.json"), "--registry",
       str(P / "registry.json"), "--p1", "none"]
results["canary"] = run(txc, OUT / "canary")
results["taxonomy_nop1"] = run(["taxonomy", "--sources", str(P / "scripts/experiments/corpus_sources.json"),
                                "--registry", str(P / "registry.json"), "--p1", "none"], P)
(exp / "taxonomy_nop1.json").write_bytes(results["taxonomy_nop1"][1].encode())
summary = {k: {"rc": v[0], "stdout": v[1].replace(str(OUT), "<FIX>"), "stderr": v[2].replace(str(OUT), "<FIX>")}
           for k, v in results.items()}
(exp / "oracle_runs.json").write_bytes((json.dumps(summary, indent=1, sort_keys=True) + chr(10)).encode())
print(json.dumps(summary, indent=1)[:3000])
```

`build_holdout_fixtures.py` (synthetic seal stand-in and corpus.py's verdict per state, expected/holdout.json):

```python
"""Scratch (not committed): a small synthetic seal stand-in for MG-913 and corpus.py's verdicts on each planted state.
Never touches the real holdout: everything lives under tests/fixtures/r7/corpus/standin and a scratch folder."""
import hashlib, json, shutil, subprocess, sys, tempfile
from pathlib import Path

SLOT = Path(sys.argv[1]).resolve()
FIX = SLOT / "tests/fixtures/r7/corpus/standin"
EXP = SLOT / "tests/fixtures/r7/corpus/expected"
H = "tests/fixtures/r6/holdout"
EB = "docs/lab/engineering/rounds/round6/evidence-build.json"
def sha(b): return hashlib.sha256(b).hexdigest()

files = {}
for n in (1, 2, 3):
    files[f"briefs/brief-{n:02d}.md"] = f"Synthetic stand-in brief {n}: a short piece in D minor.\n".encode()
    files[f"sidecars/brief-{n:02d}.targets.json"] = (json.dumps({"brief_id": f"brief-{n:02d}", "schema": "midigenesis.r6.brief_targets.v1"}, sort_keys=True) + "\n").encode()
for n in (1, 2):
    files[f"songs/song-{n:02d}.mgl"] = f"MGL 1\nTEMPO {100 + n}\nSECTION A 2 BARS {{ TYPE verse; ENERGY 0.5 }}\n".encode()
lines = [f"{sha(d)}  {rel}" for rel, d in sorted(files.items())]
hashfile = ("\n".join(lines + ["set " + sha("\n".join(lines).encode())]) + "\n").encode()
if FIX.exists(): shutil.rmtree(FIX)
for rel, d in files.items():
    (FIX / "sealed" / rel).parent.mkdir(parents=True, exist_ok=True); (FIX / "sealed" / rel).write_bytes(d)
(FIX / "sealed.sha256").write_bytes(hashfile)
set_hash = lines and sha("\n".join(lines).encode())

tmp = Path(tempfile.mkdtemp(prefix="mg913-"))
repo = tmp / "repo"
def git(*a, check=True):
    r = subprocess.run(["git", "-C", str(repo), *a], capture_output=True, text=True)
    if check and r.returncode: raise SystemExit(r.stderr)
    return r.stdout.strip()
def put(rel, data):
    p = repo / rel; p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(data)
def verify():
    r = subprocess.run([sys.executable, "-I", str(SLOT / "scripts/experiments/corpus.py"), "holdout", "verify", "--root", str(repo)],
                       capture_output=True, text=True)
    doc = json.loads(r.stdout) if r.returncode == 0 else None
    keep = {k: doc[k] for k in ("outcome", "problems", "files", "set_sha256") if doc and k in doc} if doc else {}
    if doc and "not_estimable" in doc: keep["not_estimable"] = doc["not_estimable"]
    return {"rc": r.returncode, **keep}
out = {}
put(H + "/sealed.sha256", hashfile); put("README.md", b"planted\n")
git("init", "-q"); git("config", "user.email", "s@example.invalid"); git("config", "user.name", "s"); git("config", "core.autocrlf", "false")
git("add", "-A"); git("commit", "-qm", "root")
out["sealed"] = verify()
put(H + "/extra.txt", b"x"); out["unexpected_sealed"] = verify(); (repo / H / "extra.txt").unlink()
src = git("rev-parse", "HEAD")
put(EB, (json.dumps({"source_commit": src}) + "\n").encode()); git("add", "-A"); git("commit", "-qm", "freeze")
for rel, d in files.items(): put(H + "/" + rel, d)
unseal = {"schema": "midigenesis.r6.holdout_unseal.v1", "set_sha256": set_hash, "evidence_source_commit": src, "excluded": []}
put(H + "/unseal.json", (json.dumps(unseal, indent=1, sort_keys=True) + "\n").encode())
out["not_committed"] = verify()
git("add", "-A"); git("commit", "-qm", "unseal")
out["verified"] = verify()
(repo / H / "songs/song-02.mgl").unlink(); out["missing"] = verify(); put(H + "/songs/song-02.mgl", files["songs/song-02.mgl"])
put(H + "/songs/song-02.mgl", b"changed\n"); out["mismatch"] = verify(); put(H + "/songs/song-02.mgl", files["songs/song-02.mgl"])
put(H + "/extra.txt", b"x"); out["unexpected_unsealed"] = verify(); (repo / H / "extra.txt").unlink()
put(EB, (json.dumps({"source_commit": "0" * 40}) + "\n").encode()); out["not_after_freeze"] = verify()
put(EB, (json.dumps({"source_commit": src}) + "\n").encode())
put(H + "/unseal.json", b"{not json"); out["malformed_unseal"] = verify(); git("checkout", "--", H + "/unseal.json")
put(H + "/sealed.sha256", hashfile.replace(b"\n", b"\r\n")); out["malformed_cr"] = verify()
put(H + "/sealed.sha256", hashfile[:-70] + b"\n"); out["malformed_set"] = verify()
(repo / H / "sealed.sha256").unlink(); out["unreadable"] = verify()
EXP.mkdir(parents=True, exist_ok=True)
(EXP / "holdout.json").write_bytes((json.dumps(out, indent=1, sort_keys=True) + "\n").encode())
print(json.dumps(out, indent=1))
```

Attributes oracle: `python -I scripts/experiments/corpus.py attributes` on the repository (equal) and on a scratch copy
with one sidecar row edited (rc 1, the two reasons "... differs from its regeneration by rule r6-attr-1" and "... sha256
differs from its pin in corpus_sources.json").

## Verdicts (per field)

| check | Python | C++ / CLI | verdict |
|---|---|---|---|
| census document and text bytes (23 records) | corpus.py census | `corpus census --out/--check`, core.r7_corpus C1 | identical bytes |
| records by identity (all kinds) | corpus.py records | `corpus read [--kind] [--source]`, C2 (strict type equality) | identical |
| conflict and unknown-kind refusals | corpus.py messages | C3, exit 5 | identical message text |
| taxonomy JSON and markdown (with P1, and `--p1 none`) | corpus.py taxonomy | `corpus taxonomy --json-out --md [--check]`, T1, T2 | identical bytes |
| canary refusal | corpus.py taxonomy | T3, exit 5; message names record and field, holds no canary text | identical |
| attributes (repository and planted edit) | corpus.py attributes | `corpus attributes`, A1, A2 | identical outcome and reasons |
| holdout verdicts (sealed, unexpected sealed, not committed, verified, missing, mismatch, unexpected unsealed, not after freeze, malformed unseal, malformed CR, malformed set, unreadable) | corpus.py holdout verify | `corpus holdout-verify` on both hosts (cli.r7_corpus_holdout_verify) and FakeGit cases (core.r7_corpus) | identical outcome, problems and exits |

## Known differences

- `taxonomy --json OUT` is `corpus taxonomy --json-out OUT` (`--json` is the studio envelope flag).
- `attributes` is check-only; corpus.py's write path stays in Python (`--write` exits 2).
- holdout-verify lists the commits that added the unseal record with `git log --diff-filter=A --pretty=oneline
  --no-abbrev-commit` (first word of each line) instead of `--format=%H`, because the platform process helper refuses
  a literal `%`; the commit list is the same.
- Path sorting compares path parts case-sensitively; Python on Windows compares lowercased parts. All fixture and
  repository paths are lower case, so no output differs; a mixed-case source folder could order differently.
- A missing registry or P1 file maps to studio.validation.corpus.source (exit 5).
- The holdout guard refuses a root, source list or source path naming out/r6-holdout or its backup folder before any
  read (exit 7); corpus.py has no such guard.

## Condition 9 (real-shaped inputs)

The planted MG-286, MG-642 and MG-201 folders reproduce the recorded layouts field for field (the MG-739 taxonomy fixture
shape), including wire.jsonl rows, result.json cells and stage files; no recorded LLM output is copied.

## Condition 10 (required versus optional keys)

The census, records, taxonomy and holdout documents are compared as whole values (or bytes), so every key corpus.py
emits is required here; no key is treated as optional. The `outcome`, `differing_keys`, `differing_files` and
`written` keys are added by the studio check and write modes only and never change the corpus.py document keys.

## Path-map row proposals

| old path | new command | commit | tests |
|---|---|---|---|
| scripts/experiments/corpus.py census, records | `studio corpus census [--out/--check]`, `studio corpus read` | (this branch) | core.r7_corpus, cli.r7_corpus |
| scripts/experiments/corpus.py attributes (check) | `studio corpus attributes` | (this branch) | core.r7_corpus, cli.r7_corpus |
| scripts/experiments/corpus.py taxonomy | `studio corpus taxonomy` | (this branch) | core.r7_corpus_taxonomy, cli.r7_corpus |
| scripts/experiments/corpus.py holdout verify | `studio corpus holdout-verify` | (this branch) | cli.r7_corpus_holdout_verify |
| corpus.py single_reader_violations | governance.r7_corpus_single_reader | (this branch) | governance.r7_corpus_single_reader |
