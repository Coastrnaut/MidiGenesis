# Targeted tests: MG-1062 (slot-8, agent-ninja-release, Windows x64, 2026-12-10)

Full Release build through the build token: 659/659, 0 errors. Targeted runs through the test token (cycle-time rule 2);
the batch gate is the full run. Dev fixtures only; no provider, no network, nothing under out/.

## Feature tests

- core.motif_continuity: passed. Output:
  - seeds 7, 11, 23: motif_placed=4, the independent note oracle finds the hook's onset offsets, lengths and pitch
    steps in all 3; the planted altered result (same report, one onset moved 120 ticks) is not a match.
  - no hook: `no_hook`, event hash equal to the run without motif (nothing invented).
  - register [60,62]: `regen.context_conflict` ("the motif ... spans pitches 60-72 and fits register [60,62] in no
    octave; nothing was changed"); event hash and project text unchanged.
  - chord conflict: `regen.context_conflict` ("chord G at 3.4 has no tone within 6 semitones of pitch 64 inside
    register [63,66]"); with [60,67] the nearest G tone 62 is taken.
  - octave shift +12 places the motif inside [60,72]; regen.context_required and regen.bad_register refusals.
  - variant generator: default options equal the no-argument generator; the context mode differs; motif without the
    context arm is refused.
- evidence.r8_kit_regen_arms: passed. 3 dev briefs x seed 5 x 2 arms, 6 of 6 attempts ok, both operation versions
  listed, the arms give different songs; planted register: 3 context attempts `failed regen.context_conflict`, 3 basic ok
  (run completed_with_failures, nothing omitted); the basic arm refuses a context parameter (evidence.kit.param, 3 of 3);
  listening pair A.mid/B.mid by brief-seed parity with pair-key.json beside the folder. No listening verdict (owner-only).
- core.region_context_standalone (SC-004, MG-1061 fixtures unchanged), core.variant_jobs, evidence.r8_kit_* (46 tests:
  44 passed incl. ops_parity with the two approved operation_versions entries; ver_packet fails before and after this
  change because MG-1045's render WAVs under tests/evidence/kit/verify/packet/src are excluded by `.gitignore` `*.wav`).

## Area and governance tests (`^((governance|docs)\.|core\.(edit|regen|selective)|cli\..*regen)`, 426 tests)

416 passed. Failures: the brief's known list (r6_evidence_build_record, r8_dispositions, r6_studio_client_catalog,
r6_studio_catalog_docs, r6_cli_reference_complete, r6_studio_cli_reference, r8_repo_check_subcommands, r8_module_edges,
r8_loc_census, r8_source_paths) and r6_corpus_census / r6_critique_stored_corpus, which skip when run alone (corpus
absent). None of the failure outputs names a file of this feature.

## Convergence pass (T015, T016)

- T015: drum tracks keep each fresh note's own pitch (rhythm only); new step-level drum case passes.
- T016: 4 strategies x 40 seeds through `regenerateRegion` with register [63,66]: every refusal leaves the event hash
  unchanged. 0 of the 160 runs were refused on the final-beat chord, because the built-in strategies did not end on a
  kept pitch class in the final beat. So the chord-conflict refusal is proven at step level (`applyMotifAndRegister`,
  same code path) and the unchanged-hash rule through `regenerateRegion` by the motif-span refusal. Open item: a
  deterministic regen-level chord-conflict fixture would need a generator hook; it is not added here.
- Rerun after rebuild: core.motif_continuity, core.region_context_standalone, core.variant_jobs,
  evidence.r8_kit_regen_arms, evidence.r8_kit_ops_parity: 5 of 5 passed.
