"""MG-3628: accept.py verdicts on the repository's funk fixture (the four private strict passes run by hand)."""
import json
import math
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

folder = Path(sys.argv[1]).resolve()
here = Path(__file__).resolve().parents[1]
root = here.parents[2]
sys.path.insert(0, str(here))
import accept

cli = folder/"midigenesis.exe"
sha = accept.ev.file_hash


def run(contract, *extra):
    p = subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), str(contract), "--bin-dir", str(folder)]
                       + list(extra), capture_output=True)
    return p.returncode, json.loads(p.stdout)


with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    src = tmp/"song.mgchart"
    shutil.copyfile(root/"tests/fixtures/chart/funk-002.mgchart", src)
    mid = tmp/"song.mid"
    subprocess.check_call([cli, "midi-export", src, "--out", mid, "--dialect", "funk", "--credit", "Pair A"])
    pair = {"source": {"path": src.name, "sha256": sha(src)}, "midi": {"path": mid.name, "sha256": sha(mid)}}
    c = dict(schema="mg.accept.contract/1", title="fixture", weights="funk", dialect="funk", lead="CLAV",
             final=pair, parent=dict(pair, spans=[[1, 1]]), original=pair)
    (tmp/"c.json").write_text(json.dumps(c), encoding="utf-8")
    # A tie (the pair against itself) is never a pass: no gain above 1e-9 against either record (10A).
    rc, v = run(tmp/"c.json")
    assert rc == 3 and v["verdict"] == "retained reference", v["verdict"]
    v_tie_causes = v["causes"]
    # MG-3652: --out writes verdict.json and binding.json together; a non-strict verdict binds credit none.
    bound = tmp/"bound"
    rc_o, v_o = run(tmp/"c.json", "--out", str(bound), "--credit-label", "strict", "--coverage", str(tmp/"c.json"),
                    "--build-id", "dev")
    b = json.loads((bound/"binding.json").read_text(encoding="utf-8"))
    assert rc_o == 3 and sorted(x.name for x in bound.iterdir()) == ["binding.json", "verdict.json"]
    assert b["schema"] == "mg.binding/1" and b["credit_label"] == "none" and b["drop_sha"] is None
    assert b["verdict"] == {"sha256": sha(bound/"verdict.json"), "outcome": v_o["verdict"]}
    assert b["chart"]["sha256"] == sha(src) and b["midi"]["sha256"] == sha(mid) and b["coverage"]["sha256"] == sha(tmp/"c.json")
    assert b["rules_stamp"] == v_o["rules_stamp"] and b["rule_hashes"]["constants_sha256"] == v_o["rule_hashes"]["constants_sha256"]
    assert json.loads((bound/"verdict.json").read_text(encoding="utf-8")) == v_o and b["trace"] is None
    again = subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), str(tmp/"c.json"), "--bin-dir", str(folder),
                            "--out", str(bound)], capture_output=True)
    assert again.returncode == 2 and b"nothing is replaced" in again.stderr
    # The product check reads the same record: bound with label none.
    chk = subprocess.run([cli, "factory", "binding-check", bound/"binding.json", "--chart", src, "--midi", mid,
                          "--verdict", bound/"verdict.json", "--rules-stamp", v_o["rules_stamp"]], capture_output=True)
    assert chk.returncode == 0 and chk.stdout.startswith(b"bound none"), chk
    assert sum("gain against" in x for x in v["causes"]) == 2 and len(v["records"]) == 2
    assert v["sound"]["decision"] == "not_required" and v["silent"].startswith("not measured")
    assert v["states"]["installed"].startswith("unchanged") and v["hook"].startswith("not judged")
    assert all(r["full_terms_changed"] == [] and r["attack_count_changed"] == [] for r in v["records"])
    # The parent chain is walked from O: the final step does not beat its parent (a tie), the first failure.
    assert v["chain"]["first_failure"] == {"step": "final", "codes": ["chain_not_improving"]}
    # MG-3686: the parent is O, so its provenance is the historical record (never refused).
    assert v["provenance"] == {"class": "historical", "code": None, "record_sha256": None}, v["provenance"]
    # With a historical record the O parent carries its title's entry (built by the product from an inventory).
    (tmp/"inv.tsv").write_text("fixture\t\t\t%s\t%s\t\nother\t\t\t\t\t\n" % (src.name, mid.name), encoding="utf-8")
    subprocess.check_call([cli, "factory", "provenance", "historical", "--inventory", tmp/"inv.tsv", "--out", tmp/"hist.json"],
                          stdout=subprocess.DEVNULL)
    rc_h, v_h = run(tmp/"c.json", "--historical", str(tmp/"hist.json"))
    entry = v_h["provenance"]["historical"]
    assert entry["title"] == "fixture" and entry["transform"] == "unknown" and entry["v2"]["chart_sha256"] == sha(src), v_h["provenance"]
    assert (rc_h, v_h["verdict"]) == (rc, v["verdict"]), "the historical entry never moves a verdict"
    # A factory parent: the product's post-step makes attempt-1 with its provenance record (a hand reply: send unknown).
    h64 = "a" * 64
    hdr = dict(schema="mg.factory.song/1", run_id="run-prov", cell=1, purpose="dev", mock=True,
               build=dict(version="0.0.0-test", commit="0000000"), brief=dict(sha256=h64, seed="7"),
               prompt=dict(schema="mg.factory.prompt/1", sha256=h64),
               arm=dict(label="api dev", route="api", model="test-model", effort="default", tools="none"),
               api=dict(model_id="test-model", key_label="dev"), consent="consent-dev")
    (tmp/"header.json").write_text(json.dumps(hdr), encoding="utf-8")
    song = tmp/"song-p"/"002"
    subprocess.check_call([cli, "factory", "record", "init", song, "--header", tmp/"header.json"], stdout=subprocess.DEVNULL)
    (tmp/"reply.txt").write_text("BEGIN CHART\n" + src.read_text(encoding="utf-8") + "\nEND CHART\n", encoding="utf-8")
    post = subprocess.run([cli, "factory", "post", tmp/"reply.txt", "--dialect", "funk", "--song", song], capture_output=True)
    assert post.returncode in (0, 5), post
    att = song/"attempt-1"
    fpair = {"source": {"path": str(att/"chart.mgchart"), "sha256": sha(att/"chart.mgchart")},
             "midi": {"path": str(att/"song.mid"), "sha256": sha(att/"song.mid")}}
    assert fpair["midi"]["sha256"] != pair["midi"]["sha256"], "the factory parent must not be O"

    def prov_case(name, parent, *extra):
        cp = dict(c, parent=parent)
        (tmp/name).write_text(json.dumps(cp), encoding="utf-8")
        return run(tmp/name, *extra)

    rc_f, v_f = prov_case("p-forward.json", dict(fpair, provenance=str(att/"provenance.json"), cohort="factory"))
    assert v_f["verdict"] != "error" and v_f["provenance"]["class"] == "forward", v_f.get("causes")
    assert v_f["provenance"]["record_sha256"] == json.loads((att/"provenance.json").read_text(encoding="utf-8"))["sha256"]
    mid_b = tmp/"song-b.mid"
    subprocess.check_call([cli, "midi-export", att/"chart.mgchart", "--out", mid_b, "--dialect", "funk", "--credit", "Pair B"])
    rc_m, v_m = prov_case("p-mismatch.json", dict(fpair, provenance=str(att/"provenance.json"),
                                                  midi={"path": str(mid_b), "sha256": sha(mid_b)}))
    assert v_m["verdict"] == "error" and v_m["causes"][0].startswith("provenance_mismatch"), v_m
    rc_c, v_c = prov_case("p-cohort.json", dict(fpair, cohort="factory"))
    assert v_c["verdict"] == "error" and v_c["causes"][0].startswith("provenance_missing"), v_c
    rc_r, v_r = prov_case("p-require.json", dict(fpair), "--require-provenance")
    assert v_r["verdict"] == "error" and v_r["causes"][0].startswith("provenance_missing"), v_r
    rc_n, v_n = prov_case("p-missing.json", dict(fpair))
    assert v_n["verdict"] != "error" and v_n["provenance"]["class"] == "missing", v_n.get("causes")
    rc_l, v_l = prov_case("p-legacy.json", dict(fpair, id="002-s001"))
    assert v_l["verdict"] != "error" and v_l["provenance"]["class"] == "legacy_step_record", v_l.get("causes")
    assert (rc_n, v_n["verdict"], v_n["scores"]) == (rc_l, v_l["verdict"], v_l["scores"]), "the class never moves a verdict"
    assert [r["step"] for r in v["chain"]["steps"]] == ["final"] and "chain_not_improving at final" in v["causes"]
    # RG7 is stamped and blocking by default; the tie moves no register, so --register-report-only changes nothing.
    # MG-3640: the fixture's final pair has no step id and no step.json, so it is a new step and E1 blocks: +E1.
    assert v["rules_stamp"] == accept.RULES_STAMP + "+E1" == "128-142+RG7+HD1+E1" and v["register"]["codes"] == [] and not v["register"]["rule"]["report_only"]
    assert v["e1"]["outcome"] == "pass" and v["e1"]["delta"] == 0.0 and v["e1"]["blocking_mode"] and not v["e1"]["blocking"]
    assert (v["e1"]["registration"]["status"], v["e1"]["registration"]["source"]) == ("new", "default_new")
    # Rule hashes beside the stamp: the two files' own hashes and every rule, ordered by id, with its source hash.
    rh = v["rule_hashes"]
    assert rh["files"] == {"accept.py": sha(here/"accept.py"), "review_evidence.py": sha(here/"review_evidence.py")}
    assert rh == accept.rule_hashes(accept.rule_modes(e1_blocking=True)), "rule hashes differ from an independent run"
    assert [r["id"] for r in rh["rules"]] == sorted(accept.rule_table()) and all(len(r["code_sha256"]) == 64 for r in rh["rules"])
    assert v["chain"]["steps"][0]["register_drift"] == {} and "role_separation_gain" in v["chain"]["steps"][0]
    assert all(x == "unknown" or isinstance(x, dict) for x in v["playable_range"]["lanes"].values())
    # Decision 154: HD1, pcset30, bass_line, legato and held_ratio block by default (all clean on the tie).
    hr, lr = v["harmony_drift"]["rule"], v["legato"]["rule"]
    assert v["harmony_drift"]["flagged"] == [] and not any(hr[k] for k in ("report_only", "pcset30_report_only",
                                                                         "bass_line_report_only"))
    assert not lr["stretch_report_only"] and not lr["ratio_report_only"] and set(v["harmony_drift"]["rules"]) == {
        "HD1", "pcset30", "bass_line"} and set(v["legato"]["rules"]) == {"legato", "held_ratio"}
    assert all(v[k]["missing_lanes"] == dict(o_only=[], cand_only=[]) for k in ("register", "harmony_drift", "legato"))
    assert "lowpc.py" in v["harmony_drift"]["bass_line_provenance"]
    assert v["legato"]["codes"] == [] and not v["legato"]["blocking"] and "AGENT-RULES" in v["legato"]["rule"]["source"]
    # The old switches are no-ops; each report-only switch sets its rule and drops HD1 from the stamp.
    for extra in (["--harmony-rule", "pcset30"], ["--harmony-blocking"]):
        rc5, pc = run(tmp/"c.json", *extra)
        assert (rc5, pc["verdict"], pc["causes"], pc["rules_stamp"], pc["harmony_drift"]["rule"], pc["legato"]["rule"]) \
            == (rc, v["verdict"], v["causes"], v["rules_stamp"], hr, lr), extra
    for flag, part, key in (("--harmony-report-only", "harmony_drift", "report_only"),
                            ("--pcset30-report-only", "harmony_drift", "pcset30_report_only"),
                            ("--bass-line-report-only", "harmony_drift", "bass_line_report_only"),
                            ("--legato-report-only", "legato", "stretch_report_only"),
                            ("--held-ratio-report-only", "legato", "ratio_report_only")):
        rc3, ro = run(tmp/"c.json", flag)
        assert ro[part]["rule"][key] and ro["rules_stamp"] == "128-142+RG7+E1", flag
        assert (rc3, ro["verdict"], ro["causes"]) == (rc, v["verdict"], v["causes"]), flag
    rc6, e1ro = run(tmp/"c.json", "--e1-report-only")
    assert e1ro["rules_stamp"] == "128-142+RG7+HD1" and not e1ro["e1"]["blocking_mode"] and (rc6, e1ro["causes"]) == (rc, v["causes"])
    assert next(r for r in e1ro["rule_hashes"]["rules"] if r["id"] == "E1")["blocking_mode"] is False
    rc2, rep = run(tmp/"c.json", "--register-report-only")
    assert rep["register"]["rule"]["report_only"] and (rc2, rep["verdict"], rep["causes"]) == (rc, v["verdict"], v["causes"])
    # A pinned chain step is part of the walk; a stale chain hash is an error.
    (tmp/"chain.json").write_text(json.dumps(dict(c, chain=[dict(pair, id="s001")])), encoding="utf-8")
    rc, v = run(tmp/"chain.json")
    assert [r["step"] for r in v["chain"]["steps"]] == ["s001", "final"] and v["chain"]["first_failure"]["step"] == "s001"
    # Decision 144: edit sizes are reported per step and in total, and never change a verdict.
    assert v["chain"]["steps"][0]["edit_size"]["notes_changed"] == 0 and v["chain"]["edit_size_total"]["notes_changed"] == 0
    rc2, bare = run(tmp/"chain.json", "--no-edit-size")
    assert "edit_size_total" not in bare["chain"] and (rc2, bare["verdict"], bare["causes"]) == (rc, v["verdict"], v["causes"])
    # A step listed in the revocation TSV is refused on the walk (chain_revoked), by its real id.
    (tmp/"revoked.tsv").write_text("step\tutc\treason\ns001\t2026-12-17T00:00:00Z\tfixture\n", encoding="utf-8")
    rc4, rv = run(tmp/"chain.json", "--revoked", str(tmp/"revoked.tsv"))
    assert "chain_revoked" in rv["chain"]["steps"][0]["codes"] and rv["chain"]["first_failure"]["step"] == "s001"
    assert rv["chain"]["revoked_list"] == sha(tmp/"revoked.tsv") and rv["verdict"] != "strict pass"
    (tmp/"named.json").write_text(json.dumps(dict(c, final=dict(pair, id="s001"))), encoding="utf-8")
    assert "chain_revoked" in run(tmp/"named.json", "--revoked", str(tmp/"revoked.tsv"))[1]["chain"]["first_failure"]["codes"]
    (tmp/"stale.json").write_text(json.dumps(dict(c, chain=[dict(pair, midi=dict(pair["midi"], sha256="1" * 64))])))
    assert run(tmp/"stale.json")[1]["verdict"] == "error"
    # A source or MIDI hash that differs from the contract is an error, with its cause.
    bad = dict(c, final=dict(pair, midi=dict(pair["midi"], sha256="0" * 64)))
    (tmp/"bad.json").write_text(json.dumps(bad), encoding="utf-8")
    rc, v = run(tmp/"bad.json")
    assert v["rules_stamp"] == "128-142+RG7+HD1" and v["rule_hashes"]["files"]["accept.py"] == sha(here/"accept.py")
    assert rc == 3 and v["verdict"] == "error" and "does not match its recorded sha256" in v["causes"][0]
    (tmp/"none.json").write_text(json.dumps(dict(c, original=dict(pair, source=dict(pair["source"], path="x")))))
    assert run(tmp/"none.json")[1]["causes"] == ["original source missing: x"]
    # A different lead lane is never compared silently.
    (tmp/"lead.json").write_text(json.dumps(dict(c, lead="GTL")), encoding="utf-8")
    assert run(tmp/"lead.json")[1]["verdict"] in ("error", "inconclusive", "retained reference")
    # The silent-key rule runs through the same keymap code (decision 140); nothing moved, so nothing is silent.
    km = {"schema": "mg.kit.keymap/1", "lanes": {"CLAV": {"ranges": [[0, 127]]}}}
    (tmp/"k.json").write_text(json.dumps(km), encoding="utf-8")
    rc, v = run(tmp/"c.json", "--keymap", str(tmp/"k.json"))
    assert v["silent"]["silent_new"] == 0 and v["silent"]["blocking"] and v["silent"]["receipts"] == "none supplied"
    # The verdict helper refuses an unknown contract schema.
    (tmp/"schema.json").write_text(json.dumps(dict(c, schema="x")), encoding="utf-8")
    assert run(tmp/"schema.json")[1]["verdict"] == "error"
    # MG-3640 E1 end to end: the clavinet collapsed to one pitch (same attacks) against the fixture as O.
    flat_src = tmp/"flat.mgchart"
    text = (root/"tests/fixtures/chart/funk-002.mgchart").read_text(encoding="utf-8")
    for a, b in ((": A3 C#4 D4 E4 [G3 C#4] [G3 C#4] [C#4 E4] [C#4 E4] [C#4 G4] [C#4 G4] E3",
                  ": A3 A3 A3 A3 [G3 A3] [G3 A3] [G3 A3] [G3 A3] [G3 A3] [G3 A3] A3"),
                 (": A3 C#4 D4 E4 E3 [G3 C#4 E4]", ": A3 A3 A3 A3 A3 [E3 G3 A3]"),
                 ("N 1:0.7:A3:94 2:0.6:C#4:80 3:0.6:D4:86 4:2.6:E4:104", "N 1:0.7:A3:94 2:0.6:A3:80 3:0.6:A3:86 4:2.6:A3:104")):
        assert a in text
        text = text.replace(a, b)
    flat_src.write_text(text, encoding="utf-8")
    flat_mid = tmp/"flat.mid"
    subprocess.check_call([cli, "midi-export", flat_src, "--out", flat_mid, "--dialect", "funk", "--credit", "Pair A"])
    flat = {"source": {"path": flat_src.name, "sha256": sha(flat_src)}, "midi": {"path": flat_mid.name, "sha256": sha(flat_mid)}}
    (tmp/"e1.json").write_text(json.dumps(dict(c, final=dict(flat, id="200-s001"), parent=flat)), encoding="utf-8")
    rc, v = run(tmp/"e1.json")
    assert v["e1"]["outcome"] == "fail" and v["e1"]["blocking"] and v["e1"]["delta"] < -0.2 and v["verdict"] != "strict pass"
    assert any(x.startswith("e1_entropy_drop (E1): lead ") for x in v["causes"]) and v["rules_stamp"].endswith("+E1")
    # Grandfathered by --grandfathered, by the built-in list, or report only: reported, never a cause, no +E1.
    (tmp/"gf.txt").write_text("# grandfathered steps\n\n200-s001\n", encoding="utf-8")
    (tmp/"e1b.json").write_text(json.dumps(dict(c, final=dict(flat, id="133-s018"), parent=flat)), encoding="utf-8")
    for contract, extra, source in (("e1.json", ["--grandfathered", str(tmp/"gf.txt")], "grandfathered_file"),
                                    ("e1b.json", [], "builtin_list"), ("e1.json", ["--e1-report-only"], "default_new")):
        rc7, g = run(tmp/contract, *extra)
        assert g["e1"]["outcome"] == "fail" and not g["e1"]["blocking"] and g["e1"]["registration"]["source"] == source
        assert not any("e1_entropy_drop" in x for x in g["causes"]) and not g["rules_stamp"].endswith("+E1"), extra
        assert [x for x in v["causes"] if "e1_entropy_drop" not in x] == g["causes"], extra
    # Hook survival (decisions 161 and 163), report only: a map in Music's format whose hook is O's first 4 clav top notes.
    lead = v["e1"]["lead"]
    top = accept.ev.lead_top_line(mid.read_bytes(), lead)[:4]
    hm = dict(id="002", status="mapped", o_midi_sha256=sha(mid), lead_track=lead, ppq=480,
              hook_intervals=[b[1] - a[1] for a, b in zip(top, top[1:])],
              occurrences=[dict(bar=1, beat=1.0, ticks=[t for t, _ in top], keys=[k for _, k in top])])
    (tmp/"hook.json").write_text(json.dumps(hm), encoding="utf-8")
    for contract, survival, label in (("c.json", 1.0, None), ("e1.json", 0.0, "lead/hook replaced")):
        base = run(tmp/contract)[1]
        rc8, hv = run(tmp/contract, "--hookmap", str(tmp/"hook.json"))
        assert (hv["hook_survival"]["survival"], hv["hook_survival"]["label"]) == (survival, label), hv["hook_survival"]
        assert hv["hook_survival"]["map"] == dict(name="hook.json", sha256=sha(tmp/"hook.json"))
        assert hv["hook_survival"]["matcher"] == accept.ev.MATCH_HOOK and hv["category_matcher"] == accept.ev.MATCH_EDIT
        assert (hv["verdict"], hv["causes"], hv["rules_stamp"]) == (base["verdict"], base["causes"], base["rules_stamp"])
        assert base["hook_survival"].startswith("not measured")
        assert next(r for r in hv["rule_hashes"]["rules"] if r["id"] == "hook_161")["enabled"]
    (tmp/"hook2.json").write_text(json.dumps(dict(hm, o_midi_sha256="0" * 64)), encoding="utf-8")
    assert run(tmp/"c.json", "--hookmap", str(tmp/"hook2.json"))[1]["hook_survival"]["status"] == "map_mismatch"
    assert run(tmp/"c.json", "--hookmap", str(tmp/"none.txt"))[1]["verdict"] == "error"
    # An unreadable --grandfathered file is an error verdict, never a silent "new".
    bad_gf = run(tmp/"e1.json", "--grandfathered", str(tmp/"missing.txt"))[1]
    assert bad_gf["verdict"] == "error" and "rule_hashes" in bad_gf
    # Decision 171: notes may be added or removed; such a candidate fails only on a guard, never on the note count.
    guards = ("gain against", "CHART ", "chain_", "e1_entropy_drop", "register_", "HD1", "pcset30", "bass_line", "legato",
              "held_ratio", "needs_", "silent_new", "chart known terms", "midi known terms", "analyze --all known set",
              "final: not verified", "parent: not verified", "original: not verified", "lead track differs",
              "MIDI chunk layout", "line endings", "source changes outside")
    end = "N 1:0.7:A3:94 2:0.6:C#4:80 3:0.6:D4:86 4:2.6:E4:104"
    for name, line, delta in (("added", "N 1:0.7:A3:94 1.5:0.3:B3:90 2:0.6:C#4:80 3:0.6:D4:86 4:2.6:E4:104", 1),
                              ("removed", "N 1:0.7:A3:94 3:0.6:D4:86 4:2.6:E4:104", -1)):
        text = (root/"tests/fixtures/chart/funk-002.mgchart").read_text(encoding="utf-8")
        assert end in text
        cand_src, cand_mid = tmp/(name + ".mgchart"), tmp/(name + ".mid")
        cand_src.write_text(text.replace(end, line), encoding="utf-8")
        subprocess.check_call([cli, "midi-export", cand_src, "--out", cand_mid, "--dialect", "funk", "--credit", "Pair A"])
        cand = {"source": {"path": cand_src.name, "sha256": sha(cand_src)}, "midi": {"path": cand_mid.name, "sha256": sha(cand_mid)}}
        (tmp/(name + ".json")).write_text(json.dumps(dict(c, final=dict(cand, id="200-s00" + str(delta + 5)),
                                                          parent=dict(pair, spans=[[1, 400]]))), encoding="utf-8")
        rc9, nv = run(tmp/(name + ".json"))
        clav = [k for k in nv["lane_counts"]["lanes"] if k.endswith("Clavinet")][0]
        lane = nv["lane_counts"]["lanes"][clav]
        assert lane["delta"] == lane["cand"] - lane["o"] != 0 and (lane["delta"] > 0) == (delta > 0), lane
        assert nv["records"][1]["attack_count_changed"] and nv["verdict"] in ("retained reference", "inconclusive", "pending")
        assert not any("attack count" in x for x in nv["causes"]), nv["causes"]
        assert all(x.startswith(guards) for x in nv["causes"]), [x for x in nv["causes"] if not x.startswith(guards)]
        assert nv["source"]["outside_spans"] == [] and nv["lane_counts"]["note"].startswith("decision 171")
        assert nv["e1"]["moving_intervals"]["final_source"].startswith("scorer") and nv["e1"]["flags"] == []
    # MG-3628 T013 (FR-7): five separate states; accept.py writes none of private, reversed or installed.
    st = run(tmp/"c.json")[1]["states"]
    assert sorted(st) == ["audio_qualified", "installed", "private", "reversed", "strict"], st
    assert st["strict"] == "retained reference" and st["audio_qualified"] == "not_required"
    assert all(st[k].startswith("unchanged") for k in ("private", "reversed", "installed"))
    assert run(tmp/"bad.json")[1]["states"]["audio_qualified"] == "not judged"
    base = (root/"tests/fixtures/chart/funk-002.mgchart").read_text(encoding="utf-8")

    def candidate(name, text):
        s, m = tmp/(name + ".mgchart"), tmp/(name + ".mid")
        s.write_text(text, encoding="utf-8")
        subprocess.check_call([cli, "midi-export", s, "--out", m, "--dialect", "funk", "--credit", "Pair A"])
        p = {"source": {"path": s.name, "sha256": sha(s)}, "midi": {"path": m.name, "sha256": sha(m)}}
        (tmp/(name + ".json")).write_text(json.dumps(dict(c, final=p, parent=dict(pair, spans=[[1, 400]]))), encoding="utf-8")
        return run(tmp/(name + ".json"))
    # MG-3628 T004 (SC-2 report-only, owner Q2 2026-12-18): a moved hook onset and a nudge of about 16 ms (0.11 of a
    # sixteenth at 92-102 bpm) in the closing hook statement are reported as moved onsets, never a cause; the hook
    # stays "not judged". MG-3607's identity check still fails such moves (core.chart_identity, onset_shift_too_far,
    # onset_shift_in_hook); FR-3 as amended for decisions 128 and 136 keeps them out of the verdict.
    assert end in base
    for name, line in (("hook_onset", end.replace("1:0.7:A3:94", "1.5:0.7:A3:94")),
                       ("nudge16", end.replace("2:0.6:C#4:80", "2.11:0.6:C#4:80"))):
        rc, v = candidate(name, base.replace(end, line))
        assert v["verdict"] != "error" and v["records"][1]["reference"] == "original", v["verdict"]
        assert v["records"][1]["onsets_moved"] >= 1 and v["records"][1]["pitches_changed"] == 0, (name, v["records"][1])
        assert not any(w in x.lower() for x in v["causes"] for w in ("onset", "nudge", "timing", "hook")), (name, v["causes"])
        assert all(x.startswith(guards) for x in v["causes"]), (name, v["causes"])
        assert v["hook"].startswith("not judged"), v["hook"]
    # MG-3628 T009 (SC-2): a lost metric. One section only: longform.transition_smoothness becomes unknown, so the
    # verdict is inconclusive and names the term against both records.
    lines = base.splitlines()
    rc, v = candidate("lost", "\n".join(lines[:lines.index('SECTION "Refrain 1" bars=8')]) + "\n\nEND OF SONG\n")
    assert rc == 3 and v["verdict"] == "inconclusive", v["verdict"]
    for ref in ("parent", "original"):
        assert any(x.startswith("chart known terms differ from %s:" % ref) and "longform.transition_smoothness" in x
                   for x in v["causes"]), v["causes"]
    # MG-3628 T009 (SC-2, FR-6, FR-12): a velocity cell below the lane minimum with no receipt. The sound decision is
    # pending (never pass, never a measured failure) and the symbolic verdict is still given, not a strict pass.
    assert end in base
    rc, v = candidate("quiet", base.replace(end, end.replace("A3:94", "A3:1", 1)))
    assert v["sound"]["decision"] == "pending" and v["sound"]["notes_below_lane_minimum"] >= 1, v["sound"]
    assert v["sound"]["first"] and v["sound"]["why"] == "needs MG-3608 receipts"
    assert rc == 3 and v["verdict"] != "strict pass" and v["states"]["audio_qualified"] == "pending"
    assert v["states"]["installed"].startswith("unchanged")
    # MG-3628 T011 (SC-1): nonmusical negative controls are refused as errors with their named cause, even when the
    # contract pins their hashes.
    (tmp/"text.mid").write_bytes(b"this is not a midi file\n")
    (tmp/"trunc.mid").write_bytes(mid.read_bytes()[:30])
    (tmp/"noise.mid").write_bytes(bytes(range(256)) * 8)
    (tmp/"empty.mgchart").write_bytes(b"")
    (tmp/"prose.mgchart").write_text("A shopping list: eggs, milk, bread.\n", encoding="utf-8")
    for name, s, m, cause in (("text_midi", src, tmp/"text.mid", "Invalid reference MIDI"),
                              ("truncated_midi", src, tmp/"trunc.mid", "Invalid reference MIDI"),
                              ("noise_midi", src, tmp/"noise.mid", "Invalid reference MIDI"),
                              ("swapped", mid, src, "Invalid reference MIDI"),
                              ("empty_source", tmp/"empty.mgchart", mid, "Chart check failed"),
                              ("prose_source", tmp/"prose.mgchart", mid, "Chart check failed")):
        p = {"source": {"path": s.name, "sha256": sha(s)}, "midi": {"path": m.name, "sha256": sha(m)}}
        (tmp/(name + ".json")).write_text(json.dumps(dict(c, final=p)), encoding="utf-8")
        rc, v = run(tmp/(name + ".json"))
        assert rc == 3 and v["verdict"] == "error" and v["causes"][0].startswith("reader failed:") and cause in v["causes"][0], (name, v["causes"])
        assert v["states"]["strict"] == "error" and v["states"]["audio_qualified"] == "not judged", name
    # MG-3684: contract lead "map" reads the pinned industrial lead-lane map; unknown and absent titles, the funk
    # dialect and a malformed title are error verdicts (never a guessed lane); a stale map is refused.
    lane, rec = accept.lead_from_map(dict(title="001", dialect="industrial"))
    assert lane == "LEAD" and rec["state"] == "mapped" and len(rec["map_sha256"]) == 64 and len(rec["source_sha256"]) == 64
    for title, dialect, why in (("009", "industrial", "lead unknown (no SOUND LEAD)"), ("999", "industrial", "absent (unscored)"),
                                ("001", "funk", "industrial only"), ("1", "industrial", "three digits")):
        (tmp/"lm.json").write_text(json.dumps(dict(c, title=title, dialect=dialect, weights="industrial", lead="map")),
                                   encoding="utf-8")
        rc, v = run(tmp/"lm.json")
        assert rc == 3 and v["verdict"] == "error" and why in v["causes"][0], (title, v["causes"])
        assert title != "009" or v["causes"][0] == why, v["causes"]
    # A stale copy: the manifest row no longer matches the file's bytes.
    fake = tmp/"repo"
    (fake/"resources"/"factory"/"industrial").mkdir(parents=True)
    (fake/"resources"/"kit"/"keymaps").mkdir(parents=True)
    real = accept.MANIFEST.parents[1]
    (fake/"resources"/"MANIFEST.json").write_bytes(accept.MANIFEST.read_bytes())
    for rel in ("resources/factory/industrial/lead-lanes.tsv", "resources/kit/keymaps/industrial-full5.json"):
        (fake/rel).write_bytes((real/rel).read_bytes() + b"\n")
    for call in (lambda: accept.lead_from_map(dict(title="001", dialect="industrial"), fake/"resources"/"MANIFEST.json"),
                 lambda: accept.profile_keymap("industrial", fake/"resources"/"MANIFEST.json")):
        try:
            call()
            raise AssertionError("a stale resource was accepted")
        except accept.Error as e:
            assert "stale" in str(e), e
    # MG-3685: the industrial keymap profile is the pinned file; unknown profiles and --keymap with it are refused.
    km = accept.profile_keymap("industrial")
    assert km["schema"] == "mg.kit.keymap/1" and len(km["lanes"]) == 18 and "01 Kick" not in km["lanes"]
    assert km["sources"]["kit"] == "industrial-full5" and km["lanes"]["18 Lead double or harmony"]["shift"] == 12
    try:
        accept.profile_keymap("funk")
        raise AssertionError("unknown profile accepted")
    except accept.Error:
        pass
    (tmp/"k.json").write_text(json.dumps(km), encoding="utf-8")
    both = subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), str(tmp/"c.json"), "--bin-dir", str(folder),
                           "--keymap", str(tmp/"k.json"), "--keymap-profile", "industrial"], capture_output=True)
    assert both.returncode == 2, both.stderr
    # MG-3688: --genre takes the key map from the pinned genre table; the selection record equals the parity file the
    # product's genre_selection_check also matches; funk (no pinned key map) and a weights mismatch are error verdicts;
    # an unknown genre and --genre with a key map option are usage errors; a batch follows the same rules.
    expected = json.loads((root/"tests/fixtures/genre/selection-expected.json").read_text(encoding="utf-8"))
    sel, gkm = accept.select_genre("industrial")
    assert sel == expected["industrial"] and gkm == km, sel
    for g in ("funk", "techno"):
        try:
            accept.select_genre(g)
            raise AssertionError("genre %s selected" % g)
        except accept.Error as e:
            assert str(e) == expected[g]["error"], e
    ind = tmp/"ind.mgchart"
    shutil.copyfile(root/"tests/fixtures/chart/industrial-035.mgchart", ind)
    imid = tmp/"ind.mid"
    subprocess.check_call([cli, "midi-export", ind, "--out", imid, "--dialect", "industrial", "--credit", "Pair I"])
    ipair = {"source": {"path": ind.name, "sha256": sha(ind)}, "midi": {"path": imid.name, "sha256": sha(imid)}}
    ic = dict(c, title="035", weights="industrial", dialect="industrial", lead="LEAD", final=ipair,
              parent=dict(ipair, spans=[[1, 1]]), original=ipair)
    (tmp/"ic.json").write_text(json.dumps(ic), encoding="utf-8")
    rc, v = run(tmp/"ic.json", "--genre", "industrial")
    # The dev fixture's own verdict does not matter here (its reference fails the scorer's range gate); the genre path
    # must accept the contract and record the selection.
    assert v["selection"] == expected["industrial"] and not any("genre" in x for x in v.get("causes", [])), v.get("causes")
    rc, v = run(tmp/"c.json", "--genre", "funk")
    assert rc == 3 and v["verdict"] == "error" and v["causes"] == [expected["funk"]["error"]] and "selection" not in v, v["causes"]
    rc, v = run(tmp/"c.json", "--genre", "industrial")
    assert rc == 3 and v["verdict"] == "error" and "differ from genre industrial" in v["causes"][0], v["causes"]
    for extra in (["--genre", "techno"], ["--genre", "industrial", "--keymap-profile", "industrial"]):
        r = subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), str(tmp/"ic.json"), "--bin-dir", str(folder)]
                           + extra, capture_output=True)
        assert r.returncode == 2, (extra, r.stderr)
    (tmp/"b.json").write_text(json.dumps(dict(schema="mg.suggest.score_batch.input/1", dialect="funk", weights="funk",
                                              lead="CLAV")), encoding="utf-8")
    r = subprocess.run([sys.executable, "-I", "-B", str(here/"accept.py"), "--batch", str(tmp/"b.json"), "--bin-dir",
                        str(folder), "--genre", "funk"], capture_output=True)
    bv = json.loads(r.stdout)
    assert r.returncode == 3 and bv["schema"] == "mg.accept.batch/1" and bv["causes"] == [expected["funk"]["error"]], bv
    # Decision 168: e1_short_lead flags (report only) a lead under 24 moving intervals; in-process with a raised limit.
    import os   # noqa: E402
    os.environ["MG_BIN_DIR"] = str(folder)
    accept.SHORT_LEAD = 10 ** 6
    short = accept.accept(tmp/"c.json", folder)
    assert short["e1"]["flags"] == ["e1_short_lead"] and short["causes"] == v_tie_causes and short["rules_stamp"].endswith("+E1")
    assert isinstance(short["e1"]["moving_intervals"]["final"], int) and short["e1"]["moving_intervals"]["o"] > 24
    # MG-3628 T014 (amendment 006): a below-floor velocity cell clears only on an exact receipt match. The product's
    # key check is stubbed (it is proven in cli.audibility); the planted receipt files decide the exact match.
    accept.SHORT_LEAD = 24
    KIT, MIX, BUILD = "1" * 64, "2" * 64, "3" * 64
    (tmp/"setup.json").write_text(json.dumps(dict(schema="mg.audibility.setup/1", mix_sha256=MIX, template=dict(
        rpp_sha256="4" * 64, fx_state_sha256=KIT, reaper_version="7.86/x64"))), encoding="utf-8")
    asked = []

    def stub(args, **k):
        cells = json.loads(Path(args[args.index("--keys") + 1]).read_text(encoding="utf-8"))["cells"]
        asked.extend(cells)
        rows = [dict(track=x["track"], key=x["key"], velocity=x["velocity"], status=stub.status) for x in cells]
        return subprocess.CompletedProcess(args, 0, json.dumps({"result": {"keys": rows}}).encode(), b"")
    stub.status = "proven"
    low = run(tmp/"quiet.json")[1]["sound"]["first"][0]
    cell = dict(title="fixture", track=low["track"], key=low["key"], trigger=low["key"], velocity=low["velocity"],
                mix_sha256=MIX, cc=dict(cc7=None, cc11=None), keyswitch=None, template=dict(fx_state_sha256=KIT))
    good = dict(cell=cell, verdict="pass", measured_from="wav",
                pins=dict(kit_sha256=KIT, mix_sha256=MIX, probe_binary_sha256=BUILD, probe_script_sha256="5" * 64))
    keymap = {"schema": "mg.kit.keymap/1", "lanes": {low["track"]: {"shift": 0, "ranges": [[0, 127]]}}}

    def judge(name, body, km=keymap, build=BUILD):
        rdir = tmp/("receipts-" + name)
        rdir.mkdir()
        if body is not None:
            (rdir/"r.json").write_text(json.dumps(body), encoding="utf-8")
        got = accept.accept(tmp/"quiet.json", folder, keymap=km, receipts=rdir, setup=tmp/"setup.json", runner=stub,
                            receipt_build_sha=build)
        return got, rdir
    plain = accept.accept(tmp/"quiet.json", folder)
    assert plain["sound"]["decision"] == "pending" and plain["sound"]["receipts"]["refused"][0]["reason"] == "no keymap lane: trigger shift unknown"
    ok, rdir = judge("pass", good)
    s = ok["sound"]
    assert s["decision"] == "proven" and s["uncleared"] == 0 and s["receipts"]["receipt_sha256"] == [sha(rdir/"r.json")], s
    assert (s["receipts"]["build"], s["receipts"]["kit"], s["receipts"]["mix"]) == (BUILD, KIT, MIX)
    assert (ok["verdict"], ok["causes"]) == (plain["verdict"], plain["causes"]), "the sound decision never moves a verdict"
    assert ok["states"]["strict"] == plain["verdict"] and asked[-1]["shift"] == 0 and asked[-1]["keyswitch"] is None
    for name, body, km, build, reason in (
            ("fail", dict(good, verdict="fail"), keymap, BUILD, "verdict"),
            ("keymap", good, {"schema": "mg.kit.keymap/1", "lanes": {low["track"]: {"shift": 12, "ranges": [[0, 127]]}}},
             BUILD, "trigger shift"),
            ("build", good, keymap, "6" * 64, "build"),
            ("kit", dict(good, pins=dict(good["pins"], kit_sha256="7" * 64)), keymap, BUILD, "kit"),
            ("velocity", dict(good, cell=dict(cell, velocity=low["velocity"] + 1)), keymap, BUILD, "none for this cell")):
        got, _ = judge(name, body, km, build)
        r = got["sound"]["receipts"]
        assert got["sound"]["decision"] == "pending" and r["receipt_sha256"] == [], name
        assert r["refused"][0]["reason"] == "no receipt matches exactly: " + reason, (name, r["refused"])
    stub.status = "refused"
    got, _ = judge("product", good)
    assert got["sound"]["decision"] == "pending" and got["sound"]["receipts"]["refused"][0]["reason"] == \
        "the product found no proving receipt"
    stub.status = "proven"
    # Controller state stays unclearable (MG-3678 amendment 001): never asked, never cleared, even with a receipt.
    n = len(asked)
    u = accept.ev.velocity_receipts([dict(track=low["track"], key=low["key"], velocity=low["velocity"], cc7=None, cc11=64)],
                                    "fixture", rdir, None, tmp/"setup.json", keymap, BUILD, stub)
    assert u["cleared"] == [] and len(u["unclearable"]) == 1 and u["unclearable"][0]["reason"] == "controller state"
    assert len(asked) == n and u["asked"] == 0
    rh = {r["id"]: r for r in ok["rule_hashes"]["rules"]}
    assert rh["velocity_3628"]["enabled"] and not rh["velocity_3628"]["blocking_mode"]
    # MG-3628 T002 (amendment 007): the exclusive boundaries, on both sides. A gain of exactly 1e-9 (CHART or MIDI) is
    # not above it and fails against both records; the next float above passes. A CHART score of exactly 0.90 is not
    # above the goal; the next float above is. Scores are planted per (source, MIDI) key; three exports of the same
    # chart differ only in their credit, so their notes, guards and known terms are equal.
    pairs = {}
    for k in ("original", "parent", "final"):
        m = tmp/("edge-%s.mid" % k)
        subprocess.check_call([cli, "midi-export", src, "--out", m, "--dialect", "funk", "--credit", "Edge " + k],
                              stderr=subprocess.DEVNULL)
        pairs[k] = {"source": {"path": src.name, "sha256": sha(src)}, "midi": {"path": m.name, "sha256": sha(m)}}
    ec = dict(c, final=pairs["final"], parent=dict(pairs["parent"], spans=[[1, 1]]), original=pairs["original"])
    planted = accept.suggest(cli, ec, accept.pinned(tmp, pairs["original"], "original"))

    def edge(scores):
        docs = {}
        for k, (chart, midi) in scores.items():
            d = json.loads(json.dumps(planted))
            d["chart"]["score"], d["midi"]["score"] = chart, midi
            docs[(pairs[k]["source"]["sha256"], pairs[k]["midi"]["sha256"])] = d
        return accept.verdict(ec, tmp, folder, scored=docs, edit_sizes=False, parents=registered)
    # MG-3702: a strict pass needs the official reading, so O is checked against a planted registered parent list.
    (tmp/"edge-parents.json").write_text(json.dumps([dict(id=ec["title"], source_sha256=pairs["original"]["source"]["sha256"],
                                                          midi_sha256=pairs["original"]["midi"]["sha256"])]), encoding="utf-8")
    registered = accept.load_parents(tmp/"edge-parents.json")
    up = lambda x: math.nextafter(x, 1.0)
    for side in (0, 1):
        for gain, strict in ((accept.FLOOR, False), (up(accept.FLOOR), True)):
            fin = [0.5, 0.5]
            fin[side] = gain
            ev = edge({"original": (0.0, 0.0), "parent": (0.0, 0.0), "final": tuple(fin)})
            name = ("chart", "midi")[side]
            assert all(r["delta"][name] == gain for r in ev["records"]), ev["records"]
            assert [r["strict_gain"] for r in ev["records"]] == [strict, strict], (name, gain)
            assert sum(x.startswith("gain against") for x in ev["causes"]) == (0 if strict else 2), ev["causes"]
    for chart, strict in ((accept.GOAL, False), (up(accept.GOAL), True)):
        ev = edge({"original": (0.5, 0.5), "parent": (0.6, 0.6), "final": (chart, 0.9)})
        assert all(r["strict_gain"] for r in ev["records"]) and (ev["verdict"] == "strict pass") == strict, ev["causes"]
        assert any(x.startswith("CHART 0.900000000000000 is not above 0.90") for x in ev["causes"]) != strict
# The E1 measure, its fixtures and the registration order (run here so cli.chart_accept covers it in CTest).
subprocess.check_call([sys.executable, "-I", "-B", str(here/"tests"/"entropy_rule_test.py"), "--bin-dir", str(folder)])
print("accept_test: OK")
