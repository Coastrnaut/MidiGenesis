"""MG-304..MG-308: the Round 3 research checker accepts the committed notes and rejects every seeded defect.

Each case copies the register, the notes and every repository file the notes reference in backticks into a temp
root, applies one defect and expects exit 1 with a named error.
"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from source_register import load_register  # noqa: E402
LEGACY_REGISTER = json.dumps(load_register(ROOT / "docs/lab/engineering/research"), ensure_ascii=False, indent=2)
TOOL = ROOT / "scripts" / "round3_research_check.py"
NOTES = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "research"
REGISTER = Path("docs/lab/engineering/research/sources.json")
DOCS = {
    "MG-304": "human-ai-guidelines.md",
    "MG-305": "usability-heuristics.md",
    "MG-306": "daw-editing.md",
    "MG-307": "music-co-creation.md",
    "MG-308": "accessibility.md",
}


def run(root, feature="all"):
    return subprocess.run([sys.executable, "-I", str(TOOL), "--feature", feature, "--root", str(root)],
                          cwd=ROOT, capture_output=True, text=True, timeout=60)


class Round3ResearchCheckTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg_r3research_"))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def make_root(self):
        root = self.tmp / self._testMethodName
        (root / REGISTER.parent).mkdir(parents=True)
        (root / REGISTER).write_text(LEGACY_REGISTER, encoding="utf-8")
        shutil.copytree(NOTES, root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "research")
        for note in NOTES.glob("*.md"):
            for tok in re.findall(r"`([^`]+)`", note.read_text(encoding="utf-8")):
                rel = re.sub(r":\d+$", "", tok.strip())
                src = ROOT / rel
                if "/" in rel and " " not in rel and src.is_file():
                    dst = root / rel
                    dst.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy(src, dst)
        return root

    def note(self, root, fid):
        return root / "docs" / "lab" / "engineering" / "rounds" / "round3" / "research" / DOCS[fid]

    def edit_note(self, root, fid, fn):
        p = self.note(root, fid)
        before = p.read_text(encoding="utf-8")
        after = fn(before)
        self.assertNotEqual(before, after, "mutation did not change the note")
        p.write_text(after, encoding="utf-8")

    def edit_register(self, root, fn):
        p = root / REGISTER
        d = json.loads(p.read_text(encoding="utf-8"))
        fn(d)
        p.write_text(json.dumps(d, indent=2), encoding="utf-8")

    def src(self, d, sid):
        return next(s for s in d["sources"] if s["id"] == sid)

    def assertFails(self, root, fid, needle):
        r = run(root, fid)
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(needle, r.stdout)

    # ------------------------------------------------------------------ positive
    def test_live_repository_passes(self):
        r = run(ROOT)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        for fid in DOCS:
            self.assertIn(f"round3 research {fid}: OK", r.stdout)

    def test_unmodified_copy_passes(self):
        r = run(self.make_root())
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    # ------------------------------------------------------------------ common rules
    def test_missing_evidence_marker(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: t.replace("No statement in this note is observed", "Nothing here is"))
        self.assertFails(root, "MG-304", "marker sentence")

    def test_observed_evidence_wording(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: t + "\nOur users preferred the ghost layers.\n")
        self.assertFails(root, "MG-304", "our users")

    def test_unknown_source(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: t + "\nSee also S349.\n")
        self.assertFails(root, "MG-304", "unknown source S349")

    def test_source_not_informing_feature(self):
        root = self.make_root()
        self.edit_register(root, lambda d: self.src(d, "S311")["informs"].remove("MG-304"))
        self.assertFails(root, "MG-304", "S311 does not list MG-304")

    def test_source_missing_round3_field(self):
        root = self.make_root()
        self.edit_register(root, lambda d: self.src(d, "S310").pop("method"))
        self.assertFails(root, "MG-304", "S310 lacks Round 3 field 'method'")

    def test_missing_section(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: t.replace("## Limitations", "## Caveats"))
        self.assertFails(root, "MG-304", "section '## Limitations' missing")

    def test_missing_note_exit_2(self):
        root = self.make_root()
        self.note(root, "MG-304").unlink()
        r = run(root, "MG-304")
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    # ------------------------------------------------------------------ MG-304 profile
    def test_mg304_missing_guideline_row(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: re.sub(r"^\| G9 \|.*\n", "", t, flags=re.M))
        self.assertFails(root, "MG-304", "row G9: guideline missing")

    def test_mg304_blank_cell(self):
        root = self.make_root()
        def blank(t):
            m = re.search(r"^(\| G4 \|[^|]*\|[^|]*\|)[^|]*\|", t, flags=re.M)
            return t[:m.start()] + m.group(1) + "  |" + t[m.end():]
        self.edit_note(root, "MG-304", blank)
        self.assertFails(root, "MG-304", "row G4: column 'Requirement' empty")

    def test_mg304_wrong_phase(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: re.sub(r"^(\| G7 \|[^|]*\|) When wrong \|", r"\1 Over time |", t,
                                                         flags=re.M))
        self.assertFails(root, "MG-304", "row G7: phase")

    def test_mg304_feature_out_of_range(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: re.sub(r"^(\| G1 \|.*?)MG-(\d{3})", r"\1MG-999", t, count=1,
                                                         flags=re.M))
        self.assertFails(root, "MG-304", "MG-999 outside")

    def test_mg304_partial_without_path(self):
        root = self.make_root()
        def strip_paths(t):
            out = []
            for ln in t.splitlines(keepends=True):
                if ln.startswith("| G") and "partially present (baseline)" in ln:
                    ln = re.sub(r"`[^`]*/[^`]*`", "the code", ln)
                out.append(ln)
            return "".join(out)
        self.edit_note(root, "MG-304", strip_paths)
        self.assertFails(root, "MG-304", "needs an existing repository path")

    def test_mg304_not_applicable(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: re.sub(r"^(\| G5 \|[^|]*\|[^|]*\|[^|]*\|)[^|]*\|",
                                                         r"\1 not applicable |", t, flags=re.M))
        self.assertFails(root, "MG-304", "'not applicable' is not allowed")

    def test_mg304_test_prefix(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: re.sub(r"^(\| G2 \|(?:[^|]*\|){5}) (Automated|Owner walkthrough):",
                                                         r"\1 Maybe:", t, flags=re.M))
        self.assertFails(root, "MG-304", "row G2: Test must start")

    def test_mg304_missing_required_source_in_row(self):
        root = self.make_root()
        self.edit_note(root, "MG-304", lambda t: re.sub(r"^(\| G18 \|.*)S311", r"\1S312", t, flags=re.M))
        self.assertFails(root, "MG-304", "row G18: Sources must cite S311")

    # ------------------------------------------------------------------ MG-305 profile
    def finding_row(self, t, fid):
        return re.search(rf"^\| {fid} \|.*$", t, flags=re.M)

    def test_mg305_unknown_identifier(self):
        root = self.make_root()
        self.edit_note(root, "MG-305", lambda t: re.sub(r"^(\| F01 \|(?:[^|]*\|){3})", r"\1 `actionDoesNotExist`", t,
                                                         count=1, flags=re.M))
        self.assertFails(root, "MG-305", "identifier 'actionDoesNotExist' not found")

    def test_mg305_missing_file(self):
        root = self.make_root()
        self.edit_note(root, "MG-305", lambda t: re.sub(r"^(\| F02 \|(?:[^|]*\|){3})", r"\1 `src/gui/nope.cpp:1`", t,
                                                         count=1, flags=re.M))
        self.assertFails(root, "MG-305", "src/gui/nope.cpp does not exist")

    def test_mg305_line_out_of_range(self):
        root = self.make_root()
        self.edit_note(root, "MG-305", lambda t: re.sub(r"^(\| F03 \|(?:[^|]*\|){3})", r"\1 `src/gui/editors.cpp:99999`",
                                                         t, count=1, flags=re.M))
        self.assertFails(root, "MG-305", "line 99999 beyond")

    def test_mg305_severity_order(self):
        root = self.make_root()
        def swap(t):
            rows = [m for m in re.finditer(r"^\| F\d\d \|.*\n", t, flags=re.M)]
            last = rows[-1]
            moved = t[:last.start()] + t[last.end():]
            first = re.search(r"^\| F\d\d \|", moved, flags=re.M)
            return moved[:first.start()] + last.group(0) + moved[first.start():]
        self.edit_note(root, "MG-305", swap)
        self.assertFails(root, "MG-305", "not sorted by severity")

    def test_mg305_missing_coverage_row(self):
        root = self.make_root()
        self.edit_note(root, "MG-305", lambda t: re.sub(r"^\| H6 \|.*\n", "", t, flags=re.M))
        self.assertFails(root, "MG-305", "coverage row H6 missing")

    def test_mg305_missing_steps(self):
        root = self.make_root()
        def strip_steps(t):
            m = self.finding_row(t, "F01")
            row = re.sub(r"\b2\. ", "then ", m.group(0))
            return t[:m.start()] + row + t[m.end():]
        self.edit_note(root, "MG-305", strip_steps)
        self.assertFails(root, "MG-305", "F01: reproduction steps")

    def test_mg305_coverage_inconsistent(self):
        root = self.make_root()
        def drop(t):
            m = re.search(r"^\| H1 \|[^|]*\|([^|]*)\|", t, flags=re.M)
            ids = [x.strip() for x in m.group(1).split(",") if x.strip().startswith("F")]
            return t[:m.start(1)] + " " + ", ".join(ids[1:] or ["none"]) + " " + t[m.end(1):]
        self.edit_note(root, "MG-305", drop)
        self.assertFails(root, "MG-305", "coverage row H1")

    def test_mg305_bad_severity(self):
        root = self.make_root()
        self.edit_note(root, "MG-305", lambda t: re.sub(r"^(\| F01 \|) \d \|", r"\1 5 |", t, flags=re.M))
        self.assertFails(root, "MG-305", "F01: severity")


    # ------------------------------------------------------------------ MG-306 profile
    def test_mg306_no_copy_statement_missing(self):
        root = self.make_root()
        self.edit_note(root, "MG-306", lambda t: t.replace("No vendor screenshots, icons, artwork, manual text or code are reproduced in this note.", "Assets were handled carefully."))
        self.assertFails(root, "MG-306", "no-copy statement")

    def test_mg306_unverified_not_marked(self):
        # S322 was upgraded to an official page (MG-316, lead browser reading); downgrade it in the temp register so the
        # note's unmarked S322 lines must be rejected.
        root = self.make_root()
        def downgrade(d):
            next(s for s in d["sources"] if s["id"] == "S322")["verification_level"] = "bibliographic record"
        self.edit_register(root, downgrade)
        self.assertFails(root, "MG-306", "S322 is a bibliographic-record source")

    def test_mg306_too_few_conventions(self):
        root = self.make_root()
        def cut(t):
            a = t.index("## Convention comparison")
            b = t.index("\n## ", a + 5)
            sec = t[a:b].splitlines(keepends=True)
            rows = [i for i, ln in enumerate(sec) if ln.startswith("| ") and not ln.startswith("| Convention")]
            drop = set(rows[7:])
            return t[:a] + "".join(ln for i, ln in enumerate(sec) if i not in drop) + t[b:]
        self.edit_note(root, "MG-306", cut)
        self.assertFails(root, "MG-306", "at least 8 conventions")

    def test_mg306_empty_decision(self):
        root = self.make_root()
        def blank(t):
            m = re.search(r"^(\| Edit scope control \|(?:[^|]*\|){5})[^|]*\|", t, flags=re.M)
            return t[:m.start()] + m.group(1) + "  |" + t[m.end():]
        self.edit_note(root, "MG-306", blank)
        self.assertFails(root, "MG-306", "column 'MidiGenesis decision' empty")

    def test_mg306_bad_alternative_decision(self):
        root = self.make_root()
        self.edit_note(root, "MG-306", lambda t: re.sub(r"^(\| A1 \|(?:[^|]*\|){4}) [^|]*\|", r"\1 maybe |", t, count=1, flags=re.M))
        self.assertFails(root, "MG-306", "A1: decision")

    # ------------------------------------------------------------------ MG-307 profile
    def section_rows(self, t, heading, first_col):
        a = t.index(heading)
        b = t.find("\n## ", a + 5)
        b = len(t) if b < 0 else b
        sec = t[a:b].splitlines(keepends=True)
        rows = [i for i, ln in enumerate(sec) if ln.startswith("| ") and not ln.startswith(f"| {first_col}")]
        return a, b, sec, rows

    def test_mg307_too_few_studies(self):
        root = self.make_root()
        def cut(t):
            a, b, sec, rows = self.section_rows(t, "## Studies", "Source")
            drop = set(rows[4:])
            return t[:a] + "".join(ln for i, ln in enumerate(sec) if i not in drop) + t[b:]
        self.edit_note(root, "MG-307", cut)
        self.assertFails(root, "MG-307", "at least 5 primary studies")

    def test_mg307_empty_limits(self):
        root = self.make_root()
        self.edit_note(root, "MG-307", lambda t: re.sub(r"^(\| S328 \|(?:[^|\n]*\|){5})[^|\n]*\|", r"\1  |", t, count=1, flags=re.M))
        self.assertFails(root, "MG-307", "column 'Limits' empty")

    def test_mg307_verification_mismatch(self):
        root = self.make_root()
        self.edit_note(root, "MG-307", lambda t: re.sub(r"^(\| S327 \|(?:[^|\n]*\|){3}) abstract \|", r"\1 full text |", t, count=1, flags=re.M))
        self.assertFails(root, "MG-307", "S327: verification")

    def test_mg307_single_study_theme(self):
        root = self.make_root()
        def one(t):
            a, b, sec, rows = self.section_rows(t, "## Synthesis", "Theme")
            cells = sec[rows[0]].split("|")
            ids = re.findall(r"S\d{3}", cells[2])
            cells[2] = " " + ids[0] + " "
            sec[rows[0]] = "|".join(cells)
            return t[:a] + "".join(sec) + t[b:]
        self.edit_note(root, "MG-307", one)
        self.assertFails(root, "MG-307", "needs at least 2 studies")

    # ------------------------------------------------------------------ MG-308 profile
    def test_mg308_wrong_ratio(self):
        root = self.make_root()
        def bump(t):
            m = re.search(r"^(\| C01 \|(?:[^|\n]*\|){3}) (\d+\.\d\d):1 \|", t, flags=re.M)
            v = float(m.group(2)) + 0.5
            return t[:m.start()] + m.group(1) + f" {v:.2f}:1 |" + t[m.end():]
        self.edit_note(root, "MG-308", bump)
        self.assertFails(root, "MG-308", "C01: stated ratio")

    def test_mg308_wrong_result(self):
        root = self.make_root()
        def flip(t):
            m = re.search(r"^\| C01 \|.*$", t, flags=re.M)
            row = m.group(0)
            row = row.replace("| meets |", "| below |") if "| meets |" in row else row.replace("| below |", "| meets |")
            return t[:m.start()] + row + t[m.end():]
        self.edit_note(root, "MG-308", flip)
        self.assertFails(root, "MG-308", "C01: result")

    def test_mg308_missing_criterion(self):
        root = self.make_root()
        self.edit_note(root, "MG-308", lambda t: t.replace("2.5.7", "2.5.x"))
        self.assertFails(root, "MG-308", "criterion 2.5.7 not covered")

    def test_mg308_unlabelled_test(self):
        root = self.make_root()
        self.edit_note(root, "MG-308", lambda t: re.sub(r"^(\| A11Y-01 \|(?:[^|\n]*\|){4}) (Automated|Manual):", r"\1 Someday:", t, count=1, flags=re.M))
        self.assertFails(root, "MG-308", "A11Y-01: Test must start")

if __name__ == "__main__":
    unittest.main(verbosity=2)
