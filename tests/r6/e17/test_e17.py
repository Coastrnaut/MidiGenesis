"""research.r6_e17 (MG-785, R6-055): the E17 seam baseline analysis on a simulated studio CLI only.

Every seam value comes from planted envelopes and planted SMF bytes written by the simulator; no product binary is
started (research binding condition 2026-12-06: no seam metric or `studio analyze` on MG-760/MG-766 output before seam
deviation 3). Planted cases cover each pre-run ruling (B1, B3, M4a, M6, related pairs, MG-766 off, sep/1, the
exploratory set hash and the route refusal); hand-computed numbers are compared to 1e-9.
"""
import ast
import hashlib
import importlib.util
import json
import os
import re
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import freeze  # noqa: E402
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import entry_plant as EP  # noqa: E402
import oracle_runner  # noqa: E402  (MG-963: moved runner names from the evidence.r7_oracle_runner export)
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

ANALYSIS = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e17" / "analysis.py"  # MG-932 B2: the oracle export
# Chore C21 (research condition 9): the seams block of real `studio analyze --all` output on a development song
# (tests/fixtures/album/01_ignition.mgl, seed 20261203, humanize off, groove 0); per-track note lists dropped for size.
REAL_SEAMS = json.loads((Path(__file__).parent / "fixtures" / "seams-01_ignition.json").read_text(encoding="utf-8"))
SONGS = [f"main-{i:02d}" for i in range(1, 25)]
PPQ, BAR = 480, 1920
SEEDS = [20261203, 20261204, 20261205, 20261206, 20261207]
# The MG-891 catalog: --input and --seed are global studio options, so no command lists them in its params_schema.
FULL_PARAMS = {"snapshot": {p: {} for p in ("out", "humanize", "groove")},
               "analyze": {p: {} for p in ("all", "seeds", "engine_mode", "humanize", "groove")}}


def load():
    spec = importlib.util.spec_from_file_location("e17_analysis", ANALYSIS)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def catalog(modes=("default", "boundary-aware"), drop=None):
    cmds = []
    for cid, props in FULL_PARAMS.items():
        props = dict(props)
        if cid == "snapshot":
            props["engine_mode"] = {"enum": list(modes)}
        if drop and drop[0] == cid:
            props.pop(drop[1], None)
        cmds.append({"id": cid, "params_schema": {"properties": props}})
    return {"ok": True, "result": {"commands": cmds}}


def varlen(n):
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.insert(0, (n & 0x7F) | 0x80)
        n >>= 7
    return bytes(out)


def smf_bytes(bars):
    """One track, 4/4 at PPQ 480: bar j holds bars[j] onsets of 120 ticks each."""
    events = []
    for j, count in enumerate(bars):
        for k in range(count):
            on = j * BAR + k * (BAR // count)
            events += [(on, b"\x90\x3c\x40"), (on + 120, b"\x80\x3c\x00")]
    events.sort(key=lambda e: (e[0], e[1][0] == 0x90))
    body, last = b"", 0
    for t, ev in events:
        body += varlen(t - last) + ev
        last = t
    body += b"\x00\xff\x2f\x00"
    return (b"MThd" + (6).to_bytes(4, "big") + (0).to_bytes(2, "big") + (1).to_bytes(2, "big")
            + PPQ.to_bytes(2, "big") + b"MTrk" + len(body).to_bytes(4, "big") + body)


BARS = [4, 5, 6, 7, 8]  # bar k (1..4) starts boundary k: a = (4 + k) / 4, b = (3 + k) / 4, relative 1 / (4 + k)


class Sim:
    """A simulated studio CLI and runner context. `plant(song, seed, mode, kind, env)` may change an envelope."""

    def __init__(self, tmp, cat=None, seeds=None, plant=None, crash=(), smf_plant=None, plant_route=None,
                 no_counts=False, plans=None, strategy_catalog=True):
        self.root, self.out_dir = tmp, tmp / "out"
        self.out_dir.mkdir(parents=True, exist_ok=True)
        self.bin_dirs, self.seeds = {"release": tmp}, list(seeds or SEEDS + [20261208])
        self.cat = cat or catalog()
        self.plant, self.crash, self.smf_plant = plant, set(crash), smf_plant
        self.plant_route = plant_route  # plants on the snapshot envelope (kind snapshot)
        self.no_counts = no_counts  # C14: this build's envelopes carry no transition_counts
        self.calls, self.excluded, self.checks = [], [], []
        songs = tmp / "tests/fixtures/r6/main/songs"
        songs.mkdir(parents=True, exist_ok=True)
        for s in SONGS:  # hand-built dev plans (never the pinned R6-004 text); `plans` plants extra lines
            (songs / f"{s}.mgl").write_text("MGL 1\n" + (plans or {}).get(s, ""), encoding="utf-8")
        if strategy_catalog:  # the generated strategy catalog (engine registry) the plan scan reads
            cat_path = tmp / "docs/lab/reference/catalog/strategies.md"  # the name the old analysis reads
            cat_path.parent.mkdir(parents=True, exist_ok=True)
            cat_path.write_bytes((REPO / "tests/resources/generated/reference/catalog/strategies.md").read_bytes())

    def check(self, *a):
        self.checks.append(a)

    def exclude(self, unit, reason):
        self.excluded.append((unit, reason))

    def log(self, note):
        pass

    def studio(self, config, program, args, request=None, timeout=300):
        assert program == "midigenesis_ws" and config == "release"
        args = [str(a) for a in args]
        self.calls.append(args)
        if args == ["--help"]:
            return 0, self.cat
        opt = {args[i]: args[i + 1] for i in range(1, len(args) - 1) if args[i].startswith("--")}
        song, mode = Path(opt["--input"]).stem, opt["--engine-mode"]
        seed = int(opt["--seed"])  # MG-891: the global --seed selects the realisation
        variant = "e17-transition-variants" in opt["--input"]
        real = {"source": "mgl_plan", "seed": seed, "engine_mode": mode, "humanize": "off", "groove": 0,
                "notes_sha256": "n" * 64}  # the notes the realisation holds (the planted seams report the same)
        if (song, seed, mode, args[0]) in self.crash:
            return None, None
        if args[0] == "snapshot":
            data = smf_bytes(BARS)
            if self.smf_plant:
                data = self.smf_plant(song, seed, mode, data)
            Path(opt["--out"]).write_bytes(data)
            env = {"ok": True, "result": {"written": opt["--out"], "realisation": dict(real),
                                          "output": {"overlap_rewrites": 2 if song == "main-13" else 0}}}
            if self.plant_route:
                self.plant_route(song, seed, mode, "snapshot", env, variant)
            return 0, env
        unhum = opt.get("--humanize") == "off"  # the .mgl route never humanises: both calls report humanize off
        env = {"ok": True, "result": {"seams": seams(song, mode, variant), "report": {"metrics": [  # the real shape
            {"id": "seam.pitch_jump", "value": 0.4, "unknown": False},
            {"id": "m.flow", "value": 0.51 if mode == "boundary-aware" else 0.5, "unknown": False}]},
            "realisation": dict(real), "warnings": []}}
        if not self.no_counts:
            env["result"]["transition_counts"] = {"transition.tr_lift": 3 if variant and mode == "boundary-aware" else 0}
        if self.plant:
            self.plant(song, seed, mode, "unhumanised" if unhum else "default", env, variant)
        return 0, env


def seams(song, mode, variant):
    i = SONGS.index(song)
    ba = mode == "boundary-aware"
    subs = ["PAC", "HC", None, "DC"] if ba and i < 20 else ["PAC", "none", None, "PC"]
    hc = (0.3 if ba else 0.2) + (0.1 if variant and ba else 0.0)
    tracks = [{"index": 0, "name": "LEAD", "identity_sha256": f"id-{song}", "notes_sha256": "l" * 64}]
    if variant:  # the TRANSITION track responds to boundary-aware mode except on main-07 (planted inactive)
        tracks.append({"index": 1, "name": "TRANSITION", "identity_sha256": f"tid-{song}",
                       "notes_sha256": ("a" if ba and song != "main-07" else "b") * 64})
    rows = []
    for k in range(1, 5):
        rows.append({"index": k, "tick": k * BAR, "bar": k + 1, "section_before": f"S{k}", "section_after": f"S{k + 1}",
                     "cadence_subtype": subs[k - 1],
                     "values": {"seam.pitch_jump": 3 if ba else 5, "seam.harmonic_continuity": hc,
                                "seam.density_step": 1 / (4 + k), "seam.cadence_at_boundary": 0},
                     "unknown": {}})
    return {"schema": "mg.seam_report/2", "boundaries": rows, "cadence_scope": "monophonic_tracks",
            "cadence_scope_flags": [], "cadence_quantisation_guard": "v2_onset_pre1",
            "cadence_voice_separation": "none (planted: no voice separation)",  # chore C29: the key is always printed
            "song": {"seam.cadence_at_boundary": {"value": 0.0}},
            "scored_notes": {"notes_sha256": "n" * 64, "tracks": tracks}}


class Entry:
    id, confirmatory = "E17", True


def run(mod, **kw):
    tmp = Path(tempfile.mkdtemp(prefix="r6-e17-"))
    try:
        sim = Sim(tmp, **{k: v for k, v in kw.items() if k != "variants"})
        if kw.get("variants"):
            kw["variants"](tmp)
        res = mod.analyze(sim)
        raw = sim.out_dir / "raw.json"
        sim.raw = json.loads(raw.read_text(encoding="utf-8")) if raw.is_file() else None
        return res, sim
    finally:
        cleanup_temp(tmp)


def plant_variants(tmp, tamper=None):
    folder = tmp / "docs/lab/round6/e17-transition-variants"
    folder.mkdir(parents=True, exist_ok=True)
    lines = []
    for s in SONGS:
        data = f"MGL 1\nTRACK TRANSITION {s}\n".encode("utf-8")
        (folder / f"{s}.mgl").write_bytes(data)
        lines.append(f"{hashlib.sha256(data).hexdigest()}  {s}.mgl")
    man = ("\n".join(lines) + "\n").encode("utf-8")
    (folder / "manifest.sha256").write_bytes(man)
    if tamper == "plan":
        (folder / "main-05.mgl").write_bytes(b"changed\n")
    return hashlib.sha256(man).hexdigest()


def close(a, b):
    return a is not None and b is not None and abs(a - b) <= 1e-9


def p_keys(obj, path=""):
    if isinstance(obj, dict):
        for k, v in obj.items():
            if freeze.P_WORD.fullmatch(str(k)) and isinstance(v, (int, float)):
                yield f"{path}{k}"
            yield from p_keys(v, f"{path}{k}.")
    elif isinstance(obj, list):
        for i, v in enumerate(obj):
            yield from p_keys(v, f"{path}{i}.")


def main() -> int:
    fails, count = [], 0

    def expect(cond, what):
        nonlocal count
        count += 1
        if not cond:
            fails.append(what)
            print("FAIL:", what)

    mod = load()
    reg = json.loads((REPO / "scripts/experiments/multiplicity_registry.json").read_text(encoding="utf-8"))
    expect(mod.VARIANT_SET_SHA256 == "aa7fac016fe0e09b1eac2cf5f9847139bfc8ceca3f81ba54dc7b604630db585c",
           "exploratory set hash equals the deviation-log value")
    expect(mod.SEEDS == SEEDS and mod.MDE == 0.55 and mod.MARGIN == 0.05, "pinned seeds, MDE and margin")

    # US1 / B3 / B1: the base case (20 songs +0.25, 4 songs 0)
    res, sim = run(mod)
    pb = res.get("primary", {})
    expect(res["outcome"] == "support", f"base case supports: {res.get('outcome')} {res.get('reason')}")
    expect(close(pb.get("p_raw"), 2.0 ** -20), f"exact one-sided Wilcoxon p = 2^-20: {pb.get('p_raw')}")
    expect(close(pb.get("estimate"), 0.25) and pb.get("n_units") == 24, f"HL shift 0.25 over 24 songs: {pb}")
    expect(pb.get("interval") and 0.0 <= pb["interval"][0] <= pb["interval"][1] <= 0.25, f"CI in [0, 0.25]: {pb}")
    expect(close(pb["by_song"]["main-01"]["default"], 0.25) and close(pb["by_song"]["main-01"]["boundary-aware"], 0.5),
           "B3: PAC/IAC/HC from the subtype; PC, DC, none and undefined count 0; registry song value ignored")
    expect(pb["fallback_sign_counts"] == {"positive": 20, "negative": 0, "zeros": 4}, "sign-test counts reported")
    expect(oracle_runner.load().validate(res, Entry, reg) == [], f"result passes the runner validation: {oracle_runner.load().validate(res, Entry, reg)}")
    an = [a for a in sim.calls if a[:1] == ["analyze"] and "--engine-mode" in a]
    expect(an and all("--seed" in a and "--seeds" not in a for a in an), "every plan analyze passes --seed S (no --seeds)")
    expect(len([a for a in an if "--humanize" in a]) == 240 and all(a[a.index("--humanize") + 1] == "off" for a in an
                                                                    if "--humanize" in a)
           and not any("on" in a for a in sim.calls), "scored analyses name humanize off; no --humanize on anywhere")
    expect(len([a for a in an if "--humanize" not in a]) == 240, "one default user realisation per unit (step 6)")
    expect(all("--seed" in a for a in sim.calls if a != ["--help"]), "every call passes --seed explicitly")
    expect(res["identity_check"] == "holds by construction", f"step 6 reported: {res.get('identity_check')}")
    ov = res.get("smf_overlap_rewrites") or {}
    expect(ov.get("by_song") == {"main-13": 20} and ov.get("total") == 20 and ov.get("units_reported") == 240,
           f"shortened same-pitch overlaps counted per song (2 x 5 seeds x 2 modes) and in total: {ov}")
    sc = [a for a in sim.calls if a[:1] == ["snapshot"]]
    expect(len(sc) == 240 and all(a[a.index("--humanize") + 1] == "off" and a[a.index("--groove") + 1] == "0"
                                  for a in sc), "M4a: 240 unhumanised snapshots (24 x 5 x 2)")
    d = res["definability"]
    expect(close(d["undefined_share_shift"]["estimate"], 0.0) and not d["moved"], "undefined share unchanged")
    expect(close(res["defined_only"]["estimate"], 1 / 3), f"defined-only: (2-1)/3 = 1/3: {res['defined_only']}")
    expect(close(res["bounds"]["worst_case"]["estimate"], 0.0) and close(res["bounds"]["best_case"]["estimate"], 0.5),
           f"bounds: worst 0.5-0.5 = 0 and best 0.75-0.25 = 0.5 (20 songs): {res['bounds']}")
    sens = res["sensitivity"]
    expect(sens["result"]["n_units"] == 20 and sens["without_related_pairs"] == [["main-02", "main-03"],
                                                                                 ["main-13", "main-15"]],
           "sensitivity row without the related pairs (n = 20)")
    rows = {r["id"]: r for r in res["secondaries"]}
    expect(close(rows["E17.secondary.pitch_jump_semitones"]["estimate"], -2.0), "M6 pitch jump raw semitones -2")
    expect(close(rows["E17.secondary.harmonic_continuity"]["estimate"], 0.1), "harmonic continuity +0.1")
    expect(close(rows["E17.secondary.density_step_signed"]["estimate"], 0.0)
           and close(rows["E17.secondary.density_step_abs"]["estimate"], 0.0), "density step signed and abs diffs 0")
    expect(rows["E17.secondary.pitch_jump_semitones"]["test"].endswith("two-sided"), "secondaries two-sided")
    ni = rows.get("E17.secondary.noninferiority.m.flow", {})
    expect(close(ni.get("estimate"), 0.01) and ni.get("equivalent") is True, f"TOST margin 0.05: {ni}")
    expect("E17.secondary.noninferiority.seam.pitch_jump" not in rows, "seam metrics are not within-section metrics")
    expect(set(res["by_construction"]) >= {"seam.closing_tonic", "seam.closing_long_note", "seam.density_step"},
           "by_construction labels")
    expect(res["mg766_changed"] == [] and "R6-200" in res["attribution"], "MG-766 inactive; R6-200 attribution")
    expect(res["exploratory"]["status"] == "not_run", "variant folder missing -> exploratory not_run")
    expect(not [k for k in p_keys(res) if not re.match(r"^(primary\.p_raw|secondaries\.\d+\.p_raw)$", k)],
           f"only registered p keys: {list(p_keys(res))[:5]}")

    # density from the SMF: a - b per quarter note (bar k: (4 + k) / 4 vs (3 + k) / 4)
    recs = []
    sim2 = Sim(Path(tempfile.mkdtemp(prefix="r6-e17-")))
    r = mod.realise(sim2, str(sim2.root / "tests/fixtures/r6/main/songs/main-01.mgl"), "main-01", SEEDS[0], "default",
                    "original")
    recs.append(r)
    expect(all(close(b["density_step_signed"], 0.25) and close(b["density_step_abs"], 0.25) for b in r["boundaries"]),
           f"signed density a - b = 0.25 notes per beat at every boundary: {r['boundaries']}")
    cleanup_temp(sim2.root)

    def wrong_density(song, seed, mode, kind, env, variant):
        if song == "main-04":
            env["result"]["seams"]["boundaries"][0]["values"]["seam.density_step"] = 0.9
    res, _ = run(mod, plant=wrong_density)
    expect(any("0.9" in p for p in res["density_problems"]), "density cross-check flags a report/SMF mismatch")

    # contrary and null
    def worse(song, seed, mode, kind, env, variant):
        if mode == "boundary-aware":
            env["result"]["seams"]["boundaries"][0]["cadence_subtype"] = "none"
            env["result"]["seams"]["boundaries"][1]["cadence_subtype"] = "none"
    res, _ = run(mod, plant=worse)
    expect(res["outcome"] == "contrary" and close(res["primary"]["estimate"], -0.25), f"contrary: {res.get('primary')}")

    def same(song, seed, mode, kind, env, variant):
        if mode == "boundary-aware":
            env["result"]["seams"]["boundaries"][1]["cadence_subtype"] = "none"
    res, _ = run(mod, plant=same)
    expect(res["outcome"] == "null" and close(res["primary"]["p_raw"], 1.0), "null when nothing changes")

    # B1 definability confound: the boundary-aware arm defines more boundaries, the defined-only shift is 0
    def definable(song, seed, mode, kind, env, variant):
        b = env["result"]["seams"]["boundaries"]
        if mode == "boundary-aware":
            b[1]["cadence_subtype"], b[2]["cadence_subtype"] = "none", "PAC"
        else:
            b[1]["cadence_subtype"] = None
    res, _ = run(mod, plant=definable)
    expect(res["definability"]["moved"] and res["outcome"] == "null" and res.get("reason") == "definability_confound",
           f"B1 definability confound -> null: {res.get('outcome')} {res.get('reason')} {res['definability']}")

    # M4a assertion missing; note identity void
    res, _ = run(mod, plant=lambda s, sd, m, k, env, v: env["result"]["realisation"].update(humanize=True)
                 if (s, sd, k) == ("main-07", SEEDS[2], "unhumanised") else None)
    expect(res["outcome"] == "not_estimable" and res["reason"] == "m4a_assertion_missing" and res["coverage"],
           "M4a: humanize not asserted off -> not_estimable")
    res, _ = run(mod, plant_route=lambda s, sd, m, k, env, v: env["result"]["realisation"].update(seed=1)
                 if (s, sd, k) == ("main-04", SEEDS[1], "snapshot") else None)
    expect(res["reason"] == "m4a_assertion_missing", "a snapshot realisation of another seed -> not_estimable")
    res, _ = run(mod, plant_route=lambda s, sd, m, k, env, v: env["result"]["realisation"].update(notes_sha256="m" * 64)
                 if (s, sd, m, k) == ("main-05", SEEDS[3], "boundary-aware", "snapshot") else None)
    expect(res["outcome"] == "not_estimable" and res["reason"] == "notes_sha256_mismatch",
           f"analysed notes differ from the snapshot's realised notes -> not_estimable: {res.get('reason')}")

    def drift(song, seed, mode, kind, env, variant):
        if song == "main-09" and kind == "default" and mode == "default":
            env["result"]["seams"]["scored_notes"]["tracks"][0]["identity_sha256"] = "other"
    res, _ = run(mod, plant=drift)
    expect(res["voids"] == ["main-09"] and res["primary"]["n_units"] == 23, "note identity mismatch voids the song")

    # technical exclusions: one seed of a song, then a whole song arm
    res, sim = run(mod, crash={("main-11", SEEDS[0], "boundary-aware", "analyze")})
    expect(res["primary"]["n_units"] == 24 and sim.excluded and res["excluded_technical"] == [],
           "a failed seed is excluded and the song valued over the paired seeds")
    res, _ = run(mod, crash={("main-12", sd, "default", "snapshot") for sd in SEEDS})
    expect(res["excluded_technical"] == ["main-12"] and res["primary"]["n_units"] == 23, "a song with no paired seed")
    EP.raw_table_checks(type("C", (), {"expect": staticmethod(expect)}), "E17", lambda: (lambda r: (r[0], r[1].raw))(
        run(mod, plant=drift, crash={("main-12", sd, "default", "snapshot") for sd in SEEDS})), failed=["main-12"])

    # MG-766 off: transition counts, then a transition-off engine mode
    res, _ = run(mod, plant=lambda s, sd, m, k, env, v: env["result"]["transition_counts"].update(
        {"transition.tr_lift": 2}) if (s, m) == ("main-06", "boundary-aware") else None)
    expect(res["mg766_changed"] == ["main-06"] and "main-06" in res["by_construction"]["seam.density_step"],
           "MG-766 change listed and density step by_construction")
    res, _ = run(mod, cat=catalog(("default", "boundary-aware", "boundary-melody")),
                 smf_plant=lambda s, sd, m, data: data + b"x" if (s, m) == ("main-08", "boundary-aware") else data)
    expect(res["mg766_changed"] == ["main-08"] and "boundary-melody" in res["adapter"]["mg766_off"],
           f"SMF bytes differ from the transition-off mode: {res.get('mg766_changed')}")

    # C14 (research 75cad296a): no transition-off mode and no transition_counts -> None, never False
    sim3 = Sim(Path(tempfile.mkdtemp(prefix="r6-e17-")), no_counts=True)
    r = mod.realise(sim3, str(sim3.root / "tests/fixtures/r6/main/songs/main-02.mgl"), "main-02", SEEDS[0],
                    "boundary-aware", "original")
    expect(r["mg766_differs"] is None and r["mg766_differs"] is not False and r["transition_counts"] is None
           and r["mg766_reason"] == "no transition-off mode and no transition_counts on this build",
           f"planted envelope without transition_counts -> mg766_differs None with its reason: {r['mg766_differs']!r}")
    cleanup_temp(sim3.root)
    res, _ = run(mod, no_counts=True)
    chk = res.get("mg766_check") or {}
    scan = chk.get("plan_scan") or {}
    expect(chk.get("mechanical") == "not available" and chk.get("reasons") == [mod.NO_MG766_CHECK]
           and len(chk.get("songs_unchecked") or []) == 24 and res["mg766_changed"] == [],
           f"mechanical MG-766 check reported not available, nothing listed as changed: {chk}")
    expect(scan.get("status") == "scanned" and scan.get("engines") == sorted(
        ["riser_build", "tr_dropout", "tr_drum_fill", "tr_energy_ramp", "tr_motif_pickup", "tr_pivot_bridge",
         "tr_register_sweep", "tr_rhythmic_thinning"]) and scan.get("count") == 0 and scan.get("of") == 24,
           f"plan scan reads the 8 transition engines from the catalog and finds 0 of 24: {scan}")
    expect("plan scan" in res["attribution"] and "mechanical MG-766 check was not available" in res["attribution"]
           and "0 of 24" in res["attribution"] and chk.get("attribution_by_song") == {},
           f"attribution rests on the plan scan: {res['attribution']}")
    expect(res["outcome"] == "support", "the unavailable MG-766 check never changes the primary")
    res, _ = run(mod, no_counts=True, plans={"main-03": "TRACK T { ENGINE tr_dropout; ROLE LEAD }\n",
                                             "main-04": "// TRACK T { ENGINE riser_build }\n/* ENGINE tr_drum_fill */\n"
                                                        "TRACK K { ENGINE comp_block }\n"})
    chk = res.get("mg766_check") or {}
    expect(chk["plan_scan"]["count"] == 1 and chk["plan_scan"]["songs_with_hits"] == {"main-03": ["tr_dropout"]}
           and chk["attribution_by_song"] == {"main-03": "unverified"} and "1 of 24" in res["attribution"]
           and "unverified" in res["by_construction"]["seam.density_step"],
           f"a plan naming a transition engine is unverified; commented engines are not hits: {chk}")
    res, _ = run(mod, no_counts=True, strategy_catalog=False)
    expect(res["mg766_check"]["plan_scan"]["status"] == "catalog_missing" and "could not run" in res["attribution"]
           and len(res["mg766_check"]["attribution_by_song"]) == 24, "no catalog: every unchecked song unverified")

    # sep/1
    def poly(song, seed, mode, kind, env, variant):
        if song == "main-14" and kind == "unhumanised":
            env["result"]["seams"]["cadence_scope"] = "diagnostic_polyphonic"
    res, _ = run(mod, plant=poly)
    expect(res["outcome"] == "not_estimable" and res["reason"] == "sep1_missing" and res["strata"]["polyphonic"]
           ["songs"] == 1 and res["strata"]["monophonic"]["songs"] == 23 and not list(p_keys(res["strata"])),
           f"sep/1 missing -> not_estimable with strata: {res.get('reason')}")

    def poly_sep(song, seed, mode, kind, env, variant):
        poly(song, seed, mode, kind, env, variant)
        env["result"]["seams"]["voice_separation"] = "sep/1"
    res, _ = run(mod, plant=poly_sep)
    expect(res["outcome"] == "support" and res["out_of_scope"] == ["main-14"] and res["primary"]["n_units"] == 23,
           "with sep/1 reported, a song still out of scope is excluded and listed")

    # chore C21: the real studio analyze --all key is cadence_voice_separation (metric_seam.cpp), never voice_separation
    def poly_real(song, seed, mode, kind, env, variant):
        poly(song, seed, mode, kind, env, variant)
        env["result"]["seams"]["cadence_voice_separation"] = REAL_SEAMS["cadence_voice_separation"]
    res, _ = run(mod, plant=poly_real)
    expect(res["outcome"] == "support" and res["out_of_scope"] == ["main-14"],
           f"chore C21: sep/1 read from cadence_voice_separation, as studio prints it: {res.get('reason')}")

    # chore C29 item 5: a seam report with NEITHER sep key is a runner failure naming the unit; an explicit sep/1 under
    # either key alone still classes
    def no_sep(song, seed, mode, kind, env, variant):
        poly(song, seed, mode, kind, env, variant)
        if song == "main-03" and kind == "unhumanised":
            del env["result"]["seams"]["cadence_voice_separation"]
    try:
        run(mod, plant=no_sep)
        expect(False, "chore C29: a seam report without either sep key must raise, not read as no sep/1")
    except KeyError as ex:
        expect("voice_separation" in str(ex) and "main-03" in str(ex),
               f"chore C29: the missing sep keys are named with the unit: {ex}")

    def only_old_key(song, seed, mode, kind, env, variant):
        poly(song, seed, mode, kind, env, variant)
        del env["result"]["seams"]["cadence_voice_separation"]
        env["result"]["seams"]["voice_separation"] = "sep/1"
    res, _ = run(mod, plant=only_old_key)
    expect(res["outcome"] == "support" and res["out_of_scope"] == ["main-14"],
           f"chore C29: an explicit sep/1 under voice_separation alone still classes: {res.get('reason')}")

    # chore C20: voids and out-of-scope songs stay out of the raw table (fails when that filter is removed)
    def void_and_poly(song, seed, mode, kind, env, variant):
        drift(song, seed, mode, kind, env, variant)
        poly_real(song, seed, mode, kind, env, variant)
    res, sim = run(mod, plant=void_and_poly)
    units = {r["unit"] for r in (sim.raw or {}).get("rows", [])}
    expect(res["voids"] == ["main-09"] and res["out_of_scope"] == ["main-14"] and len(units) == 22
           and not units & {"main-09", "main-14"},
           f"chore C20: raw.json leaves out the void and the out-of-scope song: {sorted(units & {'main-09', 'main-14'})}")

    # chore C21: an empty transition_counts {} is absent, never a zero count
    res, _ = run(mod, plant=lambda s, sd, m, k, env, v: env["result"].update(transition_counts={}))
    expect(res["mg766_check"]["mechanical"] == "not available" and len(res["mg766_check"]["songs_unchecked"]) == 24,
           f"chore C21: transition_counts {{}} treated as absent: {res['mg766_check'].get('mechanical')}")

    # chore C21: string-aware comment strip in the plan scan
    expect(mod.plan_engines('TITLE "a//b"; TRACK T { ENGINE tr_dropout }') == {"tr_dropout"}
           and mod.plan_engines('TITLE "x/*y"; TRACK T { ENGINE tr_lift } // ENGINE riser_build') == {"tr_lift"},
           "chore C21: // and /* inside a quoted string are text; a real comment still hides its engine")

    # refusals before any realisation
    res, sim = run(mod, cat=catalog(drop=("analyze", "engine_mode")))
    expect(res["outcome"] == "not_estimable" and res["reason"] == "studio_route_missing" and sim.calls == [["--help"]],
           f"route missing -> refused after the catalog only: {sim.calls[:3]}")
    res, sim = run(mod, seeds=[1, 2, 3, 4, 5])
    expect(res["reason"] == "seeds_differ" and sim.calls == [], "other seeds refused before any call")

    # exploratory secondary: match (planted hash), plan tamper, set mismatch
    saved = mod.VARIANT_SET_SHA256
    holder = {}

    def fallback(song, seed, mode, kind, env, variant):
        if variant and song == "main-10":
            env["warnings"] = ["input: mgl.compile.engine_fallback: TRANSITION in CHORUS fell back"]  # studio text form
    res, sim = run(mod, plant=fallback, variants=lambda t: holder.update(h=plant_variants(t)))
    expect(res["exploratory"]["status"] == "refused", "set hash differs from the registered value -> refused")
    mod.VARIANT_SET_SHA256 = None

    def planted(t):
        mod.VARIANT_SET_SHA256 = plant_variants(t)
    res, sim = run(mod, plant=fallback, variants=planted)
    ex = res["exploratory"]
    expect(ex["status"] == "run" and ex["excluded_fallback"] == ["main-10"], f"exploratory runs: {ex.get('detail')}")
    expect(close(ex["rows"]["seam.harmonic_continuity"]["estimate"], 0.1)
           and close(ex["rows"]["seam.pitch_jump (semitones)"]["estimate"], 0.0)
           and ex["rows"]["seam.harmonic_continuity"]["n_units"] == 23, f"DiD hand values: {ex['rows']}")
    expect(ex["manipulation_check"]["transition_rule_counts"]["transition.tr_lift"] == 24 * 5 * 3,
           f"manipulation check counts: {ex['manipulation_check']}")
    expect(not list(p_keys(ex)) and "claim-free" in ex["label"], "exploratory block has no p and is claim-free")
    expect(res["outcome"] == "support", "the exploratory block never changes the primary")

    res, _ = run(mod, no_counts=True, variants=planted)
    mc = res["exploratory"].get("manipulation_check") or {}
    expect("TRANSITION-track" in mc.get("method", "") and mc.get("inactive") == ["main-07"]
           and mc["by_song"]["main-07"] == "transition engine inactive"
           and mc["by_song"]["main-01"] == "transition engine active" and len(mc["by_song"]) == 24,
           f"no transition_counts: TRANSITION-track notes compared, identical notes -> inactive: {mc}")

    def tampered(t):
        mod.VARIANT_SET_SHA256 = plant_variants(t, tamper="plan")
    res, _ = run(mod, variants=tampered)
    expect(res["exploratory"]["status"] == "refused" and "main-05" in res["exploratory"]["detail"],
           "a plan off its manifest line refuses the exploratory block")
    mod.VARIANT_SET_SHA256 = saved

    names = set()
    for node in ast.walk(ast.parse(ANALYSIS.read_text(encoding="utf-8"))):
        if isinstance(node, ast.Import):
            names |= {a.name.split(".")[0] for a in node.names}
        elif isinstance(node, ast.ImportFrom):
            names.add((node.module or "").split(".")[0])
    expect(not names & {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "os"},
           f"no network, process or environment module: {sorted(names)}")

    # chore C21 (research condition 9): every seams key E17 reads is in a fixture captured from real studio output
    for k in ("cadence_voice_separation", "cadence_scope", "cadence_scope_flags", "boundaries", "scored_notes"):
        expect(k in REAL_SEAMS, f"condition 9: real `studio analyze --all` seams carry {k}")
    expect(REAL_SEAMS.get("cadence_voice_separation") == "sep/1" and "voice_separation" not in REAL_SEAMS,
           f"condition 9: real seams report sep/1 under cadence_voice_separation: {REAL_SEAMS.get('cadence_voice_separation')}")
    expect(all(k in REAL_SEAMS["scored_notes"] for k in ("notes_sha256", "tracks"))
           and all(k in REAL_SEAMS["scored_notes"]["tracks"][0] for k in ("name", "identity_sha256", "notes_sha256")),
           "condition 9: real scored_notes carry notes_sha256 and per-track name, identity_sha256, notes_sha256")

    if fails:
        print(f"r6_e17: {len(fails)} of {count} checks failed")
        return 1
    print(f"r6_e17: OK ({count} checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
