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
    assert sum("gain against" in x for x in v["causes"]) == 2 and len(v["records"]) == 2
    assert v["sound"]["decision"] == "not_required" and v["silent"].startswith("not measured")
    assert v["states"]["installed"].startswith("unchanged") and v["hook"].startswith("not judged")
    assert all(r["full_terms_changed"] == [] and r["attack_count_changed"] == [] for r in v["records"])
    # The parent chain is walked from O: the final step does not beat its parent (a tie), the first failure.
    assert v["chain"]["first_failure"] == {"step": "final", "codes": ["chain_not_improving"]}
    assert [r["step"] for r in v["chain"]["steps"]] == ["final"] and "chain_not_improving at final" in v["causes"]
    # RG7 is stamped and blocking by default; the tie moves no register, so --register-report-only changes nothing.
    assert v["rules_stamp"] == accept.RULES_STAMP == "128-142+RG7+HD1" and v["register"]["codes"] == [] and not v["register"]["rule"]["report_only"]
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
        assert ro[part]["rule"][key] and ro["rules_stamp"] == "128-142+RG7", flag
        assert (rc3, ro["verdict"], ro["causes"]) == (rc, v["verdict"], v["causes"]), flag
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
    assert v["rules_stamp"] == "128-142+RG7+HD1"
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
print("accept_test: OK")
