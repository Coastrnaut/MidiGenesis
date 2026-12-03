# Paper vs code mismatches to fix in the paper (from RP-158 inventory)

From the Round 6 planning session, 2026-12-03. Source: `docs/lab/round6/inventory.md` (pinned 089194fa; the lines
below were re-read on branch claude/research-round6-plan-582249 after merging origin/main 9f61236b). These are
paper-side fixes for the research lead (`docs/lab/paper/`, which this session does not edit). Where the code, not
the paper, should change, the item is also planned as a Round 6 feature (R6 theme in brackets).

## A. Paper statements the code contradicts

1. **C18 (claim, node, preregistration RQ18):** the paper says there is no album layer in the product. There is:
   `src/composer/album.cpp`, `src/composer/album_metrics.cpp`, `midigenesis_ws album` (`src/cli_ws/ws_cli.cpp:994-1001`),
   tests and fixtures under `tests/fixtures/album/` (MG-629/630, merged, ledger pending). RQ18 is no longer blocked by
   software: shared bible vs independent songs vs shuffled order can run offline at 0 USD. Also say: palette and
   harmonic signature are stored and validated but never checked (`album.cpp:266-284`); one fixed arc template
   (`classic-v1`), so order profiles are not user-chosen; no album duplication screen. [T13]
2. **C12-R3 "automatic resend only for rate limits":** the durable retry policy classifies 500/502/503 as transient
   and retries up to twice (`src/workspace/retry_policy.cpp:60-63`, `:94`; `include/midigenesis/workspace/retry_policy.h:45`).
   Its runner `runWithRetryPolicy` has no caller in `src/` (tests only). Either say "on reachable paths" or engineering
   removes it. [T9]
3. **C11 "pinned versions only":** the Claude connect step picks the newest Opus available to the key
   (`src/ai/claude_connect.cpp:229-245`). The audit has no requested-vs-served model check. Narrow the wording to
   "versions recorded" or wait for a pin option. [T9]
4. **C20 "recorded (what was sent and received)" vs C09:** by default the provider audit stores hashes and the musical
   result; transcripts are off (`include/midigenesis/workspace/transcripts.h:40`, `src/workspace/transcripts.cpp:64`).
   C09's wording matches the code; C20 should say "hashes and musical results recorded; full prompts and replies only
   with opt-in transcripts".
5. **C16 "style/tempo ranges are soft":** the genre specialist checks tempo against the preset range with a 0.01 BPM
   tolerance and proposes a clamp (`src/orchestration/genre_specialist.cpp:66`, `:192`, `:525`). The AI layer warns
   only beyond +-10% (`src/ai/ai.cpp:343-347`). State the inconsistency or wait for the fix. [T7/T12]
6. **C14 Pareto retention:** inside a front, `rankCandidates` orders by the weighted preference score first; crowding
   only breaks ties (`src/analysis/ranking.cpp:133-140`). If the text implies crowding-based diversity retention, say
   it is score-first. Also: evolve.search caps population at 16 and evaluations at 64
   (`src/mcp/evolution_tools.cpp:1147-1150`), far below the pool sizes the claim's condition needs. [T12]
7. **C07 locks:** the commit-time section lock compares the Section record (label, type, bars, energy), not the notes
   in its bars (`src/orchestration/state.cpp:363-368`); MGL `replaceRegion` does refuse such edits. Say "at the
   checked grain: section metadata at commit, notes via region locks and MGL". [T11]
8. **C19-R1 "engine version" in lineage:** the app version is stored per workspace (`include/midigenesis/workspace/store.h:35-41`),
   not per revision. The screen half of C19 is a library function only (`src/analysis/analysis.cpp:622-640`, tests are
   its only callers), the reference's provenance label is checked but not stored, only its source name (`:615-619`), and the report carries no threshold or detector id
   (`include/midigenesis/analysis/analysis.h:84-86`). [T2/T5]
9. **C10:** `sanitizeRequest` redacts and caps system and turn text and tool descriptions, but not tool-result content
   (`src/ai/privacy.cpp:250-258`). The "withheld categories" statement holds for prompts and turns only; nothing checks
   that the local server binds to loopback. [T10]
10. **C08 "differences are enumerable":** the bundle MusicXML export silently drops tempo changes after bar 0, key
    changes, within-chord duration differences and duplicate pitches (`src/export/package.cpp:223`, `:229`, `:244`,
    `:249-250`), and SMF v2 rewrites same-pitch overlaps without notice (`src/midi/smf.cpp:231-245`). The structure
    check runs only in the MCP export tool (`src/mcp/export_tools.cpp:116`). List these as known drops. [T8]

## B. Statements whose scope should be stated

11. **C01-R4 / C17 adherence checks:** `promptAdherence` (`src/analysis/analysis.cpp:562`) and
    `evaluateStructureAdherence` (`src/analysis/structure_adherence.cpp:76`) are called only from test tools; the key
    item compares the requested key with the composition's declared key (`analysis.cpp:569-571`; the estimate is shown
    but not scored). An accepted LLM plan's TEMPO and METER replace the brief's without comparison
    (`src/orchestration/llm_song_plan.cpp:414-421`). [T2]
12. **C06 revision loop:** the shipped loop's reviser is deterministic seeded regeneration
    (`src/orchestration/revision_specialist.cpp:192-199`); its check is distance from the song's own median
    (`src/analysis/localization.cpp:136-147`), not a brief constraint; the critic receives brief constraints but does
    not use them (`src/orchestration/independent_critic.cpp:56-61`, `:91`); the loop is reachable only through
    `real_validation fullsong`. [T4/T12]
13. **C13:** CLI `analyze` reports 39 of about 110 metrics (`src/cli/main.cpp:204-235`); MG-622 guards cover the MCP
    evolve tools, but CLI `campaign` evolves on the unguarded composite (`src/evolution/campaign.cpp:160-164`); four
    different rules handle unknown values (Pareto incomparable, variant ranking last, QD imputes 0.5, composite
    rescales). [T2/T12]
14. **C17-R4 TENSION:** stored and measured (`tension.curve_correlation`) but realised by no engine; CADENCE gets a
    no-effect warning only (MG-637). The "control" is untested. [T7]
15. **C03-R2:** `density` is still silently truncated (`src/generators/catalog.cpp:181-182`, `:247`) and drum energy
    has a 0-0.5 no-effect zone (`src/generators/rhythm_arrangement.cpp:112-131`). [T7]
16. **C20/C03 cross-compiler signal (an opportunity, not a fix):** CI builds with VS 2022 on `windows-2022`; local
    presets use VS 2026; both run pinned-fingerprint and compiled-MIDI hash tests (`catalog.cli_reachability`,
    `tests/.../test_mgl_corpus.cpp:291`). That is implicit cross-compiler agreement the paper does not report, valid
    only for green runs; the last green `windows-ci` run on main is 2026-12-01. The artifact manifest records the
    compiler without its version, although the preregistration promised one. [T6]
17. **Round 5 credit:** `.autonomy/ledger.json` on origin/main records 4 of 32 Round 5 features as pass (MG-612, 618,
    623, 641), while code for most of MG-613..636 is merged. Cite Round 5 behaviour as "merged, not yet gated" until
    the gate records them.

## C. Added from the paper's review rounds (research lead, 2026-12-03; lines re-read at origin/main 7aedb502)

18. **C11 per-call latency:** the C11 wording named per-call latency records; the build records none. `AuditRecord`
    (`include/midigenesis/ai/audit.h:40-57`) and the budget `AttemptRecord` (`include/midigenesis/ai/budget.h:97-110`)
    hold token usage, cache counts and a cost estimate (plus `waitBeforeMs`), and only the last exchange's elapsed time
    is kept (`include/midigenesis/qt/llm.h:117`, `include/midigenesis/qt/provider_factory.h:178`), not persisted. The
    paper now says latency is unrecorded (node C11; manuscript Section 3.4). Code-side option: record per-call
    duration in the audit. [T9]
19. **C11-R2 "empirical probes":** capability checks use declared per-provider capabilities
    (`src/ai/provider.cpp:184-187`), the provider's model list (`src/ai/claude_connect.cpp:175`) and a documented Claude
    capability table (`src/ai/model_parameters.cpp:94-123`); `src/ai` runs no capability probe. The paper now says no
    probe is shipped (manuscript Section 3.4; C11 round 7 issue 4). [T9]
20. **C07 section locks vs whole-score edits** (extends item 7): `change.commit` replaces the whole score, and the
    commit-time section lock compares only the Section record (`src/orchestration/state.cpp:363-369`), so a whole-score
    edit can change notes inside a locked section unless a region lock covers them. Engineering has accepted this as a
    Round 5 defect and is fixing it; cite the fix once it is gated. [T11]
21. **C10 track names through tool results** (extends item 9): `sanitizeRequest` does not redact tool-result content
    (`src/ai/privacy.cpp:250-258`), and `song.summary` and `song.notes` return track names
    (`src/orchestration/song_tools.cpp:118-131`, `:194`), so names that the prompt withholds by default
    (`shareTrackNames = false`) reach the provider. Engineering has accepted this as a Round 5 defect and is fixing
    it; the manuscript (Section 3.4) states it. [T10]

## Already known to you (no action from this note)
- argument-map.md lines 27 and 32-33 lack the one-machine scope (review-round4-C20).
- C01-R3 and C01-R4 still lack their own blind red team.
