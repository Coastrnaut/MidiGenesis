"""MG-652 governance.r6_premerge_freshness: pre-merge check refuses stale gated evidence and open checklist items."""
import json
import shutil
import subprocess
import sys
import time
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402

REPLAY_BRANCH, REPLAY_BASE = "d119dc5bfe^", "8c9fb5a5^"  # MG-202 spec edited after its gate (RP-167, revert d119dc5bfe)


def run_check(*args, cwd=P.ROOT):
    return subprocess.run([sys.executable, "-I", str(P.SCRIPTS / "premerge_check.py"), "check", *args], cwd=cwd,
                          capture_output=True, text=True)


class HistoricalReplay(unittest.TestCase):
    def test_replay_of_edited_gated_spec_fails(self):
        have = subprocess.run(["git", "cat-file", "-e", "d119dc5bfe^{commit}"], cwd=P.ROOT).returncode == 0
        if not have:
            self.skipTest("replay commits not in this clone (shallow history)")
        t0 = time.monotonic()
        r = run_check("--branch", REPLAY_BRANCH, "--base", REPLAY_BASE)
        dt = time.monotonic() - t0
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"STALE MG-202 specs/202-mg-202-composition-state/spec\.md")
        self.assertLess(dt, 10.0)

    def test_repository_branch_against_main_is_fast(self):
        t0 = time.monotonic()
        r = run_check("--branch", "HEAD", "--base", "HEAD")
        self.assertIn(r.returncode, (0, 1), r.stderr)
        self.assertLess(time.monotonic() - t0, 10.0)

    def test_unknown_revision_is_usage_error(self):
        r = run_check("--branch", "no-such-ref-mg652")
        self.assertEqual(r.returncode, 2)


class Planted(unittest.TestCase):
    def setUp(self):
        self.r, self.sp, self.rev = P.gated_repo("MG-700")
        self.r.git("checkout", "-q", "-b", "feat/mg-701-x")

    def tearDown(self):
        self.r.close()

    def check(self, *extra):
        return self.r.run("premerge_check.py", "check", "--repo", str(self.r.path), "--branch", "HEAD", "--base", "main", *extra)

    def test_clean_branch_passes_fast(self):
        self.r.write("src/b.txt", "b\n")
        sp2 = self.r.spec("MG-701")  # new feature, all items ticked
        self.r.commit("feat")
        t0 = time.monotonic()
        res = self.check("--feature", "MG-701")
        self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
        self.assertIn("premerge_check check: OK", res.stdout)
        self.assertLess(time.monotonic() - t0, 10.0)

    def test_edited_gated_spec_is_stale(self):
        self.r.write(f"{self.sp}/spec.md", "# MG-700\n\n- **FR-001**: edited after the gate.\n")
        self.r.commit("edit")
        res = self.check()
        self.assertEqual(res.returncode, 1)
        self.assertIn(f"STALE MG-700 {self.sp}/spec.md", res.stdout)

    def test_edited_gated_checklist_and_removed_plan_are_stale(self):
        self.r.write(f"{self.sp}/checklists/build.md", "- [x] CHK001 new\n")
        self.r.remove(f"{self.sp}/plan.md")
        self.r.commit("edit")
        res = self.check()
        self.assertEqual(res.returncode, 1)
        self.assertIn(f"STALE MG-700 {self.sp}/checklists/build.md", res.stdout)
        self.assertIn(f"STALE MG-700 {self.sp}/plan.md", res.stdout)

    def test_unticked_checklist_item_fails(self):
        sp2 = self.r.spec("MG-701", checklist="- [x] CHK001 ok\n- [ ] CHK002 open\n  - [ ] CHK003 nested open\n")
        self.r.commit("feat")
        res = self.check()
        self.assertEqual(res.returncode, 1)
        self.assertIn(f"UNTICKED MG-701 {sp2}/checklists/requirements.md (2 open item(s))", res.stdout.replace("-", "-"))

    def test_unticked_item_of_named_feature_found_after_merge(self):
        # the slot release step runs after the merge: the diff is empty, --feature still finds open items
        sp2 = self.r.spec("MG-701", checklist="- [ ] CHK001 open\n")
        self.r.commit("feat")
        self.r.git("checkout", "-q", "main")
        self.r.git("merge", "-q", "--no-ff", "-m", "merge", "feat/mg-701-x")
        led = json.loads((self.r.path / ".autonomy/ledger.json").read_text(encoding="utf-8"))
        led["features"].append(P.feature("MG-701", sp2, state="in_progress"))
        self.r.ledger(led["features"])
        self.r.commit("ledger")
        self.assertEqual(self.check().returncode, 0)
        res = self.check("--feature", "MG-701")
        self.assertEqual(res.returncode, 1)
        self.assertIn("UNTICKED MG-701", res.stdout)

    def test_round6_pass_feature_always_in_scope(self):
        r, sp, rev = P.gated_repo("MG-650")
        try:
            r.write(f"{sp}/spec.md", "edited\n")
            r.commit("edit on main")  # not in any branch diff: base == branch
            res = r.run("premerge_check.py", "check", "--repo", str(r.path), "--branch", "HEAD", "--base", "HEAD")
            self.assertEqual(res.returncode, 1)
            self.assertIn("STALE MG-650", res.stdout)
            res = r.run("premerge_check.py", "check", "--repo", str(r.path), "--branch", "HEAD", "--base", "HEAD", "--from", "900")
            self.assertEqual(res.returncode, 0, res.stdout)
        finally:
            r.close()

    def test_branch_predating_a_merged_feature_is_not_blamed(self):
        # main gains a newly gated feature after the branch was cut; the branch never had its spec directory
        self.r.write("src/b.txt", "b\n")
        self.r.commit("feat work")
        self.r.git("checkout", "-q", "main")
        sp2 = self.r.spec("MG-702")
        rev2 = self.r.commit("MG-702 merged")
        led = json.loads((self.r.path / ".autonomy/ledger.json").read_text(encoding="utf-8"))
        led["features"].append(P.feature("MG-702", sp2, rev=rev2))
        self.r.ledger(led["features"])
        self.r.commit("ledger: MG-702 pass")
        self.r.git("checkout", "-q", "feat/mg-701-x")
        res = self.check("--from", "644")
        self.assertEqual(res.returncode, 0, res.stdout)
        # but a branch that edits that spec after merging main is refused
        self.r.git("merge", "-q", "--no-edit", "main")
        self.r.write(f"{sp2}/spec.md", "edited\n")
        self.r.commit("edit")
        res = self.check()
        self.assertEqual(res.returncode, 1)
        self.assertIn(f"STALE MG-702 {sp2}/spec.md", res.stdout)

    def test_wording_note_accepted(self):
        self.r.write(f"{self.sp}/spec.md", "# MG-700\n\n- **FR-001**: planted, reworded.\n")
        self.r.commit("wording")
        blob = self.r.git("rev-parse", f"HEAD:{self.sp}/spec.md")
        plan = self.r.git("rev-parse", f"HEAD:{self.sp}/plan.md")
        led = json.loads((self.r.path / ".autonomy/ledger.json").read_text(encoding="utf-8"))
        led["features"][0]["wording_note"] = {"note": "wording", "source_revision": self.rev,
                                              "blobs": {"spec.md": blob, "plan.md": plan}}
        self.r.git("checkout", "-q", "main")
        self.r.ledger(led["features"])
        self.r.commit("ledger: wording note")
        self.r.git("checkout", "-q", "feat/mg-701-x")
        res = self.check()
        self.assertEqual(res.returncode, 0, res.stdout)

    def test_unreadable_ledger_is_usage_error(self):
        res = self.check("--ledger", str(self.r.path / "missing.json"))
        self.assertEqual(res.returncode, 2)


class SlotRelease(unittest.TestCase):
    """agent_slot.ps1 -Check / -Release run the check; a failing check refuses the release."""

    def test_release_calls_check_statically(self):
        text = (P.SCRIPTS / "agent_slot.ps1").read_text(encoding="utf-8")
        rel = text[text.index("if ($Release) {"):]
        self.assertIn("Invoke-PremergeCheck", rel[:600])
        self.assertIn("premerge_check.py", text)

    def test_release_refused_on_stale_slot(self):
        if not shutil.which("powershell"):
            self.skipTest("powershell not available")
        r, sp, rev = P.gated_repo("MG-700")
        try:
            for s in ("premerge_check.py", "agent_slot.ps1"):
                r.write(f"scripts/{s}", (P.SCRIPTS / s).read_text(encoding="utf-8"))
            r.write(".gitignore", ".claude/\n")
            r.commit("scripts")
            slot = r.path / ".claude" / "worktrees" / "slot-1"
            r.git("worktree", "add", "-q", "-b", "feat/mg-701-x", str(slot), "main")
            (slot / sp / "spec.md").write_text("edited\n", encoding="utf-8")
            subprocess.run(["git", "commit", "-qam", "edit"], cwd=slot, env=P.ENV, check=True, capture_output=True)
            env = dict(P.ENV, MG_PYTHON=sys.executable)

            def ps(*a):
                return subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File",
                                       str(r.path / "scripts/agent_slot.ps1"), "-Slot", "1", *a], cwd=r.path, env=env,
                                      capture_output=True, text=True)
            c = ps("-Check")
            self.assertNotEqual(c.returncode, 0, c.stdout + c.stderr)
            self.assertIn("STALE MG-700", c.stdout)
            rel = ps("-Release")
            self.assertNotEqual(rel.returncode, 0)
            head = subprocess.run(["git", "rev-parse", "--abbrev-ref", "HEAD"], cwd=slot, capture_output=True, text=True)
            self.assertEqual(head.stdout.strip(), "feat/mg-701-x")
            # clean slot: check passes and release detaches
            subprocess.run(["git", "revert", "--no-edit", "HEAD"], cwd=slot, env=P.ENV, check=True, capture_output=True)
            self.assertEqual(ps("-Check").returncode, 0)
            self.assertEqual(ps("-Release").returncode, 0)
        finally:
            subprocess.run(["git", "worktree", "prune"], cwd=r.path, capture_output=True)
            r.close()


if __name__ == "__main__":
    unittest.main()
