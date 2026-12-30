# Research: MG-1153 tokenizer bound report

All decisions are documented reversible defaults (autonomous run, no blocking questions).

## D1 Pre-fixed column list (settled: MG-1134 uses the same)

- **Decision**: the usage file header is exactly, in this order: `request_id`, `lane`, `bound_version`, `e_micro_usd`,
  `input`, `cache_read`, `cache_write_5m`, `cache_write_1h`, `output`, `size_tier`, `service_tier`, `priority_tier`,
  `batch_tier`, `fees`. Order is fixed so the header comparison is one exact string match per column.
- **T001 (implement, 2026-12-10)**: MG-1134 unspecified, provisional list kept (no specs/ folder or field list for
  MG-1134 on this branch); re-compare at T016 and before the gate.
- **T018 (2026-12-30), compared again**: same. specs/1134-mg-1134-fullsong-records-resume (data-model.md, "Usage row") takes the 14 columns
  in this order, and its test compares the header (tests/qt/fs/fsc_records.cpp, `fullsong.fsc_usage_rows`). E, lane, cache-write
  duration, tiers and fees are there for each request, so no gap goes back to MG-1134. Three values to know: `lane` is the experiment's
  name; `bound_version` is `wire-worst/1`; without a reported service tier the three tier columns are `-`, which this report refuses.
- **Rationale**: spec FR-003 lists these groups; the two cache-write durations are the ones the provider reports today;
  `bound_version` gives the report the "bound version named in the rows" (FR-005).
- **Alternatives**: free column order (rejected: harder to refuse unknown columns and to read); one generic
  `cache_write` column (rejected: §13 prices cache durations separately, and F0 plants a cache-write premium).
- **Divergence**: MG-1134 owns the real field names. If they differ, the contract's list is edited before the gate
  (plan, Dependencies).

## D2 Exit codes

- **Decision** (lead decision 2026-12-10, reversible): the MG-1023 table. 0 = every compared row passes check (i) and
  E >= B_ue; 5 = fail: at least one row fails, or every row is excluded (report written, every failing row named in
  the envelope); 7 = every input refusal (column, value, overflow, empty, price table, ended-lanes list, lane not on
  the ended list, forbidden path), told apart by the error code; 2 = usage (missing option, no `--check`); 3 = I/O
  (cannot read or write); 1 = internal error only. Refusals write no report.
- **Rationale**: one exit table across the Round 8 commands; the envelope's error code (`token_bound.row_fail`,
  `token_bound.class_unpriced`, `token_bound.none_compared` or the refusal code) names the reason, and the tests
  assert the code, not only the number.
- **Alternatives**: rc 0/1 as first allocated (rejected by the lead decision: 1 means internal error in the table);
  separate 5 validation / 7 policy refusal codes (rejected: every refusal exits 7, the error code separates them).

## D3 Price table format

- **Decision**: strict JSON, schema `mg.token_bound.prices/1`: `dated` (YYYY-MM-DD), `input_micro_usd_per_mtok`,
  `output_micro_usd_per_mtok` (integers), `allowed_usage_classes` (list from `input`, `cache_read`, `cache_write_5m`,
  `cache_write_1h`, `output`), `allowed_tiers` (object: marker -> list of allowed values), `fees` (object: fee name ->
  integer micro-USD per unit, every listed fee is allowed). Unknown keys refuse the table.
- **Rationale**: B_ue needs only the uncached input rate and the output rate plus the allowed lists; JSON is parsed by
  the existing strict parser.
- **Alternatives**: MG-1127's table directly (not specified yet); TSV (rejected: nested allowed lists).

## D4 Check (i) semantics

- **Decision**: a usage class "appears" when its count is non-zero; a non-zero count in a class not in
  `allowed_usage_classes` fails the row with `token_bound.class_unpriced` naming the class. A tier marker value not in
  its allowed list fails the row the same way (`<marker>=<value>`). A fee name not in `fees` fails the row.
- **Rationale**: §13 "an excluded class that appears anyway fails check (i)"; a zero count is not an appearance.

## D5 B_ue arithmetic and rounding

- **Decision**: B_ue = sum over the input-side classes (`input`, `cache_read`, `cache_write_5m`, `cache_write_1h`) of
  ceil(count x input rate / 1,000,000) + ceil(`output` x output rate / 1,000,000) + sum of fee count x fee price, all in
  unsigned 64-bit micro-USD with checked multiply and add. Rounding up is per class (the stricter of per-class and
  per-row, so the check can only get harder).
- **Alternatives**: one ceil per row (rejected: can be up to 4 micro-USD lower).

## D6 Rows without reported usage

- **Decision**: a row whose nine usage and tier columns are all `-` and whose `fees` is `-` is "no reported usage":
  excluded, counted in `counts.excluded_no_usage`, never a pass. A row with only some `-` values is refused (7,
  `token_bound.partial_usage`). An empty `fees` value meaning "no fees" is written `none`.

## D7 Ended lanes

- **Decision**: `--ended-lanes FILE` is tab-separated, header `lane<TAB>end_record_sha256`, one line per ended lane,
  sha256 as 64 lowercase hex. Every row's `lane` must be listed, else exit 7 `token_bound.lane_not_ended`. The command
  does not open end records; it records the list's own sha256 in the report.

## D8 Forbidden paths

- **Decision**: any of `--in`, `--prices`, `--ended-lanes`, `--out` whose lower-cased path contains `holdout`
  (which covers `r6-holdout`), `bin-root`, `freeze` or `reserve-build` is refused (7, `token_bound.forbidden_path`) before any file is
  opened.
- **Rationale**: spec Edge Cases; same pattern as MG-1140 `listening-check` (path-name test, no folder walk).

## D9 Report determinism

- **Decision**: canonical JSON (sorted keys, LF, no timestamps, input files named by sha256 and base name only), rows
  in input order. Byte-equal reruns are tested (SC-003) and the all-pass fixture's report is compared with a committed
  expected file.

## D10 Scope notes

- F0 receipt row 9 mentions "actual E_avail used"; that belongs to the real-data receipt step, not to this command
  (spec Assumptions), and is not added here.
- The billed money check (billed <= kappa x B_ue, check (ii)) stays with MG-1079.
