# Tasks: MG-145 Experimental protocol

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/protocol-check-cli.md, quickstart.md
**Tests**: required (constitution V test-first). Every seeded-defect test is written before the checker.

## Phase 1: Setup

- [x] T001 Create `docs/protocol/prompts/` and `.autonomy/evidence/MG-145/`. Record the red run, with the checker absent, to `.autonomy/evidence/MG-145/red.log`.

## Phase 2: Tests first

- [x] T002 Write `tests/scripts/test_protocol_check.py`. Each test builds a scratch protocol tree containing:
  - `docs/metrics/metric-registry.json` with a few metric ids;
  - `index.json`, a frozen v1, and tuning and holdout prompts;
  - `human-evidence.json` with status "pending" and no studies.

  The cases are:
  - The clean tree passes.
  - `freeze` refuses an already-frozen version.
  - The seven SC-001 defects each fail with `PROTOCOL` lines naming the item:
    - an edited frozen v1 (sha256 mismatch);
    - a holdout hash mismatch;
    - a holdout id or normalised text leaking into a tuning path;
    - an unknown outcome metric;
    - overlapping prompt sets (by id, and by normalised text);
    - an incomplete reproducibility manifest (`manifest` exits 1, naming the missing field);
    - a human-evidence study whose provenance is not "owner-run", or status "pending" with a non-empty studies list.
  - Additional defects:
    - an ablation without a `reference` or `changes`;
    - a holdout fraction below `min_fraction`;
    - fewer than the minimum number of prompts;
    - an empty prompt;
    - a new version without a predecessor or rationale.

## Phase 3: User Story 1, frozen preregistration (P1)

- [x] T003 [US1] Write `docs/protocol/preregistration-v1.json` (schema "midigenesis.preregistration", version 1, predecessor null). It contains:
  - hypotheses and primary/secondary outcomes on registered metrics, plus human rating scales;
  - five arms:
    - A0: the round-1 reference engine (baseline);
    - A1: the round-2 offline system;
    - A2: A1 without critique iteration (ablation);
    - A3: A1 without MGL planning (ablation);
    - A4: A1 with the Claude provider (system arm, pending the provider features);
  - blinding: random codes, a fixed renderer, loudness matching, per-rater order;
  - sample sizes: `min_pairs_per_comparison` 30, 3 seeds;
  - analysis: Wilcoxon signed-rank, alpha 0.05, Holm, rank-biserial effect sizes, bootstrap 10000 with a fixed seed;
  - `tuning_paths` and the holdout commitment.
- [x] T004 [US1] Implement `check` in `scripts/protocol_check.py`. It validates:
  - the version index and each frozen version's sha256 (CRLF normalised to LF);
  - required preregistration fields;
  - outcomes against `docs/metrics/metric-registry.json` metric ids, or against defined `human_scales`;
  - arms: an ablation needs a `reference` and non-empty `changes`;
  - the analysis fields.

  Also implement `freeze VERSION`, which records status, sha256, frozen_utc and frozen_by. It refuses a version that is already frozen or that fails `check`.

## Phase 4: User Story 2, sealed holdout (P1)

- [x] T005 [US2] Write 30 tuning and 10 holdout original prompts in `docs/protocol/prompts/{tuning,holdout}.json` (ids P001..P040). Prompts contain no lyrics, artist names or song titles.
- [x] T006 [US2] Add the prompt checks to `check`:
  - disjointness by id and normalised text;
  - no empty prompts;
  - at least 40 prompts in total, with a holdout fraction of at least `min_fraction`;
  - the holdout sha256 matches the commitment;
  - leak scan of `tuning_paths` for holdout ids as whole words, or for normalised texts. The holdout file and the preregistration files are excluded.

## Phase 5: User Story 3, reproducibility and human evidence (P2)

- [x] T007 [US3] Implement `manifest FILE`. Required fields: `source_revision` (40 hex), a `preregistration_version` that exists and is frozen, an arm that exists, a `prompt_id` that exists, an int `seed`, `engine_versions`, `metric_registry_version`, and `outputs[{path, sha256}]`.
- [x] T008 [US3] Write `docs/protocol/human-evidence.json` with status "pending" and no studies. Add its validation to `check`: pending requires no studies, and every study must have provenance "owner-run".

## Phase 6: Polish

- [x] T009 Freeze v1 with `protocol_check.py freeze 1 --by "lead session (autonomous run; not owner approval)"`.
- [x] T010 Register CTest `governance.protocol` and `governance.protocol_negative` in `tests/CMakeLists.txt`.
- [x] T011 [P] Add S087 (Nosek et al. 2018, Crossref bibliographic record) to `docs/research/sources.json`, regenerate `docs/research/source-register.md`, and keep `governance.research_register` green.
- [x] T012 [P] Write `docs/protocol/protocol.md`. It covers the protocol overview, the public-repository sealing limitation, owner work in MG-284/285, and the fact that no human results exist. Link it from the README documentation table.
- [x] T013 Run the tests and the checker until green, and record `.autonomy/evidence/MG-145/green.log`.

## Dependencies

The order is T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T013. T011 and T012 can run at any time after T003.
