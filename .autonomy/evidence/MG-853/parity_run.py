"""MG-853 (R6-277) parity run: each C++ check beside its Python original, on the current tree and on every planted
fixture. Run with `python -I` while the Python files still exist:
    python -I .autonomy/evidence/MG-853/parity_run.py <build dir with Release binaries> <work dir under the slot>
Writes .autonomy/evidence/MG-853/parity.md and tests/repo_check/parity/r6-277.json. Evidence script only (not a
product check); the Python originals are deleted afterwards.

Old: `python -I scripts/<file> ...` (online_offer_docs_check.py has no --root, so a copy runs inside each planted
tree). New: `mg_repo_check <subcommand> ...`, through the job driver tests/repo_check/drivers/r6-277-jobs.cmake when
programs must run (its real exit code is read from the driver's "exited with N" line). Planted trees are written once
and each side gets its own copy. Defect lines = every output line except summary/self-test lines; scratch paths are
scrubbed (`<SCRATCH>`, `<ROOT>`, `<SLOT>`) so no user path reaches the record.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

SLOT = Path(__file__).resolve().parents[3]
BIN = Path(sys.argv[1]).resolve()
WORK = Path(sys.argv[2]).resolve()
EXE = BIN / "mg_repo_check.exe"
MG = BIN / "midigenesis.exe"
DRIVER = SLOT / "tests/repo_check/drivers/r6-277-jobs.cmake"
CMAKE = shutil.which("cmake")
PY = [sys.executable, "-I"]

SUMMARY = re.compile(r"^(docs check: \d+ blocks|docs check selftest: |mgl grammar doc: (OK|FAILED)|mgl grammar doc selftest: |"
                     r"release docs: (OK|\d+ violation)|release docs selftest: all|online offer docs: (OK|FAILED)|"
                     r"[a-z-]+ self-test: (OK|\d+ of))")


def env():
    e = dict(os.environ)
    cache = (SLOT / "build/windows-msvc/CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
    m = re.search(r"^Qt6_DIR:PATH=(.*)$", cache, re.M)
    if m:
        qt = Path(m.group(1)).parents[2]
        e["PATH"] = str(qt / "bin") + os.pathsep + e.get("PATH", "")
        e["QT_PLUGIN_PATH"] = str(qt / "plugins")
    return e


ENV = env()


def run(cmd, cwd=None):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, encoding="utf-8", errors="replace",
                       timeout=1800, env=ENV, cwd=cwd)
    return r.returncode, r.stdout + r.stderr


def new(check, root, args, work):
    cmd = [CMAKE, f"-DMG_RC_EXE={EXE}", f"-DMG_RC_CHECK={check}", f"-DMG_RC_ROOT={root}", f"-DMG_RC_WORK={work}",
           f"-DMG_RC_ARGC={len(args)}"] + [f"-DMG_RC_ARG{i}={a}" for i, a in enumerate(args)] + ["-P", DRIVER]
    rc, out = run(cmd)
    m = re.search(r"mg_repo_check \S+ exited with (\d+)", out)
    real = int(m.group(1)) if m else rc
    # drop the driver's own CMake error banner (not program output)
    lines = [l for l in out.splitlines() if not re.match(r"^(CMake Error at |  mg_repo_check \S+ exited with |\s*$)", l)]
    return real, "\n".join(lines)


def scrub(out, *roots):
    out = re.sub(r"[A-Za-z]:[\\/][^\s:]*?[\\/](example_\d+\.mgl)", r"<SCRATCH>/\1", out)
    for root, label in roots:
        for form in (str(root).replace("\\", "\\\\"), str(root), Path(root).as_posix()):
            out = out.replace(form, label)
    for form in (str(SLOT), SLOT.as_posix()):
        out = out.replace(form, "<SLOT>")
    return out


def defects(out):
    return sorted(l for l in out.splitlines() if l.strip() and not SUMMARY.match(l))


def verdict(rc, out):
    d = defects(out)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}, d


def last_line(out):
    lines = [l for l in out.splitlines() if l.strip()]
    return lines[-1] if lines else "(no output)"


def copy_into(src_root, rels, dst):
    for rel in rels:
        (dst / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src_root / rel, dst / rel)


# ---------------------------------------------------------------------------------------------- online-offer-docs
ONLINE_FILES = [".specify/memory/constitution.md", "docs/guides/privacy-security.md", "docs/guides/provider-operations.md",
                "docs/guides/ai-composer.md", "docs/lab/engineering/release/offline-regression.md"]


def online_cases():
    plants = {}

    def tree(name, mutate):
        root = WORK / "online" / "plants" / name
        copy_into(SLOT, ONLINE_FILES, root)
        mutate(root)
        plants[name] = root

    def edit(root, rel, old, new_):
        p = root / rel
        s = p.read_text(encoding="utf-8")
        assert old in s, (rel, old)
        p.write_text(s.replace(old, new_), encoding="utf-8", newline="\n")

    tree("clean-copy", lambda r: None)
    tree("constitution_missing_version", lambda r: edit(r, ONLINE_FILES[0], "**Version**: 2.2.0", "**Version**: 2.1.0"))
    tree("privacy_missing_accept", lambda r: edit(r, ONLINE_FILES[1], "before you accept", "after you accept"))
    tree("provider_missing_switch_refused", lambda r: edit(r, ONLINE_FILES[2], "switch_refused", "switch_ignored"))
    tree("composer_missing_announced", lambda r: edit(r, ONLINE_FILES[3], "always announced", "shown"))
    tree("regression_missing_probe", lambda r: edit(r, ONLINE_FILES[4], "release.offline_pre_acceptance", "release.offline"))
    tree("outdated_claim_wrapped", lambda r: (r / ONLINE_FILES[3]).write_text(
        (r / ONLINE_FILES[3]).read_text(encoding="utf-8") + "\nOffline is the\n  default.\n", encoding="utf-8"))
    tree("outdated_claim_offline_only", lambda r: (r / ONLINE_FILES[1]).write_text(
        (r / ONLINE_FILES[1]).read_text(encoding="utf-8") + "\nThe studio is offline-only by default.\n", encoding="utf-8"))
    tree("missing_file", lambda r: (r / ONLINE_FILES[4]).unlink())
    cases = [("current-tree", run(PY + [SLOT / "scripts/online_offer_docs_check.py"]),
              run([EXE, "online-offer-docs", "--root", SLOT]))]
    for name, root in plants.items():
        o, n = WORK / "online" / "old" / name, WORK / "online" / "new" / name
        shutil.copytree(root, o)
        shutil.copytree(root, n)
        (o / "scripts").mkdir()
        shutil.copyfile(SLOT / "scripts/online_offer_docs_check.py", o / "scripts/online_offer_docs_check.py")
        orc, oout = run(PY + [o / "scripts/online_offer_docs_check.py"])
        nrc, nout = run([EXE, "online-offer-docs", "--root", n])
        cases.append((name, (orc, scrub(oout, (o, "<ROOT>"))), (nrc, scrub(nout, (n, "<ROOT>")))))
    return cases


# ---------------------------------------------------------------------------------------------- release-docs
PACKAGING = "docs/lab/engineering/release/packaging.md"
README = "README.md"
LEDGER = ".autonomy/ledger.json"
QT_CMAKE = "cmake/MidiGenesisQt.cmake"
HYPERV = "scripts/owner/hyperv-clean-vm.ps1"


def release_cases():
    files = [PACKAGING, README, LEDGER, QT_CMAKE, HYPERV, "cmake/owner/midi_device_check.cmake",
             "cmake/owner/gpu_console_check.cmake", "src/gui/CMakeLists.txt", "tests/CMakeLists.txt"]
    files += sorted(p.relative_to(SLOT).as_posix() for p in (SLOT / "tests").glob("*/CMakeLists.txt"))

    def edit(root, rel, old, new_, regex=False):
        p = root / rel
        s = p.read_text(encoding="utf-8")
        s2 = re.sub(old, new_, s, count=1, flags=re.M) if regex else s.replace(old, new_, 1)
        assert s2 != s, (rel, old)
        p.write_text(s2, encoding="utf-8")

    def replace_all(root, rel, pattern, repl):
        p = root / rel
        s = p.read_text(encoding="utf-8")
        s2 = re.sub(pattern, repl, s)
        assert s2 != s, (rel, pattern)
        p.write_text(s2, encoding="utf-8")

    def ledger_pass(root, fid):
        p = root / LEDGER
        d = json.loads(p.read_text(encoding="utf-8"))
        for f in d["features"]:
            if f["id"] == fid:
                f["real_validation"] = {"state": "pass", "scope": "fixture", "note": "fixture",
                                        "evidence": [{"kind": "clean-vm", "path": "x"}]}
        p.write_text(json.dumps(d), encoding="utf-8")

    muts = [
        ("module_missing", lambda r: edit(r, PACKAGING, r"^\|\s*`?Qt6::Sql`?\s*\|.*\n", "", True)),
        ("extra_module", lambda r: edit(r, PACKAGING, "| `Qt6::Core` |", "| `Qt6::Quick` | shipped | fixture |\n| `Qt6::Core` |")),
        ("wrong_group", lambda r: edit(r, PACKAGING, r"(`Qt6::OpenGL`\s*\|\s*)optional", r"\1shipped", True)),
        ("build_gains_module", lambda r: edit(r, QT_CMAKE, "set(MG_QT_COMPONENTS Core", "set(MG_QT_COMPONENTS Core Svg")),
        ("od1_without_issue", lambda r: edit(r, PACKAGING, "through an issue in the GitHub", "through a letter in the GitHub")),
        ("od4_not_hold", lambda r: edit(r, PACKAGING, r"(\*\*OD-4\*\*[^\n]*?)\bhold\b", r"\1go", True)),
        ("od5_missing", lambda r: edit(r, PACKAGING, "**OD-5**", "**OD-9**")),
        ("email", lambda r: edit(r, PACKAGING, "## Owner-only checks", "Contact: someone@example.org\n\n## Owner-only checks")),
        ("profile_path", lambda r: edit(r, README, "## License", "See C:\\Users\\someone\\x.\n\n## License")),
        ("owner_section_removed", lambda r: edit(r, PACKAGING, "## Owner-only checks", "## Owner checks")),
        ("owner_script_missing", lambda r: edit(r, PACKAGING, "cmake/owner/midi_device_check.cmake", "cmake/owner/none.cmake")),
        ("hyperv_row_gone", lambda r: edit(r, PACKAGING, HYPERV, "cmake/owner/gpu_console_check.cmake")),
        ("owner_row_passed", lambda r: edit(r, PACKAGING, r"(\|[^\n]*hyperv-clean-vm\.ps1[^\n]*\|\s*)owner-pending", r"\1passed", True)),
        ("clean_vm_claim", lambda r: edit(r, PACKAGING, "## Owner-only checks", "The ZIP was verified on a clean Windows VM.\n\n## Owner-only checks")),
        ("publication_claim", lambda r: edit(r, README, "## License", "Download the release from GitHub.\n\n## License")),
        ("readme_research_preview", lambda r: replace_all(r, README, r"(?i)research preview", "preview build")),
        ("readme_stale_planned", lambda r: edit(r, README, "## Quick start", "Studio 2.0 is planned.\n\n## Quick start")),
        ("readme_never_observed", lambda r: edit(r, README, "## Quick start", "DAW import: never observed.\n\n## Quick start")),
        ("readme_link_missing", lambda r: replace_all(r, README, r"\(docs/lab/engineering/release/packaging\.md", "(docs/lab/engineering/release/other.md")),
        ("allowed_clean_vm_claim_with_pass", lambda r: (edit(r, PACKAGING, "## Owner-only checks",
                                                              "The ZIP was verified on a clean Windows VM.\n\n## Owner-only checks"),
                                                         ledger_pass(r, "MG-123"))),
        ("missing_packaging", lambda r: (r / PACKAGING).unlink()),
    ]
    cases = [("current-tree", run(PY + [SLOT / "scripts/release_docs_check.py"]), run([EXE, "release-docs", "--root", SLOT])),
             ("self-test", run(PY + [SLOT / "scripts/release_docs_check.py", "--self-test"]),
              run([EXE, "release-docs", "--root", SLOT, "--self-test"]))]
    for name, mutate in [("clean-fixture", lambda r: None)] + muts:
        root = WORK / "release" / "plants" / name
        copy_into(SLOT, files, root)
        mutate(root)
        o, n = WORK / "release" / "old" / name, WORK / "release" / "new" / name
        shutil.copytree(root, o)
        shutil.copytree(root, n)
        orc, oout = run(PY + [SLOT / "scripts/release_docs_check.py", "--root", o])
        nrc, nout = run([EXE, "release-docs", "--root", n])
        cases.append((name, (orc, scrub(oout, (o, "<ROOT>"))), (nrc, scrub(nout, (n, "<ROOT>")))))
    return cases


# ---------------------------------------------------------------------------------------------- mgl-grammar-doc
LEXER = "src/mgl/lexer.cpp"
GDOC = "docs/mgl/grammar.md"


def grammar_cases():
    lex = (SLOT / LEXER).read_text(encoding="utf-8")
    doc = (SLOT / GDOC).read_text(encoding="utf-8")
    plants = [
        ("g1_undocumented_keyword", lex, re.sub(r"`LENGTH`", "length", doc)),
        ("g2_invented_row", lex, doc.replace("| `VOICING` |", "| `VOICING` |\n| `SWING` | invented |", 1)),
        ("g2_missing_row", lex.replace('"VOICING"}', '"VOICING", "ZEBRA"}', 1), doc + "\nThe `ZEBRA` keyword.\n"),
        ("g3_example_invalid", lex, doc.replace("```mgl\nMGL 1\n", "```mgl\nMGL 1\nTRACK {\n", 1)),
        ("g2_duplicate_row", lex, doc.replace("| `VOICING` |", "| `VOICING` | x |\n| `VOICING` |", 1)),
        ("no_keyword_list", lex.replace("kKeywords", "kWords"), doc),
    ]
    old = SLOT / "scripts/check_mgl_grammar_doc.py"
    cases = [("current-tree", run(PY + [old, "--midigenesis", MG]),
              new("mgl-grammar-doc", SLOT, ["--midigenesis", MG], WORK / "grammar" / "w-current")),
             ("current-tree-no-cli", run(PY + [old]), run([EXE, "mgl-grammar-doc", "--root", SLOT])),
             ("self-test", run(PY + [old, "--midigenesis", MG, "--self-test"]),
              new("mgl-grammar-doc", SLOT, ["--midigenesis", MG, "--self-test"], WORK / "grammar" / "w-self"))]
    for name, l, d in plants:
        o, n = WORK / "grammar" / "old" / name, WORK / "grammar" / "new" / name
        for t in (o, n):
            (t / LEXER).parent.mkdir(parents=True, exist_ok=True)
            (t / GDOC).parent.mkdir(parents=True, exist_ok=True)
            (t / LEXER).write_text(l, encoding="utf-8", newline="\n")
            (t / GDOC).write_text(d, encoding="utf-8", newline="\n")
        orc, oout = run(PY + [old, "--root", o, "--midigenesis", MG])
        nrc, nout = new("mgl-grammar-doc", n, ["--midigenesis", MG], WORK / "grammar" / ("w-" + name))
        cases.append((name, (orc, scrub(oout, (o, "<ROOT>"))), (nrc, scrub(nout, (n, "<ROOT>")))))
    return cases


# ---------------------------------------------------------------------------------------------- docs-check
def docs_cases():
    sys.path.insert(0, str(SLOT / "tests/scripts"))
    import test_docs_check as h  # the harness being folded (base revision); builds the planted trees

    old = SLOT / "scripts/docs_check.py"
    tools = ["--midigenesis", MG, "--mcp", BIN / "midigenesis_mcp.exe", "--metric-tool", BIN / "mg_core_tests.exe",
             "--program", "metric_tool", "--ws", BIN / "midigenesis_ws.exe"]
    cases = [("current-tree", run(PY + [old] + tools), new("docs-check", SLOT, tools, WORK / "docs" / "w-current")),
             ("self-test", run(PY + [SLOT / "tests/scripts/test_docs_check.py", MG]),
              new("docs-check", SLOT, ["--midigenesis", MG, "--self-test"], WORK / "docs" / "w-self"))]
    base = WORK / "docs" / "plants" / "clean"
    h.clean_tree(MG, base)
    term = h.removed_term()
    plants = [
        ("clean", "examples,counts,generated,models,links,samples", lambda r: None),
        ("drift", "examples", lambda r: h.edit(r, "README.md", "wrote a.mid bars=4", "wrote a.mid bars=5")),
        ("exit", "examples", lambda r: h.edit(r, "README.md", "[exit 3]", "[exit 0]")),
        ("foreign", "examples", lambda r: h.edit(r, "README.md", "$ midigenesis validate a.mid", "$ cmd /c echo hi")),
        ("count", "counts", lambda r: h.edit(r, "README.md", "-->", "-->1")),
        ("count_kind", "counts", lambda r: h.edit(r, "README.md", "count:strategies", "count:widgets")),
        ("generated", "generated", lambda r: h.append(r, "docs/mgl/coverage-matrix.md", "stale line\n")),
        ("model", "models", lambda r: h.append(r, "docs/guides/g.md", f"Use the {term} engine for melodies.\n")),
        ("link", "links", lambda r: h.append(r, "docs/guides/g.md", "[gone](nowhere.md)\n")),
        ("anchor", "links", lambda r: h.edit(r, "README.md", "#second-heading", "#third-heading")),
        ("sample_committed_differs", "samples", lambda r: h.make_sample(MG, r, committed_bytes=b"MThd-not-the-sample")),
        ("sample_manifest_hash", "samples", lambda r: h.make_sample(MG, r, sha="0" * 64)),
        # extra cases beyond the harness: command splitting, unsupplied tool, unknown section
        ("unclosed_quote", "examples", lambda r: h.edit(r, "README.md", "$ midigenesis validate a.mid", "$ midigenesis validate 'a.mid")),
        ("ws_not_supplied", "examples", lambda r: h.edit(r, "README.md", "$ midigenesis validate a.mid", "$ midigenesis_ws --help")),
        ("no_verify_command", "examples", lambda r: h.edit(r, "README.md", "```console mg-verify\n", "```console mg-verify\nhello\n```\n\n```console mg-verify\n")),
        ("all_sections_planted", "examples,counts,generated,models,links,samples",
         lambda r: (h.edit(r, "README.md", "wrote a.mid bars=4", "wrote a.mid bars=5"), h.append(r, "docs/guides/g.md", "[gone](nowhere.md)\n"))),
    ]
    for name, only, plant in plants:
        root = WORK / "docs" / "plants" / name
        if name != "clean":
            shutil.copytree(base, root)
        plant(root)
        o, n = WORK / "docs" / "old" / name, WORK / "docs" / "new" / name
        shutil.copytree(root, o)
        shutil.copytree(root, n)
        orc, oout = run(PY + [old, "--midigenesis", MG, "--root", o, "--only", only])
        nrc, nout = new("docs-check", n, ["--midigenesis", MG, "--root", n, "--only", only], WORK / "docs" / ("w-" + name))
        cases.append((name, (orc, scrub(oout, (o, "<ROOT>"))), (nrc, scrub(nout, (n, "<ROOT>")))))
    # usage errors
    cases.append(("missing_tool", run(PY + [old, "--midigenesis", WORK / "no-such.exe", "--root", base, "--only", "examples"]),
                  new("docs-check", base, ["--midigenesis", WORK / "no-such.exe", "--only", "examples"], WORK / "docs" / "w-missing")))
    cases.append(("unknown_section", run(PY + [old, "--midigenesis", MG, "--root", base, "--only", "examples,bogus"]),
                  new("docs-check", base, ["--midigenesis", MG, "--only", "examples,bogus"], WORK / "docs" / "w-unknown")))
    # --write-samples on copies of the committed samples: both sides write the same bytes as committed (SC-003)
    wo, wn = WORK / "docs" / "write-old", WORK / "docs" / "write-new"
    for t in (wo, wn):
        shutil.copytree(SLOT / "docs/samples", t / "docs/samples")
    orc, oout = run(PY + [old, "--midigenesis", MG, "--root", wo, "--write-samples"])
    nrc, nout = new("docs-check", wn, ["--midigenesis", MG, "--write-samples"], WORK / "docs" / "w-write")
    same = []
    for p in sorted((SLOT / "docs/samples").iterdir()):
        a, b, c = (wo / "docs/samples" / p.name).read_bytes(), (wn / "docs/samples" / p.name).read_bytes(), p.read_bytes()
        norm = (lambda x: x.replace(b"\r\n", b"\n")) if p.suffix == ".json" else (lambda x: x)
        same.append(f"{p.name}: old==new {a == b}, new==committed {norm(b) == norm(c)}")
    oout += "\n" + "\n".join("WRITE " + s for s in same)
    nout += "\n" + "\n".join("WRITE " + s.replace("old==new", "old==new") for s in same)
    cases.append(("write-samples", (orc, scrub(oout, (wo, "<ROOT>"))), (nrc, scrub(nout, (wn, "<ROOT>")))))
    return cases, same


def main():
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    head = subprocess.run(["git", "-C", str(SLOT), "rev-parse", "--short=12", "HEAD"], capture_output=True, text=True).stdout.strip()
    docs, write_same = docs_cases()
    groups = [
        ("docs-check", ["docs.check", "docs.check_negative"], ["scripts/docs_check.py", "tests/scripts/test_docs_check.py"], docs),
        ("mgl-grammar-doc", ["docs.mgl_grammar_complete", "docs.mgl_grammar_complete_negative"],
         ["scripts/check_mgl_grammar_doc.py"], grammar_cases()),
        ("release-docs", ["governance.release_docs", "governance.release_docs_negative"], ["scripts/release_docs_check.py"],
         release_cases()),
        ("online-offer-docs", ["docs.online_offer_policy"], ["scripts/online_offer_docs_check.py"], online_cases()),
    ]
    md = ["# MG-853 (R6-277) parity record", "",
          f"Base revision of the old files: `{head}`. Run by `.autonomy/evidence/MG-853/parity_run.py` before the replaced"
          " files were deleted. Old: `python -I scripts/<file> ...`; new: `mg_repo_check <subcommand> ...` (through the job"
          " driver `tests/repo_check/drivers/r6-277-jobs.cmake` when programs run; its real exit code is taken from the"
          " driver). Defect lines = every output line except the summary and self-test lines, compared sorted; planted"
          " roots are shown as `<ROOT>`, the slot as `<SLOT>`, G3 example files as `<SCRATCH>/example_N.mgl`.", "",
          "Planted cases: docs-check, the trees of the folded harness tests/scripts/test_docs_check.py (built with its own"
          " functions) plus extra cases; mgl-grammar-doc, the four self-test plants plus a duplicate row and a missing"
          " keyword list; release-docs, the 21 self-test cases as trees; online-offer-docs, one missing statement per file,"
          " two outdated claims and a missing file. The FOREIGN plant of the C++ self-test runs `git --version` instead of"
          " the harness's shell command (both are foreign programs; the harness tree with the shell command is the parity"
          " case `foreign`).", ""]
    record = {"batch": "R6-277", "mg": "MG-853",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines (every output line except summary and self-test lines); full lines in .autonomy/evidence/MG-853/parity.md",
              "checks": []}
    all_equal = True
    summary_rows, detail = [], []
    for sub, tests, replaces, cases in groups:
        entry = {"check": sub, "tests": tests, "replaces": replaces, "cases": []}
        md.extend([f"## {sub} (replaces {', '.join(replaces)})", "",
                   "| Case | Old exit | New exit | Old defects | New defects | Equal |", "|---|---|---|---|---|---|"])
        n_eq = 0
        for name, (orc, oout), (nrc, nout) in cases:
            oout, nout = scrub(oout), scrub(nout)
            ov, od = verdict(orc, oout)
            nv, nd = verdict(nrc, nout)
            eq = ov == nv
            n_eq += eq
            all_equal = all_equal and eq
            entry["cases"].append({"case": name, "old": ov, "new": nv})
            md.append(f"| {name} | {orc} | {nrc} | {len(od)} | {len(nd)} | {'yes' if eq else 'NO'} |")
            detail += [f"### {sub} / {name}", "", "Old defect lines:", "```text", *(od or ["(none)"]), "```"]
            if not eq:
                detail += ["New defect lines:", "```text", *(nd or ["(none)"]), "```"]
            else:
                detail += ["New defect lines: identical."]
            detail += [f"Old last line: `{last_line(oout)}`  ", f"New last line: `{last_line(nout)}`", ""]
        md.append("")
        summary_rows.append(f"- {sub}: {n_eq}/{len(cases)} cases with equal verdicts")
        record["checks"].append(entry)
    md.extend(["## Summary", ""] + summary_rows + ["", "--write-samples on copies of docs/samples:", ""] +
              [f"- {s}" for s in write_same] + ["", f"Overall: {'every case agrees' if all_equal else 'DIFFERENCES FOUND'}.", ""])
    md.extend(["## Defect lines per case", ""] + detail)
    text = "\n".join(md) + "\n"
    assert "Users" not in text.replace("C:\\Users\\someone", ""), "user path leaked into the parity record"
    (SLOT / ".autonomy/evidence/MG-853/parity.md").write_text(text, encoding="utf-8", newline="\n")
    (SLOT / "tests/repo_check/parity/r6-277.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8", newline="\n")
    print("parity:", "OK" if all_equal else "DIFFERENCES")
    print("\n".join(summary_rows))
    return 0 if all_equal else 1


if __name__ == "__main__":
    sys.exit(main())
