#!/usr/bin/env python3
"""MG-611 role tool sets document: generates or checks docs/lab/engineering/rounds/round4/role-toolsets.md from the role tool table.

The table comes from the core itself (`role_tool_use_check --json` prints orch::roleToolSetsToJson()), so the document
can never drift from the code; the rationale per role lives here and every provider role must have one.

Usage: python -I scripts/role_toolsets_doc.py write|check --exe PATH_TO_role_tool_use_check [--program NAME] [--doc PATH]
Exit 0 OK, 1 stale or invalid, 2 unusable input. Standard library only; read-only except `write`.
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOC = ROOT / "docs" / "lab" / "engineering" / "rounds" / "round4" / "role-toolsets.md"

KIND_TEXT = {
    "planning": "Planning roles shape the song (sections, tracks, engines, harmony plan). They read the song and its MGL plan, "
                "use arrangement and MGL tools, check a revised plan or MGL patch with the draft check and stage it with the "
                "propose tool.",
    "generation": "Generation roles write material. They read the part they work on, draft material with the generation tools "
                  "of their domain (results are material only, never applied), check the MGL patch or plan revision with the "
                  "draft check and stage it with the propose tool.",
    "analysis": "Analysis roles report findings. They read and measure (song metrics, the metric catalog), check their answer "
                "with the draft check and never propose.",
    "offline": "Offline roles never consult a provider (native algorithms only) and get no tools.",
}

RATIONALE = {
    "lead_composer": "Plans the whole song: needs the section list, the plan text and measurements, arrangement templates and "
                     "section expansion, a progression generator for the harmony plan and MGL validation before proposing.",
    "music_theorist": "Revises chords: reads the chord timeline and plan, uses substitution, voicing, cadence and modulation "
                      "tools and the reference guide, proposes revise_chord patches.",
    "melody_specialist": "Writes themes: reads notes, chords and motifs, drafts with motif, phrase, variation, constrained-melody "
                         "and melody generators, measures the pitch/interval families and proposes replace_motif patches.",
    "harmony_specialist": "Writes harmony: reads chords and plan, drafts with progression, substitution, voicing, cadence, "
                          "modulation and chord-part tools, proposes revise_chord patches or plan revisions.",
    "rhythm_specialist": "Writes rhythm: reads notes and sections, drafts with drum, fill, groove, accent and polyrhythm tools, "
                         "proposes regenerate_phrase or adjust_track patches.",
    "bass_specialist": "Writes the bass: reads notes and chords, drafts with the bass generator, voicing and groove tools, "
                       "proposes regenerate_phrase or adjust_track patches.",
    "percussion_specialist": "Writes percussion: reads notes and sections, drafts with drum, fill, drum-part and polyrhythm tools, "
                             "proposes drum-track patches.",
    "counterpoint_specialist": "Writes a second voice: reads notes and chords, uses first-species counterpoint and voicing tools.",
    "orchestrator": "Orchestrates: reads sections and plan, uses arrangement templates and section expansion, the arpeggio "
                    "generator and voicing, proposes track changes or plan revisions.",
    "expression_specialist": "Shapes dynamics and feel: reads notes, uses accent and groove tools, proposes adjust_track or plan "
                             "revisions.",
    "transition_specialist": "Bridges sections: reads sections and boundary notes, uses transition, fill and modulation tools.",
    "form_specialist": "Revises the form: reads sections and plan, uses section expansion, templates, MGL validate and format, "
                       "proposes plan revisions.",
    "genre_specialist": "Fits a target style: reads the plan and measurements, searches engines and describes generators, "
                        "proposes engine or plan changes.",
    "independent_critic": "Critiques the whole song: reads sections, notes, chords and motifs, measures with song metrics and "
                          "the metric catalog, consults the guide; never proposes.",
    "harmonic_analyst": "Reports harmonic findings: reads chords and notes, measures harmony families, consults the guide.",
    "rhythmic_analyst": "Reports rhythmic findings: reads notes and sections, measures rhythm families, uses the accent tool as a "
                        "reference for metric weight.",
    "mix_texture_reviewer": "Reports texture findings: reads sections and notes, measures density/texture families, compares "
                            "with arrangement templates.",
}


def table(exe: str, program: str | None = None) -> dict:
    try:
        p = subprocess.run([str(Path(exe).resolve()), *([program] if program else []), "--json"], capture_output=True, text=True, timeout=120)
    except (OSError, subprocess.TimeoutExpired) as e:
        raise SystemExit(f"role toolsets doc: cannot run {exe}: {e}")
    if p.returncode:
        raise SystemExit(f"role toolsets doc: {exe} --json exited {p.returncode}")
    return json.loads(p.stdout)


def provider_name(tool: str) -> str:
    return tool.replace(".", "_")


def render(t: dict) -> str:
    out = ["# Role tool sets (MG-611)", "",
           "Generated by `python -I scripts/role_toolsets_doc.py write` from the core table "
           f"(`{t['schema']}`, version {t['version']}); do not edit by hand. Owner amendment 2026-12-02: each kind of role gets "
           "the tools it needs. Every tool is read, analyze or propose; no shell, file, network, export or code tool; a propose "
           "tool only stages a change for the person's approval. Contract: "
           "specs/611-mg-611-role-tool-sets-and-tool-use-prompting/contracts/role-tool-use.md.", "",
           "Bindings: the **session** binding is a composer session (the app's role tasks, including the AI song flow); the "
           "**workspace** binding is an MCP song workspace (stdio MCP and the developer harness). Song tools (`song_*` "
           "without a registry entry) read the version the role works on; registry tools compute from their arguments.", "",
           "## Kinds", ""]
    for k in ("planning", "generation", "analysis", "offline"):
        roles = [r["role"] for r in t["roles"] if r["kind"] == k]
        out.append(f"- **{k}** ({len(roles)}): {KIND_TEXT[k]} Roles: {', '.join(roles)}.")
    out += ["", "## Roles", "",
            "| Role | Kind | Session binding (provider names) | Workspace binding only | Count (session / workspace) |",
            "|---|---|---|---|---|"]
    for r in t["roles"]:
        sess = [provider_name(x["tool"]) for x in r["tools"] if x["availability"] in ("both", "session")]
        ws_only = [provider_name(x["tool"]) for x in r["tools"] if x["availability"] == "workspace"]
        ws = [x for x in r["tools"] if x["availability"] in ("both", "workspace")]
        out.append(f"| {r['role']} | {r['kind']} | {', '.join(sess) or 'none'} | {', '.join(ws_only) or '-'} | {len(sess)} / {len(ws)} |")
    out += ["", "## Why each role has its tools", ""]
    for r in t["roles"]:
        if r["kind"] != "offline":
            out.append(f"- **{r['role']}**: {RATIONALE.get(r['role'], '')}")
    out += ["", "## Tool classes", "", "| Tool | Class | Source |", "|---|---|---|"]
    seen = {}
    for r in t["roles"]:
        for x in r["tools"]:
            seen.setdefault(x["tool"], (x["class"], x["source"]))
    for name in sorted(seen):
        c, s = seen[name]
        out.append(f"| {provider_name(name)} | {c} | {s} |")
    out += ["", "Real-model benefit is not claimed here: the owner-approved MG-375 rerun (read/analyze tools plus a draft "
            "check) motivates the sets; real runs of these exact sets need separate owner approval.", ""]
    return "\n".join(out)


def problems(t: dict) -> list:
    errs = []
    for r in t["roles"]:
        if r["kind"] != "offline" and not RATIONALE.get(r["role"]):
            errs.append(f"{r['role']}: no rationale")
        if r["kind"] == "offline" and r["tools"]:
            errs.append(f"{r['role']}: offline role with tools")
    for k in RATIONALE:
        if k not in {r["role"] for r in t["roles"]}:
            errs.append(f"{k}: rationale for an unknown role")
    return errs


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("cmd", choices=("write", "check"))
    ap.add_argument("--exe", required=True)
    ap.add_argument("--program", default=None)
    ap.add_argument("--doc", default=str(DOC))
    a = ap.parse_args(argv)
    t = table(a.exe, a.program)
    errs = problems(t)
    for e in errs:
        print(f"FAIL: {e}")
    if errs:
        return 1
    text = render(t)
    doc = Path(a.doc)
    if a.cmd == "write":
        doc.parent.mkdir(parents=True, exist_ok=True)
        doc.write_text(text, encoding="utf-8", newline="\n")
        print(f"wrote {doc}")
        return 0
    try:
        cur = doc.read_text(encoding="utf-8").replace("\r\n", "\n")
    except OSError as e:
        print(f"FAIL: {doc} unreadable ({e})")
        return 1
    if cur != text:
        print(f"FAIL: {doc} is stale; run `python -I scripts/role_toolsets_doc.py write --exe ...`")
        return 1
    print("role toolsets doc: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
