# Cluster drafts 003 (E4): selection/lock preview and post-edit audition

6 MG feature drafts with 26 acceptance rows, made from the six workflows measured in counting-001.md (W1-W6). No ids are allocated and there are no ledger edits. The 31 unique rows come from reader-receipts/claude-ledger-crosswalk-codex*.tsv. A row that describes two workflows is cited in both, so drafts-003-index.tsv has one line per row and draft. Ledger text was read from origin/main .autonomy/ledger.json.

**Merge key** (steer.md 11.7.57 item 3; 11.7.59 item 2). Rows merge only when the musician action, the preconditions, the artifact and the observable acceptance all coincide. Every example that can fail on its own has its own acceptance row, with one passing fixture and one failing fixture; the failing fixture is a planted wrong behaviour the test must reject. Every row is meant to run offline on dev or synthetic fixtures, with no provider contact and no holdout.

| draft | title | rows | AC rows |
|---|---|---|---|
| DRAFT-W1 | Scope preview of a selection and its locks before an edit | 7 | 4 |
| DRAFT-W2 | Boundary audition after a scoped regeneration | 8 | 4 |
| DRAFT-W3 | Pre/post A/B of an edited region | 15 | 5 |
| DRAFT-W4 | The accepted revision is the one that was auditioned | 9 | 5 |
| DRAFT-W5 | Rejected and alternative takes kept for audition | 4 | 4 |
| DRAFT-W6 | Downstream impact preview of a harmony change | 2 | 4 |

## DRAFT-W1: Scope preview of a selection and its locks before an edit

Rows: 7 crosswalk rows (counting-001.md W1).

**Musician action.** Before an edit runs, see exactly which bars, tracks and notes the selection will change and which notes the locks protect, and correct the selection.

**Preconditions.** A song with a selection (bars and tracks) and at least one track, section or note lock; no edit applied yet.

**Artifact.** A scope preview (studio and `--json`) listing the editable notes, the locked notes with the lock that protects each, and the excluded complement, with counts.

**Scope.** Preview of the resolved selection, lock coverage down to the note, and the frozen complement, computed from the same rule the edit uses. Out of scope: hearing the result (W3), stale-revision checks (W4).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | The preview lists the notes the edit may change and the notes it must not. | Selection lead bars 5-8 with the bass locked: 14 lead notes editable, 22 bass notes locked (bass lock named), everything outside bars 5-8 frozen. | A preview that lists the locked bass notes as editable, or omits the frozen complement: the test fails. |
| AC-2 | The preview and the edit use one scope rule. | Apply the edit after the preview: every changed note is in the previewed editable set. | A planted rule mismatch in which the edit changes a note the preview showed as frozen: the test fails. |
| AC-3 | A note sustained into the selection from outside is shown with its status. | A bass note starting at bar 4 and held into bar 5: shown as "outside, sustained in", frozen. | The held note shown as editable, or not shown at all: the test fails. |
| AC-4 | A plain-language selection resolves to named tracks and bars, and an empty range is explained. | "the chorus piano" on a song with no piano in the chorus: an empty selection with the reason "no piano notes in chorus". | An empty selection that proceeds silently, or resolves to another track: the test fails. |

**Amendment target.** None: new item. Related: MG-655 (pass, note-level section locks and declared scope; refuses, does not preview), MG-1059 (pending, 0 attempts; R8F14 scoped regeneration locks and crossing notes).

**Merge rationale.** Every row asks for the same artifact (the scope preview) under the same precondition (selection and locks set, before the edit).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0004 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:121-238 (anchors 170-185,199-215,221-236) | Codex background reader / codex-wave-011 |
| CX012-0006 | xw-codex-011-012.tsv | docs/lab/paper/technical-report.md:1-399 (anchors 69-102,104-137,157-180,185-216,219-232,258-271,320-342,355-385,394-399) | Codex background reader / codex-wave-012 |
| CX012-0059 | xw-codex-011-012.tsv | docs/lab/research-review-audit/r05-design-memo.md:1-179 (anchors 15-39,58-77,85-116,118-153) | Codex background reader / codex-wave-012 |
| CX014-0117 | xw-codex-013-014.tsv | docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockVariations-windows.png:whole PNG (anchors entire decoded image; named controls and panel regions) | Codex engineering reader / codex-wave-014 |
| CX015-0446 | xw-codex-015.tsv | docs/lab/research-review-audit/r08-novelty-prep.md:1-253 (anchors 53-80,102-121,165-195) | Codex background reader / codex-wave-015 |
| CX016-0258 | xw-codex-016-017.tsv | docs/lab/research-review-audit/rev09-narrowings.md:1-221 (anchors 23-29,41-76) | Codex background reader / codex-wave-016 |
| CX017-0014 | xw-codex-016-017.tsv | docs/lab/reference/mcp/protocol.md:1-545 (anchors 65-96 real host vs fixtures; 152-245 generator preview and apply; 250-326 orchestration, evaluation and evolution; 391-415 cache hints; 466-545 kept work and usability) | Codex engineering reader / codex-wave-017 |

## DRAFT-W2: Boundary audition after a scoped regeneration

Rows: 8 crosswalk rows (counting-001.md W2).

**Musician action.** After regenerating a selection, hear both joins into and out of it, and see whether notes held across the selection edge were kept, cut or replaced.

**Preconditions.** A scoped regeneration of a bounded selection is staged; the context outside it is unchanged.

**Artifact.** A join view per boundary: playable excerpts across each edge (two bars either side), the notes crossing the edge with their before/after lengths, and the seam values.

**Scope.** Join audition and a crossing-note report for scoped regenerations, on the staged candidate before acceptance. Out of scope: the A/B of the whole region (W3), seam metric definitions (MG-756).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Each boundary has a playable excerpt across it. | Selection bars 9-12: excerpts bars 7-10 and 11-14 play from the staged candidate. | An excerpt that plays the committed revision instead of the staged candidate: the test fails. |
| AC-2 | A note held across the selection start is reported kept, shortened or replaced. | A locked pitch held from bar 8 into bar 9, against a generated note of the same pitch at bar 9: the report shows the held note kept at its full length and the new note listed separately. | The held note replaced or cut with no report: the test fails. |
| AC-3 | Spill outside the selection is reported even when the onsets outside are unchanged. | An eligible note at the last beat of the selection held into the next section is replaced: reported as audible spill at that bar. | "Outside notes unchanged" reported because the onsets outside match: the test fails. |
| AC-4 | Each join shows its seam values for the candidate and the prior revision. | The pitch jump at the bar 13 join is 3 semitones before and 11 after: both shown. | Only the candidate value shown: the test fails. |

**Amendment target.** None: new item. Related: MG-1059 (pending, 0 attempts; R8F14 crossing notes), MG-921 (pass, seam rows).

**Merge rationale.** Same action (hear the joins), precondition (staged scoped regeneration) and artifact (join view).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0005 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:239-355 (anchors 239-250,260-266) | Codex background reader / codex-wave-011 |
| CX012-0024 | xw-codex-011-012.tsv | docs/lab/research-review-audit/continuity-oracle-proposal.md:1-292 (anchors 84?94, 115?138, 164?179, 217?228, 243?250) | Codex background reader / codex-wave-012 |
| CX012-0059 | xw-codex-011-012.tsv | docs/lab/research-review-audit/r05-design-memo.md:1-179 (anchors 15-39,58-77,85-116,118-153) | Codex background reader / codex-wave-012 |
| CX012-0103 | xw-codex-011-012.tsv | docs/lab/engineering/rounds/round8/planning/F14-scoped-regeneration.md:1-176 (anchors 19-25,31-74,80-126,143-176) | Codex engineering reader / codex-wave-012 |
| CX015-0369 | xw-codex-015.tsv | docs/lab/research-review-audit/uncounted-direct-ratings.md:1-75 (anchors 18-45,48-62,66-75) | Codex background reader / codex-wave-015 |
| CX017-0014 | xw-codex-016-017.tsv | docs/lab/reference/mcp/protocol.md:1-545 (anchors 65-96 real host vs fixtures; 152-245 generator preview and apply; 250-326 orchestration, evaluation and evolution; 391-415 cache hints; 466-545 kept work and usability) | Codex engineering reader / codex-wave-017 |
| CX007-0065 | xw-codex.tsv | docs/lab/engineering/backlog.md:581-890 (anchors 590-595,652-676,697-723,733-744,780-795,816-833,845-852,888) | Codex engineering reader / codex-wave-007 |
| CX007-0194 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:1-3528 (anchors 2800,2841-2847,2867-2873,2972-2977,3033-3037,3115-3121,3140-3146,3176-3180,3214-3219,3252-3257,3486-3488,3504-3522) | experiment_reader / codex-wave-007 |

## DRAFT-W3: Pre/post A/B of an edited region

Rows: 15 crosswalk rows (counting-001.md W3).

**Musician action.** Hear an edited region against the revision before the edit under identical playback, and see which events were kept and which changed, before accepting.

**Preconditions.** A staged edit (proposal, repair or regeneration) on a region of a song with a prior revision.

**Artifact.** An A/B player and report: the two versions of the same bars with the same renderer, patch, gain and start position, plus counts of preserved, changed, added and removed events, and the requested targets reached.

**Scope.** Matched A/B audition of staged edits and the event delta that goes with it. Out of scope: joins (W2), stale revisions (W4), blind listening studies.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A and B play the same bars with the same renderer, patch, gain and start. | Region bars 5-8: both play from bar 5 with the same patch and gain; the report lists renderer and patch. | B played at a different gain or patch, or from a different start: the test fails. |
| AC-2 | The report counts preserved and changed events exactly. | An edit that changes 6 of 20 lead notes: preserved 14, changed 6, added 0, removed 0. | Counts taken from the plan text instead of the events: the test fails. |
| AC-3 | Changes outside the target are reported. | An edit to the lead that also moves one drum hit: one non-target change listed with its track and bar. | "Only the target changed": the test fails. |
| AC-4 | A rejected B leaves A untouched and keeps the selection. | Reject B: head hash unchanged, selection unchanged, playback can resume. | Rejecting clears the selection or changes the head: the test fails. |
| AC-5 | An ensemble side effect is shown with the A/B. | A lead edit that improves the range but now doubles the bass at the octave in bar 6: a doubling note shown beside the A/B. | No ensemble finding: the test fails. |

**Amendment target.** None: new item. Related: MG-498 (pass, before/after note diff overlay; no matched audition), MG-1095 (pending, 0 attempts; note diff for the more-space control only).

**Merge rationale.** Same action (A/B the edited region), precondition (staged edit with a prior revision) and artifact (matched A/B and delta).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0004 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:121-238 (anchors 170-185,199-215,221-236) | Codex background reader / codex-wave-011 |
| CX011-0076 | xw-codex-011-012.tsv | docs/lab/engineering/research/round2-musical-intelligence.md:343-522 (anchors 345–365,369–447,450–487,489–522) | Codex engineering reader / codex-wave-011 |
| CX012-0006 | xw-codex-011-012.tsv | docs/lab/paper/technical-report.md:1-399 (anchors 69-102,104-137,157-180,185-216,219-232,258-271,320-342,355-385,394-399) | Codex background reader / codex-wave-012 |
| CX012-0103 | xw-codex-011-012.tsv | docs/lab/engineering/rounds/round8/planning/F14-scoped-regeneration.md:1-176 (anchors 19-25,31-74,80-126,143-176) | Codex engineering reader / codex-wave-012 |
| CX012-0263 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:2731-3528 (anchors 2749-2766,2867-2873,2972-2977,3033-3037,3115-3121,3140-3146,3176-3180,3214-3219,3252-3257,3486-3488,3503-3524) | experiment_reader / codex-wave-012 |
| CX014-0117 | xw-codex-013-014.tsv | docs/lab/engineering/rounds/round3/ux/screenshots/dock-dockVariations-windows.png:whole PNG (anchors entire decoded image; named controls and panel regions) | Codex engineering reader / codex-wave-014 |
| CX014-0248 | xw-codex-013-014.tsv | docs/lab/paper/evidence/literature/C06.json:1-295 (anchors 4?9 soundness scope, guards; 100?115 four contract families/600 paired failures; 123?141 task and feedback dependence; 156?160 crossed denominators; 235?238 19 models/no no-feedback; 271?274 oracle-selected diverse baseline) | experiment_reader / codex-wave-014 |
| CX014-0257 | xw-codex-013-014.tsv | docs/lab/paper/evidence/literature/C06.json:2521-2775 (anchors 2522?2523 preservation may retain errors; 2538?2542 assumed costs/logits; 2554?2559 narrowing; 2613?2617 OA vs listeners; 2667?2688 preference labels; 2728?2744 single-pass and advisory similarity; 2754?2768 controls) | experiment_reader / codex-wave-014 |
| CX015-0092 | xw-codex-015.tsv | docs/catalog/fixtures.json:1-1759 (anchors 4-214;220-478;484-754;760-850;856-994;1000-1168;1186-1270;1288-1330;1366-1444;1498-1570;1600-1672;1708-1759) | Codex engineering reader / codex-wave-015 |
| CX015-0446 | xw-codex-015.tsv | docs/lab/research-review-audit/r08-novelty-prep.md:1-253 (anchors 53-80,102-121,165-195) | Codex background reader / codex-wave-015 |
| CX016-0059 | xw-codex-016-017.tsv | docs/lab/engineering/rounds/archive/autocreator-round4.md:1-631 (anchors 18 owner amendment; 24–55 baseline, task-flow targets, distinction between script and human; 166–321 connect/fallback and context edits; 338–459 activity/panels/review; 531–631 validation and role tools) | Codex engineering reader / codex-wave-016 |
| CX016-0060 | xw-codex-016-017.tsv | docs/lab/engineering/rounds/archive/autocreator-round3.md:1-5206 (anchors 9–23 remove separate score authority and distinguish old workbench previews; 45–77 overlapping notes, plan detachment, durability and role tools; 1021–1922 recovery, scoped invalidation, comparisons; 1937–2863 navigation and editing; 2880–3731 region instructions, durable provider handoff; 3752–4489 A/B, accessibility; 4504–5189 scale, fault matrix and validation; 5190–5206 handoff) | Codex engineering reader / codex-wave-016 |
| CX016-0089 | xw-codex-016-017.tsv | docs/lab/reference/guides/generator-browser.md:1-75 (anchors 10-16,24-33,59-75) | Codex engineering reader / codex-wave-016 |
| CX007-0066 | xw-codex.tsv | docs/lab/engineering/backlog.md:891-1000 (anchors 898-908,914-925,929,933-947,951,974-976) | Codex engineering reader / codex-wave-007 |
| CX007-0194 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:1-3528 (anchors 2800,2841-2847,2867-2873,2972-2977,3033-3037,3115-3121,3140-3146,3176-3180,3214-3219,3252-3257,3486-3488,3504-3522) | experiment_reader / codex-wave-007 |

## DRAFT-W4: The accepted revision is the one that was auditioned

Rows: 9 crosswalk rows (counting-001.md W4).

**Musician action.** When accepting a proposal, accept exactly the version that was heard; if the song changed since, see the conflict and hear again before accepting.

**Preconditions.** A proposal was auditioned against revision R; a concurrent edit, rebase or late answer may have moved the head since.

**Artifact.** Acceptance check: the auditioned candidate hash and base revision, compared at accept time, with a typed refusal or re-preview when they differ.

**Scope.** Bind acceptance to the auditioned candidate and base. Out of scope: building the A/B (W3), automatic merge policy.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Accepting with an unchanged head commits the exact auditioned candidate. | Audition candidate C on R, accept: the committed notes hash equals C. | Committed notes differ from C: the test fails. |
| AC-2 | A head that moved since the audition is refused or re-previewed, never accepted silently. | Manual edit to bar 3 after the audition, then accept: refused with the stale code and an offer to preview again on the new head. | Accepted onto the new head without a new audition: the test fails. |
| AC-3 | A transposed or retimed part invalidates a proposal even when the note ids are unchanged. | Proposal for bars 5-8; the bass is transposed after the audition: re-preview required. | Accepted because the note ids match: the test fails. |
| AC-4 | A late answer is tied to its original draft and can be heard against the current head. | A reply arrives after two edits: shown as based on R, with an A/B against the head. | Applied to the head as if current: the test fails. |
| AC-5 | Three competing values for one note can each be heard, with origin and lock kept. | Model value, manual value and the original: all three playable, origin labelled, lock unchanged. | Only the last value kept: the test fails. |

**Amendment target.** None: new item. Related: MG-329 (pass, compare-and-commit with stale refusal; no audition binding), MG-1059 (pending, 0 attempts; stale revision in scoped regeneration).

**Merge rationale.** Same action (accept what was heard), precondition (proposal auditioned on a base) and artifact (accept-time check).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0005 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:239-355 (anchors 239-250,260-266) | Codex background reader / codex-wave-011 |
| CX013-0180 | xw-codex-013-014.tsv | docs/lab/engineering/rounds/round3/research/mg-385-three-way-conflict-ui-contract.md:1-23 (anchors 9-23) | Codex engineering reader / codex-wave-013 |
| CX013-0306 | xw-codex-013-014.tsv | docs/lab/paper/archive/reread-audit/reread-C07.json:1-1578 (anchors 21-111,138-177,258-303,361-378,460-500,520-567,641-679,721-739,918-989,1080-1240,1261-1500,1541-1578) | Codex background reader / codex-wave-013 |
| CX014-0134 | xw-codex-013-014.tsv | docs/lab/engineering/rounds/round3/ux/wireframes.md:1-145 (anchors 13-31;47-60;62-87;89-113;115-145) | Codex engineering reader / codex-wave-014 |
| CX014-0245 | xw-codex-013-014.tsv | docs/lab/round6/tools/blocks/a12_end_user_fixes.py:1-217 (anchors 17?27 audit 103 findings/45 of 117 failure paths; 29?55 no-server explanation and cancel; 57?75 duplicate Piano IDs; 77?101 markers/keys/export; 103?122 PICKUP; 124?146 late answers; 148?169 journal; 171?191 draft promotion/credits/round stop; 193?217 failure tests) | experiment_reader / codex-wave-014 |
| CX015-0010 | xw-codex-015.tsv | docs/lab/eng-support/opportunities-b.md:132-175 (anchors 135-162;168-174) | Codex engineering reader / codex-wave-015 |
| CX015-0254 | xw-codex-015.tsv | docs/lab/paper/archive/review-wave2/citation-health.json:18265-19359 (anchors 18313,18552,18628,18752,18877,19054,19179) | Codex background reader / codex-wave-015 |
| CX016-0060 | xw-codex-016-017.tsv | docs/lab/engineering/rounds/archive/autocreator-round3.md:1-5206 (anchors 9–23 remove separate score authority and distinguish old workbench previews; 45–77 overlapping notes, plan detachment, durability and role tools; 1021–1922 recovery, scoped invalidation, comparisons; 1937–2863 navigation and editing; 2880–3731 region instructions, durable provider handoff; 3752–4489 A/B, accessibility; 4504–5189 scale, fault matrix and validation; 5190–5206 handoff) | Codex engineering reader / codex-wave-016 |
| CX017-0004 | xw-codex-016-017.tsv | docs/lab/reference/guides/developer-architecture.md:1-217 (anchors 19-61 service/command authority; 62-119 graphs, rendering and tools; 120-217 rules, exceptions and symbol-level facts) | Codex engineering reader / codex-wave-017 |

## DRAFT-W5: Rejected and alternative takes kept for audition

Rows: 4 crosswalk rows (counting-001.md W5).

**Musician action.** Keep rejected variants and phrases from abandoned takes playable against the current song, with their source revision, and reuse one without a project-wide rollback.

**Preconditions.** A song with rejected candidates or abandoned takes on other branches.

**Artifact.** A variant shelf: each rejected or alternative take with its source revision, playable in the context of the current head, and reusable as a new proposal.

**Scope.** Retention, audition and reuse of non-accepted material. Out of scope: deleting variants, provider calls.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A rejected variant stays listed and playable after reopen. | Reject variant V, reopen the song: V listed with its source revision and playable. | V missing after reopen: the test fails. |
| AC-2 | A phrase from an abandoned take is heard against the current arrangement. | Phrase bars 9-12 from take T2 played over the current head's other tracks. | Played only with T2's own tracks: the test fails. |
| AC-3 | Reusing the phrase creates a proposal with its provenance, not a rollback. | Reuse: a proposal on the head naming T2 and its revision; other bars untouched. | Head reset to T2, or provenance lost: the test fails. |
| AC-4 | A key or metre mismatch is flagged before reuse. | Phrase from a take in D, current song in E: adaptation required, shown before the proposal. | Pasted in D with no notice: the test fails. |

**Amendment target.** None: new item. Related: MG-509 (pass, reject and retain), MG-363 (pass, candidate storage).

**Merge rationale.** Same action (hear and reuse material that was not accepted), precondition and artifact (variant shelf).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0005 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:239-355 (anchors 239-250,260-266) | Codex background reader / codex-wave-011 |
| CX012-0006 | xw-codex-011-012.tsv | docs/lab/paper/technical-report.md:1-399 (anchors 69-102,104-137,157-180,185-216,219-232,258-271,320-342,355-385,394-399) | Codex background reader / codex-wave-012 |
| CX012-0263 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:2731-3528 (anchors 2749-2766,2867-2873,2972-2977,3033-3037,3115-3121,3140-3146,3176-3180,3214-3219,3252-3257,3486-3488,3503-3524) | experiment_reader / codex-wave-012 |
| CX015-0255 | xw-codex-015.tsv | docs/lab/paper/archive/review-wave2/citation-health.json:19360-20335 (anchors 19360,19512,19589,19770,19871,19943,20183) | Codex background reader / codex-wave-015 |

## DRAFT-W6: Downstream impact preview of a harmony change

Rows: 2 crosswalk rows (counting-001.md W6).

**Musician action.** Before applying a harmony change, see which later bars and locked tracks depend on it, and hear the affected bars.

**Preconditions.** A pending harmony change with tracks or branches whose notes were written against the old harmony.

**Artifact.** An impact preview: affected bars and tracks, lock status, and stale flags for audition, before the change is applied or promoted.

**Scope.** Dependency of notes on harmony, shown before apply or promotion. Out of scope: automatic re-voicing.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Bars written against the changed chord are flagged. | Change bar 9 C to Am: the bass and pad in bar 9 flagged stale; bar 10 untouched. | No stale flags: the test fails. |
| AC-2 | A locked track is reported as locked and stale, not rewritten. | Bass locked: flagged "locked, now clashes", left unchanged. | The locked bass rewritten, or not flagged: the test fails. |
| AC-3 | An unrelated pending edit is kept. | Pending percussion edit in bar 9: kept and not flagged. | Percussion edit dropped or flagged stale: the test fails. |
| AC-4 | A branch that depends on the old harmony is flagged before promotion. | Branch B voiced over the old bar 9 chord: promotion shows the dependency. | Promoted with no notice: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Same action (see what a harmony change affects before applying it) and artifact (impact preview).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX016-0258 | xw-codex-016-017.tsv | docs/lab/research-review-audit/rev09-narrowings.md:1-221 (anchors 23-29,41-76) | Codex background reader / codex-wave-016 |
| CX007-0203 | xw-codex.tsv | docs/lab/paper/assertionoutline.md:347-504 (anchors 347-354,369-391,395-425,428-440,455-490,494-504) | Codex background reader / codex-wave-007 |

