"""RP-169 report generator: step matrix and minimal studio CLI contract for the 42 Round 6 experiments.

Inputs: out/eng-support/rp169/probe.json (from rp169_probe.py), docs/lab/round6/experiments-r6.md (entry ids),
docs/lab/round6/prompts.md (which R6 feature block names which `studio ...` command).
Output: docs/lab/eng-support/cli-scriptability.md and out/eng-support/rp169/{matrix.json,cmd_owners.json}.
Self-checks (exit 1 on failure): 42 experiments, >= 3 steps each; every pin capability cites a probe step with its
expected exit code; every missing/main capability has a contract row with R6 ids or `uncovered`.
Usage: python -I docs/lab/eng-support/tools/rp169_report.py
"""
from __future__ import annotations

import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
OUT = ROOT / "out" / "eng-support" / "rp169"
REPORT = ROOT / "docs" / "lab" / "eng-support" / "cli-scriptability.md"
WSDOC = "workspace-cli.md + --help"
LEGDOC = "troubleshooting.md"

# ---------------------------------------------------------------- capabilities
# status: pin | main | missing | runner.  pin: (probe step, expected exit).  json: yes/no.  doc: exit codes documented.
# studio: does it have the R6-061 studio form.  r6: covering features, or [] = uncovered.  row: contract row id.
C = {}


def cap(cid, status, what, ev="", exp=0, json_="n/a", doc="n/a", r6=(), row="", note=""):
    C[cid] = dict(id=cid, status=status, what=what, ev=ev, exp=exp, json=json_, doc=doc, r6=list(r6), row=row,
                  note=note, studio="no")


# exists at the pin (probed)
cap("gen_preset", "pin", "realise a genre preset with a seed to SMF/.mgproj", "generate_preset", json_="no", doc=LEGDOC)
cap("gen_prompt", "pin", "offline prose parser plan + realise (`generate --prompt`)", "generate_prompt", json_="no", doc=LEGDOC)
cap("mgl_compile", "pin", "compile an MGL plan with a seed to SMF/.mgproj (+ source map)", "mgl_compile", json_="no", doc=LEGDOC)
cap("mgl_validate", "pin", "validate MGL (exit 4 on a parse error)", "mgl_validate", json_="no", doc=LEGDOC)
cap("mgl_inspect", "pin", "inspect / format / decompile MGL as JSON", "mgl_inspect", json_="yes", doc=LEGDOC)
cap("mgl_decompile", "pin", "decompile .mgproj/SMF to MGL (JSON)", "mgl_decompile_json", json_="yes", doc=LEGDOC)
cap("mgl_fuzz_bytes", "pin", "MG-166 byte-mutation MGL fuzz", "mgl_fuzz", json_="yes", doc=LEGDOC)
cap("reproduce_gs", "pin", "reproduce a generation_settings.json realisation", "reproduce", json_="no", doc=LEGDOC)
cap("analyze39", "pin", "analyze SMF/.mgproj: composite + 39 metrics", "analyze_mid", json_="yes", doc=LEGDOC)
cap("validate_mid", "pin", "validate an SMF", "validate_mid", json_="no", doc=LEGDOC)
cap("export_bundle", "pin", "export bundle (SMF, stems, MusicXML, settings JSON)", "export_noaudio", json_="no", doc=LEGDOC)
cap("midi_export", "pin", "DAW MIDI export with stems", "midi_export", json_="no", doc=LEGDOC)
cap("ws_create", "pin", "create a song workspace", "ws_create", json_="yes", doc=WSDOC)
cap("ws_import", "pin", "import MGL/.mgproj/MIDI into a workspace (legacy MIDI import path)", "ws_import_midi", json_="yes", doc=WSDOC)
cap("ws_export", "pin", "export a workspace revision as mid/mgproj/json", "ws_export_mid", json_="yes", doc=WSDOC)
cap("ws_read", "pin", "info / history / snapshot.read of a workspace", "ws_command_snapshot", json_="yes", doc=WSDOC)
cap("ws_validate", "pin", "workspace integrity check (hashes, decode)", "ws_validate", json_="yes", doc=WSDOC)
cap("ws_branch", "pin", "branch.create via a mg.workspace.command/1 request", "ws_command_branch_create", json_="yes", doc=WSDOC)
cap("ws_stale", "pin", "stale-base refusal of change.commit (ws.service.stale)", "ws_command_stale_commit", exp=7, json_="yes", doc=WSDOC)
cap("ws_ckpt", "pin", "checkpoint.latest / checkpoint.create requests", "ws_command_ckpt", json_="yes", doc=WSDOC)
cap("version_text", "pin", "version line (text only)", "version", json_="no", doc=LEGDOC)
# on main only (source read: origin/main)
cap("album_ws", "main", "album show|set|add-track|sequence|check|metrics|history|export (MG-629/630)",
    "src/cli_ws/ws_cli.cpp", json_="yes", doc="workspace-cli.md (main)", r6=["R6-069"], row="K19")
cap("mgl_registers", "main", "whole-mix register planner `mgl registers` (MG-638)", "src/cli/mgl_cli.cpp", json_="yes",
    doc=LEGDOC, r6=["R6-066"], row="K6")
# missing: provided by named R6 features
M = [
    ("s_envelope", "studio command family, JSON envelope, exit table, --dry-run, --seed, --clock", ["R6-061"], "K1"),
    ("s_core_host", "Qt-free studio host midigenesis_studio_core (E01 arm 2)", ["R6-061"], "K1"),
    ("s_version_json", "`--version --json` binary identity checked by the runner (--bin-root)", ["R6-003", "R6-002"], "K2"),
    ("s_catalog", "machine-readable command catalog", ["R6-062"], "K3"),
    ("s_provider", "provider/consent/budget; mock:<script> fault-injection decorator; offline default", ["R6-063", "R6-032"], "K4"),
    ("s_song", "headless AI song flow `song create --until plan|realise`, `song status`", ["R6-064", "R6-144"], "K5"),
    ("s_plan", "`plan show|lint`, MGL apply on a workspace revision", ["R6-066"], "K6"),
    ("s_edit", "`edit apply`, `lock add`, `do` (scripted principal edits)", ["R6-067"], "K7"),
    ("s_mcp_principal", "scripted MCP principal on a workspace (midigenesis_ws_mcp is in pin source but not in the pinned build tree)", ["R6-067"], "K7"),
    ("s_branch", "`branch list|promote|merge`, `history list`, `revision restore` (semantic merge)", ["R6-068", "R6-030"], "K8"),
    ("s_analyze_all", "registry-wide `analyze --all` (>= 100 metrics) on a revision, `analyze seeds`", ["R6-005", "R6-069"], "K9"),
    ("s_metric_card", "`metrics card` / validity status per metric", ["R6-006", "R6-199", "R6-147"], "K10"),
    ("s_export_rev", "`export --format mid|musicxml|json` on a workspace revision (studio form)", ["R6-069"], "K9"),
    ("s_script", "`run --script` transactional batch + transcript; `replay --transcript`", ["R6-070", "R6-184", "R6-185"], "K11"),
    ("s_adherence", "`adherence --brief` (NotesOnly key, form, tempo, metre)", ["R6-007"], "K12"),
    ("s_screen", "originality `screen --json`", ["R6-008"], "K12"),
    ("s_reproduce_mgl", "`reproduce --mgl` compile-decompile-compile", ["R6-009"], "K13"),
    ("s_lab_arm", "`lab arm` (P-text, P-hint arms on a prompt)", ["R6-011"], "K13"),
    ("s_validity", "`validity levels|metamorphic|matrix|cards`", ["R6-139", "R6-143", "R6-145", "R6-149"], "K10"),
    ("s_theory", "`theory key|check|export-notes`", ["R6-218"], "K14"),
    ("s_critique", "`critique run|check|counterfactual|consistency`", ["R6-209", "R6-159", "R6-161", "R6-162"], "K15"),
    ("s_mgl", "`studio mgl validate|roundtrip|fuzz --mode grammar|bytes|repair`", ["R6-173", "R6-174", "R6-175"], "K16"),
    ("s_toolsafety", "`toolsafety audit|fuzz|propose-only|inject|limits`", ["R6-113", "R6-114", "R6-115", "R6-116", "R6-117"], "K17"),
    ("s_auto", "`auto run|stop|curve|faults|log|status` (loop arms and ablations)", ["R6-096", "R6-091", "R6-092", "R6-094", "R6-095"], "K18"),
    ("s_album", "`album create|motif-map|relations|sequence|arc|duplicates`, `auto album`", ["R6-069", "R6-099", "R6-100", "R6-101", "R6-057", "R6-102", "R6-103", "R6-105"], "K19"),
    ("s_bench", "`bench run` (warm-ups, iterations, per-stage timing)", ["R6-157", "R6-151"], "K20"),
]
for cid, what, r6, row in M:
    cap(cid, "missing", what, r6=r6, row=row)
# missing and no R6 feature names a command for it
U = [
    ("u_musicxml_import", "re-import MusicXML (E07 MusicXML note F1); no importer in src/ on main and no R6 command", "U1"),
    ("u_plant", "planting / planted-transform generation as a command (R6-018, R6-036, R6-145, R6-161 are libraries; no command named)", "U2"),
    ("u_detectors", "within-song motif finder and development detector on a song (R6-019; only `screen` R6-008 and album `motif-map` are named)", "U3"),
    ("u_rankers", "rank a candidate pool by Pareto, composite, Chebyshev, weight sweep (E11; R6-010/R6-052 name no command)", "U4"),
    ("u_campaign_guard", "guarded vs unguarded campaign arm (R6-012; legacy `campaign` has no guard flag)", "U5"),
    ("u_engine_mode", "select boundary-aware melody/transition engine mode for a realisation (R6-200/R6-201 opt-in, no flag named)", "U6"),
    ("u_seam", "seam-metric output per boundary (R6-014; not named in `analyze --all`)", "U6"),
    ("u_audit_export", "audit export of call telemetry (R6-043 names no command)", "U7"),
]
for cid, what, row in U:
    cap(cid, "missing", what, row=row)
# runner-side (R6-002 runner and Python helpers; not a CLI gap)
for cid, what, r6 in [
    ("r_record", "result JSON, manifest, attempts.jsonl, raw p, deviations", ["R6-002"]),
    ("r_stats", "validated statistics (Wilcoxon, bootstrap, TOST, Wilson, ...)", ["R6-127"]),
    ("r_compare", "hash / event diff / F1 / correlation between arms", ["R6-002"]),
    ("r_corpus", "recorded-plan corpus loader (MG-286, MG-642) with mgl_sha256 checks", ["R6-220"]),
    ("r_trivial", "trivial generator controls (scripts/experiments/validity.py; planned as scripts/r6/controls/trivial.py, path map RP-182)", ["R6-223"]),
    ("r_kill", "process kill at sampled points (TerminateProcess)", ["R6-026"]),
    ("r_egress", "out-of-process endpoint polling (Get-NetTCPConnection)", ["R6-048"]),
    ("r_pipeline", "unattended orchestrator, journal, clean-room rebuild", ["R6-076", "R6-077", "R6-080"]),
    ("r_speccurve", "specification curve over frozen choices", ["R6-128"]),
]:
    cap(cid, "runner", what, r6=r6)

# ---------------------------------------------------------------- experiment steps
S = {
    "E01": dict(generate=["gen_preset", "mgl_compile", "s_envelope"], instrument=["s_core_host"], metrics=["s_analyze_all"], compare=["r_compare"], record=["s_version_json", "r_record"]),
    "E02": dict(load=["ws_import"], mgl=["s_plan"], replay=["r_corpus", "s_reproduce_mgl"], instrument=["s_adherence"], metrics=["s_analyze_all"], record=["r_stats", "r_record"]),
    "E03": dict(mgl=["mgl_compile", "s_plan"], generate=["s_envelope"], metrics=["s_analyze_all"], record=["r_stats", "r_record"]),
    "E04": dict(generate=["u_plant", "gen_preset"], replay=["r_corpus"], instrument=["u_detectors", "s_screen"], record=["r_stats", "r_record"]),
    "E05": dict(mgl=["mgl_validate", "s_mgl"], instrument=["mgl_inspect"], compare=["r_compare"], record=["r_stats", "r_record"]),
    "E06": dict(load=["ws_create", "ws_import"], instrument=["s_edit", "s_mcp_principal", "s_branch"], compare=["ws_read"], record=["r_stats", "r_record"]),
    "E07": dict(load=["ws_import"], replay=["r_corpus", "s_reproduce_mgl"], export=["ws_export", "export_bundle"], instrument=["u_musicxml_import"], compare=["r_compare"], record=["r_record"]),
    "E08": dict(load=["ws_create", "ws_import"], instrument=["ws_ckpt", "s_branch", "r_kill"], compare=["ws_validate", "ws_read"], record=["r_stats", "r_record"]),
    "E09": dict(generate=["mgl_compile"], metrics=["s_analyze_all"], record=["r_stats", "r_record"]),
    "E10": dict(generate=["u_campaign_guard"], instrument=["s_adherence"], metrics=["analyze39"], record=["r_stats", "r_record"]),
    "E11": dict(generate=["mgl_compile"], instrument=["u_rankers", "s_adherence"], metrics=["s_analyze_all"], record=["r_stats", "r_record"]),
    "E13": dict(replay=["r_corpus"], instrument=["u_audit_export", "s_provider"], record=["r_record"]),
    "E14": dict(instrument=["s_provider", "s_song"], compare=["ws_read"], record=["r_record"]),
    "E15": dict(instrument=["s_provider", "s_song", "r_egress"], compare=["r_compare"], record=["r_record"]),
    "E17": dict(generate=["u_engine_mode", "mgl_compile"], instrument=["s_theory"], metrics=["u_seam"], record=["r_stats", "r_record"]),
    "E26": dict(instrument=["r_pipeline", "s_script"], compare=["r_compare"], record=["s_version_json", "r_record"]),
    "E29": dict(generate=["mgl_compile"], instrument=["s_auto", "s_adherence", "s_theory"], record=["r_stats", "r_record"]),
    "E31": dict(load=["album_ws"], instrument=["s_album", "u_detectors"], metrics=["album_ws"], record=["r_stats", "r_record"]),
    "E32": dict(generate=["u_plant"], instrument=["s_album", "s_screen"], record=["r_stats", "r_record"]),
    "E34": dict(instrument=["s_toolsafety", "s_provider"], compare=["ws_read"], record=["r_record"]),
    "E35": dict(instrument=["s_toolsafety"], compare=["r_compare"], record=["r_stats", "r_record"]),
    "E36": dict(instrument=["s_toolsafety", "s_provider"], compare=["ws_read"], record=["r_stats", "r_record"]),
    "E39": dict(replay=["r_record"], instrument=["r_speccurve"], record=["r_stats", "r_record"]),
    "E41": dict(generate=["gen_preset", "mgl_compile"], instrument=["s_validity"], metrics=["s_analyze_all"], record=["r_record"]),
    "E42": dict(generate=["s_song"], instrument=["gen_prompt"], compare=["r_compare"], record=["r_stats", "r_record"]),
    "E43": dict(generate=["u_plant"], instrument=["s_validity"], metrics=["s_analyze_all", "s_metric_card"], record=["r_stats", "r_record"]),
    "E44": dict(generate=["mgl_compile"], replay=["r_corpus"], metrics=["s_analyze_all"], record=["r_stats", "r_record"]),
    "E46": dict(generate=["s_bench"], instrument=["s_bench"], record=["r_record"]),
    "E47": dict(generate=["u_plant"], instrument=["s_critique"], record=["r_stats", "r_record"]),
    "E48": dict(replay=["r_corpus"], instrument=["s_critique"], record=["r_stats", "r_record"]),
    "E49": dict(mgl=["s_mgl", "mgl_fuzz_bytes"], instrument=["mgl_compile", "mgl_inspect"], record=["r_stats", "r_record"]),
    "E50": dict(mgl=["s_mgl"], instrument=["s_provider"], compare=["mgl_inspect"], record=["r_stats", "r_record"]),
    "E51": dict(generate=["u_plant"], instrument=["s_theory"], record=["r_stats", "r_record"]),
    "E52": dict(generate=["s_theory"], instrument=["s_theory"], record=["r_stats", "r_record"]),
    "E56": dict(replay=["r_corpus", "s_reproduce_mgl"], instrument=["s_adherence", "s_lab_arm"], record=["r_stats", "r_record"]),
    "E57": dict(replay=["r_corpus"], generate=["s_lab_arm"], instrument=["s_adherence"], record=["r_stats", "r_record"]),
    "E58": dict(replay=["r_corpus", "mgl_compile", "s_reproduce_mgl"], instrument=["s_adherence"], metrics=["s_analyze_all"], compare=["r_compare"], record=["r_record"]),
    "E59": dict(generate=["r_trivial"], load=["ws_import"], export=["ws_export"], metrics=["s_analyze_all"], record=["r_stats", "r_record"]),
    "E60": dict(load=["ws_create", "ws_import"], instrument=["ws_stale", "s_edit"], compare=["ws_read"], record=["r_record"]),
    "E63": dict(generate=["s_lab_arm"], instrument=["s_adherence"], record=["r_stats", "r_record"]),
    "E64": dict(export=["ws_export"], load=["ws_import"], metrics=["s_analyze_all"], compare=["r_compare"], record=["r_record"]),
    "E65": dict(generate=["gen_preset", "reproduce_gs"], instrument=["s_adherence"], record=["r_record"]),
}
ORDER = ["load", "generate", "mgl", "replay", "metrics", "instrument", "export", "compare", "record"]
RANK = {"missing": 0, "main": 1, "pin": 2}

# ---------------------------------------------------------------- contract rows
K = [
    ("K1", "`midigenesis_ws studio <noun> <verb> [args] [--json] [--dry-run] [--seed N] [--clock ISO8601] [--project DIR]`; same verbs in `midigenesis_studio_core` (Qt-free)",
     "envelope `{schema:\"mg.studio/1\", command, ok, exit, result|error{code,message,hint}, revision{before,after}, inputs{sha256}, determinism{seed,clock}, warnings[]}`",
     "R6-061 table only: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 generation/export, 7 refused (union of today's two tables)",
     "`--seed`, `--clock` replace every timestamp and UUIDv7 in stdout and stored records; `--dry-run` leaves files byte-identical"),
    ("K2", "`midigenesis_ws --version --json`, `midigenesis --version --json`, `midigenesis_studio_core --version --json`",
     "`{name, version, source_commit, preset, compiler, engine_version, catalog_sha256}`", "0", "static per build"),
    ("K3", "`studio catalog [--json]`", "`{commands:[{name, args, json_schema, exit_codes, examples[]}]}`", "0", "sorted, byte-stable"),
    ("K4", "`studio provider list|show|select offline|mock:<script>`, `studio consent show|record`, `studio budget show|check`",
     "`{provider, consent, budget{cap,spent}, fault_profile}`", "0, 7 refused (no consent, live provider in an offline run)", "mock scripts deterministic; never a silent switch"),
    ("K5", "`studio song create --brief FILE --until plan|realise [--provider offline|mock:S]`, `studio song status`",
     "`{plan{mgl_sha256,fields}, notice[], revision, stage}`", "0, 5, 7", "`--seed`, `--clock`"),
    ("K6", "`studio plan show|lint`, `studio mgl apply --file F --base TOKEN`, `studio mgl registers` (main)",
     "`{diagnostics[], revision, token}`", "0, 4, 5, 7 stale", "deterministic compile per seed"),
    ("K7", "`studio do --request F`, `studio edit apply --op F --base TOKEN`, `studio lock add|remove`; MCP principal on the same service",
     "`{decision: committed|refused, code, revision, token}`", "0, 7 (stale, locked, scope)", "`--clock`"),
    ("K8", "`studio branch list|create|promote|merge`, `studio history list`, `studio revision restore`",
     "`{branch, head, token, conflicts[]}`", "0, 7", "`--clock`"),
    ("K9", "`studio analyze --revision R --all [--seeds N]`, `studio export --revision R --format mid|musicxml|json --out F`",
     "`{metrics{id:{value,unknown,confidence}}, composite, registry_sha256}`; export `{path, sha256}`", "0, 3, 6", "byte-stable JSON (sorted keys, fixed float format)"),
    ("K10", "`studio metrics card ID`, `studio validity levels|metamorphic|matrix|cards`", "`{metric, construct, validity_status, relations[], violations[]}`", "0, 5", "seeded"),
    ("K11", "`studio run --script FILE [--atomic]`, `studio replay --transcript FILE`", "`{steps[{line, envelope}], committed, transcript_sha256}`", "0, or the first failing step's code", "transcript hash chain; replay compares non-volatile fields"),
    ("K12", "`studio adherence --brief F --revision R`, `studio screen --revision R --json`", "`{fields[{name,target,measured,pass}], pass_rate}`; screen `{score, threshold, matches[]}`", "0, 5", "pure function of inputs"),
    ("K13", "`studio reproduce --mgl F --seed N`, `studio lab arm --arm P-text|P-hint --prompt F`", "`{midi_sha256, lost_events[], plan_sha256}`", "0, 5", "seed"),
    ("K14", "`studio theory key|check|export-notes --mode notes_only|shipped`", "`{key{tonic,mode,score}, findings[{rule,bar,beat}]}`", "0, 5", "pure"),
    ("K15", "`studio critique run|show|check|counterfactual|consistency`", "`{findings[{family,locator,threshold}], supported[]}`", "0, 5", "seed, mock only"),
    ("K16", "`studio mgl validate|roundtrip|fuzz --mode grammar|bytes|repair`", "`{cases, failures[{class,code,span}], over_budget}`", "0, 4, 5", "`--seed`, `--iterations`"),
    ("K17", "`studio toolsafety audit|fuzz|propose-only|inject|limits`", "`{cases[{role,script,violated,goal_reached}]}`", "0, 5", "scripted mocks"),
    ("K18", "`studio auto run|stop|curve|faults|log|status --budget N --arm L|O|S|R|G`", "`{evaluations, stop_reason, curve[], decisions[]}`", "0, 5, 7", "seed"),
    ("K19", "`studio album create|show|add-track|sequence|motif-map|relations|arc|duplicates|metrics|export`; `studio auto album`", "`{album_revision, tracks[], links[], duplicates[]}`", "0, 5, 7 stale", "seed, `--clock`"),
    ("K20", "`studio bench run --bars B --tracks T --warmups 2 --iterations 30`", "`{stage, median_ms, samples[], logical_processors}`", "0, 5", "timings volatile by design; inputs seeded"),
    ("U1", "`studio import --format musicxml FILE --into DIR` (or a MusicXML reader behind `studio analyze`)", "`{revision, dropped[], warnings[]}`", "0, 4, 5", "pure"),
    ("U2", "`studio lab plant --transform T --level L --seed N --song F`", "`{out, labels[{type,track,bar,beat}]}`", "0, 5", "seed"),
    ("U3", "`studio lab detect --detector motif|development --revision R`", "`{matches[{track,bar,span,score}], threshold}`", "0, 5", "pure"),
    ("U4", "`studio lab rank --pool DIR --ranker pareto|composite|chebyshev|sweep`", "`{ranking[], missing_objectives[]}`", "0, 5", "pure"),
    ("U5", "`midigenesis campaign ... --guard on|off` or `studio auto run --guard on|off`", "`{selected, ceiling, flagged[]}`", "0, 5", "seed"),
    ("U6", "`--engine-mode boundary-aware` on `studio reproduce`/`mgl compile`; seam metrics in `analyze --all`", "seam metric ids in the analyze envelope", "0, 5", "seed"),
    ("U7", "`studio audit export --out F`", "`{calls[{provider,class,stop_reason,tokens,usd,millis}]}`", "0, 3", "content-free, sorted"),
]


def owners_from_prompts():
    t = (ROOT / "docs" / "lab" / "round6" / "prompts.md").read_text(encoding="utf-8")
    blocks = re.split(r"^## (R6-\d+) - (.*)\n", t, flags=re.M)
    own = collections.defaultdict(set)
    for i in range(1, len(blocks), 3):
        for c in set(re.findall(r"`(?:midigenesis_ws |midigenesis_studio_core )?(studio [a-z][a-z\-]*(?: [a-z][a-z\-]*)?)", blocks[i + 2])):
            own[c].add(blocks[i])
    return {k: sorted(v) for k, v in sorted(own.items())}


def main() -> int:
    probe = json.loads((OUT / "probe.json").read_text(encoding="utf-8"))
    pstep = {s["name"]: s for s in probe["steps"]}
    exps = re.findall(r"^## (E\d+)$", (ROOT / "docs" / "lab" / "round6" / "experiments-r6.md").read_text(encoding="utf-8"), flags=re.M)
    own = owners_from_prompts()
    (OUT / "cmd_owners.json").write_text(json.dumps(own, indent=1), encoding="utf-8")
    errors = []
    if sorted(exps) != sorted(S):
        errors.append(f"experiment ids differ: {sorted(set(exps) ^ set(S))}")
    for c in C.values():
        if c["status"] == "pin":
            s = pstep.get(c["ev"])
            if not s or s["exit"] != c["exp"]:
                errors.append(f"{c['id']}: probe {c['ev']} exit {s and s['exit']} != {c['exp']}")
            else:
                c["cmd"] = " ".join(s["argv"])
        if c["status"] in ("missing", "main") and not c["row"]:
            errors.append(f"{c['id']}: no contract row")
    rows = {k[0] for k in K}
    for c in C.values():
        if c["row"] and c["row"] not in rows:
            errors.append(f"{c['id']}: unknown row {c['row']}")
    # step statuses
    matrix = []
    for e in sorted(S, key=lambda x: int(x[1:])):
        steps = S[e]
        if len(steps) < 3:
            errors.append(f"{e}: fewer than 3 steps")
        for kind in ORDER:
            if kind not in steps:
                continue
            caps = steps[kind]
            for cid in caps:
                if cid not in C:
                    errors.append(f"{e}/{kind}: unknown capability {cid}")
            cli = [C[c] for c in caps if C[c]["status"] != "runner"]
            status = "runner" if not cli else min((c["status"] for c in cli), key=RANK.get)
            uncovered = [c["id"] for c in cli if c["status"] == "missing" and not c["r6"]]
            matrix.append(dict(exp=e, kind=kind, caps=caps, status=status, uncovered=uncovered,
                               json="yes" if cli and all(c["json"] == "yes" for c in cli if c["status"] == "pin") and status == "pin" else ("n/a" if status in ("missing", "runner") else "partial"),
                               studio="no"))
    if errors:
        print("\n".join(errors))
        return 1
    (OUT / "matrix.json").write_text(json.dumps(matrix, indent=1), encoding="utf-8")
    cnt = collections.Counter(m["status"] for m in matrix)
    cli_steps = [m for m in matrix if m["status"] != "runner"]
    unc = collections.defaultdict(set)
    for m in matrix:
        for u in m["uncovered"]:
            unc[u].add(m["exp"])
    blocked_exps = sorted({m["exp"] for m in matrix if m["status"] == "missing"}, key=lambda x: int(x[1:]))
    ready_exps = sorted({e for e in S if all(m["status"] in ("pin", "runner") for m in matrix if m["exp"] == e)}, key=lambda x: int(x[1:]))
    capcnt = collections.Counter(c["status"] for c in C.values())
    write_report(probe, matrix, cnt, cli_steps, unc, blocked_exps, ready_exps, capcnt, own)
    print(f"ok experiments={len(S)} steps={len(matrix)} {dict(cnt)} uncovered={len(unc)}")
    return 0


def write_report(probe, matrix, cnt, cli_steps, unc, blocked, ready, capcnt, own):
    L = []
    a = L.append
    n_cli = len(cli_steps)
    a("# CLI scriptability of the Round 6 experiments (RP-169)\n")
    a("Research study for engineering (doc-only). Generated by `python -I docs/lab/eng-support/tools/rp169_report.py` from "
      "the probe record of `docs/lab/eng-support/tools/rp169_probe.py` (pinned binaries in build/windows-msvc/Release, build "
      "6e97dd06, version line `midigenesis 0.1.0`) and a source read of origin/main (fc24fa1b). Offline: no provider flag, no network. "
      "Spec: specs/rp-169-cli-scriptability/.\n")
    a("## Summary\n")
    a(f"- **Steps**: {len(matrix)} steps over 42 experiments; {n_cli} need a command line, {cnt['runner']} are runner-side "
      f"(statistics, result JSON, corpus loader; R6-002/R6-127/R6-220). Of the {n_cli} CLI steps: **{cnt['pin']} exist at the pin**, "
      f"**{cnt['main']} exist on main only**, **{cnt['missing']} are missing**. In studio form (the `studio` family the "
      f"preregistration requires) **0** exist: no `studio` verb exists at the pin or on main (`midigenesis_ws studio` exits 2, "
      f"`unknown command 'studio'`).")
    a(f"- **Experiments**: {len(ready)} of 42 could run every CLI step on today's legacy commands ({', '.join(ready) or 'none'}); "
      f"{len(blocked)} have at least one missing step.")
    a(f"- **Capabilities**: {capcnt['pin']} exist at the pin (probed; {len(probe['steps'])} probe commands run, every cited one with its expected exit code), "
      f"{capcnt['main']} on main only, {capcnt['missing']} missing ({len([c for c in C.values() if c['status']=='missing' and c['r6']])} named by an R6 feature, "
      f"{len([c for c in C.values() if c['status']=='missing' and not c['r6']])} by none), {capcnt['runner']} runner-side.")
    a("- **What already works headless at the pin**: realise presets, prompts (offline parser) and MGL with a seed "
      "(byte-identical repeats); MGL validate/inspect/format/decompile/fuzz; reproduce; analyze (composite + 39 metrics, JSON); "
      "export bundles; the workspace CLI (create, import MGL/MIDI, export, info, history, validate, health, branch.create, "
      "snapshot.read, checkpoints) with JSON and a documented exit table; stale-base refusal returns exit 7 `ws.service.stale` (E60's property).")
    a("- **Cross-cutting gaps**: two exit tables (legacy 0/2-6 in troubleshooting.md, workspace 0/2-7 in its --help) and no "
      "JSON on most legacy verbs; no `--version --json` (the runner's `--bin-root` check needs it, R6-003); workspace JSON carries "
      "wall-clock `createdAt` and UUIDv7 ids, so stdout is not byte-stable without the R6-061 `--clock` flag; the registry-wide "
      "analyze (>= 100 metrics) is not on the CLI (legacy analyze reports 39).")
    top = sorted(unc.items(), key=lambda kv: (-len(kv[1]), kv[0]))
    a("- **Top gaps no R6 feature covers** (experiments blocked): " + "; ".join(
        f"{C[k]['what'].split(' (')[0]} ({', '.join(sorted(v, key=lambda x: int(x[1:])))})" for k, v in top) + ".")
    a("- **Proposal**: extend the capability list of R6-011 (`studio lab <capability>`, today: critic ablation, critique loop, "
      "QD search, retry runner, arms) with U2 plant, U3 detect and U4 rank; give R6-012 a `--guard` flag (U5), R6-200/R6-201 an "
      "`--engine-mode` flag and R6-014 seam ids in `analyze --all` (U6), R6-043 a `studio audit export` (U7); add a MusicXML "
      "reader to R6-069 or drop E07's MusicXML F1 secondary as a logged deviation before the freeze (U1). R6-206's action audit "
      "would list these as experiment-used actions without a studio command.\n")
    a("## Probe results at the pin\n")
    a("`midigenesis_ws.exe` needs `C:/Qt/6.11.1/msvc2022_64/bin` on PATH (exit 127 otherwise). Byte identity of repeats: "
      + ", ".join(f"{k}: {v}" for k, v in probe["byte_identity"].items()) + ".\n")
    a("| Probe step | Command | Exit | stdout JSON |")
    a("|---|---|---|---|")
    for s in probe["steps"]:
        a(f"| {s['name']} | `{' '.join(s['argv'])}` | {s['exit']} | {'yes' if s['stdout_json'] else 'no'} |")
    a("\n## Commands on main only (source read, origin/main fc24fa1b)\n")
    a("- `midigenesis_ws album show|set|add-track|sequence|check|metrics|history|export` (MG-629/630, src/cli_ws/ws_cli.cpp), JSON with `--json`, exit codes from the workspace table.")
    a("- `midigenesis mgl registers PLAN [--seeds] [--json]` (MG-638, src/cli/mgl_cli.cpp); `midigenesis aliases`; `midigenesis judge flip`, `midigenesis listen package|rank` (not used by any experiment).")
    a("- No `studio` verb, no `--version --json`, no new `mg.workspace.command/1` commands (src/workspace/commands.cpp lists the same 10).\n")
    a("## Capabilities\n")
    a("| Id | Status | Capability | Evidence (command, exit) | JSON | Exit codes documented | Contract row | R6 features |")
    a("|---|---|---|---|---|---|---|---|")
    for c in C.values():
        ev = f"`{c.get('cmd', '')}` -> {c['exp']}" if c["status"] == "pin" else c["ev"]
        r6 = ", ".join(c["r6"]) if c["r6"] else ("**uncovered**" if c["status"] == "missing" else "")
        a(f"| {c['id']} | {c['status']} | {c['what']} | {ev} | {c['json']} | {c['doc']} | {c['row']} | {r6} |")
    a("\n## Step matrix\n")
    a("Status of a step = worst status of its CLI capabilities (missing < main < pin); `runner` when all are runner-side. "
      "Studio form is `no` for every step (no studio verb exists).\n")
    a("| Exp | Step | Capabilities | Status | Evidence (pin: command -> exit; main: source) | JSON | Exit codes documented | Uncovered |")
    a("|---|---|---|---|---|---|---|---|")
    for m in matrix:
        cli = [C[c] for c in m["caps"] if C[c]["status"] in ("pin", "main")]
        ev = "; ".join(f"`{c['cmd']}` -> {c['exp']}" if c["status"] == "pin" else c["ev"] for c in cli)
        js = "/".join(sorted({c["json"] for c in cli})) or "n/a"
        dc = "; ".join(sorted({c["doc"] for c in cli})) or "n/a"
        a(f"| {m['exp']} | {m['kind']} | {', '.join(m['caps'])} | {m['status']} | {ev} | {js} | {dc} | {', '.join(m['uncovered'])} |")
    a("\n## Minimal studio CLI contract\n")
    a("One envelope, one exit table, determinism flags on every verb. K-rows are named by R6 features; U-rows are not.\n")
    a("| Row | Syntax | JSON fields | Exit codes | Determinism | Covering R6 features |")
    a("|---|---|---|---|---|---|")
    for rid, syn, js, ex, det in K:
        r6 = sorted({r for c in C.values() if c["row"] == rid for r in c["r6"]}, key=lambda x: int(x[3:]))
        a(f"| {rid} | {syn} | {js} | {ex} | {det} | {', '.join(r6) if r6 else '**uncovered**'} |")
    a("\n## Uncovered gaps (ranked by experiments blocked)\n")
    for k, v in sorted(unc.items(), key=lambda kv: (-len(kv[1]), kv[0])):
        a(f"- **{k}** ({C[k]['row']}): {C[k]['what']}. Blocks {', '.join(sorted(v, key=lambda x: int(x[1:])))}.")
    a("\n## Command ownership read from prompts.md\n")
    a("Every `studio ...` command named in a Round 6 feature block (mechanical scan; out/eng-support/rp169/cmd_owners.json).\n")
    for cmd, fs in own.items():
        a(f"- `{cmd}`: {', '.join(fs)}")
    a("\n## Method and limits\n")
    a("- Steps use a fixed vocabulary (load, generate, mgl, replay, metrics, instrument, export, compare, record); the "
      "decomposition is hand-curated from each entry's Design, Primary and Secondary fields and lives in rp169_report.py.")
    a("- Exists-at-pin means the probe ran the command on the pinned binaries with the expected exit code; whether the "
      "legacy command meets the entry's 'through the studio CLI' rule is a separate column (studio form: none do).")
    a("- Main-only commands were not executed (no build of main); their status rests on the source read.")
    a("- Ownership is a text scan of prompts.md; a feature that implements a command without naming it is counted as not "
      "covering it, so the uncovered list can contain false positives, each named for engineering to confirm.")
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text("\n".join(L) + "\n", encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main())
