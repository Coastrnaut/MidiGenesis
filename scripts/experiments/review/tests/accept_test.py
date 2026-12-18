"""MG-3628: accept.py verdicts on the repository's funk fixture (the four private strict passes run by hand)."""
import json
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
    # MG-3691: no trace refuses the gen171 label, but unchanged counts give no attack-count cause.
    assert (v["gen171"]["label"], v["gen171"]["reason"]) == ("refused", "no edit trace")
    assert v["gen171"]["attack_count"]["blocking"] == [] and not any("attack count" in x for x in v["causes"])
    # The parent chain is walked from O: the final step does not beat its parent (a tie), the first failure.
    assert v["chain"]["first_failure"] == {"step": "final", "codes": ["chain_not_improving"]}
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
    # Decision 171: notes may be added or removed by proven generator output only (MG-3691). A hand-edited candidate
    # with no edit trace fails on its guards and, against the parent, on the attack-count rule (label refused).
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
        assert [x for x in nv["causes"] if "attack count" in x] == [
            "attack count changed against parent on %s (MG-3691 label refused: no edit trace)" % clav], nv["causes"]
        assert nv["verdict"] == "inconclusive" and nv["gen171"]["attack_count"]["original"] == [clav]
        assert all(x.startswith(guards + ("attack count changed against parent",)) for x in nv["causes"]), nv["causes"]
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
def lane_notes(chart, lane):
    """A lane's full notes in absolute ticks from the per-section extracts (crossing notes once)."""
    notes = []
    count = sum(l.startswith("SECTION ") for l in Path(chart).read_text(encoding="utf-8").splitlines())
    for section in range(1, count + 1):
        p = subprocess.run([str(cli), "chart-extract", str(chart), "--dialect", "funk", "--lane", lane, "--section",
                            str(section), "--boundary-policy", "preserve"], capture_output=True)
        if p.returncode == 0:
            part = json.loads(p.stdout)
            notes += [dict(n, start=n["start"] + part["begin_tick"]) for n in part["request"]["notes"]]
            notes += [n for n in part["request"]["locked_notes"] if n not in notes]
    return notes


# MG-3691: the decision-171 label from the edit traces. Planted generator output: a chart-replace of the BASS lane that
# adds one note, its directive op set to a catalogue generator id (no strategy changes the fixture's note counts).
with tempfile.TemporaryDirectory(prefix="mg-3691-") as tmp:
    tmp = Path(tmp)
    call = lambda *a: json.loads(subprocess.check_output([str(cli)] + [str(x) for x in a], stderr=subprocess.DEVNULL))
    src, mid = tmp/"parent.mgchart", tmp/"parent.mid"
    shutil.copyfile(root/"tests/fixtures/chart/funk-002.mgchart", src)
    subprocess.check_call([cli, "midi-export", src, "--out", mid, "--dialect", "funk"], stderr=subprocess.DEVNULL)
    bass = lane_notes(src, "BASS")
    s3 = call("chart-extract", src, "--dialect", "funk", "--lane", "BASS", "--section", "3", "--boundary-policy", "preserve")
    track = s3["track"]
    gen = dict(start=s3["begin_tick"] + 7, duration=30, pitch=45, velocity=90)

    def replace(base, notes, name, op=None):
        req = tmp/(name + ".req.json")
        req.write_text(json.dumps(dict(schema="mg.chart.replace/1", dialect="funk", source_sha256=sha(base),
                                       lanes=[dict(lane="BASS", notes=notes)])), encoding="utf-8")
        out, m, trace = tmp/(name + ".mgchart"), tmp/(name + ".mid"), tmp/(name + ".trace.json")
        answer = call("chart-replace", req, "--base", base, "--out", out)
        for s in answer["scopes"] if op else []:
            for d in s["edit_trace"]["directives"]:
                d["op"] = op
        trace.write_text(json.dumps(answer), encoding="utf-8")
        subprocess.check_call([cli, "midi-export", out, "--out", m, "--dialect", "funk"], stderr=subprocess.DEVNULL)
        return out, m, trace

    def contract(final, traces, name):
        two = lambda s, m: {"source": {"path": s.name, "sha256": sha(s)}, "midi": {"path": m.name, "sha256": sha(m)}}
        c = dict(schema="mg.accept.contract/1", title="fixture", weights="funk", dialect="funk", lead="CLAV",
                 final=two(*final[:2]), parent=two(src, mid), original=two(src, mid))
        if traces is not None:
            c["traces"] = [t if isinstance(t, dict) else {"path": t.name, "sha256": sha(t)} for t in traces]
        (tmp/(name + ".c.json")).write_text(json.dumps(c), encoding="utf-8")
        return tmp/(name + ".c.json")
    cause = lambda v: [x for x in v["causes"] if x.startswith("attack count changed against parent")]
    g = replace(src, bass + [gen], "gen", op="bass_walking")
    # Pure generator output: gen171, the lane exempt, no attack-count cause; counts against O reported only.
    rc, v = run(contract(g, [g[2]], "pure"))
    g1 = v["gen171"]
    assert (g1["label"], g1["generators"], g1["reason"], g1["source"]) == ("gen171", ["bass_walking"], None, "contract"), g1
    assert g1["exempt_lanes"] == [track] and g1["attack_count"]["parent"] == [track] and not cause(v), v["causes"]
    assert g1["attack_count"]["original"] == [track] and g1["edits"] == 1 and g1["traces"] == [sha(g[2])]
    assert v["rules_stamp"] == accept.RULES_STAMP + "+E1", "the stamp is unchanged (FR-012)"
    rh = {r["id"]: r for r in v["rule_hashes"]["rules"]}
    assert rh["gen171_3691"]["enabled"] and rh["gen171_3691"]["blocking_mode"]
    # The same trace through --trace when the contract names none.
    rc, v = run(contract(g, None, "flag"), "--trace", str(g[2]))
    assert (v["gen171"]["label"], v["gen171"]["source"]) == ("gen171", "--trace") and not cause(v)
    # Post edits after generation (a later non-generator replace of the generated note): re-pitched and shortened keep
    # the attack-count rule by default and not under --post-edit-policy allow; a velocity change is not a post edit.
    for name, change, field in (("repitch", dict(pitch=47), "pitch"), ("shorten", dict(duration=20), "duration")):
        later = replace(g[0], bass + [dict(gen, **change)], name)
        c2 = contract(later, [g[2], later[2]], name)
        rc, v = run(c2)
        g1 = v["gen171"]
        assert g1["label"] == "gen171+post-edit" and g1["post_edit_count"] == 1 and g1["exempt_lanes"] == [], (name, g1)
        pe = g1["post_edits"][0]
        assert (pe["fields"], pe["op"], pe["kind"], pe["track"]) == ([field], "replace", "changed", track), pe
        assert pe["before"][field] == gen["duration" if field == "duration" else "pitch"] and v["verdict"] == "inconclusive"
        assert cause(v) == ["attack count changed against parent on %s (MG-3691 label gen171+post-edit: post-edit "
                            "policy keep-attack-count)" % track], cause(v)
        rc, v = run(c2, "--post-edit-policy", "allow")
        assert (v["gen171"]["label"], v["gen171"]["policy"], v["gen171"]["post_edit_count"]) == (
            "gen171+post-edit", "allow", 1) and not cause(v), v["gen171"]
    louder = replace(g[0], bass + [dict(gen, velocity=100)], "louder")
    rc, v = run(contract(louder, [g[2], louder[2]], "louder"))
    assert v["gen171"]["label"] == "gen171" and v["gen171"]["edits"] == 2 and not cause(v), v["gen171"]
    # No generator directive: label none, the attack-count rule applies.
    plain = replace(src, bass + [gen], "plain")
    rc, v = run(contract(plain, [plain[2]], "plain"))
    assert v["gen171"]["label"] == "none" and cause(v) == ["attack count changed against parent on %s (MG-3691 label "
                                                            "none: lane not edited by a generator)" % track], cause(v)
    # No trace, a wrong hash, an unreadable file, a non-joining trace: refused with the reason, never an error verdict.
    junk = tmp/"junk.json"
    junk.write_text("{not json", encoding="utf-8")
    other = replace(src, bass + [dict(gen, pitch=40)], "other", op="bass_walking")
    for name, traces, reason in (
            ("missing", None, "no edit trace"),
            ("hash", [{"path": g[2].name, "sha256": "0" * 64}], "trace gen.trace.json does not match its recorded sha256"),
            ("gone", [{"path": "nope.json", "sha256": "0" * 64}], "trace nope.json missing"),
            ("junk", [junk], "trace junk.json is not an edit trace"),
            ("apart", [other[2]], "the traces do not join the parent to the final"),
            ("extra", [g[2], other[2]], "the traces do not join the parent to the final")):
        rc, v = run(contract(g, traces, name))
        assert v["verdict"] == "inconclusive" and (v["gen171"]["label"], v["gen171"]["reason"]) == ("refused", reason), \
            (name, v["gen171"])
        assert cause(v) == ["attack count changed against parent on %s (MG-3691 label refused: %s)" % (track, reason)]
    # Going forward only (research review): a step registered at or before MG3691_SINCE keeps its verdict; the cause
    # becomes a report-only "would be" note. Registered after the cut, or not registered, the rule blocks.
    assert v["gen171"]["scope"] == dict(applies=True, registered_utc=None, since=accept.MG3691_SINCE,
                                        note="no step.json beside the MIDI") and v["gen171"]["ancestors"] == []
    rec = tmp/"step.json"
    for utc, applies in (("2026-12-17T20:00:00Z", False), (accept.MG3691_SINCE, False), ("2026-12-18T07:00:00Z", True)):
        rec.write_text(json.dumps(dict(step="fixture-s001", utc=utc, rules="128-142+RG7", midi_sha256=sha(plain[1]))),
                       encoding="utf-8")
        rc, v = run(contract(plain, [plain[2]], "plain"))
        g1 = v["gen171"]
        assert (g1["scope"]["applies"], g1["scope"]["registered_utc"]) == (applies, utc), g1["scope"]
        want = ["attack count changed against parent on %s (MG-3691 label none: lane not edited by a generator)" % track]
        assert cause(v) == (want if applies else []), cause(v)
        assert ("would_be" in g1) == (not applies) and (applies or g1["would_be"] == "would be inconclusive under "
                                                        "MG-3691: " + want[0]), g1
    rec.unlink()
    # Ancestors (the chain, then a parent other than O): the rule version each was judged under, from its registration
    # time; reported, never re-judged. Here the parent is the planted generator step, registered before the cut.
    cc = json.loads(contract(plain, [plain[2]], "plain").read_text(encoding="utf-8"))
    cc["parent"] = dict(source={"path": g[0].name, "sha256": sha(g[0])}, midi={"path": g[1].name, "sha256": sha(g[1])},
                        id="fixture-s000")
    (tmp/"anc.c.json").write_text(json.dumps(cc), encoding="utf-8")
    rec.write_text(json.dumps(dict(step="fixture-s000", utc="2026-12-17T20:00:00Z", rules="128-142+RG7",
                                   midi_sha256=sha(g[1]))), encoding="utf-8")
    rc, v = run(tmp/"anc.c.json")
    assert v["gen171"]["ancestors"] == [dict(step="fixture-s000", registered_utc="2026-12-17T20:00:00Z",
                                             rules_stamp="128-142+RG7", judged_under="earlier",
                                             note="ancestor unverified under MG-3691")], v["gen171"]["ancestors"]
    rec.unlink()
    print("MG-3691 gen171 label from edit traces: pure, flag, post edits, policy, none, refusals, cut, ancestors OK",
          flush=True)
# The E1 measure, its fixtures and the registration order (run here so cli.chart_accept covers it in CTest).
subprocess.check_call([sys.executable, "-I", "-B", str(here/"tests"/"entropy_rule_test.py"), "--bin-dir", str(folder)])
print("accept_test: OK")
