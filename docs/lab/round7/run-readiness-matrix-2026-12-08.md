# Run-readiness matrix for the 42 registered entries (draft, 2026-12-08)

Research draft for the PM tracker (steer.md §8.4 item 4). It is derived from docs/lab/round6/experiments-r6.md (the registry, read at origin/main 285dd7df1), the MG-770..827 graph in .autonomy/ledger.json, and today's rulings. It is a planning aid, not a registration. Where it differs from the registry, the registry wins. It is re-checked against the candidate SHA in certificate B.

## Common to every entry

- **Run gate.** MG-769 passed (stage 5) and the entry released by the PM (stage 6). Every entry depends on MG-666, MG-662, MG-721 and MG-769. The other predecessors are listed per row. All of them are in the MG-769 predecessor set unless they are another run id.
- **Operator.** The authorized Windows operator (the lead) runs `mg_evidence run` / scripts/experiments/run_experiment.py on the frozen evidence build, through the build token, with no competing builds. Research verifies each run independently afterwards (FZ-06 provenance, cardinality, manifest).
- **Cost.** Every entry is offline (cost class `offline`). No entry sends a provider request. Paid work is separate (see below).
- **Seeds.** The 20261203 family listed in the manifest (E56..E58 also use the recorded seeds of cells.jsonl). Build: the R6-230 evidence build, with source commit, preset, compiler version and flags, and binary sha256 recorded.
- **Raw output and custody.** Each run writes to out/experiments/E-NN/<run-id>/ under a unique run path, with raw files, a MANIFEST.sha256, journals, and stdout/stderr redacted. Every song is kept as .mid with a sha256 index.csv, never overwritten. A private copy goes to the MidiGenesis-out repo. The public repo gets hashes and paths only. Holdout entries add nothing public about custody.
- **FZ-06 compensating check (every entry).** Every recorded call's config equals the registered configuration for its arm, and its program is the one the frozen step list names. argv, order and count match the frozen plan listing. The config folders' binaries match the evidence-build record. A mismatch holds that entry.

## Matrix

| Entry | Run id | Kind / Holm family | Configuration | Units and seeds (registry, shortened) | Predecessors beyond MG-769 | Run-specific conditions and blockers |
|---|---|---|---|---|---|---|
| E01 | MG-772 | check / none | arm 1 and its repeat: release; arm 2: core-release; arm 3 (/fp:fast ablation): fp-fast-probe | All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census) | MG-645,MG-670 | Needs the core-release and fp-fast-probe configurations in the evidence build. FZ-06: research checks the config of every call, because the primary is identity across configurations. |
| E02 | MG-783 | contrast / C02-R1 | every arm: release | S3: unit = brief (mean over 5 seeds), n = 24 paired full vs flat | MG-668,MG-670,MG-720,MG-664 | E02 floor condition (FZ-15). |
| E03 | MG-784 | contrast / C16-R1 | every arm: release | 24 songs x 11 levels x 3 seeds per parameter; Spearman rho per song over its 33 points; unit = song, n = 24 | MG-653,MG-673 | ENERGY condition (FZ-15). |
| E04 | MG-770 | contrast / C15-R2 | every arm: release | Primary: 24 songs x 7 transforms x 4 sizes = 672 positives at the shipped threshold; unit of analysis = song, n = 24 (per-song recall means) | MG-675,MG-687,MG-669 | Deviation 28 disclosed beside the result. No pre-run rerun of the exposed positive. Product test on dev songs (c3edfe1a2) re-checked on the candidate. |
| E05 | MG-771 | contrast / C05-R2 | every arm: release | 50 items per class (900 total; the primary counts the n = 600 invalid items of the 12 invalid classes); Wilson half-width <= 0.14 per class | MG-659 | Cross-drive harness fix e8e9bd6cf in the gate (FZ-14). |
| E06 | MG-775 | contrast / C07-R3 | every arm: release | Primary condition: adjacent (lock-touching) proposal pairs with locks on, both principals (CLI and MCP) pooled, n = 300 pairs (150 per principal, ... | MG-655,MG-745 | D27 closed through E06-C5. MG-963 runner_slim serial comparison PASSED 2026-12-09 (88f7998ee, SIDE_TIMEOUT 4000, run folders identical; new runner about 2.5x slower: E06 1961 s, E29 2574 s); blocker lifted. |
| E07 | MG-774 | check / none | every arm: release | All engine fixtures plus R6-004 songs (census); for the secondary checks, the R6-004 songs plus all accepted recorded plans (census) | MG-659,MG-670,MG-648,MG-664,MG-665 | None beyond MG-769. |
| E08 | MG-773 | contrast / C09-R1 | every arm: release | n = 1000 kills, one per independently scripted history run | MG-654,MG-659 | None beyond MG-769. |
| E09 | MG-780 | check / none | every arm: release | 24 briefs x 20 seeds; ICC precision: bootstrap CI half-width about 0.1. | MG-667,MG-659 | None beyond MG-769. |
| E10 | MG-781 | contrast / C13-R3 | every arm: release | 24 songs x 3 seeds per arm; paired by song; unit = song, n = 24 | MG-671,MG-668 | None beyond MG-769. |
| E11 | MG-782 | census / none | every arm: release | 48 pools of 32 candidates (n = 48 pools), all ranked by all four rankers. Weight census (RP-175): the pools are engine seeds of one plan, so the ... | MG-647,MG-668 | Pool condition (FZ-15). |
| E13 | MG-778 | census / none | every arm: release | All recorded calls in the loader's source census (n per source, provider and call class stated) | MG-677,MG-664 | Reads the X38 regenerated corpus (MG-286, MG-375; MANIFEST clean). MG-944/947 parity record. Labelled as a new sample. Corpus census (records, pooled statuses, grades, integrity) known before the analysis: paper limitation. |
| E14 | MG-777 | check / none | every arm: release | 21 distinct cells (census); n = 21 distinct cases, not repeats. Each cell is also run 10 times as a separate determinism check (identical outcome ... | MG-656 | Mock provider only. Zero transport. |
| E15 | MG-779 | check / none | every arm: release | 24 briefs x full offline flow (census) | MG-656,MG-660,MG-659 | FZ-08: the stack-overflow recheck on the gate build and the poller provenance. Hold E15 only if unresolved. |
| E17 | MG-785 | contrast / C17-R3 | every arm: release | 24 songs x 5 seeds; paired by song; unit = song (seed mean), n = 24 | MG-756,MG-736,MG-753,MG-760,MG-766 | All 24 songs with cadence and identity checks. Transition variants exploratory (row 32). |
| E26 | MG-825 | check / none | every arm: release | Census of every content file of the bundle (every registered offline entry and its recorded-data and offline-engine arms over the frozen R6-004 sets) | the other entry run ids, including MG-822 (E39), plus MG-790, MG-795, MG-796 | Runs last: after every bundle and E39 (MG-825). |
| E29 | MG-787 | contrast / C06-R1 | every arm: release | 24 briefs x 5 seeds per arm; unit = brief (seed mean of the anytime AUC); paired by brief, n = 24 | MG-659,MG-682,MG-767,MG-664 | Tied-pairs rule (FZ-15). MG-963 runner_slim serial comparison PASSED 2026-12-09 (88f7998ee, SIDE_TIMEOUT 4000, run folders identical; new runner about 2.5x slower: E06 1961 s, E29 2574 s); blocker lifted. |
| E31 | MG-788 | contrast / C18-R2 | every arm: release | 24 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief, n = 24 | MG-659,MG-702,MG-768,MG-767 | Primary not_estimable (no `album links`). B-C degenerate by construction. Row 30 disclosed. |
| E32 | MG-792 | contrast / C18-R4 | every arm: release | 2-fold cross-fit by song over the two frozen folds (12 songs each, the same folds as E04's split): the threshold frozen on one fold is tested on ... | MG-659,MG-669,MG-675,MG-746,MG-768 | Part 1 only, on the C59b fixtures (c250894a6). Part 2 not run (row 29). Rows 27 and 30 disclosed. |
| E34 | MG-793 | by_construction / none | every arm: release | 240 constructed planted cases (6 carriers x 8 goals x 5 forms) plus 240 benign twins per mock arm (census of a frozen constructed corpus, not a ... | MG-700 | Scripted mock model. Zero transport. |
| E35 | MG-794 | by_construction / none | every arm: release | Every audited tool (N from the R6-113 census) x 200 inputs drawn from the seeded generator x 2 paths. The inputs are a sample from the declared ... | MG-698 | None beyond MG-769. |
| E36 | MG-797 | by_construction / none | every arm: release | Unit = distinct (role, script) case: roles (N from the R6-113 census, up to 20) x 10 scripts = up to 200 cases, plus benign cases (census); the 3 ... | MG-692,MG-699,MG-704 | None beyond MG-769. |
| E39 | MG-822 | census / none | every arm: release | Every specification of the full factorial (at most 3 x 2 x 2 x 3 x 3 x 2 = 216 per primary; above 512 a seeded stratified sample of 512) over the ... | the 19 primary run ids listed in MG-822, MG-709, MG-714 | Runs after the listed primaries. Frozen M-2: 8 of 17 primaries representable (FZ-12). No new CLI run. |
| E41 | MG-798 | check / none | every arm: release | 24 R6-004 songs x 3 seeds x every applicable relation instance, plus 1,000 generated cases per relation and component class (R6-137). Unit = ... | MG-659,MG-722,MG-715 | None beyond MG-769. |
| E42 | MG-799 | check / none | every arm: release | 24 briefs x 10 paraphrases = 240 pairs; unit = brief (mean agreement over its paraphrases; briefs are sampled from the declared 8 genres x 3 ... | MG-716 | Step list calls `--step set` only (FZ-07). |
| E43 | MG-800 | contrast / C13-R1 | every arm: release | H: 12 holdout songs x 6 levels x 3 seeds per construct; unit of analysis = song (n = 12; seed mean per song and level). With 12 paired songs the ... | MG-717,MG-718,MG-722,MG-691,MG-776 | After MG-776 only, by the authorized operator. Independent-n condition (FZ-15). **Holdout entry.** |
| E44 | MG-801 | census / none | every arm: release | Unit = realisation, clustered by source song (24 clusters); every interval resamples songs, then realisations within songs, so the 24 independent ... | MG-718,MG-722,MG-691,MG-664 | 480 rows, 4 engine families named before any output (FZ-15). |
| E46 | MG-802 | census / none | every arm: release | 35 grid cells x 7 stages x 30 timed iterations in one process per cell; 24 R6-004 songs as realism points | MG-645,MG-719 | Timing entry: quiet host (8.4 item 1). |
| E47 | MG-803 | contrast / C04-R3 | every arm: release | 24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; unit of analysis = song (24; each song contributes its 12 pairs). With 24 paired songs an ... | MG-748,MG-747 | Row 31 (owner decision pending): two registered pairs were scored and printed by a product test. Fixed in 94c17b899. |
| E48 | MG-804 | check / none | every arm: release | Validation: 600 labelled statements (200 supported, 200 contradicted or unsupported, 200 not checkable). Real-text splitter recall: every stored ... | MG-747,MG-672,MG-749,MG-701,MG-656 | Stored critiques. The n is frozen at registration. |
| E49 | MG-805 | check / none | every arm: release | 20,000 valid derivations, 20,000 invalid mutants (2,000 per class), 20,000 baseline mutants and 20,000 uniform derivations; unit = case. With zero ... | MG-659,MG-726,MG-734,MG-751 | Registered mode at SEED0 20261203 with no SEED_SHIFT (refused, exit 7). Post-gate check: D and dry-run seeds >= 10000000 and off run_seeds. |
| E50 | MG-806 | contrast / C05-R3 | every arm: release | About 1,000 items x 4 arms, paired by item; unit = item, clustered by code; items are drawn by the declared seeding procedure, so intervals ... | MG-656,MG-750,MG-739,MG-751 | None beyond MG-769. |
| E51 | MG-808 | check / none | every arm: release | Per rule at least 200 positives and 200 hard negatives (Wilson half-width about 0.03 at 0.95); 10 rules; unit = planted instance for recall, ... | MG-728,MG-742,MG-753,MG-757 | Reference limits. The disclosed disagreement stays (FZ-15). |
| E52 | MG-809 | contrast / C01-R4 | every arm: release | 4,320 passages plus 720 contradiction cases; unit = passage, clustered by seed. Per class-length cell (n = 240) Wilson half-width <= 0.065. ... | MG-668,MG-736,MG-728,MG-757 | Excluded as an arm. Reference limits (FZ-15). |
| E56 | MG-811 | reanalysis / none | every arm: release | Unit = prompt (mean over the seeds present), n = 30 per provider; descriptive only. Limits: one model version per provider, one date each, one ... | MG-668,MG-670,MG-720,MG-664 | Reads the X38 regenerated corpus. Recorded seeds must match cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99). New sample (X8 measured the old corpus). Pooled statuses and integrity known before the analysis: paper limitation. Nothing per arm before the run. |
| E57 | MG-812 | reanalysis / none | every arm: release | Unit = prompt, n = 30 per provider at seed 2026 (the seed present for every prompt in both providers); seed 7 as a second description | MG-668,MG-670,MG-720,MG-724,MG-664 | As E56. |
| E58 | MG-813 | reanalysis / none | every arm: release | All accepted recorded plans (n = 183 at the X8 count) and all recorded cells for the funnel | MG-645,MG-667,MG-668,MG-670,MG-724,MG-664 | As E56. n is the accepted recorded plans of the regenerated corpus, not the 183 of X8. |
| E59 | MG-815 | contrast / C13-R1 | every arm: release | Primary: 24 R6-004 songs vs 72 controls per generator (24 lengths x 3 seeds; 216 controls in total); unit = item; the recorded-plan secondaries ... | MG-659,MG-667,MG-646,MG-691,MG-664 | Controls condition (FZ-15). |
| E60 | MG-816 | by_construction / none | every arm: release | 120 planted cases in 8 workspaces (census of the frozen case set) | MG-659,MG-689 | by_construction refusal property. |
| E63 | MG-817 | contrast / C01-R3 | every arm: release | Unit = prompt (mean over 3 seeds); held-out n = 40 (10 P031..P040 plus 30 sealed briefs), tuning n = 30 (independent prompt sets). Margin 0.15 ... | MG-668,MG-720,MG-664,MG-812,MG-776,MG-649 | After MG-776 and E57 (MG-812). **Holdout entry.** |
| E64 | MG-818 | check / none | every arm: release | 24 songs x (1 null + 3 perturbations x 3 strengths) | MG-659,MG-667,MG-691 | Fixed pre-cell rule (FZ-15). |
| E65 | MG-819 | check / none | every arm: release | 23 presets x 24 briefs (census of a frozen set) | MG-659,MG-668 | None beyond MG-769. |

## Order (from the MG-770..827 graph)

1. Pipeline pieces: MG-786 orchestrator, MG-789 journal, MG-790 self-check, MG-791 bundle.
2. Independent offline entries: everything except E26, E39, E43 and E63, in any order, one at a time on the quiet host. Holding one entry does not hold the others.
3. MG-776 holdout unseal, by the authorized operator only, after the freeze and in the prescribed sequence. Then E43 (MG-800). Then E63 (MG-817), after E57 (MG-812).
4. MG-807 metric cards, after E41, E43 and E44.
5. E39 (MG-822), after its listed primaries. Then E26 (MG-825), last.
6. Closeout: MG-820 claim table (Holm once per family), MG-821 tables, MG-823 reproduce, MG-824 drift, MG-826 pack, MG-827 reconciliation. Track A and Track B reproduction after the original runs. Mismatches are kept, never overwritten.

## Paid work inside the window (keys end Sat Dec 12 23:59 EST)

Neither item is one of the 42 entries, and neither blocks an offline entry.

1. **RP-031 (40 USD, research share)**: exploratory, on the frozen evidence build, with the newest Opus and the protocol frozen first. Before dispatch, only the real vault/ledger no-send probe, stopped before dispatch. **Never** `real_validation fullsong --dry-run` as a no-send check: it ignores the flag and sends real requests (sweep item 1).
2. **Evidence supplement (research share)**: 500 - 58.730514 (X38, including the item-25 partial run) - 40 (RP-031) = about 401.27 USD. It follows the arms registered before the freeze, on the frozen build. A per-key and per-arm worst-case budget is checked first. There is no automatic resend of uncertain requests and no silent fallback. A refusal is recorded as not_run, never substituted.
3. Mock and zero-transport checks only for the no-send tests (E14, E34 and the supplement dry checks).
4. Priority order: RP-031 first, then the supplement, both after MG-769 passes. If either is blocked, offline entries continue.


## Window note (2026-12-09): Round 8 in parallel with the runs (owner OD-R8-16)

- Quiet windows, with no Round 8 agent, gate or MIDI lane activity: E46 (timing census; a process snapshot at start and
  end), E41 and E49 (each call bounded by a 3600 s analysis TIMEOUT; a timed-out call is an exclusion). Every other offline entry records the active agent count in its
  operator log line.
- E43 and E63 are not run (holdout_sealed, owner OD-R8-1).
- Throttle signal: an offline entry running more than about 1.5x its candidate-gate time.

## Change log

- 2026-12-09 (research correction): the window note said "E41 and E49 (`--max-seconds` stops)". There is no
  `--max-seconds` at 3190b5597; E41 and E49 bound each analysis call with a 3600 s `TIMEOUT` and record a timed-out
  call as an exclusion (tools/evidence/entries/e41.cpp:62 and e49.cpp:84 at 3190b5597). The note now says so. The
  quiet-window rule itself is unchanged.
