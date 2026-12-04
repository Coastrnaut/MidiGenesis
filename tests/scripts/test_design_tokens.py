"""MG-312: the design-token checker detects every seeded defect class (temp copies; written before the tokens)."""
import io
import json
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import design_tokens as dt  # noqa: E402


class DesignTokenTests(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg312_"))
        shutil.copytree(ROOT / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design", self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design")
        self.tok = self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design" / "tokens.json"
        self.icons = self.tmp / "docs" / "lab" / "engineering" / "rounds" / "round3" / "design" / "icons"

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def mutate(self, fn, report=True):
        d = json.loads(self.tok.read_text(encoding="utf-8"))
        fn(d)
        self.tok.write_text(json.dumps(d, indent=2), encoding="utf-8")
        if report:  # keep the generated table fresh so only the seeded defect is reported
            with redirect_stdout(io.StringIO()):
                dt.main(["report", "--root", str(self.tmp)])

    def run_check(self):
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = dt.main(["check", "--root", str(self.tmp)])
        return rc, buf.getvalue()

    def assertFails(self, needle):
        rc, out = self.run_check()
        self.assertEqual(rc, 1, out)
        self.assertIn(needle, out)

    def colors(self, d, theme):
        return d["themes"][theme]["colors"]

    def test_baseline_passes(self):
        rc, out = self.run_check()
        self.assertEqual(rc, 0, out)
        self.assertIn("design tokens: 3 themes", out)

    def test_track_style_is_id_stable(self):
        tok = json.loads(self.tok.read_text(encoding="utf-8"))
        ids = [7, 3, 19, 42, 0, 12]
        before = {i: dt.track_style(tok, i, "light") for i in ids}
        after = {i: dt.track_style(tok, i, "light") for i in reversed(ids)}
        self.assertEqual(before, after)
        self.assertEqual(dt.track_style(tok, 12, "dark")["color"], dt.track_style(tok, 0, "dark")["color"])
        self.assertNotEqual(dt.track_style(tok, 12, "dark")["pattern"], dt.track_style(tok, 0, "dark")["pattern"])
        self.assertEqual(dt.track_style(tok, 5, "high-contrast")["color"], tok["trackPalette"]["dark"][5])

    def test_low_contrast_text(self):
        self.mutate(lambda d: self.colors(d, "light").update(textSecondary="#B0B0B8"))
        self.assertFails("ERROR contrast light textSecondary/window")

    def test_low_contrast_ui(self):
        self.mutate(lambda d: self.colors(d, "dark").update(border="#3A3B40"))
        self.assertFails("ERROR contrast dark border/window")

    def test_high_contrast_text_needs_seven(self):
        self.mutate(lambda d: self.colors(d, "high-contrast").update(link="#3D7BD9"))
        self.assertFails("ERROR contrast high-contrast link/window")

    def test_missing_token_in_one_theme(self):
        self.mutate(lambda d: self.colors(d, "dark").pop("statusDraft"))
        self.assertFails("ERROR theme dark")

    def test_pair_unknown_token(self):
        self.mutate(lambda d: d["pairs"].append({"fg": "nope", "bg": "window", "kind": "text", "use": "x"}))
        self.assertFails("ERROR schema pair nope/window")

    def test_palette_low_contrast(self):
        self.mutate(lambda d: d["trackPalette"]["light"].__setitem__(3, "#E8E8F0"))
        self.assertFails("ERROR palette light[3]")

    def test_palette_cvd_collision(self):
        def f(d):
            p = d["trackPalette"]["dark"]
            p[5] = p[4]
        self.mutate(f)
        self.assertFails("ERROR cvd dark")

    def test_palette_length(self):
        self.mutate(lambda d: d["trackPalette"]["light"].pop())
        self.assertFails("ERROR palette light: 11 colours")

    def test_status_without_icon(self):
        self.mutate(lambda d: d["status"]["saved"].update(icon="missing-icon"))
        self.assertFails("ERROR status saved")

    def test_status_label_not_glossary(self):
        self.mutate(lambda d: d["status"]["saved"].update(label="Synced"))
        self.assertFails("ERROR status saved")

    def test_icon_raster(self):
        p = self.icons / "play.svg"
        p.write_text(p.read_text(encoding="utf-8").replace("</svg>", '<image width="1" height="1"/></svg>'), encoding="utf-8")
        self.assertFails("ERROR icon play.svg")

    def test_icon_external_href(self):
        p = self.icons / "stop.svg"
        p.write_text(p.read_text(encoding="utf-8").replace("</svg>", '<use href="https://example.invalid/a.svg#x"/></svg>'),
                     encoding="utf-8")
        self.assertFails("ERROR icon stop.svg")

    def test_icon_fixed_colour(self):
        p = self.icons / "lock.svg"
        p.write_text(p.read_text(encoding="utf-8").replace('stroke="currentColor"', 'stroke="#FF0000"', 1), encoding="utf-8")
        self.assertFails("ERROR icon lock.svg")

    def test_icon_missing_file(self):
        (self.icons / "loop.svg").unlink()
        self.assertFails("ERROR icon loop")

    def test_font_too_small(self):
        self.mutate(lambda d: d["typography"]["ramp"]["caption"].update(size=10))
        self.assertFails("ERROR type caption")

    def test_spacing_grid(self):
        self.mutate(lambda d: d["spacing"].update(sm=6))
        self.assertFails("ERROR spacing sm")

    def test_control_min(self):
        self.mutate(lambda d: d["sizes"].update(controlMin=20))
        self.assertFails("ERROR size controlMin")

    def test_motion_reduced(self):
        self.mutate(lambda d: d["motion"]["panel"].update(reducedMs=120))
        self.assertFails("ERROR motion panel")

    def test_unknown_qt_role(self):
        self.mutate(lambda d: d["qt"].update(Fancy="text"))
        self.assertFails("ERROR qt Fancy")

    def test_missing_windows_mapping(self):
        self.mutate(lambda d: d["windowsHighContrast"].pop("link"))
        self.assertFails("ERROR qt windowsHighContrast link")

    def test_focus_pair_required(self):
        self.mutate(lambda d: d.__setitem__("pairs", [p for p in d["pairs"] if p["fg"] != "focus"]))
        self.assertFails("ERROR contrast focus")

    def test_stale_table(self):
        self.mutate(lambda d: self.colors(d, "light").update(text="#111114"), report=False)
        self.assertFails("ERROR stale design-system.md")


if __name__ == "__main__":
    unittest.main(verbosity=1)
