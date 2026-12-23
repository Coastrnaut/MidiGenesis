# Research: MG-1354

## R1 Where the replay count comes from

- Decision: count in the bench loop as the delta of `Checkpoint::replayed` around one cell's `generateRealArm`.
- Rationale: `ReplayProvider::send` raises `cp_->replayed` exactly when it serves a saved answer
  (tests/tools/real_validation.cpp:1623) and writes nothing to the wire log on that path, so no later reader can
  recover it; the bench runs cells one at a time on one thread, so the delta belongs to that cell. The counter is read
  under `cp->m`.
- Alternatives: a field in `bench::Cell` (changes `reportToJson`, the bench report schema and its goldens); inferring
  replay from the wire log (replays leave no line there).

## R2 Why replayed cells are excluded whole

- Decision: a cell with `replayed_requests > 0` goes wholly to `usd_replayed_excluded`.
- Rationale: the row's `usd` is computed from the cell's total tokens (real_validation.cpp:6677..6680), which include
  the replayed answers' usage; the split is not recorded. The sent spend is the wire log's `charged_usd`, shown as
  `charged_usd_wire` beside the totals.
- Alternatives: proportional split by request count (a guess presented as a fact; rejected).

## R3 Model labels

- Decision: `provider` `claude` → `provider_reported`; any other provider (today `local`, LM Studio or an approved
  compatible endpoint) → `endpoint_claim_unverified`; `mock` true → `mock`. `model_verified` is always false.
- Rationale: the bench's served model is the provider's `response_model` (comparative_benchmark.h:113 "response model
  reported by the provider"); nothing checks it. A compatible endpoint chooses that string itself.
- Alternatives: comparing with the requested model and calling a match "verified" (a match proves nothing; rejected —
  a match or difference is reported as `model_differs` only).

## R4 Old rows

- Decision: a row without `replayed_requests` has replay state `unknown`, its USD counted in `usd_total` as before, and
  `cells_replay_unknown` counts them.
- Rationale: binding rule "a missing stored field takes the old route".

## R5 Duplicate cell keys

- Decision: two rows with one `arm|prompt|seed` key (A4 rows use arm `A4`-named rows of their own) → 7
  `evidence.bench_present.duplicate_cell`.
- Rationale: the bench's resume skips done keys (6640..6649), so a duplicate means a broken folder; summing it would
  double the money.
