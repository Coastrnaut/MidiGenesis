"""b56: tests for verify_index_hashes.py --offline on planted fixtures only.

  python -I -B test_offline.py      (standard library unittest; temporary folders, nothing else is read)
"""
import hashlib, importlib.util, io, os, random, shutil, subprocess, sys, tempfile, unittest

HERE = os.path.dirname(os.path.abspath(__file__))


def load(name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


V, F = load("verify_index_hashes"), load("make_fixtures")
WORD = "hold" + "out"


def run(out, *args):
    p = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "verify_index_hashes.py"), out, *args],
                       capture_output=True, text=True, timeout=300)
    rows = [l.split("\t") for l in p.stdout.splitlines()]
    return p.returncode, p.stdout + p.stderr, rows


def kinds(rows, folder):
    return sorted({r[0] for r in rows if len(r) > 1 and r[1].endswith(folder) and r[0] not in ("offline", "info")})


class Offline(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="b56-")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def test_good_tree_passes_and_skips_placeholder(self):
        F.build(self.tmp, "good")
        rc, text, rows = run(self.tmp, "--offline")
        self.assertEqual(rc, 0, text)
        self.assertNotIn(WORD, text.lower())
        self.assertIn(["skipped_blocked", "1"], rows)
        summ = {r[1]: r for r in rows if r[0] == "offline" and r[2].startswith("bundle")}
        whole, part = summ["rc1/offline/E90"], summ["rc1/offline/E91-r2"]
        self.assertEqual(whole[2], "bundle:whole")
        self.assertEqual(part[2], "bundle:split")
        for r in (whole, part):
            self.assertEqual(r[3], r[4])          # every checked hash matched
            self.assertGreater(int(r[5]), 0)      # zip entries listed
            self.assertEqual(r[5], r[6])          # and all verified
            self.assertEqual(r[7], "0")
        mans = [r for r in rows if r[0] == "offline" and r[2] == "manifest"]
        self.assertEqual(len(mans), 4)            # manifest.json + runner-run.json in two entries
        self.assertTrue(all(r[3] == r[4] and int(r[3]) >= 2 for r in mans), mans)
        self.assertTrue(any(r[0] == "info" and "songs index" in r[3] for r in rows))

    def test_corrupted_part(self):
        F.build(self.tmp, "all")
        rc, text, rows = run(self.tmp, "--offline")
        self.assertEqual(rc, 1)
        self.assertEqual(kinds(rows, "E92-r2"), ["part_mismatch", "sidecar_mismatch", "whole_mismatch"])
        bad = [r for r in rows if r[0] == "part_mismatch"]
        self.assertEqual([r[2] for r in bad], ["bundle.zip.part-01"])

    def test_missing_listed_part(self):
        F.build(self.tmp, "all")
        rc, text, rows = run(self.tmp, "--offline")
        self.assertEqual(kinds(rows, "E93-r2"), ["bundle_missing", "part_missing"])
        self.assertIn(["part_missing", "rc1/offline/E93-r2", "bundle.zip.part-02"], rows)
        self.assertEqual(kinds(rows, "E90"), [])
        self.assertEqual(kinds(rows, "E91-r2"), [])
        self.assertNotIn(WORD, text.lower())
        self.assertIn(["skipped_blocked", "1"], rows)

    def test_run_manifest_and_beside_manifest_tamper(self):
        F.build(self.tmp, "good")
        e = os.path.join(self.tmp, "rc1", "offline", "E90")
        with open(os.path.join(e, "E-90", "raw.json"), "ab") as f:
            f.write(b" ")
        os.remove(os.path.join(e, "E-90", "recorded", "index.jsonl"))
        with open(os.path.join(e, "bundle-manifest.json"), "ab") as f:
            f.write(b"\n")
        rc, text, rows = run(self.tmp, "--offline", "rc1/offline/E90")
        self.assertEqual(rc, 1)
        got = sorted(r[0] for r in rows if r[0] not in ("kind", "offline", "info", "skipped_blocked", "index"))
        self.assertEqual(got, ["manifest_differs", "manifest_mismatch", "manifest_missing"])

    def test_zip_entry_tamper_in_whole_bundle(self):
        F.build(self.tmp, "good")
        z = os.path.join(self.tmp, "rc1", "offline", "E90", "bundle.zip")
        data = bytearray(F.read_bytes(z))
        at = data.find(bytes((i * 7) % 251 for i in range(10, 40)))
        data[at] ^= 0x01
        with open(z, "wb") as f:
            f.write(bytes(data))
        rc, text, rows = run(self.tmp, "--offline", "rc1/offline/E90")
        self.assertEqual(rc, 1)
        self.assertIn("sidecar_mismatch", kinds(rows, "E90"))
        self.assertIn("zip_entry_unreadable", kinds(rows, "E90"))  # CRC failure on the tampered entry

    def test_joined_parts_stream(self):
        rnd = random.Random(56)
        paths, blob = [], b""
        for i, n in enumerate((5, 0, 4096, 1, 777)):
            b = bytes(rnd.randrange(256) for _ in range(n))
            p = os.path.join(self.tmp, "p%d" % i)
            F.write(p, b)
            paths.append(p)
            blob += b
        self.assertEqual(V.stream_sha(paths), (hashlib.sha256(blob).hexdigest(), len(blob)))
        with V.JoinedParts(paths) as j:
            r = io.BufferedReader(j, 64)
            for _ in range(200):
                a = rnd.randrange(len(blob) + 3)
                n = rnd.randrange(300)
                r.seek(a)
                self.assertEqual(r.read(n), blob[a:a + n])
            r.seek(-10, 2)
            self.assertEqual(r.read(), blob[-10:])
        self.assertEqual(os.listdir(self.tmp), ["p0", "p1", "p2", "p3", "p4"])  # nothing joined on disk

    def test_index_mode_unchanged(self):
        F.build(self.tmp, "good")
        songs = os.path.join(self.tmp, "midi", "M9")
        F.write(os.path.join(songs, "a.mid"), b"MThd-planted")
        F.write(os.path.join(songs, "a.plan.json"), b"{}")
        F.write(os.path.join(songs, "index.csv"), ("path,sha256,plan_path,plan_sha256\na.mid,%s,a.plan.json,%s\n"
                %(F.sha(b"MThd-planted"), F.sha(b"{}"))).encode())
        rc, text, rows = run(self.tmp, "midi/M9")
        self.assertEqual(rc, 0, text)
        self.assertIn(["index", "midi/M9", "midi/M9/index.csv", "index.csv", "2", "1", "2", "2", "0", "0"], rows)
        F.write(os.path.join(songs, "a.mid"), b"MThd-changed")
        rc, text, rows = run(self.tmp, "midi/M9")
        self.assertEqual(rc, 1)
        self.assertTrue(any(r[0] == "mismatch" and r[2] == "a.mid" for r in rows))

    def test_without_offline_flag_bundles_are_not_read(self):
        F.build(self.tmp, "all")
        rc, text, rows = run(self.tmp, "rc1/offline")
        self.assertEqual(rc, 0, text)
        self.assertFalse(any(r[0] == "offline" for r in rows))


if __name__ == "__main__":
    unittest.main(verbosity=2)
