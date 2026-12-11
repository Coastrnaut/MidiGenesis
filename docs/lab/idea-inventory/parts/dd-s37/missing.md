# dd-s37 missing and partly-done ideas

Slice dd-s37, pin f91f77541. Grouped by theme; one line per idea.

## Key and harmony measurement

- R-IDEA-43701 (missing, b:new): On third-poor material the notes-only key estimate should report tied or undecided mode instead of picking major, so mode misses are not overcounted (FB-029). Gap: All of it.
- R-IDEA-43702 (missing, b:new): Cadence and key checks use one key per song, so a local cadence or passage in another key reads as none; checkers need a local (per-section or windowed) key. Gap: All of it.
- R-IDEA-43710 (missing, b:MG-1054): Adherence reads only the first tempo and first metre of a song, so a later tempo or metre change the brief did not ask for is not seen. Gap: All of it.
- R-IDEA-43711 (partly done, b:new): The seam cadence rate counts a half cadence the same as a perfect authentic cadence, and any section ending on V counts; report subtypes and offer a closing-cadence rate that excludes half cadences. Gap: The rate split.
- R-IDEA-43716 (missing, b:new): Chord fit judges each note only by the chord at its onset in the engine chord map, with an uncalibrated pass line; a located repair can satisfy the map without changing heard harmony. Gap: All of it.
- R-IDEA-43746 (partly done, b:MG-1054): A stated-form guard (section count, length band, key, tempo, metre from the brief text) exists only in protocol wording, with no code; checking a finished song against what the brief said is a product check. Gap: Ranges and realised-notes length.

## Metric validity and composites

- R-IDEA-43705 (missing, b:MG-1105): Other no-input-scored-as-a-value defaults are not covered by MG-1105: leap_recovery scores its maximum when a melody has no leaps, stepwise_ratio scores 0 on repeated notes, and the weight-profile composite returns 0.0 with coverage 0 instead of undefined when no metric is known. Gap: All of it beyond MG-1105.
- R-IDEA-43708 (partly done, b:MG-1058): The metric relation table assumes the key and chord map move with the notes (fails when the key is estimated from notes) and leaves most sub-beat shift and section-reorder cells undeclared, so they are never tested. Gap: Completeness rule and the missing declarations.
- R-IDEA-43714 (missing, c): Metric confidence is a sample-size ramp, not a reliability estimate, yet it reads like one; rename it or add a real reliability estimate. Gap: All of it.
- R-IDEA-43752 (missing, b:new): The lab cycle ranks drum candidates on a single syncopation band, so a tom fill ranks beside full grooves and an energy parameter step leaves the score unchanged; band-only shortlists need a role or density guard and a parameter dead-zone report. Gap: All of it.

## Album building

- R-IDEA-43717 (missing, b:new): No command measures cross-track motif links in an album (studio album links does not exist), so album coherence (E31 primary and link secondaries) cannot be measured. Gap: All of it.
- R-IDEA-43720 (missing, b:MG-1138): Redesign the album-coherence entry: units should be independent albums (neighbouring briefs now share most songs), arms B and C should differ (shared bible vs independent songs), and the within-album diversity check should be estimable. Gap: All design items.

## Evidence runner and records

- R-IDEA-43722 (partly done, b:new): The canonical JSON writer refuses a non-finite number, so an analysis that legitimately produces an infinite threshold crashes; write non-finite values as null with a status field. Gap: Merge and an id.
- R-IDEA-43723 (missing, b:new): An experiment analysis error records only analysis_error: RuntimeError; the runner should record the exception text, the entry step and the input path and line. Gap: All of it.
- R-IDEA-43724 (missing, b:new): mg_evidence exits 0 when it refuses an entry before execution, so an operator log reading exit codes records refusals as success. Gap: Exit code mapping for run --entry refusals.
- R-IDEA-43725 (missing, b:new): A run of record cannot start from a root at the freeze commit itself: the runner reads the untracked evidence-build record from the root and requires a clean tree, and freeze-env refuses any other HEAD; the record should be readable without dirtying the root. Gap: All of it.
- R-IDEA-43726 (partly done, b:MG-1149): Every paid or offline run line should log the sha256 of the executable it ran, per invocation, and the exact command line; the first runner and the D1 rank step logged neither. Gap: Product-side logging for all commands, not only wrappers.
- R-IDEA-43735 (partly done, b:new): A deterministic analysis step hit the runner per-step time bound only because the machine was loaded; the runner needs an analysis-only rerun mode on recorded calls and a bound that is not sensitive to load. Gap: All of it.
- R-IDEA-43736 (partly done, b:MG-1151): Operator log lines repeat one stale concurrency value and print each entry outcome next to the process fields; record the paid lines running at entry start and end, and keep outcome fields out of the operator log. Gap: Concurrency at end in product drivers.
- R-IDEA-43737 (partly done, b:MG-1151): Lane process checks matched by program name (a test binary in a build slot stopped a paid chain; shell processes made wait checks wait); checks must use recorded PIDs or exact paths. Gap: Product drivers.
- R-IDEA-43738 (partly done, c): Run bundles over the hosting file-size limit blocked every automatic backup for hours; the bundle writer or backup should split large files into hashed parts with a whole-file hash sidecar. Gap: Automation.
- R-IDEA-43739 (partly done, c): A batch was reported complete when only the launched block range had run; batch reports must state the planned range beside the count, and readers check the row count against the protocol before reading results. Gap: Driver change.
- R-IDEA-43740 (partly done, c): A scripted rank step read brief names with CR line endings and reran into the same folders, overwriting earlier attempts; each attempt must write its own folder and list inputs must be read line-ending-safe. Gap: Tool guard.
- R-IDEA-43751 (partly done, c): Research run-file checkers refuse a copied segment only by its folder name and accept rows that claim real and not mock with a non-pinned model id; checks should detect duplicate content by hash and require the pinned model id. Gap: Content and model checks.
- R-IDEA-43712 (partly done, c): A tools arm means tools were offered, not used; report the share of cells that called at least one tool beside every tools-arm result. Gap: Product summary field; research column fill.

## Paid generation spending and keys

- R-IDEA-43727 (missing, b:MG-1079): Key-ring and share reservations are kept only as per-key totals, so a held reservation cannot be traced to its request; record each reservation with request id, share, worst case, time and settle outcome. Gap: All of it.
- R-IDEA-43728 (missing, b:MG-1079): The key ring and the share book failed requests under different rules (truncated answers charged to the share but not booked by the ring; different worst-case estimators), so ring spend understates billing; use one booking rule or report both. Gap: All of it.
- R-IDEA-43729 (partly done, b:new): Key switching should cover every definite spend or credit refusal (not one message text), rerun the refused cell once on the next key, charge 0 for refusals that used 0 tokens, stop a driver after consecutive 0-token refusals, allow capping a key at its spent amount, and be tested with a mocked 400. Gap: In-product switching, 0-token booking, driver stop rule.
- R-IDEA-43742 (missing, b:new): The aisong dry run prices every role call at the session token limit times the call count, so the worst case of a song is far above any real charge and blocks larger settings; price roles at their real limit while keeping an upper bound. Gap: All of it.
- R-IDEA-43749 (missing, b:MG-1079): The frozen binary takes a machine-wide key-ring lock, so two paid lanes cannot run at once even with different keys; per-key locks, separate spend files and one combined credit gate would let lanes run in parallel safely. Gap: All of it.

## Study design

- R-IDEA-43734 (missing, c): The key-accuracy entry was under-clustered for its registered cluster bootstrap; a redesigned entry needs enough clusters for the validated minimum of the method. Gap: All of it.
- R-IDEA-43744 (missing, c): Paid study arms ran in sequential blocks, so provider drift and late stops fall on one arm; later studies should interleave arms per brief. Gap: All of it.
- R-IDEA-43748 (partly done, c): An optimised-settings learning loop needs guards: one change per batch with a dated note, a fixed rule or a confirmation batch against the winner curse, one-at-a-time ablations of bundled settings, and songwriter-guide advice tied to records without quality claims. Gap: Rule and ablation plan.

## Privacy and export checks

- R-IDEA-43753 (missing, b:new): The egress check polls endpoints every 100 ms, so a shorter connection can be missed and a zero count bounds only longer connections; add an event-based connection record. Gap: All of it.
- R-IDEA-43757 (missing, b:MG-1037): SMF round trips are checked only by a project-written reader and MusicXML is not measured; add an outside-reader cross-check and a MusicXML round trip. Gap: All of it.
