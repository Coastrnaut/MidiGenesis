"""MG-311: the wireframe checker detects every seeded defect class (temp copies; written before the wireframes)."""
import io
import json
import re
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import ux_wireframes as wf  # noqa: E402


class WireframeTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg311_"))
        shutil.copytree(ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux", self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux")
        self.wd = self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "wireframes"
        self.svg = self.wd / "compose-1280x720.svg"

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def run_check(self):
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = wf.main(["check", "--root", str(self.tmp)])
        return rc, buf.getvalue()

    def sub(self, path, pattern, repl):
        text = path.read_text(encoding="utf-8")
        new, n = re.subn(pattern, repl, text, count=1)
        self.assertEqual(n, 1, f"pattern not found: {pattern}")
        path.write_text(new, encoding="utf-8")

    def spec(self, mutate):
        p = self.wd / "screens.json"
        data = json.loads(p.read_text(encoding="utf-8"))
        mutate(data)
        p.write_text(json.dumps(data, indent=1), encoding="utf-8")
        buf = io.StringIO()
        with redirect_stdout(buf):
            wf.main(["render", "--root", str(self.tmp)])

    def assertFails(self, needle):
        rc, out = self.run_check()
        self.assertEqual(rc, 1, out)
        self.assertIn(needle, out)

    def screen(self, data, sid):
        return next(s for s in data["screens"] if s["id"] == sid)

    def test_baseline_passes(self):
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)
        self.assertIn("wireframes: 14 SVGs", out)

    def test_missing_file(self):
        (self.wd / "history-1920x1080.svg").unlink()
        self.assertFails("ERROR missing history-1920x1080.svg")

    def test_wrong_size(self):
        self.sub(self.svg, r'width="1280"', 'width="1200"')
        self.assertFails("ERROR size compose-1280x720.svg")

    def test_viewbox_mismatch(self):
        self.sub(self.svg, r'viewBox="0 0 1280 720"', 'viewBox="0 0 1280 800"')
        self.assertFails("ERROR size compose-1280x720.svg")

    def test_missing_title_label(self):
        self.sub(self.svg, r"<title>Conceptual wireframe", "<title>Wireframe")
        self.assertFails("ERROR label compose-1280x720.svg")

    def test_missing_visible_label(self):
        self.sub(self.svg, r'id="conceptual-label"', 'id="other-label"')
        self.assertFails("ERROR label compose-1280x720.svg")

    def test_missing_header_item(self):
        self.sub(self.svg, r'data-item="save"', 'data-item="unknown"')
        self.assertFails("ERROR header compose-1280x720.svg")

    def test_unmatched_callout(self):
        self.sub(self.svg, r'<text class="annotation" data-n="1"', '<text class="annotation" data-n="99"')
        self.assertFails("ERROR callout compose-1280x720.svg")

    def test_unknown_capability(self):
        self.spec(lambda d: self.screen(d, "edit")["callouts"][0].update(capability="actionDoesNotExist"))
        self.assertFails("ERROR capability")

    def test_too_few_callouts(self):
        self.spec(lambda d: self.screen(d, "analyze").update(callouts=self.screen(d, "analyze")["callouts"][:3]))
        self.assertFails("ERROR callout analyze-1280x720.svg")

    def test_font_too_small(self):
        self.sub(self.svg, r'font-size="12"', 'font-size="9"')
        self.assertFails("ERROR font compose-1280x720.svg")

    def test_coloured_fill(self):
        self.sub(self.svg, r'fill="#FFFFFF"', 'fill="#FF0000"')
        self.assertFails("ERROR colour compose-1280x720.svg")

    def test_stale_render(self):
        self.sub(self.svg, r"</svg>", "<!-- hand edit --></svg>")
        self.assertFails("ERROR stale compose-1280x720.svg")

    def test_recovery_keyword_missing(self):
        def drop(d):
            for c in self.screen(d, "recovery")["callouts"]:
                for k in ("action", "result"):
                    c[k] = re.sub("nothing is sent", "it waits", c[k], flags=re.I)
        self.spec(drop)
        self.assertFails("ERROR keyword recovery")

    def test_keyboard_route_missing(self):
        def drop(d):
            for c in self.screen(d, "arrange")["callouts"]:
                c["action"] = c["action"].replace("Ctrl+", "Control ")
                c["result"] = c["result"].replace("Ctrl+", "Control ")
        self.spec(drop)
        self.assertFails("ERROR keyword arrange")

    def test_responsive_rule_violated(self):
        def f(d):
            for e in self.screen(d, "compose")["regions"]["right"]:
                e.pop("collapse", None)
        self.spec(f)
        self.sub(self.svg, r'data-collapsed="[^"]*"', 'data-collapsed="alternatives,session,mgl,generators"')
        self.assertFails("ERROR layout compose-1280x720.svg")

    def test_recovery_banner_missing(self):
        p = self.wd / "recovery-1920x1080.svg"
        self.sub(p, r'<g class="banner"', '<g class="box"')
        self.assertFails("ERROR keyword recovery recovery-1920x1080.svg")

    def test_doc_not_listing_screen(self):
        doc = self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "ux" / "wireframes.md"
        self.sub(doc, r"<!-- wireframes:begin -->", "<!-- wireframes:begun -->")
        self.assertFails("ERROR doc wireframes.md")


if __name__ == "__main__":
    unittest.main(verbosity=1)
