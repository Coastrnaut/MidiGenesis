"""User-guide facts against recorded evidence and code (RP-178 bug audit F8-02, F8-03).

Usage: python -I scripts/guide_audit_facts_check.py [--root DIR] [--self-test]

Checks, offline and build-independent (standard library only):
  F8-02  docs/guides/song-and-album.md, section "## Budget": cites the recorded real song run
         (.autonomy/evidence/MG-642/real-song/summary.json, which must exist), and the per-song figure on the
         "one song" line is at least the recorded campaign_totals.claude.known_cost_usd; the guide no longer says
         that no real run has been recorded.
  F8-03  docs/guides/troubleshooting.md: no outdated "cannot recover" text; links
         workspace-format.md#after-a-crash (the heading must exist there), cites test_studio_recovery (the test
         source must exist), and every recovery prompt it quotes is a string in src/gui/mainwindow.cpp.

Output: one `<ID> <file> <detail>` line per defect, then `guide audit facts: C checks, D defects`.
--self-test applies one mutation per defect class to in-memory copies and prints
`guide audit facts selftest: all N defects detected` when every mutation is caught.
Exit 0 clean, 1 defects.
"""
import argparse
import json
import re
import sys
from pathlib import Path

SONG_GUIDE = "docs/guides/song-and-album.md"
TROUBLE = "docs/guides/troubleshooting.md"
WS_FORMAT = "docs/guides/workspace-format.md"
MAINWINDOW = "src/gui/mainwindow.cpp"
RUN_RECORD = ".autonomy/evidence/MG-642/real-song/summary.json"
RECOVERY_TEST = "tests/gui/test_studio_recovery.cpp"
STALE_RUN = ("No real full-song run has been recorded", "no real run is recorded yet", "no real\n  run is recorded yet")
STALE_RECOVERY = ("does not offer the *Recover* prompt", "cannot load it yet")
# Prompt texts the troubleshooting page quotes; each must be a literal in the studio code.
PROMPTS = ("Recover song", "A recovery journal was found. Restore the last autosaved state?")
USD_RE = re.compile(r"(\d+(?:\.\d+)?) USD")


def section(text: str, heading: str) -> str:
    m = re.search(rf"^## {re.escape(heading)}\b.*$", text, re.M)
    if not m:
        return ""
    nxt = re.search(r"^## ", text[m.end():], re.M)
    return text[m.end(): m.end() + nxt.start()] if nxt else text[m.end():]


def anchors(text: str) -> set:
    out = set()
    for h in re.findall(r"^#+ +(.+?)\s*$", text, re.M):
        out.add(re.sub(r"[^a-z0-9 -]", "", h.lower()).replace(" ", "-"))
    return out


def check(files: dict, record) -> tuple:
    """files: relative path -> text (or None when missing). Returns (checks, defects)."""
    defects, checks = [], 0

    def need(cond, fid, path, detail):
        nonlocal checks
        checks += 1
        if not cond:
            defects.append(f"{fid} {path} {detail}")

    song = files.get(SONG_GUIDE) or ""
    budget = section(song, "Budget")
    need(bool(budget), "F8-02", SONG_GUIDE, "no '## Budget' section")
    need(RUN_RECORD in budget, "F8-02", SONG_GUIDE, f"Budget section does not cite {RUN_RECORD}")
    need(record is not None, "F8-02", RUN_RECORD, "recorded real song run missing or unreadable")
    recorded = None
    if record is not None:
        try:
            recorded = float(record["campaign_totals"]["claude"]["known_cost_usd"])
        except (KeyError, TypeError, ValueError):
            need(False, "F8-02", RUN_RECORD, "campaign_totals.claude.known_cost_usd missing")
    lines = [ln for ln in budget.splitlines() if ln.lstrip().startswith("- one song")]
    need(bool(lines), "F8-02", SONG_GUIDE, "Budget section has no '- one song' line")
    if lines and recorded is not None:
        figures = [float(x) for x in USD_RE.findall(lines[0])]
        need(bool(figures) and max(figures) >= recorded, "F8-02", SONG_GUIDE,
             f"per-song figure {max(figures) if figures else 'none'} USD is below the recorded {recorded} USD")
    for stale in STALE_RUN:
        need(stale not in song, "F8-02", SONG_GUIDE, f"outdated statement: {stale!r}")

    trouble = files.get(TROUBLE) or ""
    need(bool(trouble), "F8-03", TROUBLE, "missing")
    for stale in STALE_RECOVERY:
        need(stale not in trouble, "F8-03", TROUBLE, f"outdated statement: {stale!r}")
    need("workspace-format.md#after-a-crash" in trouble, "F8-03", TROUBLE, "no link to workspace-format.md#after-a-crash")
    need("after-a-crash" in anchors(files.get(WS_FORMAT) or ""), "F8-03", WS_FORMAT, "no 'After a crash' heading")
    need("test_studio_recovery" in trouble, "F8-03", TROUBLE, "does not cite test_studio_recovery")
    need(files.get(RECOVERY_TEST) is not None, "F8-03", RECOVERY_TEST, "cited test source missing")
    code = files.get(MAINWINDOW) or ""
    flat = " ".join(trouble.split())  # quoted prompts may wrap across lines
    for prompt in PROMPTS:
        if prompt in flat:
            need(prompt in code, "F8-03", TROUBLE, f"quoted prompt {prompt!r} is not in {MAINWINDOW}")
        else:
            need(False, "F8-03", TROUBLE, f"does not name the studio prompt {prompt!r}")
    return checks, defects


def load(root: Path):
    files = {}
    for rel in (SONG_GUIDE, TROUBLE, WS_FORMAT, MAINWINDOW, RECOVERY_TEST):
        p = root / rel
        files[rel] = p.read_text(encoding="utf-8") if p.is_file() else None
    try:
        record = json.loads((root / RUN_RECORD).read_text(encoding="utf-8"))
    except (OSError, ValueError):
        record = None
    return files, record


def self_test(files: dict, record) -> int:
    def sub(rel, old, new):
        def f(fs, rec):
            fs = dict(fs)
            fs[rel] = (fs[rel] or "").replace(old, new)
            return fs, rec
        return f

    def drop(rel):
        def f(fs, rec):
            fs = dict(fs)
            fs[rel] = None
            return fs, rec
        return f

    def cheaper(fs, rec):
        rec = json.loads(json.dumps(rec))
        rec["campaign_totals"]["claude"]["known_cost_usd"] = 1000.0
        return fs, rec

    mutations = [
        ("uncited run record", sub(SONG_GUIDE, RUN_RECORD, "the run record")),
        ("old per-song estimate", lambda fs, rec: (dict(fs, **{SONG_GUIDE: re.sub(
            r"(?m)^- one song.*$", "- one song: about 4 to 7 Claude calls (about 0.10 to 0.25 USD);", fs[SONG_GUIDE])}), rec)),
        ("recorded cost above the guide figure", cheaper),
        ("missing run record", lambda fs, rec: (fs, None)),
        ("no real run sentence", sub(SONG_GUIDE, "## Budget\n", "## Budget\n\nNo real full-song run has been recorded yet.\n")),
        ("no Budget section", sub(SONG_GUIDE, "## Budget\n", "## Spending\n")),
        ("cannot recover text", sub(TROUBLE, "## After a crash\n",
                                    "## After a crash\n\nThe studio does not offer the *Recover* prompt at startup.\n")),
        ("missing workspace recovery link", sub(TROUBLE, "workspace-format.md#after-a-crash", "workspace-format.md")),
        ("missing After a crash heading", sub(WS_FORMAT, "## After a crash", "## Crashes")),
        ("uncited recovery test", sub(TROUBLE, "test_studio_recovery", "a test")),
        ("missing recovery test source", drop(RECOVERY_TEST)),
        ("prompt not in code", sub(MAINWINDOW, "Recover song", "Restore song")),
    ]
    _, base = check(files, record)
    if base:
        for d in base:
            print(d)
        print("guide audit facts selftest: the live documents have defects; fix them first")
        return 1
    missed = []
    for name, mutate in mutations:
        fs, rec = mutate(files, record)
        _, defects = check(fs, rec)
        if not defects:
            missed.append(name)
            print(f"MISSED {name}")
    if missed:
        print(f"guide audit facts selftest: {len(missed)} of {len(mutations)} defects missed")
        return 1
    print(f"guide audit facts selftest: all {len(mutations)} defects detected")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=str(Path(__file__).resolve().parent.parent))
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    files, record = load(Path(a.root))
    if a.self_test:
        return self_test(files, record)
    checks, defects = check(files, record)
    for d in defects:
        print(d)
    print(f"guide audit facts: {checks} checks, {len(defects)} defects")
    return 0 if not defects else 1


if __name__ == "__main__":
    sys.exit(main())
