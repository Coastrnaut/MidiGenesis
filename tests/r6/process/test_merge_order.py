"""MG-652 governance.r6_merge_order: golden-touching branches merge after all others; input order kept per group."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402


class MergeOrder(unittest.TestCase):
    def setUp(self):
        self.r = P.Repo()
        self.r.write("src/a.txt", "a\n")
        self.r.write("tests/fixtures/mcp/interop/legacy.expected.jsonl", "{}\n")
        self.r.commit("base")
        plan = [("feat/golden-fixture", "tests/fixtures/mcp/interop/legacy.expected.jsonl"),
                ("feat/plain-1", "src/b.txt"),
                ("feat/expected", "tests/cli/out.expected.txt"),
                ("feat/plain-2", "docs/x.md"),
                ("feat/golden-name", "tests/oracles/song_golden.json"),
                ("feat/inventory", "docs/lab/engineering/rounds/round3/ux/inventory.md")]
        for b, path in plan:
            self.r.git("checkout", "-q", "-b", b, "main")
            self.r.write(path, f"{b}\n")
            self.r.commit(b)
        self.r.git("checkout", "-q", "main")
        self.order = [b for b, _ in plan]

    def tearDown(self):
        self.r.close()

    def test_golden_branches_last_input_order_kept(self):
        res = self.r.run("premerge_check.py", "order", *self.order, "--repo", str(self.r.path))
        self.assertEqual(res.returncode, 0, res.stderr)
        lines = res.stdout.splitlines()
        names = [ln.split()[1] for ln in lines]
        self.assertEqual(names, ["feat/plain-1", "feat/plain-2", "feat/inventory",
                                 "feat/golden-fixture", "feat/expected", "feat/golden-name"])
        self.assertIn("golden: tests/fixtures/mcp/interop/legacy.expected.jsonl", lines[3])
        self.assertIn("regenerate: docs/lab/engineering/rounds/round3/ux/inventory.md", lines[2])
        for ln in lines[:3]:
            self.assertNotIn("golden:", ln)

    def test_every_golden_after_every_other_for_any_input_order(self):
        rev = list(reversed(self.order))
        names = [ln.split()[1] for ln in self.r.run("premerge_check.py", "order", *rev, "--repo", str(self.r.path)).stdout.splitlines()]
        golden = {"feat/golden-fixture", "feat/expected", "feat/golden-name"}
        first_golden = min(i for i, n in enumerate(names) if n in golden)
        self.assertTrue(all(n not in golden for n in names[:first_golden]))
        self.assertTrue(all(n in golden for n in names[first_golden:]))

    def test_unknown_branch_is_usage_error(self):
        res = self.r.run("premerge_check.py", "order", "feat/plain-1", "feat/nope", "--repo", str(self.r.path))
        self.assertEqual(res.returncode, 2)


if __name__ == "__main__":
    unittest.main()
