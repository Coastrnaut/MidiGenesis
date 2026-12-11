# Slice 19: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects. One line of rationale each.

## Generation and AI requests

- R-IDEA-11910 (partly done): Hook diversity and homogenisation guard: measure melodic and rhythmic similarity between hooks across seeds, candidate sets and album tracks, report the share of near-duplicates, and mark near-duplicate candidates... Still needed: Similarity across seeds and across album tracks; only within-set duplicate marking is planned.
- R-IDEA-11932 (partly done): Coordinated groove: pass kick onsets to one bass operation as a rhythm guide on the pop slice, add a named constant-swing mode (gv_swing_curve ramps), check alignment after groove and humanize, and keep every... Still needed: The post-humanize alignment check (not verified in code).
- R-IDEA-11943 (partly done): Make the next paid study ask whether MCP tools improve full MIDI songs (not just bench tasks): tools vs plan-only on the same model, budget and briefs, a defined tool subset and turn limit that avoid the... Still needed: The fullsong route on the key ring with spend safeguards (MG-1127) and a settled study text.
- R-IDEA-11949 (partly done): Pre-send hash checks for the scoped paid request builder: refuse a send when the brief manifest sha256 differs from the frozen list hash, or when the request template text differs from the frozen template hash... Still needed: The manifest-equals-frozen-list check and its MG-1109 pass record are not yet in place.
- R-IDEA-11953 (partly done): Context controls: a determinism control B' (rerun of the native arm at the same seed, must be byte-identical) and a context control C-x (the arm given another brief's declared context, deranged by the order seed) so... Still needed: C-x checker rule and generator change.
- R-IDEA-11954 (partly done): Refuse a changed or unknown served model id: the run pauses and never substitutes another model or provider. Still needed: Served-model-id check on responses.
- R-IDEA-11957 (partly done): Raise the bench validator tool-loop limit from 6 to 12 iterations only if a frozen paired study shows the limit binding, acceptance not lower and cost per accepted plan at most 1.25x. Still needed: Decision and any default change depend on the T1b outcome.
- R-IDEA-11958 (partly done): Put the full-song tools vs plan-only route (fullsong --variant plan_only|tool_use) on the same key ring, shares, credit gate and worst-case dry-run path as aisong, with no-send tests, so a real tools-vs-no-tools... Still needed: Key-ring, share and credit-gate wiring for fullsong.

## Other: spend safety

- R-IDEA-11918 (partly done): Fail-closed paid harness flags: refuse an odd argument count and any unknown option, parse every no-send flag (dry-run, preflight) strictly as yes/no on every command, make fullsong stop after a printed worst-case... Still needed: Strict parsing for production, the authorization gate and --preflight; the studio CLI and mg_evidence allowlist (NEW-2).

## Editing and locks

- R-IDEA-11919 (partly done): Scoped regeneration audit cases: one strategy per selected track by role, a recorded seed in the revision label instead of an unrecorded wall-clock seed, the applied scope equal to the scope shown (no silent widening... Still needed: Recorded GUI seed and exact scope display; lock-safe export overlap rule.
- R-IDEA-11928 (partly done): Aligned alternatives: audit and extend the existing MG-508 selective acceptance (accept by bars and tracks) inside MG-1072/1073 with the same origin and render settings, a factual note diff and reject-all, instead of... Still needed: Factual note diff, reject-all and same-origin audition on top of MG-508.

## Other: research process

- R-IDEA-11945 (partly done): Research ledger and Spec Kit weight: compare one ledger for research and engineering, separate ledgers, or one tool with two id spaces and no build gates for research; and consider a lighter Spec Kit profile for... Still needed: A decision and tooling for either option.

## Other: study statistics

- R-IDEA-11951 (partly done): Independent stats oracle methods: Newcombe hybrid score interval for paired proportions, index-based BCa bootstrap with a percentile fallback below 20 non-zero differences, Hodges-Lehmann with a Wilcoxon-inverted... Still needed: Oracle-side Newcombe, BCa fallback, HL and Pratt methods and their goldens.

## Other: study brief checks

- R-IDEA-11952 (missing): Brief inclusion script: check inclusion rules 1-4 offline at each brief's seed with a per-brief log, give the same result on two runs, and re-run it on the final study build, dropping failing briefs in list order...

## Recovery and failure handling

- R-IDEA-11955 (partly done): Typed refusal code on every attempt record: keep the workspace error code verbatim (for a lock refusal ws.service.locked, never the MCP rename), separate from the free reason, and fail refusal_code_missing or... Still needed: Checker codes and the paid-route writer under MG-1044/MG-1109.

## Other: release records

- R-IDEA-11959 (partly done): Commit gate manifests and log hashes (or a signed digest) beside the ledger pass record so the stated test counts of a freeze gate can be checked from commits alone.

## Other: reproduction checks

- R-IDEA-11960 (missing): Equivalence compare must list every differing leaf (path, both values, ULP and relative difference) and treat its own within_tolerance as necessary, not sufficient, against the frozen tolerance table.
- R-IDEA-11961 (missing): Equivalence compare --exclude drops a key name at every depth, hiding real fields such as the key mode; scope exclusions to a JSON path and assert the excluded value.
- R-IDEA-11962 (missing): mg_evidence --version --json should report source commit, compiler and fp mode like the other command-line programs, so a reproduction can prove which build ran.
- R-IDEA-11964 (partly done): Offline reproduction legs on Linux and macOS: keep loopback up inside the network sandbox, use an empty HOME, and check on each host that no key, credential entry or enabled provider exists (the spend total only sees... Still needed: Packaged sandbox wrapper and host checks.

## Export and saved files

- R-IDEA-11963 (missing): mg_evidence run writes songs outside its --out folder, and equiv compare silently skips files absent on both sides; copy songs into the compared folder and fail a compare with 0 fields compared.
