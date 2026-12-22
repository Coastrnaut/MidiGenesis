# Paper vs code mismatches to fix in the paper (from RP-158 inventory)

From the Round 6 planning session, 2026-12-03. Source: `docs/lab/round6/inventory.md` (pinned f008bc68; the lines
below were re-read on branch claude/research-round6-plan-582249 after merging origin/main 7d54b2d0). These are
paper-side fixes for the research lead (`docs/lab/paper/`, which this session does not edit). Where the code, not
the paper, should change, the item is also planned as a Round 6 feature (R6 theme in brackets).

## A. Paper statements the code contradicts

1. **C18 (claim, node, preregistration RQ18):** the paper says there is no album layer in the product. There is:
   `src/composer/album.cpp`, `src/composer/album_metrics.cpp`, `midigenesis_ws album` (`src/cli_ws/ws_cli.cpp:994-1001`),
   tests and fixtures under `tests/fixtures/album/` (MG-629/630, merged, ledger pending). RQ18 is no longer blocked by
   software: shared bible vs independent songs vs shuffled order can run offline at 0 USD. Also say: palette and
   harmonic signature are stored and validated but never checked (`album.cpp:266-284`); one fixed arc template
   (`classic-v1`), so order profiles are not user-chosen; no album duplication screen. [T13]
   Status 2026-12-12 (EST): paper side closed; not a code fix. MG-629 and MG-630 are recorded pass
   (`docs/lab/engineering/reports/feature-evidence.md`). The paper says the pinned build has no album layer (manuscript
   Section 3.9) and that the later layer is not evaluated (technical report Section 4, Table T2; node C18).
2. **C12-R3 "automatic resend only for rate limits":** the durable retry policy classifies 500/502/503 as transient
   and retries up to twice (`src/workspace/retry_policy.cpp:60-63`, `:94`; `include/midigenesis/workspace/retry_policy.h:45`).
   Its runner `runWithRetryPolicy` has no caller in `src/` (tests only). Either say "on reachable paths" or engineering
   removes it. [T9]
   Status: fixed on main at dde52f17 (2026-12-04 UTC; merged 2026-12-03 19:05 -05:00): an uncertain outcome
   (HTTP 500, 502, 503, 408, client timeouts, 504) is sent once and then held for the person (the MG-341 decision),
   in both the shipped classifier (`src/ai/resilience.cpp`) and the workspace retry policy
   (`src/workspace/retry_policy.cpp`, `include/midigenesis/workspace/retry_policy.h`); only rate limits, and an
   unresolved host name before sending (proven unsent), are resent automatically. The paper keeps the pinned-build
   description (manuscript Section 3.4, Appendix E.4) and lists the change in Appendix A.
3. **C11 "pinned versions only":** the Claude connect step picks the newest Opus available to the key
   (`src/ai/claude_connect.cpp:229-245`). The audit has no requested-vs-served model check. Narrow the wording to
   "versions recorded" or wait for a pin option. [T9]
   Status: fixed on main at dde52f17 (2026-12-04 UTC): an optional pinned Claude model in the provider settings is
   used as is; connect fails with `connect.pinned_unavailable` when the key cannot use it and never falls back to
   another model (`src/ai/claude_connect.cpp`); the audit writes `requested_model` when the served model id differs
   (`include/midigenesis/ai/audit.h`, `kAuditRecordOptionalFields`). Manuscript Appendix A.
4. **C20 "recorded (what was sent and received)" vs C09:** by default the provider audit stores hashes and the musical
   result; transcripts are off (`include/midigenesis/workspace/transcripts.h:40`, `src/workspace/transcripts.cpp:64`).
   C09's wording matches the code; C20 should say "hashes and musical results recorded; full prompts and replies only
   with opt-in transcripts".
   Status: fixed on main at 791e516d (2026-12-03): `kAuditRecordFields` and `kAuditTranscriptFields`
   (`include/midigenesis/ai/audit.h`) list the exact default and opt-in transcript fields, documented in
   `docs/guides/privacy-security.md` ("Recorded fields") and checked by CTest `docs.audit_fields`; the paper now says
   LLM calls are recorded by default as hashes and musical results, text only with opt-in transcripts (manuscript
   Sections 3.4 and 5.1, node C20 qualifiers).
5. **C16 "style/tempo ranges are soft":** the genre specialist checks tempo against the preset range with a 0.01 BPM
   tolerance and proposes a clamp (`src/orchestration/genre_specialist.cpp:66`, `:192`, `:525`). The AI layer warns
   only beyond +-10% (`src/ai/ai.cpp:343-347`). State the inconsistency or wait for the fix. [T7/T12]
   Status: fixed on main at 4f7b94c6 (merged 872a6615, 2026-12-03): genre tempo and harmonic-rhythm ranges are soft
   everywhere through the shared `gen::rangeDeviation`/`gen::softRangePenalty` (`include/midigenesis/generators/song.h`):
   penalty min(1, deviation / 0.25); `genre.target_missed` is info up to 10% outside and a warning beyond, with partial
   credit in the profile score; the tempo clamp is still an approval-gated proposal. The paper (node C16) already said
   "soft in generation, genre specialist hard" for the pinned build; it now adds the current behaviour. The MG-215 spec
   still says hard ranges (engineering follow-up).
6. **C14 Pareto retention:** inside a front, `rankCandidates` orders by the weighted preference score first; crowding
   only breaks ties (`src/analysis/ranking.cpp:133-140`). If the text implies crowding-based diversity retention, say
   it is score-first. Also: evolve.search caps population at 16 and evaluations at 64
   (`src/mcp/evolution_tools.cpp:1147-1150`), far below the pool sizes the claim's condition needs. [T12]
   Status: docs fixed, no behaviour change (6bb94756, merged 872a6615, 2026-12-03): `docs/metrics/ranking.md` and
   `kRankingOrder` (`include/midigenesis/analysis/ranking.h`, emitted as "order" in the ranking JSON) state that the
   weighted score decides first inside a front and crowding only breaks ties (not NSGA-II crowded selection), that the
   diversity archive never reorders the ranking, and the product caps (population 16, 8 generations, 64 evaluations).
   The paper's description was already correct (manuscript Section 3.7 and node C14 said score-first, 64 evaluations);
   Section 3.7 now adds the population and generation caps and the pointer.
7. **C07 locks:** the commit-time section lock compares the Section record (label, type, bars, energy), not the notes
   in its bars (`src/orchestration/state.cpp:363-368`); MGL `replaceRegion` does refuse such edits. Say "at the
   checked grain: section metadata at commit, notes via region locks and MGL". [T11]
   Status: fixed on main at 027ec269 (2026-12-03): `lockViolations` (`src/orchestration/state.cpp`) now also reports
   a locked section when the notes, controller events or chords in its bar range change on any track (via the new
   `regionMaterialChanged`, `src/core/region_locks.cpp`), so `change.commit` refuses it and `midigenesis_ws` exits 7
   with `ws.service.locked`; the paper's experiments ran on the earlier build.
8. **C19-R1 "engine version" in lineage:** the app version is stored per workspace (`include/midigenesis/workspace/store.h:35-41`),
   not per revision. The screen half of C19 is a library function only (`src/analysis/analysis.cpp:622-640`, tests are
   its only callers), the reference's provenance label is checked but not stored, only its source name (`:615-619`), and the report carries no threshold or detector id
   (`include/midigenesis/analysis/analysis.h:84-86`). [T2/T5]
   Status: engine-version part fixed on main at 99d77469 (2026-12-04 UTC): workspace schema 9
   (`src/workspace/schema/0009_revision_engine_version.sql`) stores `engine_version` per revision; revisions written
   before the migration read back with an unknown engine version. The screen half (library-only screen, provenance
   label not stored, no threshold or detector id) is unchanged. Manuscript Appendix A (item 8, in part).
9. **C10:** `sanitizeRequest` redacts and caps system and turn text and tool descriptions, but not tool-result content
   (`src/ai/privacy.cpp:250-258`). The "withheld categories" statement holds for prompts and turns only; nothing checks
   that the local server binds to loopback. [T10]
   Status: fixed on main at 6a3fe843 (2026-12-03): `sanitizeRequest` (`src/ai/privacy.cpp`) now redacts and caps
   every tool result like turn text and, unless track names are shared, replaces the song's track names with their
   "<role> <n>" aliases in the system prompt, turns, tool results and earlier tool inputs (`SongScopedProvider` attaches
   the tracks; `PrivacyFilteredProvider` restores names in the reply); the loopback-bind check is still absent.
10. **C08 "differences are enumerable":** the bundle MusicXML export silently drops tempo changes after bar 0, key
    changes, within-chord duration differences and duplicate pitches (`src/export/package.cpp:223`, `:229`, `:244`,
    `:249-250`), and SMF v2 rewrites same-pitch overlaps without notice (`src/midi/smf.cpp:231-245`). The structure
    check runs only in the MCP export tool (`src/mcp/export_tools.cpp:116`). List these as known drops. [T8]
    Status: partly fixed on main at 99d77469 (2026-12-04 UTC): MusicXML export writes tempo changes after the start
    and key changes, and lists what it still cannot write (MusicXmlReport::unsupported) in `quality_report.json`
    (`musicxmlUnsupported`, plus `musicxmlStructureIssues`) and as `musicxml_not_exported:` lines from CLI `export`
    (`src/export/package.cpp`, `src/cli/main.cpp`). Still open: key changes from MODULATE and a report of the
    same-pitch overlaps that SMF v2 rewrites. Manuscript Appendix A (item 10, in part).
    Status 2026-12-04 (UTC): rest fixed on main at 2894e557: MGL MODULATE writes song key changes, and SMF export
    v2 reports every same-pitch overlap it rewrites. Manuscript Appendix A, Table A1 (item 10, rest).

## B. Statements whose scope should be stated

11. **C01-R4 / C17 adherence checks:** `promptAdherence` (`src/analysis/analysis.cpp:562`) and
    `evaluateStructureAdherence` (`src/analysis/structure_adherence.cpp:76`) are called only from test tools; the key
    item compares the requested key with the composition's declared key (`analysis.cpp:569-571`; the estimate is shown
    but not scored). An accepted LLM plan's TEMPO and METER replace the brief's without comparison
    (`src/orchestration/llm_song_plan.cpp:414-421`). [T2]
    Status: key part fixed on main at b95cdac8 (2026-12-03): `promptAdherence` shows a notes-only key estimate
    (`estimateKey` with `KeyEvidence::NotesOnly`) and still scores the declared key; the test-tools-only reach and the
    TEMPO/METER replacement are unchanged.
    Status 2026-12-04 (UTC): rest fixed on main at c6c4fc05: brief adherence is reachable from the CLI
    (`midigenesis adherence`) and MCP (`evaluate.adherence`, tool count 76); a plan TEMPO or METER that differs from
    the brief is announced and the brief's value is kept unless the person chooses the plan's
    (`src/orchestration/llm_song_plan.cpp`, `divergenceText`).
12. **C06 revision loop:** the shipped loop's reviser is deterministic seeded regeneration
    (`src/orchestration/revision_specialist.cpp:192-199`); its check is distance from the song's own median
    (`src/analysis/localization.cpp:136-147`), not a brief constraint; the critic receives brief constraints but does
    not use them (`src/orchestration/independent_critic.cpp:56-61`, `:91`); the loop is reachable only through
    `real_validation fullsong`. [T4/T12]
    Status: docs fixed at 184cb886 (merged 872a6615, 2026-12-03; `docs/orchestration/revision-specialist.md`,
    `critique-iteration.md`, `docs/guides/ai-composer.md`, header comments): seeded regeneration, not located repair;
    deviation from the piece's own median; the critic lists intent constraints but does not evaluate them. No behaviour
    change; product entry point pending. The paper's description (manuscript Section 5.8, node C06) was already correct.
    Status 2026-12-04 (UTC): product route added on main at c6c4fc05: `midigenesis_ws compose` (and the MCP
    workspace tool) runs the offline full-song workflow with its critique/revision rounds, each kept round a candidate
    on its own draft branch, main unchanged. The reviser is still seeded regeneration against the piece's own median.
13. **C13:** CLI `analyze` reports 39 of about 110 metrics (`src/cli/main.cpp:204-235`); MG-622 guards cover the MCP
    evolve tools, but CLI `campaign` evolves on the unguarded composite (`src/evolution/campaign.cpp:160-164`); four
    different rules handle unknown values (Pareto incomparable, variant ranking last, QD imputes 0.5, composite
    rescales). [T2/T12]
    Status 2026-12-04 (UTC): CLI part fixed on main at c68c9b4d: `analyze --all` reports all 118 catalogue metrics.
    The unguarded `campaign` composite and the four unknown-value rules stay open (Round 6). Table A1 (13, 15, 23).
    Status 2026-12-12 (EST): the campaign part is closed: MG-671 (recorded pass) runs the guards on campaigns by default
    and adds `--guard on|off`. The four unknown-value rules are still different; the paper states them as they are.
14. **C17-R4 TENSION:** stored and measured (`tension.curve_correlation`) but realised by no engine; CADENCE gets a
    no-effect warning only (MG-637). The "control" is untested. [T7]
    Status: fixed on main at 5189a7a7 (2026-12-04 UTC; merged 2026-12-03 20:23 -05:00): the MGL engines realise section
    TENSION (melody notes move toward tension tones or toward stable chord tones) and harmony CADENCE (pitched parts
    voice the goal chord with the target on top and the root at the bottom); contract
    `specs/637-mg-637-plan-directive-realization/contracts/directives.md`, test `mgl_tension_cadence_check`; goldens
    re-pinned. The paper describes the pinned build, where neither directive was realised (Appendix A, Table A1).
    Status 2026-12-04 (UTC): song-engine path fixed on main at c9b11ec8: the plan JSON carries section tension and
    full-song composition realises it through the shared tension step; no goldens moved.
15. **C03-R2:** `density` is still silently truncated (`src/generators/catalog.cpp:181-182`, `:247`) and drum energy
    has a 0-0.5 no-effect zone (`src/generators/rhythm_arrangement.cpp:112-131`). [T7]
    Status 2026-12-04 (UTC): fixed on main at c68c9b4d: fractional `density` still truncates but now warns
    (`mgl.sem.param_truncated`); the drum energy mapping is documented as it behaves (no behaviour change).
16. **C20/C03 cross-compiler signal (an opportunity, not a fix):** CI builds with VS 2022 on `windows-2022`; local
    presets use VS 2026; both run pinned-fingerprint and compiled-MIDI hash tests (`catalog.cli_reachability`,
    `tests/.../test_mgl_corpus.cpp:291`). That is implicit cross-compiler agreement the paper does not report, valid
    only for green runs; the last green `windows-ci` run on main is 2026-12-01. The artifact manifest records the
    compiler without its version, although the preregistration promised one. [T6]
17. **Round 5 credit:** `.autonomy/ledger.json` on origin/main records 4 of 32 Round 5 features as pass (MG-612, 618,
    623, 641), while code for most of MG-613..636 is merged. Cite Round 5 behaviour as "merged, not yet gated" until
    the gate records them.

## C. Added from the paper's review rounds (research lead, 2026-12-03; lines re-read at origin/main 08241a1d)

18. **C11 per-call latency:** the C11 wording named per-call latency records; the build records none. `AuditRecord`
    (`include/midigenesis/ai/audit.h:40-57`) and the budget `AttemptRecord` (`include/midigenesis/ai/budget.h:97-110`)
    hold token usage, cache counts and a cost estimate (plus `waitBeforeMs`), and only the last exchange's elapsed time
    is kept (`include/midigenesis/qt/llm.h:117`, `include/midigenesis/qt/provider_factory.h:178`), not persisted. The
    paper now says latency is unrecorded (node C11; manuscript Section 3.4). Code-side option: record per-call
    duration in the audit. [T9]
    Status: fixed on main at 791e516d (2026-12-03): audit format 2 records each call's latency (`latency_ms`, steady
    clock around the call in `RecordingProvider::send`) and the provider's stop reason (`stop_reason_raw`); the
    pinned build's developer wire log (`tests/tools/real_validation.cpp`) already held `wall_ms` and `stop_reason`
    per call, which the paper now states (manuscript Section 3.4, node C11 qualifiers).
    Replay correction (2026-12-03, not an item of this list): the core `ReplayProvider` (`src/ai/audit.cpp`) has
    refused a request whose hash differs from the recorded one with `replay.diverged` since 72aae59f (MG-180, before
    the pinned build f30c9b8d); the order-only replay was the real-run checkpoint replay in
    `tests/tools/real_validation.cpp`, which since 791e516d stores the request hash and refuses a mismatch with
    `real.replay_diverged`. No paper sentence said the core replay matched by order.
19. **C11-R2 "empirical probes":** capability checks use declared per-provider capabilities
    (`src/ai/provider.cpp:184-187`), the provider's model list (`src/ai/claude_connect.cpp:175`) and a documented Claude
    capability table (`src/ai/model_parameters.cpp:94-123`); `src/ai` runs no capability probe. The paper now says no
    probe is shipped (manuscript Section 3.4; C11 round 7 issue 4). [T9]
    Status: fixed on main at dde52f17 (2026-12-04 UTC): capability checks and their refusal messages are labelled as
    declared by the adapter, never probed (`src/ai/provider.cpp`, `include/midigenesis/ai/audit.h`); no probe was
    added. Manuscript Appendix A.
20. **C07 section locks vs whole-score edits** (extends item 7): `change.commit` replaces the whole score, and the
    commit-time section lock compares only the Section record (`src/orchestration/state.cpp:363-369`), so a whole-score
    edit can change notes inside a locked section unless a region lock covers them. Engineering has accepted this as a
    Round 5 defect and is fixing it; cite the fix once it is gated. [T11]
    Status: fixed on main at 027ec269 (2026-12-03): a whole-score commit that changes notes, controller events or
    chords inside a locked section's bars is now refused (`lockViolations` in `src/orchestration/state.cpp`; CLI exit 7,
    `ws.service.locked`); edits outside the locked bars still commit.
21. **C10 track names through tool results** (extends item 9): `sanitizeRequest` does not redact tool-result content
    (`src/ai/privacy.cpp:250-258`), and `song.summary` and `song.notes` return track names
    (`src/orchestration/song_tools.cpp:118-131`, `:194`), so names that the prompt withholds by default
    (`shareTrackNames = false`) reach the provider. Engineering has accepted this as a Round 5 defect and is fixing
    it; the manuscript (Section 3.4) states it. [T10]
    Status: fixed on main at 6a3fe843 (2026-12-03): the coordinator wraps each role step's provider in
    `SongScopedProvider`, so `sanitizeRequest` aliases withheld track names inside tool results (JSON structure kept)
    and tool inputs, and redacts and caps tool results; the paper's runs used the earlier build.

## D. Added from code verification (research lead, 2026-12-03; lines read at main b7fdcf55)

22. **C01-R4 / C03 / C13 key adherence and the key estimate** (extends item 11): the paper scores X2 key adherence and
    reports it met in 24 of 24 briefs per arm (Section 5.2, Table 3; nodes C01, C17). The scorer compares the
    project's declared key field (`docs/lab/paper/exp/common.py:51-52`, `exp/x12_run.py:51`; preregistered as
    "project key tonic and mode"), not a key realised in the notes. The product's only note-based estimate,
    `estimateKey` (`src/analysis/analysis.cpp:216-235`), builds a duration-weighted pitch-class histogram (bass x2) and
    then multiplies the bin of the chord map's last root by 1.25 (`analysis.cpp:225`, "cadential emphasis"), so it
    partly reads the declared chord map. In `section.key_estimate` the section copy keeps the whole song's chord list
    and filters only notes (`src/analysis/structure_adherence.cpp:167-176`), so every section is weighted by the
    song's final chord, not its own. `promptAdherence` shows the estimate but scores the declared key
    (`analysis.cpp:567-571`, item 11). No X1-X7 number uses `estimateKey`, and `computeMetrics` reads the declared key
    (`analysis.cpp:247`). Consequence: no paper number is wrong, but "key met" means "declared key equals requested"
    and cannot be upgraded to "realised key" with the current estimator, which is not independent of the plan. Paper
    fixed: Section 5.2 and Section 7.1 now say the key was the declared key and describe the estimator's chord-map
    weighting; nodes C01 and C17 say "declared key". Code side: a note-only estimate (or report both, with and
    without the chord-map weight) and section-local chords [R6-177]; measure estimator accuracy and chord-map
    circularity on labelled fixtures [R6-180, E52].
    Status: fixed on main at b95cdac8 (fix a096a087, 2026-12-03): `estimateKey` takes `KeyEvidence::NotesOnly` (the
    default still applies the 1.25 final-chord weight), and `section.key_estimate` uses only the section's own chords
    with NotesOnly; manuscript Section 7.1 now states the pinned-build behaviour and the fix. Estimator accuracy
    [R6-180, E52] remains open.
    Status 2026-12-12 (EST): still not measured. E52 is `not run (method_not_validated)`: its data hold 10 clusters and
    the method needs 12 (`docs/lab/paper/experiments.md` Section 5.3). This is a limit, not a paper-code mismatch.
    Note 2026-12-06: amendment window 2026-12-06b deferred MG-876 (key-estimate `as` profile with verified values)
    past Round 6 (owner: "Defer past Round 6"), so E52 measures estimator accuracy without the `as` arm (deviation
    log row "E52 `as` arm not run"). The paper's key wording is unaffected.
23. **MGL grammar contract coverage** (no paper sentence depends on it): the lexer accepts 53 keywords
    (`src/mgl/lexer.cpp:16-22`). The MG-149 EBNF contract (`specs/149-mg-149-parser-and-ast/contracts/text-grammar.md`)
    names 32 of them; the other 21 (ARTICULATION, BEND, CADENCE, CC, CLEAR, DENSITY, IN, INSTRUMENT, INTERVALS, LENGTH,
    LOCK, MODULATE, MUTE, NOTE, PATCH, PHRASE, REST, TO, TRANSFORM, VELOCITY, VOICING) came with MG-152..155
    (`lexer.cpp:14-15`) and are described only in prose or tables in those features' contracts
    (`specs/152-*/contracts/harmony-language.md`, `specs/153-*/contracts/motif-language.md`,
    `specs/154-*/contracts/arrangement-language.md`, `specs/155-*/contracts/patch-directives.md`). The user reference
    `docs/mgl/model-reference.md` does not mention BPM, CLEAR, LOCK or TENSION. (The reported "31 of 51" is a
    miscount; the gap is real.) The paper calls MGL a typed plan language with a grammar (Section 1, contribution 4)
    and counts 126 constructs from `mgl coverage` (Section 3.2); it does not claim a complete written grammar, so no
    paper sentence changes. Consequence: there is no single grammar of the accepted language for readers, for
    LLM prompts or for fuzzing; any claim that MGL is formally specified must wait. Fix: generate the grammar from the
    parser [R6-166] (agent bundle R6-173, fuzz census R6-174/E49).
    Status: fixed (grammar.md); model-reference.md covers the four since c68c9b4d. Merged on main at a68a277c
    (2026-12-03): `docs/mgl/grammar.md` documents all 53 lexer keywords with validated examples, checked by
    `scripts/check_mgl_grammar_doc.py` (CTest `docs.mgl_grammar_complete`), and `docs/mgl/README.md` points to it;
    `docs/mgl/model-reference.md` is generated by `src/mgl/examples.cpp` and still lacks BPM, CLEAR, LOCK and TENSION.
    Status 2026-12-04 (UTC): model-reference follow-up fixed on main at c68c9b4d: the generated reference covers
    TEMPO BPM, TENSION, LOCK BARS and PATCH CLEAR, and states that TENSION and CADENCE shape ENGINE notes.
24. **X8 rule-parser key and tempo reading** (Section 5.8, Appendix G.8): the offline prompt compiler read the stated
    key in 18 of 30 tuning prompts (missing B-flat, E-flat, F-sharp, A-flat and bare "in E"/"in C" phrasings) and
    fell back to the genre default without notice; tempo reading covered few written phrasings.
    Status 2026-12-04 (UTC): fixed on main at 1fe09d72 (key fix 4effd7d0, tempo fix 68d69280): keys 30/30, written
    tempi read, default key and tempo announced; the MG-286 benchmark pins the Round 1 grammar. The paper keeps the
    pinned counts (Appendix A, Table A1).
25. **Decompile drops same-pitch overlaps** (Sections 5.5, 5.8): the pinned decompiler dropped same-pitch overlapping
    notes with the `mgl.decompile.overlap` warning (X5: 2,521 events lost; X8: 8).
    Status 2026-12-04 (UTC): fixed on main at f75e3cb3 (MG-665, R6-224): the notes go to `<track>_overlap` overflow lanes
    and the code is a note naming the lanes; engineering's X8 rerun lost 0 and added 0. `docs/lab/paper/exp/x8_analyze.py`
    splits dropped from moved by the lane wording. The paper keeps the pinned counts (Appendix A, Table A1).

26. **C12-R3 resend below the application layer** (Section 3.4; RP-179 systems-05): the paper says resend by the HTTP
    library on HTTP/1.1 is untested.
    Status 2026-12-05 (UTC): fixed on main at 185e8261b (merged 72c88a48b): provider POSTs use a one-shot upload body
    that Qt cannot rewind, so a resend ends with ContentReSendError; a transport loss after the body was sent reports
    `net.uncertain_delivery` on the MG-832 unknown-outcome path (no resend, no provider switch). Its test has a
    401-challenge control showing Qt resends through reset() without the one-shot body. On Qt 6.11.1 over Windows
    loopback the drop-after-body case delivered one POST even before the fix. The paper keeps the pinned wording
    ("untested") and records the change in Table A1.

27. **Fixture line endings and the X1 census** (reproducibility statement; RP-180 #1 and #7): fixture hashes failed on a
    CRLF-converting checkout, three manifest entries were hashed as CRLF bytes, and X1 kept booleans, not output hashes.
    Status 2026-12-05 (UTC): main abe6b4e4 adds `.gitattributes` eol=lf for the MGL fixtures, experiment scripts,
    `briefs.json` and `preregistration.json` (fresh CRLF clone: fixtures 20/20, scripts 10/12) and CTest
    `regression.x1_census` with a negative test (132 hashes of the current main build, not the pin). research/paper
    8bd57d25 re-recorded `briefs.json`, `x12_analyze.py` and `posthoc_x3_levels.py` as their stored LF bytes. Table A1
    has both rows; the pinned reproducibility wording stays.

28. **Library transcendental functions** (limitation 10, Section 5.1; RP-179 C20): the Gaussian sampler and four
    chaotic engines called the C math library. Status 2026-12-05 (UTC): main b9fd5893 adds portable `sin`, `cos`, `log`
    and Box-Muller (fdlibm/musl, no FMA, <=2.3e-16; CTest `core.portable_math`, 600 references plus bit-exact goldens);
    `ds_ikeda_dynamics` re-pinned as version 2. Other generator files calling the C library are unchanged. Table A1 row;
    the pinned limitation wording stays.

## Paths after the repository cleanup (2026-12-04 UTC)

Engineering documents moved to `docs/lab/engineering/` at 99452318 (autocreator.md, round folders, benchmarks,
protocol, release, research, reports, metric studies) and the PDF cache to `docs/lab/pdf/`. The paper files
(manuscript, deviations, argument map and nodes) cite none of the moved engineering documents; deviation 20's
`docs/pdf/` is noted in a dated line under that entry. `docs/metrics/ranking.md`, `docs/guides/*`, `docs/mgl/*` and
`docs/orchestration/*` did not move.

MG-869 (main 157ad8dc, 2026-12-05) deleted `run-gates.ps1`, `agent_slot.ps1`, `preflight.ps1`, `check-repro.ps1`,
`workspace_adr_check.py`, `source_register.py` and `register_layout_measure.py` and moved the DAW and Hyper-V scripts to
`docs/lab/engineering/owner-tools/`; 88dce809 removed stale script names from product code. The paper files cite none
of these scripts as instructions; research-owned notes that still name them are listed for cleanup (proposed RP-181).
RP-181 (research/paper 08606a4f, 2026-12-05) classified all 1086 listed research-owned lines: 845 history, 241 protected,
none a run-instruction, so no document was edited (`docs/lab/process/stale-script-refs-rp181.md`).

Amendment window 2026-12-06b (engineering) added MG-887..MG-893 as pending Round 6 items (theory-checker label and
reference fixes, the cadence checker's separation rule and its seam allow-list among them) and deferred MG-876 past
Round 6. None changes behaviour the paper describes: the pinned build has no Round 6 theory checker, so Table A1 gets no
row. A row is added only if one of them lands and changes a pinned statement; E17 and E52 effects are in the paper v2
deviation log.

## Already known to you (no action from this note)
- argument-map.md lines 27 and 32-33 lack the one-machine scope (review-round4-C20).
- C01-R3 and C01-R4 still lack their own blind red team.

Note 2026-12-03 (Round 6 plan): R6-107 had assumed the shipped ReplayProvider replays by order without a request check. It already refuses a request-hash mismatch (`replay.diverged`, 72aae59f, before the pinned build). R6-107 is renamed "Hash-keyed cassette mode for the existing ReplayProvider" and reuses `replay.diverged` instead of a new `replay.mismatch` code.

## Added 2026-12-22 (RP-668 recheck; all three are fixed)

- **README tool count.** The README at the pin says 69 MCP tools; the catalogue and source at the pin have 70. Fixed; both agree now.
- **`search_cadence_target` with `phrase_bars = 3` in 3/4** failed in 27 of 27 runs. Fixed on main at b11d304c1e (MG-621).
- **FB-028.** A D minor plan sounded F# above F in arms A1 and A2 (P001, seed 2026). Fixed: MG-1108, recorded pass at 5bb6d3c082.
