# MG-4134 converge (ticks only)

Date: 2026-12-25. Branch feat/group-22-ai-routes at the integ/rolling merge 635d5b5629 (code already on integ/rolling).
Outcome: the feature was built earlier; this pass ticks its tasks from the group's targeted run, where every ai.prompt_*
check and cli.request_reading_spoken_tempo with its planted twin passed (C:/GIT/MidiGenesis-tmp/spec-handover/group22-green-t1.log).
The plants live inside the checks (ai.prompt_words_planted, cli.request_reading_spoken_tempo_planted), so no patch file.

Left open: T018 (recorded hashes not re-run in this pass), T024 and T025 (the brief notes on studio song create --brief
and midigenesis_ws compose --brief were not in this run).

Wording note for the lead (lead decision AFTER-GATE-2): FR-006 names "the adherence contract page"; the slim-down moved
it, and it now lives at docs/lab/engineering/rounds/round6/contracts/adherence.md, where the key rule (tonic_and_mode,
tonic_and_pitch_class_set) is described at line 55. No FR or SC id changes, so this is a wording note, not a re-gate.
Checklist boxes are left to the outside reader.
