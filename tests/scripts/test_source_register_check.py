#!/usr/bin/env python3
"""RP-174 acceptance tests for the source-register layout, reader shim and duplicate validator.

Covers the spec's section 6 (docs/lab/eng-support/source-register-validator-spec.md): the real register, the
directory-layout fixtures, the legacy-beside-new rule, every markdown rule, union-merge damage end to end and the
add/add conflict in temporary git repositories, usage and I/O errors, the reader shim and the lossless migration round
trip. core.genre_presets covers the C++ reader. Offline; the git cases run only local git commands in temp dirs.
"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import source_register as sr  # noqa: E402
import source_register_check as chk  # noqa: E402

TOOL = ROOT / "scripts" / "source_register_check.py"
RESEARCH = ROOT / "docs" / "lab" / "engineering" / "research"
GIT_ENV = {"GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t", "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t",
           "GIT_CONFIG_NOSYSTEM": "1", "GIT_CONFIG_GLOBAL": os.devnull}


def run(*args):
    return subprocess.run([sys.executable, "-I", str(TOOL), *map(str, args)], capture_output=True, text=True,
                          encoding="utf-8", timeout=120)


def lines(r):
    return [ln for ln in r.stdout.splitlines() if not ln.startswith("source register:")]


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_srcreg_"))

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def write_dir(self, files, name="register"):
        d = self.tmp / name
        for rel, b in files.items():
            (d / rel).parent.mkdir(parents=True, exist_ok=True)
            (d / rel).write_bytes(b)
        return d

    def fixture(self, name):
        files, want = chk.DIR_FIXTURES[name]
        return run("--register", self.write_dir(files)), want


class RealRegister(Base):
    def test_real_register_clean(self):
        r = run()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout.splitlines()[-1], r"^source register: 0 errors, \d+ warnings$")

    def test_self_test_fixtures(self):
        r = run("--self-test")
        self.assertEqual(r.returncode, 0, r.stdout)
        self.assertIn("self-test: 23/23 fixtures pass", r.stdout)


class DirectoryLayout(Base):
    def test_clean(self):
        r, want = self.fixture("dir_pos_clean")
        self.assertEqual((r.returncode, lines(r)), (0, []), r.stdout)

    def test_dup_id(self):
        r, want = self.fixture("dir_neg_dup_id")
        self.assertEqual(r.returncode, 1)
        self.assertEqual(lines(r), ["ERROR sources.id_mismatch: sources/S002.json holds id 'S001'",
                                    "ERROR sources.duplicate_id: S001 at sources/S001.json and sources/S002.json"])

    def test_dup_doi(self):
        r, want = self.fixture("dir_neg_dup_doi")
        self.assertEqual(r.returncode, 1)
        self.assertEqual(lines(r), ["ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (sources/S001.json) "
                                    "and S002 (sources/S002.json)"])

    def test_dup_arxiv(self):
        r, want = self.fixture("dir_neg_dup_arxiv")
        self.assertEqual(r.returncode, 1)
        self.assertEqual(lines(r), ["ERROR sources.duplicate_arxiv: 2008.01951 in S001 (sources/S001.json) and S002 "
                                    "(sources/S002.json)"])

    def test_title_warning_and_strict(self):
        r, want = self.fixture("dir_warn_title")
        self.assertEqual((r.returncode, lines(r)), (0, want), r.stdout)
        self.assertEqual(len(want), 1)
        self.assertTrue(want[0].startswith("WARNING sources.similar_title: "))
        strict = run("--register", self.tmp / "register", "--strict")
        self.assertEqual(strict.returncode, 1, strict.stdout)

    def test_stray_file(self):
        r, want = self.fixture("dir_neg_bad_file")
        self.assertEqual((r.returncode, lines(r)), (1, want), r.stdout)
        self.assertTrue(lines(r)[0].startswith("ERROR sources.bad_file: sources/s003.json "))

    def test_parse_error(self):
        r, _ = self.fixture("dir_neg_parse")
        self.assertEqual(r.returncode, 1)
        self.assertEqual(len(lines(r)), 1, r.stdout)
        self.assertTrue(lines(r)[0].startswith("ERROR sources.parse_error: sources/S001.json: "), r.stdout)

    def test_no_header(self):
        r, want = self.fixture("dir_neg_no_header")
        self.assertEqual((r.returncode, lines(r)), (1, ["ERROR sources.header_count: 0 header records"]), r.stdout)

    def test_legacy_beside_new(self):
        files, _ = chk.DIR_FIXTURES["dir_pos_clean"]
        reg = self.write_dir(files)
        (self.tmp / "sources.json").write_text("{}\n", encoding="utf-8")
        r = run("--register", reg)
        self.assertEqual(r.returncode, 1)
        self.assertEqual(len(lines(r)), 1, r.stdout)
        self.assertRegex(lines(r)[0], r"^ERROR sources\.legacy_file_present: .*/sources\.json exists beside register/ "
                                      r"\(remove it after migration\)$")

    def test_json_format(self):
        r, _ = self.fixture("dir_neg_dup_doi")
        j = run("--register", self.tmp / "register", "--format", "json")
        self.assertEqual(j.returncode, 1)
        doc = json.loads(j.stdout)
        self.assertEqual((doc["errors"], doc["warnings"]), (1, 0))
        self.assertEqual(doc["findings"][0]["rule"], "sources.duplicate_doi")


class Markdown(Base):
    def test_markdown_rules(self):
        for name, (kind, text, want) in chk.FIXTURES.items():
            if kind != "md":
                continue
            with self.subTest(name):
                p = self.tmp / f"{name}.md"
                p.write_bytes(text.encode("utf-8"))
                r = run("--markdown", p)
                self.assertEqual(lines(r), want, r.stdout + r.stderr)
                self.assertEqual(r.returncode, 1 if want else 0)

    def test_crlf_is_ignored(self):
        p = self.tmp / "crlf.md"
        p.write_bytes(chk.FIXTURES["pos_md"][1].replace("\n", "\r\n").encode("utf-8"))
        r = run("--markdown", p)
        self.assertEqual((r.returncode, lines(r)), (0, []), r.stdout)


class GitMerges(Base):
    def git(self, repo, *args, ok=(0,)):
        env = {**os.environ, **GIT_ENV}
        r = subprocess.run(["git", "-c", "core.autocrlf=false", "-c", "init.defaultBranch=main", *args], cwd=repo,
                           capture_output=True, text=True, env=env, timeout=60)
        self.assertIn(r.returncode, ok, r.stdout + r.stderr)
        return r

    def repo(self, files):
        repo = self.tmp / "repo"
        repo.mkdir()
        self.git(repo, "init", "-q")
        for rel, text in files.items():
            (repo / rel).parent.mkdir(parents=True, exist_ok=True)
            (repo / rel).write_bytes(text.encode("utf-8"))
        self.git(repo, "add", "-A")
        self.git(repo, "commit", "-q", "-m", "base")
        return repo

    def branch(self, repo, name, edits):
        self.git(repo, "checkout", "-q", "-b", name, "main")
        for rel, fn in edits.items():
            p = repo / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(fn(p.read_text(encoding="utf-8") if p.exists() else "").encode("utf-8"))
        self.git(repo, "add", "-A")
        self.git(repo, "commit", "-q", "-m", name)

    def test_union_damage_is_reported(self):
        md = "source-register.md"
        base = "# R\n\n**S001** X.\n\n- Claim: a\n\n| Feature | Sources |\n|---|---|\n| MG-001 | S001 |\n"
        repo = self.repo({md: base, ".gitattributes": "source-register.md text eol=lf merge=union\n"})

        def add(entry, row):
            return lambda t: t.replace("\n| Feature", f"\n{entry}\n\n- Claim: b\n\n| Feature") + row + "\n"

        self.branch(repo, "a", {md: add("**S900** From branch a.", "| MG-700 | S900 |")})
        self.branch(repo, "b", {md: add("**S900** From branch b.", "| MG-700 | S900, S901 |")})
        self.git(repo, "checkout", "-q", "a")
        m = self.git(repo, "merge", "-q", "--no-edit", "b")
        self.assertEqual(m.returncode, 0)
        r = run("--markdown", repo / md)
        self.assertEqual(r.returncode, 1, r.stdout)
        rules = {ln.split(":")[0] for ln in lines(r)}
        self.assertIn("ERROR register.duplicate_entry", rules, r.stdout)
        self.assertIn("ERROR register.duplicate_row_key", rules, r.stdout)

    def test_add_add_conflict_surfaces(self):
        reg = "register"
        files = {f"{reg}/{k}": v.decode("utf-8") for k, v in chk.DIR_FIXTURES["dir_pos_clean"][0].items()}
        files[".gitattributes"] = "register/** text eol=lf\n"
        repo = self.repo(files)
        s900 = f"{reg}/sources/S900.json"
        self.branch(repo, "a", {s900: lambda _: sr.dump_bytes({"id": "S900", "title": "A"}).decode()})
        self.branch(repo, "b", {s900: lambda _: sr.dump_bytes({"id": "S900", "title": "B"}).decode()})
        self.git(repo, "checkout", "-q", "a")
        m = self.git(repo, "merge", "--no-edit", "b", ok=(1,))
        self.assertIn("CONFLICT (add/add)", m.stdout)
        self.assertIn("register/sources/S900.json", m.stdout)
        self.git(repo, "merge", "--abort")


class Usage(Base):
    def test_missing_path_is_io_error(self):
        r = run("--register", self.tmp / "nope", "--markdown", self.tmp / "nope.md")
        self.assertEqual(r.returncode, 2)
        self.assertTrue(r.stderr.startswith("ERROR io: "), r.stderr)

    def test_bad_argument_is_usage_error(self):
        r = run("--format", "xml")
        self.assertEqual(r.returncode, 2)
        self.assertTrue(r.stderr.startswith("ERROR usage: "), r.stderr)


class Shim(Base):
    def test_shim_paths_agree(self):
        via_dir = sr.load_register(RESEARCH)
        legacy = self.tmp / "research" / "sources.json"
        legacy.parent.mkdir()
        legacy.write_text(json.dumps(via_dir, ensure_ascii=False, indent=2), encoding="utf-8")
        self.assertEqual(sr.load_register(legacy), via_dir)
        self.assertEqual(sr.load_register(legacy.parent), via_dir)
        if (RESEARCH / "register").is_dir():
            self.assertEqual(sr.load_register(RESEARCH / "register"), via_dir)
            self.assertEqual(sr.load_register(RESEARCH / "sources.json"), via_dir)
        for key in ("schema_version", "access_date", "description", "sources", "feature_map", "excluded"):
            self.assertIn(key, via_dir)

    def test_migration_round_trip(self):
        data = sr.load_register(RESEARCH)
        ids = [s["id"] for s in data["sources"]]
        self.assertGreaterEqual(len(ids), 650)
        self.assertEqual(ids, sorted(ids, key=lambda s: int(s[1:])))
        legacy = self.tmp / "sources.json"
        legacy.write_bytes(sr.dump_bytes(data))
        self.assertEqual(sr.main(["to-dir", str(legacy), str(self.tmp / "register")]), 0)
        self.assertEqual(sr.main(["from-dir", str(self.tmp / "register"), str(self.tmp / "back.json")]), 0)
        back = json.loads((self.tmp / "back.json").read_text(encoding="utf-8"))
        self.assertEqual(back["schema_version"], 2)
        self.assertEqual({**back, "schema_version": data["schema_version"]}, data)
        self.assertEqual([s["id"] for s in back["sources"]], ids)
        equal, order, _ = sr.roundtrip(data)
        self.assertTrue(equal and order)

    def test_committed_files_are_canonical(self):
        reg = RESEARCH / "register"
        if not reg.is_dir():
            self.skipTest("register/ not migrated yet")
        on_disk = sr.read_dir(reg)
        canon = sr.to_files(sr.load_register(reg), bump_schema=False)
        self.assertEqual(sorted(on_disk), sorted(canon))
        bad = [p for p in canon if on_disk[p].replace(b"\r\n", b"\n") != canon[p]]
        self.assertEqual(bad, [], "register files differ from the canonical form (indent 2, final newline)")


if __name__ == "__main__":
    unittest.main(verbosity=1)
