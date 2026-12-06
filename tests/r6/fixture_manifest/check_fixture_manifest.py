#!/usr/bin/env python3
"""MG-659 (R6-004) governance check: the frozen main fixture set of Round 6 (standard library only, python -I).

Repository mode checks tests/fixtures/r6/ (contract: specs/659-mg-659-frozen-brief-and-fixture-sets/contracts/
fixture-manifest.md):
  1. manifest.json equals its regeneration: every listed file recomputes to its sha256 and size, no file under main/
     is unlisted or missing, the set hash recomputes, the authorship record is complete, seeds follow the rule.
  2. 24 briefs, 24 sidecars, 24 songs; every sidecar is valid against the R6-245 schema and equals the seeded
     redraw (draw_targets.py, seed 20261203); section bars sum to the length.
  3. Every target marked stated_in_text is found in the brief prose; an unstated length is absent; levels state
     3, 4 and 5 targets; no sentence of six or more words occurs in two briefs.
  4. Every song carries the provenance lines and matches its brief's key, tempo, metre and sections.
  5. The planted-transform seed list equals its rule.
  6. The R6-245 seal file is referenced by its sha256 and set hash; no main fixture hash appears in the seal; no
     path other than sealed.sha256 is under holdout/ (after the MG-776 unseal: the listed paths and unseal.json).
     Sealed files themselves are never opened.
  7. Every Round 6 result JSON that records fixture_set_sha256 or fixture_manifest_sha256 matches the current
     manifest, or a deviations.md in its folder or the parent folder names the current hash.
  8. No imitation request ("in the style of", "sounds like", "cover of", "like the song", "a la") in briefs or songs;
     no CR byte in any fixture.

--self-test plants each defect in a temporary copy and requires the check to fail with the expected finding;
--all runs the self-test and then repository mode (CTest governance.r6_fixture_manifest).
--write-manifest / --write-seeds regenerate manifest.json / the seed list (authoring only).
"""
import argparse
import copy
import hashlib
import json
import re
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(REPO / "tests" / "r6" / "holdout_sealed"))
import draw_targets  # noqa: E402
import check_holdout_sealed as seal  # noqa: E402

FIXTURES = REPO / "tests" / "fixtures" / "r6"
RESULTS = REPO / "docs" / "lab" / "engineering" / "rounds" / "round6" / "results"
MANIFEST = "manifest.json"
SCHEMA_FILE = "brief-targets.schema.json"
SEAL_FILE = "holdout/sealed.sha256"
UNSEAL_FILE = "holdout/unseal.json"  # MG-776 unseal record
SEEDS_FILE = "main/planted-transform-seeds.json"
MANIFEST_SCHEMA = "midigenesis.r6.fixture_manifest.v1"
SEEDS_SCHEMA = "midigenesis.r6.planted_transform_seeds.v1"
FAMILY = 20261203
N = 24
TRANSFORMS = ("transpose", "re_rhythm", "ornament", "inner_voice", "reharmonise", "fragment", "augment")
SEED_RULE = "seed = 20261203 + 1000 * (transform index + 1) + song number (transform index 0..6 in list order)"
AUTHORSHIP = {
    "author": "Claude Code agent session",
    "model_id": "claude-opus-5-5",
    "date": "2026-12-04",
    "kind": "llm_written_plans",
    "statement": ("The briefs and songs were written for MidiGenesis by a Claude Code agent session (MG-659, R6-004); "
                  "they are LLM-written plans, and every experiment entry that uses them says so. No copied music, "
                  "lyrics or text and no artist imitation; provenance per file in README.md."),
}
RUN_SEEDS = [FAMILY + k for k in range(10)]
PROVENANCE_WORDS = ("written for MidiGenesis", "MG-659")
IMITATION = re.compile(r"in the style of|sounds like|cover of|like the song|\ba la\b|à la", re.I)
METRE_ALIASES = {
    "4/4": ("4/4", "common time", "four beats to the bar", "four beats per bar"),
    "3/4": ("3/4", "waltz time", "three beats to the bar", "three beats per bar"),
    "6/8": ("6/8", "six-eight", "six eight"),
}
RECORD_KEYS = ("fixture_set_sha256", "fixture_manifest_sha256")


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def num_of(i: int) -> str:
    return f"main-{i:02d}"


# ---------------------------------------------------------------- generated parts

def expected_seeds() -> dict:
    entries = []
    for n in range(1, N + 1):
        for ti, t in enumerate(TRANSFORMS):
            entries.append({"song": num_of(n), "transform": t, "seed": FAMILY + 1000 * (ti + 1) + n})
    return {"schema": SEEDS_SCHEMA, "feature": "MG-659", "family": FAMILY, "rule": SEED_RULE,
            "transforms": list(TRANSFORMS), "entries": entries}


def render_json(doc) -> bytes:
    return (json.dumps(doc, indent=2, ensure_ascii=False) + "\n").encode("utf-8")


def listed_paths(root: Path):
    paths = [p.relative_to(root).as_posix() for p in sorted((root / "main").rglob("*")) if p.is_file()]
    paths += [SCHEMA_FILE, SEAL_FILE]
    return sorted(paths)


def set_hash(files) -> str:
    lines = [f"{f['sha256']}  {f['path']}" for f in sorted(files, key=lambda f: f["path"])]
    return sha256("\n".join(lines).encode("utf-8"))


def seal_info(root: Path):
    data = (root / SEAL_FILE).read_bytes()
    entries, sh, errors = seal.parse_hash_file(data.decode("utf-8"))
    counts = {"briefs": 0, "sidecars": 0, "songs": 0}
    for _, p in entries:
        for kind, rx in seal.PATH_RES.items():
            if rx.match(p):
                counts[kind] += 1
    return {"path": SEAL_FILE, "sha256": sha256(data), "set_sha256": sh, "counts": counts}, entries, errors


def build_manifest(root: Path) -> dict:
    files = []
    for p in listed_paths(root):
        data = (root / p).read_bytes()
        files.append({"path": p, "sha256": sha256(data), "bytes": len(data)})
    briefs = []
    for n in range(1, N + 1):
        genre, level = draw_targets.genre_level(n)
        briefs.append({"id": num_of(n), "genre": genre, "level": level,
                       "stated": list(draw_targets.LEVEL_STATES[level])})
    info, _, _ = seal_info(root)
    return {
        "schema": MANIFEST_SCHEMA, "feature": "MG-659", "r6_id": "R6-004",
        "authorship": AUTHORSHIP, "seed_family": FAMILY, "run_seeds": RUN_SEEDS, "bootstrap_seed": FAMILY,
        "draw": {"script": "tests/r6/fixture_manifest/draw_targets.py", "seed": draw_targets.SEED},
        "briefs": briefs, "files": files, "holdout_seal": info, "set_sha256": set_hash(files),
    }


# ---------------------------------------------------------------- prose rules

def tonic_patterns(tonic: str):
    letter, acc = tonic[0], tonic[1:]
    if acc == "#":
        return [re.escape(letter + "#"), letter + r"[\s-]sharp", letter + "♯"]
    if acc == "b":
        return [letter + "b", letter + r"[\s-]flat", letter + "♭"]
    return [letter]


def stated_found(target: str, value, prose: str) -> bool:
    if target == "tempo_bpm":
        return re.search(rf"(?<!\d){value}(?!\d)", prose) is not None
    if target == "metre":
        low = prose.lower()
        return any(a in low for a in METRE_ALIASES.get(value, (value,)))
    if target == "key":
        tonic, mode = value.split(" ")
        alt = "|".join(tonic_patterns(tonic))
        return re.search(rf"(?<![A-Za-z])(?:{alt})[\s-]+{mode}\b", prose, re.I) is not None
    if target == "length_bars":
        return re.search(rf"(?<!\d){value}[\s-]+(?:bars?|measures?)\b", prose, re.I) is not None
    if target == "sections":
        low = prose.lower()
        pos = 0
        for s in value:
            base = re.sub(r" \d+$", "", s["name"]).lower()
            m = re.compile(rf"\b{re.escape(base)}").search(low, pos)
            if not m:
                return False
            window = low[max(0, m.start() - 60):m.end() + 60]
            if not re.search(rf"(?<!\d){s['bars']}(?!\d)", window):
                return False
            pos = m.end()
        return True
    raise ValueError(target)


def sentences(prose: str):
    out = set()
    for sent in re.split(r"(?<=[.!?;:])\s+", prose):
        words = re.findall(r"[a-z#']+", re.sub(r"\d+", "#", sent.lower()))
        if len(words) >= 6:
            out.add(" ".join(words))
    return out


# ---------------------------------------------------------------- song parsing

def song_targets(text: str):
    def first(rx):
        m = re.search(rx, text, re.M)
        return m.group(1) if m else None
    tempo = first(r"^TEMPO\s+([0-9.]+)(?:\s+BPM)?\s*(?://.*)?$")
    return {
        "key": first(r"^KEY\s+(\S+)"),
        "tempo": tempo,
        "metre": first(r"^METER\s+(\d+/\d+)\s*(?://.*)?$"),
        "sections": [(m.group(1), int(m.group(2)))
                     for m in re.finditer(r"^SECTION\s+([A-Za-z_][A-Za-z0-9_]*)\s+(\d+)\s+BARS?\b", text, re.M)],
    }


def mgl_key(value: str) -> str:
    tonic, mode = value.split(" ")
    return f"{tonic}_{mode.upper()}"


def mgl_section(name: str) -> str:
    return name.upper().replace(" ", "_")


# ---------------------------------------------------------------- the check

def check(root: Path, results: Path):
    """(errors, recorded_runs_compared)."""
    errors = []
    mpath = root / MANIFEST
    if not mpath.is_file():
        return [f"{MANIFEST} missing"], 0
    mbytes = mpath.read_bytes()
    try:
        manifest = json.loads(mbytes.decode("utf-8"))
    except ValueError as exc:
        return [f"{MANIFEST} is not valid JSON: {exc}"], 0

    # 1. files, hashes, set hash
    listed = {f.get("path"): f for f in manifest.get("files", []) if isinstance(f, dict)}
    for p, f in sorted(listed.items()):
        fp = root / p
        if not fp.is_file():
            errors.append(f"missing listed file: {p}")
            continue
        data = fp.read_bytes()
        if sha256(data) != f.get("sha256") or len(data) != f.get("bytes"):
            errors.append(f"hash mismatch: {p}")
        if b"\r" in data and p.startswith("main/"):
            errors.append(f"CR byte in {p} (fixtures are LF only)")
    for p in listed_paths(root):
        if p not in listed:
            errors.append(f"unlisted file: {p}")
    if set_hash(list(listed.values())) != manifest.get("set_sha256"):
        errors.append("set hash does not recompute from the listed files")
    auth = manifest.get("authorship", {})
    for k in AUTHORSHIP:
        if not auth.get(k):
            errors.append(f"authorship record lacks {k}")
    if manifest.get("authorship", {}).get("kind") != "llm_written_plans":
        errors.append("authorship kind must be llm_written_plans")
    if manifest.get("run_seeds") != RUN_SEEDS or manifest.get("seed_family") != FAMILY:
        errors.append("run seeds do not follow the 20261203 family rule")
    if not errors:
        rebuilt = build_manifest(root)
        for k in rebuilt:
            if manifest.get(k) != rebuilt[k]:
                errors.append(f"manifest key {k} differs from its regeneration")
        for k in manifest:
            if k not in rebuilt:
                errors.append(f"manifest has unexpected key {k}")

    # 2-3. briefs and sidecars
    schema = json.loads((root / SCHEMA_FILE).read_text(encoding="utf-8"))
    drawn = {d["brief_id"]: d for d in draw_targets.draw()}
    shared = {}
    for kind, pattern in (("briefs", "*.md"), ("sidecars", "*.targets.json"), ("songs", "*.mgl")):
        count = len(list((root / "main" / kind).glob(pattern)))
        if count != N:
            errors.append(f"{kind}: {count} files, expected {N}")
    for n in range(1, N + 1):
        bid = num_of(n)
        sc_path = root / "main" / "sidecars" / f"{bid}.targets.json"
        br_path = root / "main" / "briefs" / f"{bid}.md"
        so_path = root / "main" / "songs" / f"{bid}.mgl"
        if not (sc_path.is_file() and br_path.is_file() and so_path.is_file()):
            errors.append(f"{bid}: brief, sidecar or song missing")
            continue
        try:
            doc = json.loads(sc_path.read_text(encoding="utf-8"))
        except ValueError as exc:
            errors.append(f"{bid}.targets.json: not JSON: {exc}")
            continue
        verr = seal.validate_sidecar(doc, schema, bid)
        if verr:
            errors += [f"{bid}.targets.json: {e}" for e in verr]
            continue
        if doc != drawn[bid]:
            errors.append(f"{bid}.targets.json differs from the seeded redraw (seed {draw_targets.SEED})")
        text = br_path.read_text(encoding="utf-8")
        first, _, prose = text.partition("\n")
        if not (first.startswith("<!-- provenance:") and all(w in first for w in PROVENANCE_WORDS)):
            errors.append(f"{bid}.md: provenance line missing")
        if IMITATION.search(text):
            errors.append(f"{bid}.md: imitation request in the brief")
        stated = 0
        for t in draw_targets.TARGETS:
            if doc[t]["stated_in_text"]:
                stated += 1
                if not stated_found(t, doc[t]["value"], prose):
                    errors.append(f"{bid}.md: stated target {t} not found in the prose")
        if not doc["length_bars"]["stated_in_text"] and re.search(
                rf"(?<!\d){doc['length_bars']['value']}\s+bars\b", prose, re.I):
            errors.append(f"{bid}.md: unstated length {doc['length_bars']['value']} bars appears in the prose")
        _, level = draw_targets.genre_level(n)
        if stated != len(draw_targets.LEVEL_STATES[level]):
            errors.append(f"{bid}: level {level} must state {len(draw_targets.LEVEL_STATES[level])} targets")
        for s in sentences(prose):
            shared.setdefault(s, []).append(bid)

        # 4. song
        song = so_path.read_text(encoding="utf-8")
        head = [ln for ln in song.split("\n")[:4] if ln.startswith("//")]
        if not (head and all(any(w in ln for ln in head) for w in PROVENANCE_WORDS + (bid,))):
            errors.append(f"{bid}.mgl: provenance lines missing")
        if IMITATION.search(song):
            errors.append(f"{bid}.mgl: imitation request in the song")
        st = song_targets(song)
        want = {"key": mgl_key(doc["key"]["value"]), "tempo": str(doc["tempo_bpm"]["value"]),
                "metre": doc["metre"]["value"],
                "sections": [(mgl_section(s["name"]), s["bars"]) for s in doc["sections"]["value"]]}
        for k in want:
            if st[k] != want[k]:
                errors.append(f"song {bid} {k} {st[k]!r} differs from its brief {want[k]!r}")
    for s, ids in shared.items():
        if len(ids) > 1:
            errors.append(f"shared sentence in {', '.join(ids)}: {s!r}")

    # 5. seed list
    sp = root / SEEDS_FILE
    if sp.is_file():
        try:
            if json.loads(sp.read_text(encoding="utf-8")) != expected_seeds():
                errors.append("planted-transform seed list differs from its rule")
        except ValueError:
            errors.append("planted-transform seed list is not JSON")
    else:
        errors.append("planted-transform seed list missing")

    # 6. holdout seal
    info, entries, _ = seal_info(root)
    rec = manifest.get("holdout_seal", {})
    if rec.get("sha256") != info["sha256"] or rec.get("set_sha256") != info["set_sha256"]:
        errors.append("manifest holdout_seal does not match the current seal file (stale seal reference)")
    sealed_hashes = {h for h, _ in entries}
    for p in listed_paths(root):
        if p.startswith("main/") and sha256((root / p).read_bytes()) in sealed_hashes:
            errors.append(f"holdout leak: {p} hashes to a sealed holdout file")
    allowed = {SEAL_FILE}
    if (root / UNSEAL_FILE).is_file():  # MG-776 (R6-235): after the unseal the listed files and the record belong here
        allowed |= {"holdout/" + q for _, q in entries} | {UNSEAL_FILE}
    for p in sorted((root / "holdout").rglob("*")):
        if p.is_file() and p.relative_to(root).as_posix() not in allowed:
            errors.append(f"unexpected holdout path: {p.relative_to(root).as_posix()}")

    # 7. registered runs
    compared = 0
    current = {"fixture_set_sha256": manifest.get("set_sha256"), "fixture_manifest_sha256": sha256(mbytes)}
    if results.is_dir():
        for jp in sorted(results.rglob("*.json")):
            try:
                doc = json.loads(jp.read_text(encoding="utf-8"))
            except (ValueError, UnicodeDecodeError):
                continue
            if not isinstance(doc, dict) or not any(k in doc for k in RECORD_KEYS):
                continue
            compared += 1
            if all(doc[k] == current[k] for k in RECORD_KEYS if k in doc):
                continue
            notes = ""
            for d in (jp.parent, jp.parent.parent):
                if (d / "deviations.md").is_file():
                    notes += (d / "deviations.md").read_text(encoding="utf-8")
            if not any(v and v in notes for v in current.values()):
                errors.append(f"recorded run {jp.as_posix()} used another fixture set and no deviation entry "
                              f"names the current hash")
    return errors, compared


# ---------------------------------------------------------------- self-test

def self_test() -> int:
    for need in (FIXTURES / MANIFEST, FIXTURES / "main"):
        if not need.exists():
            print(f"self-test: fixture set not written yet ({need.name} missing)")
            return 1
    refused = 0
    failures = []

    def fresh(tmp: Path) -> tuple:
        root = tmp / "r6"
        if root.exists():
            shutil.rmtree(root)
        shutil.copytree(FIXTURES / "main", root / "main")
        (root / "holdout").mkdir(parents=True)
        shutil.copy2(FIXTURES / SEAL_FILE, root / SEAL_FILE)
        shutil.copy2(FIXTURES / SCHEMA_FILE, root / SCHEMA_FILE)
        shutil.copy2(FIXTURES / MANIFEST, root / MANIFEST)
        results = tmp / "results"
        if results.exists():
            shutil.rmtree(results)
        results.mkdir()
        return root, results

    def remanifest(root: Path):
        (root / MANIFEST).write_bytes(render_json(build_manifest(root)))

    def edit(path: Path, fn):
        path.write_bytes(fn(path.read_bytes().decode("utf-8")).encode("utf-8"))

    def edit_json(path: Path, fn):
        doc = json.loads(path.read_text(encoding="utf-8"))
        fn(doc)
        path.write_bytes(render_json(doc))

    def sc(root, n):
        return root / "main" / "sidecars" / f"{num_of(n)}.targets.json"

    def br(root, n):
        return root / "main" / "briefs" / f"{num_of(n)}.md"

    def so(root, n):
        return root / "main" / "songs" / f"{num_of(n)}.mgl"

    drawn = draw_targets.draw()
    t1 = drawn[0]["tempo_bpm"]["value"]
    len1 = drawn[0]["length_bars"]["value"]

    def record(root, results, deviation):
        d = results / "E-99"
        d.mkdir(parents=True, exist_ok=True)
        (d / "manifest.json").write_text(json.dumps({"fixture_set_sha256": "0" * 64}), encoding="utf-8")
        if deviation:
            cur = json.loads((root / MANIFEST).read_text(encoding="utf-8"))["set_sha256"]
            (d / "deviations.md").write_text(f"- fixture set changed to {cur} (planted)\n", encoding="utf-8")

    cases = [
        ("changed byte", lambda r, x: edit(br(r, 3), lambda t: t + " "), "hash mismatch: main/briefs/main-03.md"),
        ("unlisted file", lambda r, x: (r / "main" / "songs" / "extra.mgl").write_text("MGL 1\n"),
         "unlisted file: main/songs/extra.mgl"),
        ("missing file", lambda r, x: (r / "main" / "songs" / "main-05.mgl").unlink(),
         "missing listed file: main/songs/main-05.mgl"),
        ("wrong set hash", lambda r, x: edit_json(r / MANIFEST, lambda d: d.update(set_sha256="0" * 64)),
         "set hash does not recompute"),
        ("missing authorship", lambda r, x: edit_json(r / MANIFEST, lambda d: d["authorship"].pop("model_id")),
         "authorship record lacks model_id"),
        ("invalid sidecar", lambda r, x: (edit_json(sc(r, 2), lambda d: d.pop("key")), remanifest(r)),
         "main-02.targets.json: $: missing key"),
        ("bars not summing", lambda r, x: (edit_json(sc(r, 4), lambda d: d["length_bars"].update(value=99)),
                                           remanifest(r)), "differs from the section sum"),
        ("stated tempo missing", lambda r, x: (edit(br(r, 1), lambda t: t.replace(str(t1), "one hundred")),
                                               remanifest(r)), "main-01.md: stated target tempo_bpm"),
        ("unstated length present", lambda r, x: (edit(br(r, 1), lambda t: t + f"\nIt runs {len1} bars.\n"),
                                                  remanifest(r)), "main-01.md: unstated length"),
        ("redraw mismatch", lambda r, x: (edit_json(sc(r, 7), lambda d: d["hints"].update(genre="polka")),
                                          remanifest(r)), "main-07.targets.json differs from the seeded redraw"),
        ("shared sentence", lambda r, x: ([edit(br(r, k), lambda t: t + "\nKeep the drums soft and the bass warm "
                                                "under every single line.\n") for k in (5, 6)], remanifest(r)),
         "shared sentence in main-05, main-06"),
        ("level count", lambda r, x: (edit_json(sc(r, 1), lambda d: d["length_bars"].update(stated_in_text=True)),
                                      remanifest(r)), "main-01: level 1 must state 3 targets"),
        ("imitation text", lambda r, x: (edit(br(r, 9), lambda t: t + "\nMake it in the style of a famous band.\n"),
                                         remanifest(r)), "main-09.md: imitation request"),
        ("song provenance", lambda r, x: (edit(so(r, 10), lambda t: "\n".join(
            ln for ln in t.split("\n") if not ln.startswith("//"))), remanifest(r)),
         "main-10.mgl: provenance lines missing"),
        ("song tempo", lambda r, x: (edit(so(r, 11), lambda t: re.sub(r"(?m)^TEMPO \d+", "TEMPO 300", t, 1)),
                                     remanifest(r)), "song main-11 tempo"),
        ("song sections", lambda r, x: (edit(so(r, 12), lambda t: re.sub(r"(?m)^(SECTION \w+ )(\d+)",
                                                                          lambda m: m.group(1) + "99", t, 1)),
                                        remanifest(r)), "song main-12 sections"),
        ("seed rule", lambda r, x: (edit_json(r / SEEDS_FILE, lambda d: d["entries"][0].update(seed=1)),
                                    remanifest(r)), "planted-transform seed list differs"),
        ("CR byte", lambda r, x: (edit(so(r, 13), lambda t: t.replace("\n", "\r\n", 1)), remanifest(r)),
         "CR byte in main/songs/main-13.mgl"),
        ("stale seal reference", lambda r, x: edit_json(r / MANIFEST, lambda d: d["holdout_seal"].update(
            sha256="0" * 64)), "stale seal reference"),
        ("holdout leak", lambda r, x: (r / SEAL_FILE).write_text(seal.render_hash_file(
            seal.parse_hash_file((r / SEAL_FILE).read_text(encoding="utf-8"))[0]
            + [(sha256(so(r, 14).read_bytes()), "songs/song-99.mgl")]), encoding="utf-8", newline="\n"),
         "holdout leak: main/songs/main-14.mgl"),
        ("extra holdout path", lambda r, x: ((r / "holdout" / "briefs").mkdir(),
                                             (r / "holdout" / "briefs" / "brief-01.md").write_text("x")),
         "unexpected holdout path: holdout/briefs/brief-01.md"),
        ("run without deviation", lambda r, x: record(r, x, False), "recorded run"),
    ]
    with tempfile.TemporaryDirectory(prefix="mg659-") as td:
        tmp = Path(td)
        root, results = fresh(tmp)
        errs, _ = check(root, results)
        if errs:
            print("self-test: the clean copy fails:")
            for e in errs:
                print(f"  {e}")
            return 1
        for name, plant, expect in cases:
            root, results = fresh(tmp)
            plant(root, results)
            errs, _ = check(root, results)
            if any(expect in e for e in errs):
                refused += 1
            else:
                failures.append(f"{name}: expected {expect!r}, got {errs[:3]}")
        # MG-776: once the unseal record exists, the listed holdout paths are accepted (contents are not opened here)
        root, results = fresh(tmp)
        first = seal.parse_hash_file((root / SEAL_FILE).read_text(encoding="utf-8"))[0][0][1]
        (root / "holdout" / first).parent.mkdir(parents=True, exist_ok=True)
        (root / "holdout" / first).write_text("x", encoding="utf-8")
        (root / UNSEAL_FILE).write_text("{}", encoding="utf-8")
        errs, _ = check(root, results)
        if any("unexpected holdout path" in e for e in errs):
            failures.append(f"unsealed listed path: expected acceptance, got {errs[:3]}")
        (root / "holdout" / "notes.txt").write_text("x", encoding="utf-8")
        errs, _ = check(root, results)
        if not any("unexpected holdout path: holdout/notes.txt" in e for e in errs):
            failures.append(f"unsealed unlisted path: expected refusal, got {errs[:3]}")
        # a recorded mismatch with a deviation entry naming the current hash passes
        root, results = fresh(tmp)
        record(root, results, True)
        errs, compared = check(root, results)
        if errs or compared != 1:
            failures.append(f"run with deviation entry: expected pass with 1 compared, got {errs[:3]} ({compared})")
    for f in failures:
        print(f"self-test FAIL {f}")
    print(f"self-test: {refused} of {len(cases)} planted defects refused")
    return 1 if failures else 0


def run_repo() -> int:
    errs, compared = check(FIXTURES, RESULTS)
    for e in errs:
        print(f"error: {e}")
    if errs:
        print(f"fixture manifest: FAIL ({len(errs)} findings)")
        return 1
    m = json.loads((FIXTURES / MANIFEST).read_text(encoding="utf-8"))
    print(f"fixture manifest: OK ({len(m['files'])} files, set {m['set_sha256']}, {compared} recorded runs compared)")
    return 0


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--self-test", action="store_true")
    g.add_argument("--all", action="store_true")
    g.add_argument("--write-manifest", action="store_true")
    g.add_argument("--write-seeds", action="store_true")
    a = ap.parse_args(argv)
    if a.write_seeds:
        (FIXTURES / SEEDS_FILE).write_bytes(render_json(expected_seeds()))
        print(f"wrote {SEEDS_FILE}")
        return 0
    if a.write_manifest:
        (FIXTURES / MANIFEST).write_bytes(render_json(build_manifest(FIXTURES)))
        print(f"wrote {MANIFEST}")
        return 0
    if a.self_test:
        return self_test()
    if a.all:
        rc = self_test()
        if rc:
            print("fixture manifest: FAIL (self-test)")
            return rc
    return run_repo()


if __name__ == "__main__":
    sys.exit(main())
