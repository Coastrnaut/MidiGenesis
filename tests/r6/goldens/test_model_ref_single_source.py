"""governance.r6_model_ref_single_source (MG-651, spec User Story 2).

  1. the literal values of kModelReferenceSha256 and kMglSchemaSha256 occur in exactly one repository file under
     tests/, include/ and src/ each (their header); the MCP goldens carry @MODEL_REF_SHA@ / @SCHEMA_SHA@ instead;
  2. a planted model-reference text edit (a new constant value in a planted copy of the header) needs exactly one
     checked-in file changed: the header (every other artefact reads the constant at test time);
  3. a planted fixture that copies the hash literally fails, naming the copying file;
  4. the composed planner prompt pins in songwriter_guide_check.cpp are taken over the composition with the model
     reference masked, and the composition order check still embeds the full model reference.
Usage: python -I test_model_ref_single_source.py [--cmake <ignored>]
"""
import argparse
import os
import re
import shutil
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts"))
import goldens_common as g  # noqa: E402
import repo_files  # noqa: E402

NAME = "governance.r6_model_ref_single_source"
EXAMPLES = "include/midigenesis/mgl/examples.h"
SCHEMA = "include/midigenesis/mgl/schema.h"
SONGWRITER = "tests/core_standalone/songwriter_guide_check.cpp"
GOLDENS = ("tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl",
           "tests/fixtures/mcp/interop/resources_2026-07-28.expected.jsonl")
ROOTS = ("tests/", "include/", "src/")


def constant(root, rel, name):
    m = re.search(name + r'\s*=\s*"([0-9a-f]{64})"', (Path(root) / rel).read_text(encoding="utf-8"))
    g.check(m is not None, f"{name} not found in {rel}")
    return m.group(1)


def holders(root, value):
    """Repository files under tests/, include/, src/ whose text contains value (the files a change must touch)."""
    out = []
    if Path(root).resolve() == g.ROOT:
        listing = repo_files.repo_files(root)
    else:  # planted trees change between calls: walk afresh (repo_files caches per root)
        listing = [Path(dp, f).relative_to(root).as_posix() for dp, _, fs in os.walk(root) for f in fs]
    for rel in listing:
        if not rel.startswith(ROOTS):
            continue
        try:
            if value in (Path(root) / rel).read_text(encoding="utf-8", errors="ignore"):
                out.append(rel)
        except OSError:
            continue
    return sorted(out)


def single_source(root):
    """{constant: holders} for both header constants."""
    return {name: holders(root, constant(root, rel, name))
            for rel, name in ((EXAMPLES, "kModelReferenceSha256"), (SCHEMA, "kMglSchemaSha256"))}


def body():
    # 1. the real tree
    found = single_source(g.ROOT)
    g.check(found["kModelReferenceSha256"] == [EXAMPLES], f"model reference hash copied: {found['kModelReferenceSha256']}")
    g.check(found["kMglSchemaSha256"] == [SCHEMA], f"schema hash copied: {found['kMglSchemaSha256']}")
    for rel in GOLDENS:
        text = (g.ROOT / rel).read_text(encoding="utf-8")
        g.check("@MODEL_REF_SHA@" in text and "@SCHEMA_SHA@" in text, f"{rel} must carry the hash tokens")
    # 4. composed prompt pins over the masked composition
    sw = (g.ROOT / SONGWRITER).read_text(encoding="utf-8")
    g.check('"@MODEL_REFERENCE@"' in sw and "maskedComposed" in sw,
            f"{SONGWRITER} must pin the composition with the model reference masked")
    g.check("mgl::modelReference() + \"\\n\\n\"" in sw, f"{SONGWRITER} must keep the composition order check")

    tmp = g.tempdir("mg651_modelref_")
    try:
        # planted copy of every file that could hold the value: the headers, the goldens, the songwriter check
        sub = tmp / "tree"
        for rel in (EXAMPLES, SCHEMA, SONGWRITER, *GOLDENS, "src/mcp/resources.cpp"):
            (sub / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(g.ROOT / rel, sub / rel)
        old = constant(sub, EXAMPLES, "kModelReferenceSha256")
        # 2. a planted model-reference text edit: the new text has a new hash; count the files that must change
        new = "e" * 64
        must_change = holders(sub, old)
        g.check(must_change == [EXAMPLES], f"a model-reference edit must touch exactly 1 file, would touch {must_change}")
        ex = sub / EXAMPLES
        ex.write_text(ex.read_text(encoding="utf-8").replace(old, new), encoding="utf-8")
        g.check(holders(sub, old) == [] and holders(sub, new) == [EXAMPLES],
                "after the planted edit the header alone holds the new hash")
        # 3. a planted fixture copying the literal fails, naming it
        cp = sub / "tests" / "fixtures" / "copy.json"
        cp.parent.mkdir(parents=True, exist_ok=True)
        cp.write_text(f'{{"model_reference_sha256": "{new}"}}\n', encoding="utf-8")
        found = single_source(sub)
        g.check(found["kModelReferenceSha256"] == [EXAMPLES, "tests/fixtures/copy.json"],
                f"the planted copy must be detected and named: {found['kModelReferenceSha256']}")
    finally:
        g.rmtree(tmp)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmake", default="cmake")
    ap.parse_args()
    return g.main_wrapper(NAME, body)


if __name__ == "__main__":
    sys.exit(main())
