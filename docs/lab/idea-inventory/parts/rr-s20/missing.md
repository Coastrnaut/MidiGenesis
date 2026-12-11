# rr-s20: missing and partly done ideas

Slice rr-s20 (pin f91f77541): docs/lab/round6/round6-plan.md and the plan-generator blocks __init__, a0, a10, a11, a12, a13, a1 and a2. Most ideas in these files are Round 6 features with MG ids (MG-644..869). The rows below are the ones with no id, or with an id that covers only part of the idea.

## AI providers in scripted and autonomous work

- R-IDEA-32027 (partly done): the studio CLI offers only offline, mock and replay providers. Claude and local Qwen are refused with `studio.provider.unavailable_in_cli`, so a musician who scripts the studio cannot use their consented model under the same consent and budget rules as the GUI.
- R-IDEA-32073 (partly done): the check-driven autonomous loop (studio auto) runs offline or on the mock only. Plan-level faults are reported but not repaired by a model, and `orch.auto.provider_refused` blocks any other provider.
- R-IDEA-32037 (partly done): the corpus census counts how many recorded outputs the default output caps would cut off (red-team RT-C12-1 upheld). No default cap change was found, and no plain notice tells the musician that an answer was cut off.

## Autonomous loop in the studio

- R-IDEA-32074 (missing): the new loop and the album loop can only be reached through `studio auto` commands. No GUI panel starts them or shows their anytime curve, decision log or stop reason (AutonomyLoop is not referenced under src/gui or src/qt).

## Import and plan language

- R-IDEA-32042 (partly done): MIDI markers now become sections (MG-830). On import there is still no chord-map estimate, and files without markers get no proposed sections, so imported MIDI cannot be edited or scored by harmony.
- R-IDEA-32040 (missing): MGL has no genre or style statement, so an LLM-written plan cannot record the requested genre, and genre adherence cannot be scored for model plans.

## Editing

- R-IDEA-32044 (partly done): a stale-base edit is refused even when it touches nothing that changed. Orchestration candidates can be rebased, but direct edits cannot, so the person has to prepare the edit again.

## Evidence and release reproducibility

- R-IDEA-32025 (missing): optional evidence arms. These are a third-party MIDI reader for the export roundtrip, a second toolchain or machine for determinism, a real power-cut arm and OS packet capture. None has an id.
- R-IDEA-32070 (partly done): /Brepro is on, but no path mapping is set, so binaries built in different folders can still differ. Downloads cannot be checked against a rebuild.
- R-IDEA-32071 (missing): the evidence bundle is hashed but not signed (an optional extension that needs an owner key and decision).
