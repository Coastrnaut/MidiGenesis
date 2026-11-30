"""MG-138: the active-scope check rejects removed specialized neural-model names in active paths (written first)."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "scope_check.py"


class ScopeCheckTest(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="mg_scope_"))
        for d in ("src", "include/midigenesis", "models/manifests", "scripts", "docs/guides", "docs/archive", "specs/001-x", ".autonomy"):
            (self.root / d).mkdir(parents=True, exist_ok=True)
        (self.root / "src" / "ok.cpp").write_text("int composeSong();\n", encoding="utf-8")
        (self.root / "models" / "manifests" / "candidates.json").write_text('{"entries": [{"name": "Qwen local"}]}\n', encoding="utf-8")

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def run_check(self):
        return subprocess.run([sys.executable, "-I", str(TOOL), "--root", str(self.root)], cwd=ROOT, capture_output=True, text=True)

    def violates(self, rel, text, term):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")
        r = self.run_check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(rel, r.stdout.replace("\\", "/"))
        self.assertIn(term, r.stdout.lower())

    def test_clean_tree_passes(self):
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("active scope clean", r.stdout)

    def test_model_name_in_source(self):
        self.violates("src/x.cpp", "// uses Text2midi here\n", "text2midi")

    def test_adapter_class_in_header(self):
        self.violates("include/midigenesis/y.h", "class NeuralAdapter;\n", "neuraladapter")

    def test_tokenizer_call(self):
        self.violates("src/z.cpp", "mg::ai::TokenizerConfig cfg; auto back = detokenize(t, cfg);\n", "tokenizerconfig")

    def test_manifest_entry(self):
        self.violates("models/manifests/extra.json", '{"name": "Magenta RealTime"}\n', "magenta")

    def test_user_docs(self):
        self.violates("docs/guides/g.md", "Try MIDI-GPT for infill.\n", "midi-gpt")

    def test_excluded_and_allowlisted_paths_pass(self):
        (self.root / "specs" / "001-x" / "spec.md").write_text("Text2midi history\n", encoding="utf-8")
        (self.root / "docs" / "archive" / "old.json").write_text('{"name": "MIDI-LLM"}\n', encoding="utf-8")
        (self.root / ".autonomy" / "log.txt").write_text("anticipatory\n", encoding="utf-8")
        (self.root / "scripts" / "ledger.py").write_text('LABEL = "real Text2midi inference"\n', encoding="utf-8")
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_identifier_with_tokenize_prefix_is_not_a_false_positive(self):
        # The MGL lexer may legitimately tokenize source text; only the round-1 model-tokenizer API is banned.
        (self.root / "src" / "lexer.cpp").write_text("std::vector<Token> tokenize(std::string_view src);\n", encoding="utf-8")
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
