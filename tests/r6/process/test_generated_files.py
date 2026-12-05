"""MG-652 governance.r6_generated_files_regenerated: a hand-edited UX inventory is refused, the regenerated one passes."""
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import planted as P  # noqa: E402

UX = Path("docs/lab/engineering/rounds/round3/ux")


def run(*args):
    return subprocess.run([sys.executable, "-I", str(P.SCRIPTS / "generated_files.py"), *args], cwd=P.ROOT,
                          capture_output=True, text=True)


class Generated(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg652-gen-"))
        (self.tmp / UX).mkdir(parents=True)
        for n in ("inventory.json", "inventory.md"):
            shutil.copyfile(P.ROOT / UX / n, self.tmp / UX / n)

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def test_copy_passes(self):
        r = run("check", "--root", str(self.tmp))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_hand_edit_fails_and_regeneration_passes(self):
        md = self.tmp / UX / "inventory.md"
        md.write_text(md.read_text(encoding="utf-8").replace("|", "| ", 1) + "\nhand-resolved line\n", encoding="utf-8")
        r = run("check", "--root", str(self.tmp))
        self.assertEqual(r.returncode, 1)
        self.assertIn("GENERATED-DRIFT docs/lab/engineering/rounds/round3/ux/inventory.md", r.stdout)
        sys.path.insert(0, str(P.SCRIPTS))
        import generated_files
        inv = json.loads((self.tmp / UX / "inventory.json").read_text(encoding="utf-8"))
        md.write_text(generated_files.render_md(inv), encoding="utf-8", newline="\n")
        self.assertEqual(run("check", "--root", str(self.tmp)).returncode, 0)

    def test_json_edit_without_md_regeneration_fails(self):
        js = self.tmp / UX / "inventory.json"
        inv = json.loads(js.read_text(encoding="utf-8"))
        first = next(k for k, v in inv.items() if isinstance(v, list) and v)
        inv[first] = inv[first][1:]
        js.write_text(json.dumps(inv, indent=2), encoding="utf-8")
        self.assertEqual(run("check", "--root", str(self.tmp)).returncode, 1)

    def test_missing_file_is_usage_error(self):
        (self.tmp / UX / "inventory.md").unlink()
        self.assertEqual(run("check", "--root", str(self.tmp)).returncode, 2)

    def test_list_names_every_kind(self):
        r = run("list")
        self.assertEqual(r.returncode, 0)
        kinds = [ln.split("\t")[0] for ln in r.stdout.splitlines()]
        self.assertEqual(kinds, ["ux-inventory-md", "ux-inventory-json", "feature-evidence", "owner-review", "golden-fixtures"])

    def test_repository_is_regenerated(self):
        r = run("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
