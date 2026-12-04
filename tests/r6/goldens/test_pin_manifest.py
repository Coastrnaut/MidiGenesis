"""governance.r6_pin_manifest (MG-651, spec User Story 4 and User Story 6 scenario 3).

  1. the checked-in tree passes `update_goldens.py --check-pins` (every SHA-256 literal under tests/ and include/ is
     classified, counts agree, determinism values present, behaviour entries name a registered property check);
  2. a determinism value replaced in place fails, naming the file and the value (planted copy of the real regression
     library entries, and a planted tree);
  3. a new version (library_v2 with a reason; a corpus-style pin that keeps its previous value and a reason) passes
     after `update_goldens.py --class pins`, which itself refuses an in-place change;
  4. a literal in an unlisted file and a behaviour entry without a property check fail, naming the file;
  5. the paper-critical determinism pins are classified `determinism`.
Usage: python -I test_pin_manifest.py [--cmake <ignored>]
"""
import argparse
import json
import shutil
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import goldens_common as g  # noqa: E402

NAME = "governance.r6_pin_manifest"
SCRIPT = g.ROOT / "scripts" / "update_goldens.py"
MANIFEST = "tests/fixtures/pins-manifest.json"
PAPER = ["tests/fixtures/regression/library_v1.txt", "tests/fixtures/regression/library_v2.txt",
         "tests/fixtures/regression/library_v3.txt", "tests/fixtures/mgl/corpus/corpus.json",
         "tests/fixtures/mgl/compile/oracle.json", "tests/fixtures/round5/pre-repair/pre_repair.json"]
H = ["%064x" % (0x1234 * (i + 1)) for i in range(6)]


def check_pins(root):
    return g.run([sys.executable, "-I", SCRIPT, "--check-pins", "--root", root])


def write(root, rel, text):
    p = Path(root) / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text, encoding="utf-8")


def planted_tree(root):
    write(root, "tests/CMakeLists.txt", "add_test(NAME core.planted_property COMMAND x)\n")
    write(root, "tests/fixtures/regression/library_v1.txt",
          f"# mg.regression pins version=1\n# reason: planted\nvalue={H[0]}\nvalue={H[1]}\n")
    write(root, "tests/fixtures/corpus.json",
          json.dumps({"entries": [{"midi_sha256": H[2]}]}, indent=1) + "\n")
    write(root, "tests/core/behaviour_check.cpp", f'const char* kPin = "{H[3]}";\n')
    write(root, "include/x.h", f'// input literal {H[4]}\n')
    manifest = {"schema": "mg.pins.manifest/1", "roots": ["tests", "include"], "rules": [
        {"glob": "tests/fixtures/regression/library_v*.txt", "class": "determinism", "why": "planted library"},
        {"glob": "tests/fixtures/corpus.json", "class": "determinism", "why": "planted corpus"}], "files": [
        {"path": "include/x.h", "class": "input", "count": 1, "why": "planted input"},
        {"path": "tests/core/behaviour_check.cpp", "class": "behaviour", "count": 1, "why": "planted behaviour",
         "property_check": {"test": "core.planted_property", "what": "planted property"}},
        {"path": "tests/fixtures/corpus.json", "class": "determinism", "count": 1, "values": [H[2]],
         "why": "planted corpus"},
        {"path": "tests/fixtures/regression/library_v1.txt", "class": "determinism", "count": 2,
         "values": sorted([H[0], H[1]]), "why": "planted library"}]}
    write(root, MANIFEST, json.dumps(manifest, indent=2) + "\n")
    return manifest


def body():
    # 1. real tree
    rc, out, err = check_pins(g.ROOT)
    g.check(rc == 0 and "pins: OK" in out, f"the checked-in manifest must pass: {rc}\n{out}{err}")
    real = json.loads((g.ROOT / MANIFEST).read_text(encoding="utf-8"))
    classes = {e["path"]: e["class"] for e in real["files"]}
    # 5. paper-critical pins are determinism
    for rel in PAPER:
        g.check(classes.get(rel) == "determinism", f"{rel} must be listed as determinism, got {classes.get(rel)}")
    tmp = g.tempdir("mg651_pins_")
    try:
        # 2a. real regression library entries: an in-place change of a real determinism value fails
        sub = tmp / "real"
        for rel in PAPER[:3]:
            (sub / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(g.ROOT / rel, sub / rel)
        write(sub, "tests/CMakeLists.txt", "# planted\n")
        m = dict(real)
        m["files"] = [e for e in real["files"] if e["path"] in PAPER[:3]]
        write(sub, MANIFEST, json.dumps(m, indent=2) + "\n")
        rc, out, _ = check_pins(sub)
        g.check(rc == 0, f"a copy of the real regression library entries must pass: {out}")
        v3 = sub / PAPER[2]
        text = v3.read_text(encoding="utf-8")
        victim = m["files"][2]["values"][0]
        v3.write_text(text.replace(victim, "f" * 64, 1), encoding="utf-8")
        rc, out, _ = check_pins(sub)
        g.check(rc == 1 and PAPER[2] in out and victim in out and "changed in place" in out,
                f"an in-place change of a real determinism pin must fail naming file and value: {out}")

        # planted tree
        root = tmp / "planted"
        planted_tree(root)
        rc, out, _ = check_pins(root)
        g.check(rc == 0, f"the planted baseline must pass: {out}")
        # 2b. in-place change in the planted library
        lib = root / "tests/fixtures/regression/library_v1.txt"
        good = lib.read_text(encoding="utf-8")
        lib.write_text(good.replace(H[1], H[5]), encoding="utf-8")
        rc, out, _ = check_pins(root)
        g.check(rc == 1 and "library_v1.txt" in out and H[1] in out, f"planted in-place change must fail: {out}")
        lib.write_text(good, encoding="utf-8")
        # 4a. unlisted file
        write(root, "tests/fixtures/stray.json", f'{{"sha256": "{H[5]}"}}\n')
        rc, out, _ = check_pins(root)
        g.check(rc == 1 and "tests/fixtures/stray.json: unlisted" in out, f"an unlisted literal must fail: {out}")
        (root / "tests/fixtures/stray.json").unlink()
        # 4b. behaviour without a property check, and with an unregistered test
        mpath = root / MANIFEST
        base_manifest = mpath.read_text(encoding="utf-8")
        mm = json.loads(base_manifest)
        del mm["files"][1]["property_check"]
        mpath.write_text(json.dumps(mm), encoding="utf-8")
        rc, out, _ = check_pins(root)
        g.check(rc == 1 and "behaviour_check.cpp: behaviour without property check" in out,
                f"behaviour without a property check must fail: {out}")
        mm["files"][1]["property_check"] = {"test": "core.no_such_test", "what": "x"}
        mpath.write_text(json.dumps(mm), encoding="utf-8")
        rc, out, _ = check_pins(root)
        g.check(rc == 1 and "not registered" in out, f"an unregistered property check test must fail: {out}")
        mpath.write_text(base_manifest, encoding="utf-8")
        # count drift: enforced for input and determinism entries, informational for behaviour entries
        write(root, "include/x.h", f'// input literal {H[4]}\n// another {H[5]}\n')
        rc, out, _ = check_pins(root)
        g.check(rc == 1 and "include/x.h: count 1 != 2" in out, f"an input count drift must fail: {out}")
        write(root, "include/x.h", f'// input literal {H[4]}\n')
        write(root, "tests/core/behaviour_check.cpp", f'const char* kPin = "{H[3]}";\nconst char* k2 = "{H[4]}";\n')
        rc, out, _ = check_pins(root)
        g.check(rc == 0, f"a behaviour count change (e.g. a tool added) needs no manifest edit: {out}")
        write(root, "tests/core/behaviour_check.cpp", f'const char* kPin = "{H[3]}";\n')

        # 3. new versions pass after regeneration through the front end (git repo, pins class needs no binaries)
        g.init_repo(root)
        g.commit_all(root, "planted base")
        write(root, "tests/fixtures/regression/library_v2.txt",
              f"# mg.regression pins version=2\n# reason: planted engine change\nvalue={H[0]}\nvalue={H[5]}\n")
        write(root, "tests/fixtures/corpus.json", json.dumps(
            {"entries": [{"midi_sha256": H[4], "previous_midi_sha256": H[2], "reason": "planted change"}]},
            indent=1) + "\n")
        rc, out, _ = check_pins(root)
        g.check(rc == 1, "before regeneration the new version is unlisted / counts differ")
        g.commit_all(root, "planted new versions")
        report = tmp / "pins-report.json"
        rc, out, err = g.run([sys.executable, "-I", SCRIPT, "--root", root, "--class", "pins",
                              "--reason", "planted: new versions", "--report", report])
        g.check(rc == 0, f"pins regeneration must accept new versions: {out}{err}")
        rc, out, _ = check_pins(root)
        g.check(rc == 0, f"new versions must pass after regeneration: {out}")
        regen = json.loads(mpath.read_text(encoding="utf-8"))
        v2 = next(e for e in regen["files"] if e["path"].endswith("library_v2.txt"))
        g.check(v2["class"] == "determinism" and v2["values"] == sorted([H[0], H[5]]), f"rule applied: {v2}")
        rep = json.loads(report.read_text(encoding="utf-8"))
        g.check([f["path"] for f in rep["files"]] == [MANIFEST], f"pins report lists the manifest: {rep['files']}")
        # the regeneration refuses an in-place change
        g.commit_all(root, "regenerated manifest")
        lib.write_text(good.replace(H[1], H[3]), encoding="utf-8")
        g.commit_all(root, "planted in-place change")
        before = mpath.read_bytes()
        rc, out, err = g.run([sys.executable, "-I", SCRIPT, "--root", root, "--class", "pins", "--reason", "x",
                              "--report", report])
        g.check(rc == 1 and "changed in place" in out, f"regeneration must refuse an in-place change: {rc} {out}")
        g.check(mpath.read_bytes() == before, "a refused regeneration must not rewrite the manifest")
    finally:
        g.rmtree(tmp)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmake", default="cmake")
    ap.parse_args()
    return g.main_wrapper(NAME, body)


if __name__ == "__main__":
    sys.exit(main())
