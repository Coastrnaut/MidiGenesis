"""b64 tests: synthetic CSVs only, made in a temporary folder. No real song, index or song folder is used.

Run:  python -I -B test_draw_codes.py      (from this folder, or give its absolute path)
"""
import contextlib, csv, hashlib, io, json, os, sys, tempfile, unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draw_codes as dc  # noqa: E402

LANES = ["M", "T1", "T1b", "T2", "RR", "O-prod"]


def sha(s):
    return hashlib.sha256(s.encode()).hexdigest()


def pairs_rows(n_two=14, n_one=4, n_none=2):
    rows, k = [], 0
    for b in range(n_two + n_one + n_none):
        brief = f"brief-{b:02d}"
        for seed in ("4", "5"):
            k += 1
            ok = b < n_two or (b < n_two + n_one and seed == "4")
            rows.append({"pair_id": str(k), "brief_id": brief, "seed_label": seed,
                         "f_file": f"C:/synthetic/F/{brief}-s{seed}.mid", "f_sha256": sha(f"F{brief}{seed}"),
                         "f_rc": "0" if ok else "3",
                         "o_file": f"C:/synthetic/O/{brief}-s{seed}.mid", "o_sha256": sha(f"O{brief}{seed}"),
                         "o_rc": "0", "complete": "yes" if ok else "no"})
    return rows


def pool_rows(sizes=(30, 8, 6, 24, 12, 1), extra=()):
    rows = []
    for lane, n in zip(LANES, sizes):
        for i in range(n):
            rows.append({"lane": lane, "file": f"C:/synthetic/{lane}/song-{i:03d}.mid", "sha256": sha(f"{lane}{i}")})
        rows.append({"lane": lane, "file": f"C:/synthetic/{lane}/plan.json", "sha256": sha(f"{lane}plan")})
    return rows + list(extra)


def write_csv(path, cols, rows):
    with open(path, "w", newline="", encoding="utf-8") as fh:
        w = csv.DictWriter(fh, fieldnames=cols, lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name
        self.packet = os.path.join(self.root, "packet")
        os.makedirs(self.packet)
        self.pairs = os.path.join(self.root, "pairs.csv")
        self.pool = os.path.join(self.root, "pool.csv")
        write_csv(self.pairs, dc.PAIR_COLS, pairs_rows())
        write_csv(self.pool, dc.POOL_COLS, pool_rows())

    def tearDown(self):
        self.tmp.cleanup()

    def run_tool(self, key, *extra, pairs=None, pool=None, packet=None):
        argv = ["--pairs", pairs or self.pairs, "--pool", pool or self.pool, "--key", key,
                "--packet-dir", packet or self.packet, *extra]
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            rc = dc.main(argv)
        return rc, out.getvalue(), err.getvalue()

    def key(self, name="key.json", *extra, **kw):
        path = os.path.join(self.root, "keydir", name)
        rc, out, err = self.run_tool(path, *extra, **kw)
        self.assertEqual(rc, 0, err)
        with open(path, "rb") as fh:
            body = fh.read()
        return json.loads(body), body, out


class RandomStreamTests(unittest.TestCase):
    def test_splitmix64_reference(self):
        # Published SplitMix64 outputs for seed 0.
        st, outs = 0, []
        for _ in range(3):
            st, v = dc.splitmix64(st)
            outs.append(v)
        self.assertEqual(outs, [0xE220A8397B1DCDAF, 0x6E789E6AA1B965F4, 0x06C45D188009454F])

    def test_xoshiro256starstar_reference(self):
        # Reference xoshiro256** outputs from state {1, 2, 3, 4}.
        r = dc.RandomStream(0)
        r.s = [1, 2, 3, 4]
        self.assertEqual([r.next() for _ in range(4)], [11520, 0, 1509978240, 1215971899390074240])

    def test_below_range_and_determinism(self):
        a, b = dc.RandomStream(20261210), dc.RandomStream(20261210)
        xs = [a.below(31) for _ in range(500)]
        self.assertEqual(xs, [b.below(31) for _ in range(500)])
        self.assertTrue(all(0 <= x < 31 for x in xs))
        self.assertEqual(set(xs), set(range(31)))


class DrawTests(Base):
    def test_draw_rules_b5_test2(self):
        k, _, _ = self.key()
        self.assertEqual(k["part_a_n"], 18)
        briefs = [t["brief_id"] for t in k["part_a"]]
        self.assertEqual(len(set(briefs)), 18)
        self.assertNotIn("brief-18", briefs)
        self.assertNotIn("brief-19", briefs)
        self.assertEqual(k["part_a_briefs_dropped"], ["brief-18", "brief-19"])
        self.assertEqual(sum(t["o_side"] == "A" for t in k["part_a"]), 9)
        for t in k["part_a"]:   # one-seed briefs use their only complete row
            if "brief-14" <= t["brief_id"] <= "brief-17":
                self.assertEqual(t["seed_label"], "4")
            arms = {t["side_a"]["arm"], t["side_b"]["arm"]}
            self.assertEqual(arms, {"F", "O"})
            self.assertEqual(t["side_a"]["arm"], t["o_side"] == "A" and "O" or "F")

    def test_25_briefs_give_20(self):
        write_csv(self.pairs, dc.PAIR_COLS, pairs_rows(n_two=25, n_one=0, n_none=0))
        k, _, _ = self.key()
        self.assertEqual(k["part_a_n"], 20)
        self.assertEqual(k["part_a_o_on_side_a"], 10)

    def test_part_b_strata_and_exclusion(self):
        k, _, _ = self.key()
        self.assertEqual(k["part_b_n"], 10)
        self.assertEqual(set(b["lane"] for b in k["part_b"]), set(LANES))
        used = {t["side_a"]["sha256"] for t in k["part_a"]} | {t["side_b"]["sha256"] for t in k["part_a"]}
        self.assertFalse(used & {b["sha256"] for b in k["part_b"]})
        self.assertTrue(all(b["file"].endswith(".mid") for b in k["part_b"]))
        self.assertEqual(k["part_b_non_mid_rows_skipped"], 6)

    def test_part_a_song_never_in_part_b(self):
        # Every F song is also listed in lane M, so the drawn F sides must drop out of the pool.
        extra = [{"lane": "M", "file": r["f_file"], "sha256": r["f_sha256"]}
                 for r in pairs_rows() if r["complete"] == "yes"]
        write_csv(self.pool, dc.POOL_COLS, pool_rows(sizes=(0, 0, 0, 0, 0, 0), extra=extra))
        k, _, _ = self.key()
        used = {t["side_a"]["sha256"] for t in k["part_a"]} | {t["side_b"]["sha256"] for t in k["part_a"]}
        self.assertEqual(k["part_b_pool_size"], len(extra) - 18)
        self.assertFalse(used & {b["sha256"] for b in k["part_b"]})

    def test_small_pool_all_used(self):
        write_csv(self.pool, dc.POOL_COLS, pool_rows(sizes=(2, 1, 1, 1, 1, 1)))
        k, _, _ = self.key()
        self.assertEqual(k["part_b_n"], 7)
        self.assertEqual(len({b["sha256"] for b in k["part_b"]}), 7)

    def test_missing_lane_and_duplicates(self):
        dup = {"lane": "T2", "file": "C:/synthetic/T2/copy.mid", "sha256": sha("M0")}
        write_csv(self.pool, dc.POOL_COLS, pool_rows(sizes=(5, 0, 3, 3, 3, 3), extra=[dup]))
        k, _, _ = self.key()
        self.assertEqual(k["part_b_lanes_present"], ["M", "T1b", "T2", "RR", "O-prod"])
        self.assertEqual(len(k["part_b_duplicates_dropped"]), 1)
        self.assertEqual(k["part_b_duplicates_dropped"][0]["kept_in"], "M")

    def test_codes_and_names(self):
        k, _, _ = self.key()
        codes = [t["code"] for t in k["part_a"]] + [b["code"] for b in k["part_b"]]
        self.assertEqual(len(codes), len(set(codes)))
        for c in codes:
            self.assertEqual(len(c), 6)
            self.assertTrue(set(c) <= set(dc.ALPHABET))
            self.assertFalse(set(c) & set("01OIL"))
        self.assertEqual([t["trial"] for t in k["part_a"]], [f"A{i:02d}" for i in range(1, 19)])
        self.assertEqual(k["part_a"][0]["file_a"], f"A01_{k['part_a'][0]['code']}_A.wav")
        self.assertEqual(k["part_b"][2]["filename"], f"B03_{k['part_b'][2]['code']}.wav")


class DeterminismTests(Base):
    def test_byte_identical(self):
        _, b1, o1 = self.key("k1.json")
        _, b2, o2 = self.key("k2.json")
        self.assertEqual(b1, b2)
        self.assertEqual(o1.splitlines()[-1].split("=")[1], hashlib.sha256(b1).hexdigest())

    def test_mapping_digest(self):
        k, _, out = self.key()
        lines = [f"{t['file_a']}\t{t['side_a']['sha256']}" for t in k["part_a"]] + \
                [f"{t['file_b']}\t{t['side_b']['sha256']}" for t in k["part_a"]] + \
                [f"{b['filename']}\t{b['sha256']}" for b in k["part_b"]]
        self.assertEqual(len(lines), 46)
        self.assertEqual(k["mapping_sha256"], dc.mapping_sha256(lines))
        self.assertIn(f"mapping_sha256={k['mapping_sha256']}", out)

    def test_order_seed_changes_order_not_songs(self):
        k1, _, _ = self.key("k1.json")
        k2, _, _ = self.key("k2.json", "--order-seed", "7")
        self.assertEqual(k1["selection_sha256"], k2["selection_sha256"])
        self.assertNotEqual([t["code"] for t in k1["part_a"]], [t["code"] for t in k2["part_a"]])
        self.assertNotEqual([t["brief_id"] for t in k1["part_a"]], [t["brief_id"] for t in k2["part_a"]])

    def test_draw_seed_changes_songs(self):
        k1, _, _ = self.key("k1.json")
        k2, _, _ = self.key("k2.json", "--draw-seed", "7")
        self.assertNotEqual(k1["selection_sha256"], k2["selection_sha256"])

    def test_row_order_does_not_matter(self):
        k1, _, _ = self.key("k1.json")
        rows = pool_rows()
        rows.reverse()
        write_csv(self.pool, dc.POOL_COLS, rows)
        prs = pairs_rows()
        prs.reverse()
        write_csv(self.pairs, dc.PAIR_COLS, prs)
        k2, _, _ = self.key("k2.json")
        for f in ("part_a", "part_b", "selection_sha256"):
            self.assertEqual(k1[f], k2[f])

    def test_stdout_has_no_mapping(self):
        k, _, out = self.key()
        for t in k["part_a"]:
            self.assertNotIn(t["code"], out)
            self.assertNotIn(t["brief_id"], out)
        for b in k["part_b"]:
            self.assertNotIn(b["code"], out)


class RefusalTests(Base):
    def test_key_inside_packet_refused(self):
        for p in (os.path.join(self.packet, "key.json"), os.path.join(self.packet.upper(), "sub", "key.json")):
            rc, _, err = self.run_tool(p)
            self.assertEqual(rc, 7)
            self.assertIn("key_inside", err)
        self.assertEqual(os.listdir(self.packet), [])

    def test_holdout_refused_before_reading(self):
        rc, _, _ = self.run_tool(os.path.join(self.root, "k.json"), pairs=os.path.join(self.root, "HoldOut", "x.csv"))
        self.assertEqual(rc, 7)
        write_csv(self.pool, dc.POOL_COLS, pool_rows(extra=[{"lane": "M", "file": "C:/x/r6-holdout/a.mid",
                                                              "sha256": sha("h")}]))
        rc, _, _ = self.run_tool(os.path.join(self.root, "k.json"))
        self.assertEqual(rc, 7)
        self.assertFalse(os.path.exists(os.path.join(self.root, "k.json")))

    def test_never_overwrites(self):
        path = os.path.join(self.root, "k.json")
        self.assertEqual(self.run_tool(path)[0], 0)
        self.assertEqual(self.run_tool(path)[0], 7)

    def test_bad_inputs(self):
        rows = pairs_rows()
        rows[0]["f_rc"] = "3"          # complete=yes with rc 3
        write_csv(self.pairs, dc.PAIR_COLS, rows)
        self.assertEqual(self.run_tool(os.path.join(self.root, "a.json"))[0], 5)
        write_csv(self.pairs, dc.PAIR_COLS, pairs_rows())
        write_csv(self.pool, dc.POOL_COLS, pool_rows(extra=[{"lane": "O-min", "file": "C:/s/x.mid", "sha256": sha("x")}]))
        self.assertEqual(self.run_tool(os.path.join(self.root, "b.json"))[0], 5)
        self.assertEqual(self.run_tool(os.path.join(self.root, "c.json"), "--lanes", "M,M")[0], 2)
        self.assertEqual(self.run_tool(os.path.join(self.root, "d.json"), pool=os.path.join(self.root, "none.csv"))[0], 3)


if __name__ == "__main__":
    unittest.main(verbosity=2)
