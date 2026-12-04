#!/usr/bin/env python3
"""MG-836 (R6-260) parity driver (evidence only; run with `python -I` before the Python checks are deleted).

Runs each old Python check and its mg_repo_check subcommand on the current tree (the subcommand with the git file
list, as the CTest driver passes it) and on every planted case of the old negative harnesses
(tests/scripts/test_scope_check.py, tests/scripts/test_edit_paths_check.py; artwork_check.py had none, so the
planted cases of the new artwork self-test are used). Writes parity.md (exit codes and defect lines) beside this
file and tests/repo_check/parity/r6-260.json (exit codes, defect counts, the first 16 hex digits of the sha256 of the sorted defect lines).

  python -I parity_run.py <repo root> <mg_repo_check executable>
"""
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(sys.argv[1]).resolve()
EXE = Path(sys.argv[2]).resolve()
HERE = Path(__file__).resolve().parent
TERMS = (ROOT / "tools/repo_check/data/removed-model-terms.txt").read_text(encoding="utf-8")


def defects(out, prefixes):
    return sorted(l for l in out.splitlines() if l.startswith(prefixes))


def run(argv, cwd=None):
    r = subprocess.run(argv, capture_output=True, text=True, encoding="utf-8", errors="replace", cwd=cwd, timeout=600)
    return r.returncode, r.stdout + r.stderr


def write(root, rel, text):
    p = root / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text, encoding="utf-8")


# ---- planted cases: (name, plant(root)) ----
def scope_base(root):
    for d in ("src", "include/midigenesis", "scripts", "docs/guides", "docs/lab/engineering/rounds/archive", "specs/001-x", ".autonomy"):
        (root / d).mkdir(parents=True, exist_ok=True)
    write(root, "src/ok.cpp", "int composeSong();\n")
    write(root, "tools/repo_check/data/removed-model-terms.txt", TERMS)  # read by the new check; not scanned by either


def scope_case(rel, text):
    def plant(root):
        scope_base(root)
        write(root, rel, text)
    return plant


def scope_allowed(root):
    scope_base(root)
    write(root, "specs/001-x/spec.md", "Text2midi history\n")
    write(root, "docs/lab/engineering/rounds/archive/old.json", '{"name": "MIDI-LLM"}\n')
    write(root, ".autonomy/log.txt", "anticipatory\n")
    write(root, "scripts/ledger.py", 'LABEL = "real Text2midi inference"\n')


SCOPE_CASES = [
    ("clean_tree_passes", scope_base),
    ("model_name_in_source", scope_case("src/x.cpp", "// uses Text2midi here\n")),
    ("adapter_class_in_header", scope_case("include/midigenesis/y.h", "class NeuralAdapter;\n")),
    ("tokenizer_call", scope_case("src/z.cpp", "mg::ai::TokenizerConfig cfg; auto back = detokenize(t, cfg);\n")),
    ("json_data_entry", scope_case("tests/fixtures/extra.json", '{"name": "Magenta RealTime"}\n')),
    ("user_docs", scope_case("docs/guides/g.md", "Try MIDI-GPT for infill.\n")),
    ("excluded_and_allowlisted_paths_pass", scope_allowed),
    ("tokenize_prefix_not_a_false_positive", scope_case("src/lexer.cpp", "std::vector<Token> tokenize(std::string_view src);\n")),
]

SERVICE = '''std::string_view changeKindName(ChangeKind k) {
    switch (k) {
        case ChangeKind::ManualEdit: return "manual_edit";
        case ChangeKind::Undo: return "undo";
    }
    return "manual_edit";
}
'''
INVENTORY = """# Edit paths

| Kind | Edit path | Entry file | Entry symbol | Service operation | Actor |
|---|---|---|---|---|---|
| manual_edit | Studio note edit | src/workspace/document_bridge.cpp | DocumentBridge::edit | commit | user |
| undo | Studio undo | src/workspace/document_bridge.cpp | DocumentBridge::undo | restore | user |
"""
INV = "docs/lab/engineering/rounds/round3/architecture/edit-paths.md"


def edit_case(service=SERVICE, inventory=INVENTORY, bridge="Result<X> DocumentBridge::edit() {}\nResult<X> DocumentBridge::undo() {}\n"):
    def plant(root):
        write(root, "src/workspace/service.cpp", service)
        write(root, "src/workspace/document_bridge.cpp", bridge)
        write(root, INV, inventory)
    return plant


EDIT_CASES = [
    ("clean_tree_passes", edit_case()),
    ("missing_file", edit_case(inventory=INVENTORY + "| manual_edit | Gone | src/gui/gone.cpp | gone | commit | user |\n")),
    ("missing_symbol", edit_case(bridge="Result<X> DocumentBridge::edit() {}\n")),
    ("unknown_operation", edit_case(inventory=INVENTORY.replace("| restore |", "| rewrite |"))),
    ("uncovered_change_kind", edit_case(service=SERVICE.replace('case ChangeKind::Undo: return "undo";',
                                                               'case ChangeKind::Undo: return "undo";\n        case ChangeKind::Merge: return "merge";'))),
]

ICON_DIR = "docs/lab/engineering/rounds/round3/design/icons"
TOKENS = "docs/lab/engineering/rounds/round3/design/tokens.json"
GOOD = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><title>Play (MidiGenesis original icon, MG-312)'
        '</title><path d="M4 3l9 5-9 5z" fill="currentColor" stroke="none"/></svg>\n')


def art_case(change=None):
    def plant(root):
        write(root, TOKENS, '{"icons": {"play": {"file": "play.svg"}}}\n')
        write(root, f"{ICON_DIR}/play.svg", GOOD)
        write(root, "src/gui/view.cpp", "int view();\n")
        write(root, "include/midigenesis/view.h", "int view();\n")
        if change:
            change(root)
    return plant


ART_CASES = [
    ("clean_tree_passes", art_case()),
    ("image_under_src", art_case(lambda r: write(r, "src/gui/logo.PNG", "x"))),
    ("extra_icon", art_case(lambda r: write(r, f"{ICON_DIR}/stray.svg", GOOD))),
    ("missing_icon", art_case(lambda r: write(r, TOKENS, '{"icons": {"play": {"file": "play.svg"}, "stop": {"file": "stop.svg"}}}\n'))),
    ("foreign_paint", art_case(lambda r: write(r, f"{ICON_DIR}/play.svg", GOOD.replace('fill="currentColor"', 'fill="#ff0000"')))),
    ("wrong_grid", art_case(lambda r: write(r, f"{ICON_DIR}/play.svg", GOOD.replace("0 0 16 16", "0 0 24 24")))),
    ("missing_title", art_case(lambda r: write(r, f"{ICON_DIR}/play.svg", GOOD.replace("(MidiGenesis original icon, MG-312)", "(icon)")))),
    ("embedded_link", art_case(lambda r: write(r, f"{ICON_DIR}/play.svg", GOOD.replace("<path", '<use href="#x"/><path')))),
]

CHECKS = [
    ("active-scope", "scripts/scope_check.py", ("SCOPE ",), ["governance.active_scope", "governance.active_scope_negative"],
     ["scripts/scope_check.py", "tests/scripts/test_scope_check.py"], SCOPE_CASES),
    ("edit-paths", "scripts/edit_paths_check.py", ("ERROR ",), ["governance.edit_paths", "governance.edit_paths_negative"],
     ["scripts/edit_paths_check.py", "tests/scripts/test_edit_paths_check.py"], EDIT_CASES),
    ("artwork", "scripts/artwork_check.py", ("ERROR ",), ["docs.artwork"], ["scripts/artwork_check.py"], ART_CASES),
]


def verdict(rc, out, prefixes):
    d = defects(out, prefixes)
    return {"exit": rc, "defects": len(d), "defects_digest": hashlib.sha256("\n".join(d).encode("utf-8")).hexdigest()[:16]}, d


def main():
    tmp = Path(tempfile.mkdtemp(prefix="mg836_parity_"))
    md = ["# MG-836 (R6-260) parity record", "",
          f"Old: the Python check (`python -I scripts/<file> [--root DIR]`). New: `mg_repo_check <subcommand> --root DIR`"
          f" (current tree: plus `--files` with `git ls-files -z --cached --others --exclude-standard`, as the CTest driver"
          f" does). Executable: `{EXE.name}`. Defect lines are compared sorted.", ""]
    record = {"batch": "R6-260", "mg": "MG-836",
              "note": "exit codes, defect counts and the first 16 hex digits of the sha256 of the sorted defect lines; full lines in .autonomy/evidence/MG-836/parity.md",
              "checks": []}
    all_equal = True
    try:
        listing = tmp / "files.list"
        r = subprocess.run(["git", "-C", str(ROOT), "-c", "core.quotepath=off", "ls-files", "-z", "--cached", "--others",
                            "--exclude-standard"], capture_output=True)
        listing.write_bytes(r.stdout)
        for sub, script, prefixes, tests, replaces, cases in CHECKS:
            entry = {"check": sub, "tests": tests, "replaces": replaces, "cases": []}
            md += [f"## {sub} (replaces {script})", "", "| Case | Old exit | New exit | Old defects | New defects | Equal |",
                   "|---|---|---|---|---|---|"]
            detail = []
            runs = [("current-tree", None)] + list(cases)
            for name, plant in runs:
                if plant is None:
                    old_rc, old_out = run([sys.executable, "-I", str(ROOT / script)], cwd=ROOT)
                    new_rc, new_out = run([str(EXE), sub, "--root", str(ROOT), "--files", str(listing)])
                else:
                    root = tmp / f"{sub}-{name}"
                    root.mkdir(parents=True)
                    plant(root)
                    old_rc, old_out = run([sys.executable, "-I", str(ROOT / script), "--root", str(root)])
                    new_rc, new_out = run([str(EXE), sub, "--root", str(root)])
                old_v, old_d = verdict(old_rc, old_out, prefixes)
                new_v, new_d = verdict(new_rc, new_out, prefixes)
                equal = old_v == new_v and old_d == new_d
                all_equal &= equal
                entry["cases"].append({"case": name, "old": old_v, "new": new_v})
                md.append(f"| {name} | {old_rc} | {new_rc} | {len(old_d)} | {len(new_d)} | {'yes' if equal else 'NO'} |")
                last_old = [l for l in old_out.splitlines() if l.strip()][-1:] or [""]
                last_new = [l for l in new_out.splitlines() if l.strip()][-1:] or [""]
                detail += [f"### {sub} / {name}", "", "Old defect lines:", "```text", *old_d, "```", "New defect lines:",
                           "```text", *new_d, "```", f"Old last line: `{last_old[0]}`  ", f"New last line: `{last_new[0]}`", ""]
            md += [""] + detail
            record["checks"].append(entry)
        record["checks"].append({"check": "batch-parity", "tests": ["governance.r6_repo_check_batch_parity"], "replaces": [], "cases": []})
        record["checks"].append({"check": "self-test", "tests": ["governance.r6_repo_check_helpers"], "replaces": [], "cases": []})
        md += ["## Result", "", f"All cases equal: {'yes' if all_equal else 'NO'}", ""]
        (HERE / "parity.md").write_text("\n".join(md), encoding="utf-8")
        out = ROOT / "tests/repo_check/parity/r6-260.json"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print(f"parity: {'all equal' if all_equal else 'DIFFERENCES'}")
    return 0 if all_equal else 1


if __name__ == "__main__":
    sys.exit(main())
