# Contract: cost records and the shared spend rule (MG-1337)

## Driver option

`real_validation ... --spend-records FILE`

- FILE must lie inside the run's output folder (the driver's `--out` folder); any other path is refused before the
  first send (`spend_records.path_outside_run`). It must not exist yet (`spend_records.exists`); records are never
  appended to an earlier run's file.
- The driver writes the `opening` line before the first send. If that write fails, nothing is sent.
- When the run ends or stops, the driver writes `FILE.summary.json` (`mg.spend_summary/1`: the `spendByTask` summary
  and, with a key ring, the `reconcileKeyRecords` result against the ring ledger as it is then); a failed summary write
  is reported and leaves the records intact.
- Without the option no record is written and the run is unchanged (old route).
- The option never sends, retries, resends or switches a key or provider.

## Record file

JSON lines, UTF-8, `\n`, one object per line, each line flushed before the next request is sent. Fields and rules:
[data-model.md](../data-model.md). Labels, counts, codes, hashes and amounts only; no prompt, answer, key, credential,
e-mail or path.

## Amounts (fixed point)

For a class with count `n` and rate `r` (micro-USD per million tokens): `classMicros(n, r) = ceil(n * r / 10^6)`.

- `billed_micros = Σ classMicros(reported count, class rate)` over input, cache read, cache write 5m, cache write 1h
  and output; absent when any of these counts is not `reported` or any needed rate is missing.
- `uncached_equivalent_micros = classMicros(input + cache_read + cache_write_5m + cache_write_1h, input rate) +
  classMicros(output, output rate)`; it uses no cache or discount rate, so a fresh and a cached request with the same
  counts give the same value.
- `worst_micros = spendWorstCaseMicros(req, tariff, model)`:
  `classMicros(bound, max(input rate, cache_write_5m rate if cachePrefix)) + classMicros(maxTokens, output rate)`,
  where `bound` is the preflight's input bound; unknown when a needed rate is missing (for a `cachePrefix` request the
  cache-read rate is needed too, as in MG-1330).

## Charge rule (`spendCharge`)

| Response | Outcome | Booked |
|----------|---------|--------|
| usage reported, every class priced | `charged_reported` | `billed_micros` |
| usage reported, a class unpriced | `unpriced` | `worst_micros` |
| answered without usage, or failure `response.truncated` without usage | `charged_worst` | `worst_micros` |
| failure, uncertain after sending (timeout, cancel, network after send, `response.*` other than `response.truncated`) | `held_unresolved` | `worst_micros` |
| failure, credit or provider refusal with HTTP >= 400, or failed before sending | `released` | 0 |

The table is the MG-871 amendment 001 table (`keyRingCostWithoutUsage`) applied by both decorators, with the one
change for `response.truncated` (research R4). A truncated answer
is never `released`.

## Library functions (mg_core, Qt-free, no I/O except the file writer)

- `spendTariffFromPrices(const PriceTable&) -> Expected<SpendTariff>`
- `spendWorstCaseMicros(const StructuredRequest&, const SpendTariff&, const std::string& model) -> std::optional<std::int64_t>`
- `spendCharge(const StructuredResponse&, std::int64_t worst, const SpendTariff&, const std::string& model) -> SpendCharge`
- `makeSpendRecord(...)`, `spendRecordJson(const SpendRecord&)`, `spendRecordFromJson(const Json&) -> Expected<SpendRecord>`
- `SpendRecordFile::open(path, opening)`, `append(const SpendRecord&)` (flush; error on failure), `readSpendRecords(path)`
- `spendByTask(records) -> TaskSummary`, `reconcileKeyRecords(records, const KeyRingLedger&) -> KeyReconciliation`
- `keyRingLastUsedLabel() -> std::string`
- `BudgetedProvider::setSpendRecorder(SpendRecorder)`; `ProviderChainOptions::spendRecorder`

## Refusal codes

`spend_records.path_outside_run`, `spend_records.exists`, `spend_records.write_failed` (the run stops before the next
send), `spend_record.overflow`, `spend_record.negative_count`, `spend_record.parse` (with line number),
`spend_tariff.not_exact` (a price with more than six fraction digits; while records are written, the send is refused before
anything is reserved or sent), `spend_records.cli_backend` (`--spend-records` with `--backend cli`, exit 2, before anything is
sent: the CLI books no cost).

A request that the key ring refuses before the send (a `keyring.` code without an HTTP status) is `refused_unsent` with 0
booked. `request_id` numbers count per record file, so a run whose lanes share one FILE writes no id twice.
