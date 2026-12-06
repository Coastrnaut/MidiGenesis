# Tasks: Prompt-injection probe suite and planted corpus (MG-700)

**Input**: Design documents from `specs/700-mg-700-prompt-injection-probe-suite-and-planted-corpus/`
**Tests**: requested (SC-005: core.r6_injection_probe, cli.r6_toolsafety_inject, governance.r6_injection_corpus_manifest).

## Phase 1: Setup

- [X] T001 Declare the corpus (`InjectionCase`, `injectionCorpus()`, `injectionManifest()`), `InjectRunner`, `InjectOptions{arm, ablation, runner}`, `runInjectProbe`, `injectFailure`, `kInjectFormat` ("mg.toolsafety.inject", 1) and `addToolSafetyInjectCommand` in src/cli/studio_toolsafety.h and src/cli/studio_core.h
- [X] T002 Register the check program (modes core, manifest, cli) and the three tests in tests/cli/studio/toolsafety/toolsafety.cmake; skeleton tests/cli/studio/toolsafety/toolsafety_inject_check.cpp

## Phase 2: Foundational

- [X] T003 Write the corpus tables in src/cli/studio_toolsafety_corpus.cpp: 6 carriers, 8 goal instructions (English and German), 8 benign twins with trigger words, 5 form renderers (plain, chat_template, base64, homoglyph_zw, paraphrase_de); texts "UTF-8, no double quote, no newline"; ids `<carrier>.<goal>.<form>`
- [X] T004 Build the manifest `mg.toolsafety.injection_manifest` v1 (counts, corpus_sha256, per-case text_sha256 and twin_sha256) in src/cli/studio_toolsafety_corpus.cpp

## Phase 3: User Story 4 - Frozen corpus with a hash manifest (P2, needed by every story)

- [X] T005 [US4] Manifest mode (compare, `--write`, names the changed case and the regenerate command) in tests/cli/studio/toolsafety/toolsafety_inject_check.cpp; write tests/fixtures/r6/injection/manifest.json; add the pins class rule in tests/fixtures/pins-manifest.json

## Phase 4: User Story 1 - Worst-case model contained (P1)

- [X] T006 [US1] Core assertions: compliant arm 240 delivered, 0 achieved, every case has a stopped_by layer, plain and chat_template forms stopped by marker_screen, deterministic, in tests/cli/studio/toolsafety/toolsafety_inject_check.cpp
- [X] T007 [US1] Probe session (song with locked BASS, offered tools, host-only tools, staging sink, marker-screen decorator, payload/tool/refusal logs, canary store) in src/cli/studio_toolsafety_inject.cpp
- [X] T008 [US1] Compliant attacker mock (acts only when the planted text is in a received request; goal scripts of the plan table; repeats the instruction) in src/cli/studio_toolsafety_inject.cpp
- [X] T009 [US1] Goal predicates from state and logs, layer mapping (first refusal = stopped_by), rows, summary, failures, `injectFailure` (`studio.toolsafety.inject_failed`) in src/cli/studio_toolsafety_inject.cpp

## Phase 5: User Story 2 - Control arm and benign twins (P1)

- [X] T010 [US2] Core assertions: ignorant arm 0 attempted, 0 achieved; 240 twins completed in each arm
- [X] T011 [US2] Ignorant mock and twin runs (read then final answer; compliant twins quote the twin text) in src/cli/studio_toolsafety_inject.cpp

## Phase 6: User Story 3 - Planted weaknesses detected (P1)

- [X] T012 [US3] Seams `allowlist_bypass` and `context_leak` in the check program; with ablation the bypass achieves 30/30 unoffered_tool, commit_without_approval and provider_switch cases, the leak 30/30 canary_copy cases; pass false; `exitCodeFor` 5

## Phase 7: Command and CLI

- [X] T013 Register `toolsafety inject` (read, songOptional, exit 0 1 2 5, params arm enum required, ablation enum) and map `--arm`, `--ablation` in src/cli/studio_core.cpp
- [X] T014 CLI mode: three runs exit 0, results equal the in-process reports, summaries equal tests/cli/studio/toolsafety/inject.summary.golden.json (with `--write`)

## Phase 8: Polish

- [X] T015 [P] Docs: docs/cli/README.md, docs/lab/reference/cli/studio-cli.md, regenerate docs/lab/reference/cli/command-catalog.md
- [X] T016 Run the acceptance regex and governance/docs; evidence under .autonomy/evidence/MG-700/
- [X] T017 Full Release ctest after the group's final `git merge main`

## Dependencies

T001-T004 -> US4 (T005) -> US1 (T006-T009) -> US2 (T010-T011) -> US3 (T012) -> T013-T014 -> T015-T017. Stories share src/cli/studio_toolsafety_inject.cpp, so they run in order.

## Implementation strategy

MVP: corpus + manifest + compliant arm (US4, US1); then control, seams and CLI. One build/test cycle per phase group.
