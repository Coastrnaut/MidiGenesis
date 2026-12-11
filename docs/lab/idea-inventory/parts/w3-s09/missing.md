# Missing and partly done ideas: part w3-s09

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b76 r19 registers, b8, b80 to b85r6, b87).
Funding and spend proposals are excluded. No result values are copied.

## Workflow: generate

- R-IDEA-10912 (partly done): Make the reservation input estimate closer to real input (chars/2 and a fixed 4000-token
  estimate are about twice real input), so the allowance a musician sets is not shortened by the estimator. Still
  missing: a fixed estimate exists; a closer estimator with a stated margin is missing.
- R-IDEA-10917 (missing): When the in-loop check accepts a draft, end the attempt with that checked draft byte for byte
  as the answer, with no further request.
- R-IDEA-10919 (missing): Allow one tool call per turn in the tool arm, so the check budget is equal across arms.
- R-IDEA-10920 (partly done): An inlined song-facts block (score_summary and score_sections output for the window's base
  snapshot, canonical JSON, sha256 logged per window) and a matched-request hash test with planted one-character
  differences. Still missing: the readers exist; the block, its hash log and the test are missing.
- R-IDEA-10923 (partly done): The critique stage defaults to one round and keeps the revised draft; state the default in
  the settings line and let a run set it explicitly. Still missing: the option and JSON field exist; the settings-line
  rule is missing.
- R-IDEA-10943 (partly done): An engine precondition can fail after a plan passes validation; validate those
  preconditions. Still missing: some preconditions are checked; the full list is missing.
- R-IDEA-10968 (missing): Route tests that the ceiling is hidden from the model (sentinel), that prompts are prefix-
  equivalent across arms, that nothing adapts to the remaining budget, and that each song runs in one process.
- R-IDEA-10970 (missing): Every aligned 8-bar span holds at least one note onset.

## Workflow: edit

- R-IDEA-10930 (partly done): Locks hold on every mutation entry point, including export transforms, and bind to the
  caller, not only to a role label. Still missing: section locks guard edit paths; export transforms and caller binding
  are missing.
- R-IDEA-10942 (missing): Every user control states its declared effect and invariant, tested so the control changes
  only what it says.

## Workflow: hear

- R-IDEA-10936 (partly done): The analyzer reads only the first lead track (fact stated at 3190b5597); score all melody
  tracks. Still missing: melody metrics merge lead tracks; theme recurrence for MGL songs is missing.
- R-IDEA-10940 (partly done): A structure recurrence audit (advisory), and motif recurrence measured on re-imported
  notes with metadata stripped, so recurrence is not inflated by stored motif labels. Still missing: a recurrence metric
  exists; the metadata-free measure and the audit are missing.

## Workflow: recover

- R-IDEA-10909 (partly done): Count truncated-role fallbacks after the fact from each run's final-folder wire log (never
  segment copies), one line per run with U and L counts, from a fixed template. Still missing: a template exists; the
  counting command is missing.
- R-IDEA-10916 (missing): A tool-loop failure uses up a repair instead of skipping all repairs; repair states include
  not_attempted and the rule is printed in result.json; behaviour after a window runs out of repairs is stated; a non-
  truncation failure marks the remaining windows instead of silently halting the run.
- R-IDEA-10948 (partly done): A per-request reservation journal: a reservation is released only if the request never
  left, with crash points tested. Still missing: a durable reserve exists; the per-request journal and crash tests are
  missing.
- R-IDEA-10950 (partly done): A run of consecutive zero-token spend refusals stops the driver; the credit-balance 400
  message is matched; a mocked-400 driver test. Still missing: key rollover on credit exhaustion exists; the driver stop
  and the mocked test are missing.
- R-IDEA-10953 (missing): lab rank keeps each attempt in its own folder, and a brief that yields no candidates is
  recorded as "no candidate" instead of failing with the pool_file error.
- R-IDEA-10957 (partly done): Drivers check fallback through structured result.json fields, never a grep pattern, with a
  no-send test. Still missing: the fix lives outside the repository; a repository check is missing.
- R-IDEA-10966 (partly done): A provider-side halt reruns once as the same cell in its own -a2 folder, keeping attempt
  1; a driver fault gets one rerun after a dated deviation entry; double halts are reported. Still missing: the rule
  exists; a driver check is missing.
- R-IDEA-10967 (partly done): Keep every song as .mid plus .mgproj with result.json, dry-run.json, wire log, checkpoint,
  settings line and a sha256 index, never overwritten. Still missing: .mid keeping exists; .mgproj and full records for
  fullsong are missing.
- R-IDEA-10975 (partly done): A refusal classifier that types content refusals apart from other failures. Still missing:
  some failure codes exist; a content refusal class is missing.

## Workflow: export

- R-IDEA-10928 (partly done): SMF export reports what it loses (chord map, motifs, energy and tension, roles guessed
  from program, same-pitch overlaps rewritten) with counts, and refuses to lose locked notes; the decompiler keeps same-
  pitch overlaps. Still missing: export works; the loss report, counts and locked-note refusal are missing.
- R-IDEA-10929 (missing): A repeatability contract per artifact: which outputs repeat byte for byte and which only as
  canonical notes.
- R-IDEA-10960 (partly done): Record the W3C licence line for xml.xsd in the MusicXML schema SOURCE.md. Still missing:
  the licence of xml.xsd is not recorded.
- R-IDEA-10974 (missing): The evidence bundle writer handles archives past the zip limit, and files over 100 MB have a
  stated route in the results repository.

## Workflow: other (cost records, run safety, study readiness, statistics)

- R-IDEA-10911 (partly done): Log an uncached-equivalent cost beside the cache-priced booked cost, and log cache-write
  tokens per request, so spend can be compared across runs with and without caching. Still missing: cache token fields
  are read; the uncached-equivalent figure and per-request cache-write log are missing.
- R-IDEA-10918 (partly done): A tool identity package (source, handler entry, schema sha256, handler digest, side-effect
  class, snapshot read) and a no-send census of the tools offered per request, hash-matched across arms. Still missing:
  census and identity exist for the GEN subset; the cross-arm hash match is missing.
- R-IDEA-10926 (partly done): A paid run's preflight refuses a wrong build or a dirty source tree before the first send.
  Still missing: a dirty tree is recorded; the refusal is missing.
- R-IDEA-10927 (partly done): Hash the executing image at launch and record it, with a test that swaps the binary and
  expects a refusal. Still missing: the listen command hashes itself; other commands and the swap test are missing.
- R-IDEA-10947 (partly done): Integer micro-USD amounts and cache-write and budget-token fields in every record. Still
  missing: key ring uses micros; other records still use decimal USD.
- R-IDEA-10949 (partly done): The key ring and real_validation use different worst-case estimators, and the ring books
  truncated answers as unbilled; use one estimator and reconcile booked-zero classes (HTTP 400 and above with no usage)
  against billing. Still missing: billed and booked are split in some reports; the single estimator is missing.
- R-IDEA-10955 (missing): An experiment entry's analysis step can hit the 900 s runner bound under load; give analysis
  its own stated bound or run it serially.
- R-IDEA-10956 (missing): Re-analysis of an entry finds its fixtures under --root when the tree comes from git archive.
- R-IDEA-10958 (partly done): Exact Hodges-Lehmann in tost_paired and a minimum-n check per statistical method.
