# Cluster drafts 002 (E4), drafts-001 revised under steer.md 11.7.69

34 MG feature drafts with 103 acceptance rows, labelled DRAFT-NN or DRAFT-NNx (the number is the first-pass draft it was split from). No ids allocated and no ledger edits. Rows come from reader-receipts/claude-ledger-crosswalk-eng.tsv, claude-ledger-crosswalk-codex*.tsv and claude-reconcile-001.tsv; ledger text from origin/main .autonomy/ledger.json and docs/lab/engineering/backlog.md Part B. The row-to-draft map is in drafts-002-index.tsv.

**Merge key (steer.md 11.7.57 item 3, adopted in 11.7.59 item 2).** Rows merge into one draft only when the musician action, the preconditions, the artifact and the observable acceptance all coincide. Every example that can fail independently has its own acceptance row with one passing fixture and one failing fixture; the failing fixture is a planted wrong behaviour the test must reject, so each row discriminates. The draft count follows the tests: the first pass had 10 drafts; this pass has 34. Every acceptance row is meant to run offline on dev or synthetic fixtures, with no provider contact and no holdout.

| draft | split from | title | rows | AC rows |
|---|---|---|---|---|
| DRAFT-01 | DRAFT-01 | Track-attributed seam rows | 27+0 RC | 6 |
| DRAFT-02a | DRAFT-02 | Brief read-back with field sources before generation | 14+0 RC | 5 |
| DRAFT-02b | DRAFT-02 | Missing or unmatched genre names the fallback preset | 9+0 RC | 3 |
| DRAFT-02c | DRAFT-02 | Bare tonic keeps the mode unspecified | 3+0 RC | 3 |
| DRAFT-02d | DRAFT-02 | Tempo keeps its beat unit | 2+0 RC | 2 |
| DRAFT-02e | DRAFT-02 | Explicit metre or length overrides a preset default | 3+0 RC | 4 |
| DRAFT-03a | DRAFT-03 | Per-construct realisation map with a reason when unrealised | 8+1 RC | 3 |
| DRAFT-03b | DRAFT-03 | Key, tempo and metre: parse-stage versus realisation-stage findings | 3+0 RC | 3 |
| DRAFT-03c | DRAFT-03 | Section length and track presence planned versus realised | 2+1 RC | 2 |
| DRAFT-03d | DRAFT-03 | Hook and theme return realised | 3+0 RC | 2 |
| DRAFT-03e | DRAFT-03 | Instrument request realised or fallback named | 2+0 RC | 2 |
| DRAFT-03f | DRAFT-03 | Each edit turn is judged on the property it requested | 1+0 RC | 3 |
| DRAFT-04a | DRAFT-04 | Round-trip diff located on events and tracks | 9+0 RC | 5 |
| DRAFT-04b | DRAFT-04 | Metadata-only changes kept apart from sounding changes | 3+0 RC | 4 |
| DRAFT-04c | DRAFT-04 | First divergent event and cumulative drift | 2+0 RC | 2 |
| DRAFT-04d | DRAFT-04 | Pre-export warning of events at risk | 3+0 RC | 3 |
| DRAFT-05a | DRAFT-05 | Control response at a fixed seed | 9+0 RC | 5 |
| DRAFT-05b | DRAFT-05 | Control-to-metric sweep with a planted inert control | 2+0 RC | 3 |
| DRAFT-05c | DRAFT-05 | Preview outcomes: identical, changed, unavailable, silent | 5+0 RC | 4 |
| DRAFT-06a | DRAFT-06 | Metric value unknown with reason, never zero | 5+0 RC | 4 |
| DRAFT-06b | DRAFT-06 | Comparison verdict undefined, never a tie | 7+1 RC | 5 |
| DRAFT-06c | DRAFT-06 | Request usage unknown when not reported | 1+0 RC | 1 |
| DRAFT-07a | DRAFT-07 | Similarity alert shows matched passages, reference set and threshold | 7+2 RC | 3 |
| DRAFT-07b | DRAFT-07 | Mark an intended reprise | 4+1 RC | 2 |
| DRAFT-07c | DRAFT-07 | Local and transformed copies detected under the global threshold | 2+0 RC | 3 |
| DRAFT-07d | DRAFT-07 | Common idioms labelled common, apart from near-copies | 2+0 RC | 2 |
| DRAFT-08a | DRAFT-08 | Output or tool limit keeps the last verified draft | 4+0 RC | 2 |
| DRAFT-08b | DRAFT-08 | Per-stage completion statuses | 3+0 RC | 3 |
| DRAFT-08c | DRAFT-08 | Interrupted archive write keeps the last export | 1+0 RC | 1 |
| DRAFT-08d | DRAFT-08 | Restart recognises incomplete and completed takes | 2+0 RC | 2 |
| DRAFT-09a | DRAFT-09 | Take lineage kind: replay, re-render, fresh draw, selection | 7+0 RC | 4 |
| DRAFT-09b | DRAFT-09 | Re-render drift against the saved version | 2+0 RC | 2 |
| DRAFT-10a | DRAFT-10 | Chord fit split at chord boundaries by sounding duration | 4+0 RC | 2 |
| DRAFT-10b | DRAFT-10 | Non-chord tones classified by position and resolution | 4+0 RC | 3 |

## DRAFT-01: Track-attributed seam rows

Split from: DRAFT-01. Rows: 27 crosswalk rows plus 0 reconcile rows.

**Musician action.** At a section boundary, see which track and role produced each seam measurement and the bar range to audition it.

**Preconditions.** A rendered song with at least one section boundary; seam rows computed by `studio lab seam-table` (MG-921).

**Artifact.** Per-boundary seam rows (studio panel and `--json`) with track id, role, kind, sign and bar/beat range.

**Scope.** Add source track, role, sign and audition range to existing seam rows; report velocity-only transitions as their own kind. Out of scope: changing seam metric values or E17 frozen definitions, automatic repair, listening claims.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | The pitch-jump row names the track that produced the jump. | Riser on track 3 and an unpitched drum fill on track 10 at bar 9: the pitch-jump row names track 3. | Attribution taken from the loudest track names track 10: the test fails. |
| AC-2 | The density-step row names the role whose onsets changed, with sign. | A drum fill adds 12 onsets at bar 9 (buildup): the density row names drums, sign +. | The mirror breakdown removing 12 onsets reported with sign +: the test fails. |
| AC-3 | A velocity-only boundary is a velocity-only transition with its track. | Bar 17 changes only velocity on track 2: kind velocity-only, track 2. | The same fixture reported as "no change": the test fails. |
| AC-4 | Each row gives the range and track to audition; muting the named track changes the row, muting another does not. | Mute track 3 over bars 8-9: the pitch-jump value changes; mute track 5: unchanged. | A row naming the wrong track: muting it leaves the row unchanged and the test fails. |
| AC-5 | Seam values stay byte-identical to MG-921 output; only attribution fields are added. | All 24 e17-transition-variants plans equal the MG-921 baseline values. | Any changed value against the baseline fails the test. |
| AC-6 | [11.7.69 case 01] A note sustained across a boundary on another track is reported as sustained, not as a seam event of that track. | Boundary at bar 9 moved on track 2 while track 4 holds a pad note from bar 8 into bar 10: the pad is listed "sustained across", and the pitch-jump and density rows name only tracks with new onsets at bar 9. | The sustained pad counted as a new onset or named as the source of the density step: the test fails. |

**Amendment target.** None: new item. Nearest: MG-921 (pass), MG-756 (pass); passed MGs are not reopened.

**Merge rationale.** All rows ask the same artifact (the seam row) to name its source track under the same boundary precondition; CX013-0044 (signed density) and CX015-0185 (audition range) fail independently, so each has its own AC row.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX007-0103 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/README.md:1-62 (anchors 10-21,50-57) | Codex experiment reader / codex-wave-007 |
| CX007-0105 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-01.mgl:1-21 (anchors 8-21) | Codex experiment reader / codex-wave-007 |
| CX007-0106 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-02.mgl:1-22 (anchors 8-22) | Codex experiment reader / codex-wave-007 |
| CX007-0107 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-03.mgl:1-21 (anchors 8-21) | Codex experiment reader / codex-wave-007 |
| CX007-0108 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-04.mgl:1-22 (anchors 8-22) | Codex experiment reader / codex-wave-007 |
| CX007-0109 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-05.mgl:1-22 (anchors 8-22) | Codex experiment reader / codex-wave-007 |
| CX007-0110 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-06.mgl:1-22 (anchors 8-22) | Codex experiment reader / codex-wave-007 |
| CX007-0111 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-07.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0112 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-08.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0113 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-09.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0114 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-10.mgl:1-20 (anchors 8-20) | Codex experiment reader / codex-wave-007 |
| CX007-0115 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-11.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0116 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-12.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0117 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-13.mgl:1-17 (anchors 8-17) | Codex experiment reader / codex-wave-007 |
| CX007-0118 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-14.mgl:1-16 (anchors 8-16) | Codex experiment reader / codex-wave-007 |
| CX007-0119 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-15.mgl:1-16 (anchors 8-16) | Codex experiment reader / codex-wave-007 |
| CX007-0120 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-16.mgl:1-20 (anchors 8-20) | Codex experiment reader / codex-wave-007 |
| CX007-0121 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-17.mgl:1-18 (anchors 8-18) | Codex experiment reader / codex-wave-007 |
| CX007-0122 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-18.mgl:1-18 (anchors 8-18) | Codex experiment reader / codex-wave-007 |
| CX007-0123 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-19.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0124 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-20.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0125 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-21.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0126 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-22.mgl:1-19 (anchors 8-19) | Codex experiment reader / codex-wave-007 |
| CX007-0127 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-23.mgl:1-17 (anchors 8-17) | Codex experiment reader / codex-wave-007 |
| CX007-0128 | xw-codex.tsv | docs/lab/round6/e17-transition-variants/main-24.mgl:1-20 (anchors 8-20) | Codex experiment reader / codex-wave-007 |
| CX015-0185 | xw-codex-015.tsv | docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md:1-46 (anchors 8-12,16-46) | Codex engineering reader / codex-wave-015 |
| CX013-0044 | xw-codex-013-014.tsv | docs/lab/engineering/rounds/round6/metric-cards/seam.density_step.md:1-48 (anchors 11-16;22-26;32-40;46-48) | Codex engineering reader / codex-wave-013 |

## DRAFT-02a: Brief read-back with field sources before generation

Split from: DRAFT-02. Rows: 14 crosswalk rows plus 0 reconcile rows.

**Musician action.** After typing a brief, see each value the system will use marked stated, inferred or default, with the original phrase, and correct it before notes exist.

**Preconditions.** A free-text brief on the offline route; no plan or notes generated yet.

**Artifact.** A read-back list (studio, CLI `--json`, MCP) of brief fields with value, source and text span.

**Scope.** Read-back of tempo, key, metre, length, sections and instruments with source (text span, inferred, preset default) and unresolved text; an edited value is used by generation. Out of scope: genre fallback (02b), bare-tonic mode (02c), beat units (02d), preset-metre conflicts (02e), post-generation checks (03*).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Tempo stated in words is shown with its text span. | "a lazy ninety beats a minute groove in D minor": tempo 90, source span "ninety beats a minute". | A read-back showing 90 as stated with no span, or a missed tempo not shown as "tempo: default": the test fails. |
| AC-2 | Fields the brief omits are preset defaults with the preset named. | "calm piano piece in D minor": metre, length and sections marked default with the preset id. | The same brief with metre shown as stated: the test fails. |
| AC-3 | Editing one field changes only that field in the plan. | Key D minor edited to E minor: plan key E minor, every other field and source unchanged. | An edit that also resets tempo to default: the test fails. |
| AC-4 | Meaning-equivalent phrasings give the same values and sources. | "ninety BPM" and "90 beats per minute": identical read-back. | A pair where one phrasing gives tempo default: the test fails. |
| AC-5 | The read-back makes no provider contact. | Offline fixture on a counting mock transport: zero sends. | Any send on the mock transport fails the test. |

**Amendment target.** None: new item. Related pending: MG-1054 (labels default/inferred tempo after generation). Anchors: MG-886 (pass), MG-716 (pass).

**Merge rationale.** Same action (inspect and correct the reading of a brief), precondition (before generation), artifact (read-back list) and observable (value plus source per field).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| RR12-0010 | xw-eng.tsv | docs/lab/engineering/rounds/round6/round6-plan.md:535 | rr-12 |
| RR13-0001 | xw-eng.tsv | docs/lab/engineering/rounds/round7/equivalence/e42.md:19-21;38-43 | rr-13 |
| CX011-0001 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:1-120 (anchors 4,11-14,18-33,38-42) | Codex background reader / codex-wave-011 |
| CX011-0589 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/review-round5-C01.json:1-374 (anchors 53,65,77,89,101,113-149,160,196,231-264,286,307-312,325-352) | experiment_reader / codex-wave-011 |
| CX012-0014 | xw-codex-011-012.tsv | docs/lab/paper/manuscript.md:791-1040 (anchors 842?855, 889?913, 942, 975?1017) | Codex background reader / codex-wave-012 |
| CX012-0230 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/screening-C01.csv:1-80 (anchors 15-21,26-40,50-59,63-80) | experiment_reader / codex-wave-012 |
| CX012-0256 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:551-975 (anchors 560-578,648-670,716-733,793-810,843-863,910-929,948-954) | experiment_reader / codex-wave-012 |
| CX014-0186 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/decisions.py:1-67 (anchors 3-11,19-32,34-45,54-67) | Codex background reader / codex-wave-014 |
| CX002-0035 | xw-codex.tsv | docs/lab/paper/assertionoutline.md:1-16;40-44 (remaining ranges open) (anchors 7) | Codex reader / codex-wave-002 |
| CX007-0014 | xw-codex.tsv | docs/lab/engineering/autocreator.md:903-1282 (anchors 956,962,978,984,998,1014) | Codex engineering reader / codex-wave-007 |
| CX007-0139 | xw-codex.tsv | docs/lab/paper/exp/briefs.json:1-247 (anchors 7-24,127-134,147-174,197-204) | Codex experiment reader / codex-wave-007 |
| CX007-0189 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:876-1130 (anchors 911-919,927-929,948-954,986-993,1020-1025,1063-1069,1105-1109) | experiment_reader / codex-wave-007 |
| CX007-0229 | xw-codex.tsv | docs/lab/paper/exp/briefs.py:1-44 (anchors 18-38) | Codex background reader / codex-wave-007 |
| CX007-0237 | xw-codex.tsv | docs/lab/paper/exp/x12_run.py:1-97 (anchors 37-69,72-91) | Codex background reader / codex-wave-007 |

## DRAFT-02b: Missing or unmatched genre names the fallback preset

Split from: DRAFT-02. Rows: 9 crosswalk rows plus 0 reconcile rows.

**Musician action.** When the brief names no genre or an unsupported one, see the requested term, the preset actually used and the reason, before the plan is drafted.

**Preconditions.** A brief whose genre term is absent or matches no preset on this build.

**Artifact.** A genre-resolution notice (requested, resolved preset, fallback reason) in the plan step, take comparisons and `--json`.

**Scope.** Requested versus resolved preset with the fallback rule, carried into take comparisons. Out of scope: adding presets, measuring genre traits.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | An unmatched genre is listed as unmatched with the fallback preset named. | "slow reggaeton love song" on a build without that preset: "reggaeton" unmatched, fallback preset named. | Silent substitution with no unmatched entry: the test fails. |
| AC-2 | A brief with no genre states the genre to be used and offers a change before generation. | "a short happy tune": the plan step names the default genre and offers a change. | A plan step that proceeds with no genre named: the test fails. |
| AC-3 | Take comparisons show requested and resolved preset separately. | Take 1 requested jazz resolved jazz, take 2 requested bossa resolved jazz: both fields shown. | Only the resolved label "jazz" shown for both: the test fails. |

**Amendment target.** None: new item. Anchors: MG-886 (pass), MG-716 (pass).

**Merge rationale.** Precondition (genre missing or unmatched) and artifact (genre-resolution notice) differ from 02a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| RR05-0021 | xw-eng.tsv | docs/lab/engineering/rounds/round3/research/human-ai-guidelines.md:50 | rr-05 |
| RR07-0015 | xw-eng.tsv | docs/lab/engineering/rounds/round5/research/prompt-aliases.md:22-25;136 | rr-07 |
| codex-wave-009:17 | xw-codex-009-010.tsv | docs/lab/prompt-kit/03-s0-song-spec.md:1-76 | Codex background reader |
| CX011-0015 | xw-codex-011-012.tsv | docs/lab/paper/experiments.md:1-1022 (anchors 175-186,303-343,377-425) | Codex background reader / codex-wave-011 |
| CX012-0250 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/review-round15-stats.json:1-176 (anchors 44-55,97-106,111-140,154-158) | experiment_reader / codex-wave-012 |
| CX015-0403 | xw-codex-015.tsv | docs/lab/research-review-audit/rev16-finish-log.md:1-107 (anchors 23-29,80-88) | Codex background reader / codex-wave-015 |
| CX007-0101 | xw-codex.tsv | docs/lab/paper/exp/posthoc_genre.py:1-111 (anchors 58-79,82-103) | Codex experiment reader / codex-wave-007 |
| CX007-0228 | xw-codex.tsv | docs/lab/paper/exp/briefs.json:1-247 (anchors 6-25,76-95,126-135,166-175,196-205,226-245) | Codex background reader / codex-wave-007 |
| CX007-0231 | xw-codex.tsv | docs/lab/paper/exp/posthoc_genre.py:1-111 (anchors 58-80,82-103) | Codex background reader / codex-wave-007 |

## DRAFT-02c: Bare tonic keeps the mode unspecified

Split from: DRAFT-02. Rows: 3 crosswalk rows plus 0 reconcile rows.

**Musician action.** A brief naming a tonic without a mode keeps that tonic and shows the mode as default or unknown, never as an explicit request.

**Preconditions.** A brief that names a tonic and no mode, or a mode that differs from the preset default.

**Artifact.** The key entry of the read-back and the plan key provenance (tonic source, mode source).

**Scope.** Tonic and mode with separate sources; a default mode substitution is flagged and never overrides an explicit mode; hyphenated accidentals parse. Out of scope: key estimation from notes (03b).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A bare tonic gives explicit tonic and default or unknown mode. | "bare G": tonic G explicit, mode default (preset) or unknown. | "G major (explicit)": the test fails. |
| AC-2 | An explicit mode is never overridden by the preset default. | "in D minor" with a major-default preset: D minor explicit. | Plan key D major: the test fails. |
| AC-3 | Hyphenated accidentals parse as one tonic. | "B-flat ballad": tonic Bb explicit. | Tonic B with "flat" unresolved: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Precondition (tonic without mode) and observable (separate tonic and mode sources) are specific to the key field.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX012-0252 | xw-codex-011-012.tsv | docs/lab/paper/exp/x8-results.json:1-2951 (anchors 2-25,28-79,104-155,185-192,194-301,303-1648,1943-2024,2238-2721,2934-2949) | Codex experiment reader / codex-wave-012 |
| CX007-0165 | xw-codex.tsv | docs/lab/paper/exp/x8-results.json:1-302,303-1648,1649-2721,2722-2826,2827-2951 (anchors 2-25,28-79,104-155,185-192,194-301,303-1648,1943-2024,2238-2721,2934-2949) | Codex experiment reader / codex-wave-007 |
| CX014-0226 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave2/fact-audit-C.json:1-1391 (anchors 319-395,484-539,550-637,682-714,792-836,880-935,979-1023,1056) | Codex background reader / codex-wave-014 |

## DRAFT-02d: Tempo keeps its beat unit

Split from: DRAFT-02. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** A tempo written with a beat unit keeps the unit, the original notation and the elapsed time it implies, in preview and export.

**Preconditions.** A brief or plan tempo with a non-quarter beat unit.

**Artifact.** Tempo value with beat unit in the plan, the preview and exported SMF tempo events.

**Scope.** Tempo as value plus beat unit, converted through elapsed time, original notation kept. Out of scope: tempo words (02a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A dotted-quarter tempo renders at the matching elapsed time. | 72 dotted quarters, three bars of 6/8: same duration as 108 quarters. | Rendered at 72 quarters (longer bars): the test fails. |
| AC-2 | Export and re-import keep the elapsed time. | The 72 dotted-quarter song exported and re-imported: three bars last the same time. | Re-imported bars off by more than one tick per bar: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Artifact (tempo unit) and acceptance (elapsed-time equality) differ from the read-back.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX012-0258 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:1341-1700 (anchors 1401-1404,1437-1440,1509-1512,1545-1548,1582-1585,1666-1671,1688-1692) | experiment_reader / codex-wave-012 |
| CX007-0069 | xw-codex.tsv | docs/lab/engineering/backlog.md:1647-1864 (anchors 1651-1656,1691-1710,1753-1766,1773) | Codex engineering reader / codex-wave-007 |

## DRAFT-02e: Explicit metre or length overrides a preset default

Split from: DRAFT-02. Rows: 3 crosswalk rows plus 0 reconcile rows.

**Musician action.** An explicit metre or length in the brief wins over the preset default, and the plan shows which value came from where.

**Preconditions.** A brief whose explicit metre or length conflicts with the selected preset default.

**Artifact.** Plan metre and length with source; take comparison columns requested / inherited / defaulted.

**Scope.** Precedence of explicit brief values over preset defaults, shown per control. Out of scope: the read-back listing (02a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Explicit 4/4 on a waltz preset gives 4/4. | "waltz in 4/4": plan metre 4/4, source explicit. | Plan metre 3/4 from the preset: the test fails. |
| AC-2 | Omitted metre inherits the preset and is labelled inherited. | "waltz": plan metre 3/4, source preset. | 3/4 labelled explicit: the test fails. |
| AC-3 | An explicit length in prose sets the length. | "two-minute waltz": plan length from the text, source explicit. | Preset length used with source explicit: the test fails. |
| AC-4 | [11.7.69 case 02] Explicit 4/4 and the same 4/4 supplied by a 4/4 preset default keep different sources. | "pop song in 4/4" and "pop song" on a 4/4-default preset: both plans 4/4; sources explicit and preset. | Both reported explicit, or both preset, because the values are equal: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Precondition (explicit value conflicting with a preset default) differs from 02a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX007-0138 | xw-codex.tsv | docs/lab/paper/exp/briefs.py:1-44 (anchors 19-37) | Codex experiment reader / codex-wave-007 |
| CX007-0142 | xw-codex.tsv | docs/lab/paper/exp/x12_run.py:1-97 (anchors 37-58,61-89) | Codex experiment reader / codex-wave-007 |
| CX007-0190 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:1131-1670 (anchors 1171-1177,1195,1251-1255,1337-1339,1401-1405,1437-1440,1545-1548,1582-1585,1667-1670) | experiment_reader / codex-wave-007 |

## DRAFT-03a: Per-construct realisation map with a reason when unrealised

Split from: DRAFT-03. Rows: 8 crosswalk rows plus 1 reconcile rows.

**Musician action.** After generation, see for each plan construct whether it reached the notes, where, and why not.

**Preconditions.** An accepted plan and its rendered notes.

**Artifact.** A realisation map: construct, plan value, realised bars and roles from the notes, or a reason (no effect, unsupported, overridden, fallback).

**Scope.** Each construct mapped to note evidence or a reason. Out of scope: key/tempo/metre staging (03b), section lengths (03c), hooks (03d), instruments (03e), edit turns (03f).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A validated ENERGY ramp that changes no notes is unrealised "no effect" with bars. | ENERGY ramp bars 17-24 with notes identical to the flat plan: "no effect, bars 17-24". | Entry "satisfied": the test fails. |
| AC-2 | Two plans differing only in a no-effect construct give identical notes and the map names it. | Plans differing only in a DENSITY directive the engine ignores: byte-identical notes, DENSITY listed no-effect. | No no-effect entry: the test fails. |
| AC-3 | A realised entry cites bars and roles from the notes; an annotation alone never makes it realised. | Rising final chorus executed by the engine: entry cites the bars and the velocity rise in the notes. | The same directive only annotated, notes unchanged, reported realised: the test fails. |

**Amendment target.** None: new item. Anchor: MG-637 (pass, directive realised or warned no-effect).

**Merge rationale.** Same question of the same artifact after generation; constructs with their own preconditions are split to 03b-03f.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX002-0001 | xw-codex.tsv | docs/lab/paper/argument-nodes/C01.md:1-45 (anchors 19) | Codex reader / codex-wave-002 |
| CX002-0033 | xw-codex.tsv | docs/lab/paper/exp/x8-results.md:1-135 (anchors 32) | Codex reader / codex-wave-002 |
| codex-wave-010:196 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S1101.json:1-27 | Codex engineering reader |
| CX015-0525 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C17.json:1-380 (anchors 4,49-54,186-193,218-223,315-321) | experiment_reader / codex-wave-015 |
| CX012-0062 | xw-codex-011-012.tsv | docs/lab/research-review-audit/rev02-fixes-C01.md:1-31 (anchors 6-9,14,27-31) | Codex background reader / codex-wave-012 |
| CX015-0451 | xw-codex-015.tsv | docs/lab/research-review-audit/rev04-x8-disclosure.md:1-321 (anchors 45-68,89-104,121-160,164-175,266-294) | Codex background reader / codex-wave-015 |
| CX015-0438 | xw-codex-015.tsv | docs/lab/paper/evidence-register.json:5509-5643 (anchors 5509-5562,5563-5616,5617-5643) | Codex background reader / codex-wave-015 |
| CX007-0243 | xw-codex.tsv | docs/lab/paper/exp/x8-results.json:1-2951 (anchors 2-80,104-192,194-302,303-1648,1649-2236,2237-2721,2722-2951) | Codex background reader / codex-wave-007 |
| RC-0647 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S1101.json | cites codex-wave-010:196 |

## DRAFT-03b: Key, tempo and metre: parse-stage versus realisation-stage findings

Split from: DRAFT-03. Rows: 3 crosswalk rows plus 0 reconcile rows.

**Musician action.** See whether a wrong key, tempo or metre came from reading the brief or from the notes.

**Preconditions.** A brief with explicit key, tempo or metre, its plan, and the rendered notes.

**Artifact.** Two finding types (parse-stage, realisation-stage) with location; coincidental-default label.

**Scope.** Brief, plan header and note estimate compared separately. Out of scope: other constructs (03a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Brief versus plan mismatch gives a parse-stage finding. | Brief "in D minor", plan KEY F major: one parse-stage finding. | Reported as realisation-stage: the test fails. |
| AC-2 | Plan versus notes mismatch gives a realisation-stage finding. | Plan KEY D minor, notes estimate F major: one realisation-stage finding. | No finding, or a parse-stage one: the test fails. |
| AC-3 | A missing key stays unknown, and a matching preset default is labelled coincidental. | Brief with no key, preset default C major, notes C major: key unknown, "coincidental default". | Key reported as honoured: the test fails. |

**Amendment target.** Amend MG-1054 (pending, 0 attempts; R8F13-AC01/AC02 key and tempo/metre traps against actual notes): add the parse/realisation staging and the coincidental-default label.

**Merge rationale.** MG-1054 covers key and tempo/metre against notes; the residual is the staging of the finding.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| RR21-0007 | xw-eng.tsv | docs/lab/engineering/rounds/round7/round7-plan.md:317-319 | rr-21 |
| CX015-0154 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e57.md:1-93 (anchors 11-22 planted corpus and hints; 41-47 exclusions; 55-60 parsed vs realised attributes; 67-79 random plans and proposed comparison; 85-93 shuffled controls) | Codex engineering reader / codex-wave-015 |
| CX007-0025 | xw-codex.tsv | docs/lab/engineering/autocreator.md:1591-2160 (anchors 1726,1732,1744,1774,1782) | Codex engineering reader / codex-wave-007 |

## DRAFT-03c: Section length and track presence planned versus realised

Split from: DRAFT-03. Rows: 2 crosswalk rows plus 1 reconcile rows.

**Musician action.** See any section whose realised length or track set differs from its plan.

**Preconditions.** A plan with section lengths and roles, and the rendered song.

**Artifact.** Section rows with planned and realised bar counts and tracks.

**Scope.** Planned and realised bars and tracks per section. Out of scope: form judgements.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A section realised longer than planned shows both lengths. | Verse planned 8 bars, realised 12: row 8 / 12. | A row showing only 12, or none: the test fails. |
| AC-2 | A requested track missing from a section is reported. | Plan asks bass in the chorus, bass silent there: "bass absent, bars 17-24". | No row: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Artifact (section rows) and precondition (section plan) differ from 03a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| codex-wave-010:81 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S807.json:1-26 | Codex engineering reader |
| CX007-0059 | xw-codex.tsv | docs/lab/engineering/protocol/prompts/tuning.json:1-247 (anchors 8-88,112-152,168-240) | Codex engineering reader / codex-wave-007 |
| RC-0529 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S807.json | cites codex-wave-010:81 |

## DRAFT-03d: Hook and theme return realised

Split from: DRAFT-03. Rows: 3 crosswalk rows plus 0 reconcile rows.

**Musician action.** See whether a requested hook or theme returns in the notes, where, and where it was searched for.

**Preconditions.** A plan that names a hook or theme return.

**Artifact.** Hook/theme entries with matched bars, or "not found" with the sections searched.

**Scope.** Planned returns located in the notes. Out of scope: similarity alerts (07*).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A hook that returns is located. | Hook in bars 1-2 recurs in bars 17-18: entry cites 17-18. | Entry "not found": the test fails. |
| AC-2 | A hook that never appears is unrealised with the sections searched. | Planned hook absent: "not found; searched verse, chorus". | Entry "realised" from the plan label: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Specific construct with its own observable (located return).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX002-0021 | xw-codex.tsv | docs/lab/p1/RESULTS.md:1-185 (anchors 156) | Codex reader / codex-wave-002 |
| CX013-0294 | xw-codex-013-014.tsv | docs/lab/paper/archive/reread-audit/fixes-C17.md:1-31 (anchors 9-10,17-20,30) | Codex background reader / codex-wave-013 |
| CX011-0016 | xw-codex-011-012.tsv | docs/lab/paper/experiments.md:1-1022 (anchors 218-267,435-445,521-562,798-803,853-881) | Codex background reader / codex-wave-011 |

## DRAFT-03e: Instrument request realised or fallback named

Split from: DRAFT-03. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** See whether a requested instrument was used or replaced, and by what.

**Preconditions.** A brief naming an instrument (for example choir chords).

**Artifact.** Instrument entries: requested, program used, fallback reason.

**Scope.** Requested versus realised instrument per role. Out of scope: timbre judgements.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A supported instrument request is realised. | "choir chords" with a choir program available: the chords track uses choir. | Piano used with no fallback entry: the test fails. |
| AC-2 | An unsupported request names its fallback. | Instrument with no program mapping: entry names the fallback program and reason. | Silent substitution: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Specific construct with its own precondition and artifact.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0073 | xw-codex-011-012.tsv | docs/lab/engineering/research/round2-iteration-1.md:1-122 (anchors 15–37,39–64,66–109) | Codex engineering reader / codex-wave-011 |
| CX012-0257 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:976-1340 (anchors 986-993,1019-1026,1063-1069,1105-1111,1171-1177,1216-1223,1251-1257,1337-1339) | experiment_reader / codex-wave-012 |

## DRAFT-03f: Each edit turn is judged on the property it requested

Split from: DRAFT-03. Rows: 1 crosswalk rows plus 0 reconcile rows.

**Musician action.** During repeated edits, see for each turn whether the property it asked for (pitch, tempo, timing, dynamics, structure) now holds in the realised song, with note change shown only as a descriptive field.

**Preconditions.** An edit loop of several turns on one song.

**Artifact.** Per-turn edit status: requested property, met / not met / unknown with the measured evidence, plus a descriptive field "notes changed: yes/no" that never decides the status.

**Scope.** Each turn states the property it requested; the status compares that property before and after the turn on the realised song (notes, tempo map, controllers or structure as the property needs). "Notes changed" is reported beside it and is never the success predicate. Out of scope: constraints beyond the turn.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A turn that asked to raise the bass in bars 5-8 is met only when the bass pitches in bars 5-8 rise. | Turn "raise the bass in bars 5-8" that raises them: met, evidence bars 5-8; notes changed: yes. | A turn that only reorders plan lines (identical notes) reported met or "edit applied": the test fails. |
| AC-2 | [11.7.69 case 03] A tempo-only edit with identical note tuples is met when the tempo map changes as requested. | Turn "tempo 100 to 120 from bar 9": tempo map 120 from bar 9, notes changed: no, status met. | The same turn reported "no progress" because the note tuples are identical: the test fails. |
| AC-3 | A turn that changes notes but not the requested property is not met. | Turn asked to raise the bass, but only the drums changed: not met; notes changed: yes. | Reported met or "edit applied" because notes changed: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Precondition (edit loop) and artifact (per-turn status) differ from 03a. Revised in drafts-002 (steer.md 11.7.69 item 3): the success predicate is the requested property; the tempo-only case shows note change cannot be the predicate.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX014-0188 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/agents.json:1-409 (anchors 41-98,101-140,141-180,233-248,273-331,333-356,393-409) | Codex background reader / codex-wave-014 |

## DRAFT-04a: Round-trip diff located on events and tracks

Split from: DRAFT-04. Rows: 9 crosswalk rows plus 0 reconcile rows.

**Musician action.** After export and re-import, see each lost, added or changed event with track, bar, beat and diagnostic id.

**Preconditions.** A song exported (SMF or MusicXML) and re-imported.

**Artifact.** A round-trip report listing events with track, bar, beat, pitch, before/after and diagnostic id.

**Scope.** Event-level diff of exported and re-imported scores, with overlap pairing and named dropped elements. Out of scope: metadata layers (04b), drift (04c), pre-export warnings (04d).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A one-beat move gives one lost and one added note at the right bar and track. | Copy with one note moved a beat: 1 lost, 1 added, bar and track correct. | "F1 < 1" with no event list: the test fails. |
| AC-2 | An unsupported element is named in dropped[]. | MusicXML with an unsupported element: dropped[] names it. | Empty dropped[] beside a changed event: the test fails. |
| AC-3 | Same-pitch overlaps are paired and each loss listed. | Two overlapping same-pitch notes: both survive or each loss is listed. | "No overlaps lost" beside a shortened note: the test fails. |
| AC-4 | A no-loss file reports an empty list. | Round trip of a supported score: empty list. | Any spurious entry fails the test. |
| AC-5 | [11.7.69 case 04] The round-trip event list includes controller events. | Round trip that drops a CC64 off event at bar 12: listed with track, bar and controller number. | Empty list because notes are unchanged: the test fails. |

**Amendment target.** None: new item. Anchors: MG-648 (pass), MG-665 (pass), MG-917 (pass).

**Merge rationale.** Same action (round trip), artifact (event diff) and observable (located event entries).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| P-E-0183 | xw-eng.tsv | docs/lab/eng-support/cli-scriptability.md:128,335,350 | eng-support-public |
| RR19-0030 | xw-eng.tsv | docs/lab/eng-support/tools/rp169_report.py:95-95,200-200 | rr-19 |
| RR21-0001 | xw-eng.tsv | docs/lab/engineering/rounds/round7/round7-plan.md:212-215 | rr-21 |
| CX007-0099 | xw-codex.tsv | docs/lab/paper/exp/posthoc_x5_losses.py:1-120 (anchors 23-39,79-97) | Codex experiment reader / codex-wave-007 |
| CX015-0125 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e07.md:1-105 (anchors 29-42 note diff/drop-report; 61-87 MIDI reader behavior; 89-98 failure class) | Codex engineering reader / codex-wave-015 |
| CX015-0460 | xw-codex-015.tsv | docs/lab/research-review-audit/rev17-leftovers.md:1-77 (anchors 8-23,27-49,54-76) | Codex background reader / codex-wave-015 |
| CX008-0120 | xw-codex.tsv | docs/lab/research-review-audit/after-t6/check-deviations-002.md:1-92 (anchors 25-48,65-89) | Codex background reader / codex-wave-008 |
| CX014-0274 | xw-codex-013-014.tsv | docs/lab/paper/evidence/literature/C08.json:1-290 (anchors 4,24?30,49?54,73?79,134?138,160?164,187?190,212?216,237?241) | experiment_reader / codex-wave-014 |
| CX007-0241 | xw-codex.tsv | docs/lab/paper/exp/x8_run.py:1-191 (anchors 82-112,117-144,150-177) | Codex background reader / codex-wave-007 |

## DRAFT-04b: Metadata-only changes kept apart from sounding changes

Split from: DRAFT-04. Rows: 3 crosswalk rows plus 0 reconcile rows.

**Musician action.** See whether an export or replay changed what a performer hears or only what a score reader sees.

**Preconditions.** Two versions of a song differing in metadata, notation or notes.

**Artifact.** A comparison with separate metadata, notation/structure and sounding-event layers.

**Scope.** Differences classified by layer. Out of scope: event location (04a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A metadata-only change shows zero sounding changes. | Writer name and track order changed: metadata-only, 0 sounding. | "Changed" with no layer: the test fails. |
| AC-2 | A sounding change is not hidden by equal metadata. | One pitch changed, metadata equal: 1 sounding change. | "Identical": the test fails. |
| AC-3 | Lost section markers are structure loss with notes intact. | Round trip dropping only markers: structure loss, 0 sounding. | "Lossless": the test fails. |
| AC-4 | [11.7.69 case 04] A CC64-only change with identical note tuples is a sounding change in the controller layer. | Sustain pedal (CC64) moved from bar 5 to bar 6, note tuples identical: sounding change, controller layer, bar 5-6, 0 note changes. | Reported metadata-only or identical because the note tuples match: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Observable (layer classification) differs from 04a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX007-0221 | xw-codex.tsv | docs/lab/paper/argument-map.md:1-187 (anchors 16-30,43-61,73-102,156-187) | Codex background reader / codex-wave-007 |
| CX008-0107 | xw-codex.tsv | docs/lab/eng-support/bug-audit/area-3-midi-render.md:1-213 (anchors 12-28,32-89,92-149,152-179,184-213) | Codex engineering reader / codex-wave-008 |
| CX011-0006 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:239-355 (anchors 268-294) | Codex background reader / codex-wave-011 |

## DRAFT-04c: First divergent event and cumulative drift

Split from: DRAFT-04. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** See where a round trip first diverges and how timing drift accumulates afterwards.

**Preconditions.** A round trip through a target that changes timing.

**Artifact.** A report with the first divergent event (bar, role) and drift per bar.

**Scope.** First divergence and per-bar drift in both directions. Out of scope: DAW host automation.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A mis-imported tempo change reports first divergence and growing drift. | Tempo change at bar 9 mis-imported: first divergence bar 9, drift listed per bar. | Only a total count: the test fails. |
| AC-2 | Ornamental loss is kept apart from bar-length loss. | Lost grace note: ornamental, drift 0. | Grace-note loss reported as drift: the test fails. |

**Amendment target.** CX008-0057: amend MG-1088 (pending; DAW report schema, exact comparator). Other rows: new item.

**Merge rationale.** Observable (first divergence plus drift) differs from 04a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0608 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R4.json:1-80 (anchors 15-18,41-44,67-70) | experiment_reader / codex-wave-011 |
| CX008-0057 | xw-codex.tsv | docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md:1-83 (anchors 17-35,41-48,57-68) | Codex background reader / codex-wave-008 |

## DRAFT-04d: Pre-export warning of events at risk

Split from: DRAFT-04. Rows: 3 crosswalk rows plus 0 reconcile rows.

**Musician action.** Before export, see the bars and voices whose events the target format will lose or change.

**Preconditions.** A score with content the target cannot represent.

**Artifact.** A pre-export preview listing at-risk events with bar and voice.

**Scope.** Static check against the target exporter before writing. Out of scope: post-export diff (04a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | An overrun measure is warned with its bar. | Bar 12 one beat long: warning at bar 12. | Export proceeds with no warning: the test fails. |
| AC-2 | A dangling tie is warned with bar and voice. | Tie at bar 20 with no continuation: warning bar 20, voice 1. | No warning: the test fails. |
| AC-3 | A clean score gives no warning. | Supported score: empty preview. | A spurious warning fails the test. |

**Amendment target.** None: new item.

**Merge rationale.** Precondition (before export) and artifact (preview) differ from 04a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX011-0607 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R3.json:1-28 (anchors 14-16) | experiment_reader / codex-wave-011 |
| CX014-0183 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/answers-G5.md:1-60 (anchors 10-23,41-52) | Codex background reader / codex-wave-014 |
| CX014-0216 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave2/daw.md:1-282 (anchors 36-43,88-108,121-145,158-195) | Codex background reader / codex-wave-014 |

## DRAFT-05a: Control response at a fixed seed

Split from: DRAFT-05. Rows: 9 crosswalk rows plus 0 reconcile rows.

**Musician action.** Move one control and see, at the same seed, which notes, velocities and densities changed, or why nothing did.

**Preconditions.** A song rendered twice at one seed with one control changed.

**Artifact.** A per-control response report (studio and `--json`): changed notes per bar, velocity, density, consuming engine, effective value.

**Scope.** Fixed-seed response per supported control with consuming engine and clamped value. Out of scope: sweeps (05b), preview identity labels (05c).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Energy 0.1 versus 0.4 shows per-bar note and velocity differences. | Same seed, energy 0.1 and 0.4: per-bar diff listed. | A report with no per-bar data: the test fails. |
| AC-2 | A control the engine ignores is inactive for that engine. | Swing on an engine without swing: "inactive", engine named. | Reported as a small change: the test fails. |
| AC-3 | [11.7.69 case 05] A knob upstream of an explicit override at the same seed is reported as overridden, naming the override, distinct from inactive. | Energy knob 0.2 vs 0.8 at seed 7 with an explicit section ENERGY 0.5 override: identical notes, status "overridden by section ENERGY 0.5". | Reported "inactive for this engine" or "no change": the test fails. |
| AC-4 | An energy change separates note count from attack velocity. | Energy raise adding no notes but raising velocity: notes 0, velocity +. | A single scalar "changed": the test fails. |
| AC-5 | A clamped value shows requested and effective value and the clamping step. | Density 1.4 clamped to 1.0: both values and the step named. | The requested value shown as applied: the test fails. |

**Amendment target.** None: new item. Anchors: MG-653 (pass), MG-919 (pass), MG-894 (pass).

**Merge rationale.** Same action (move a control), precondition (fixed seed), artifact (response report) and observable. Case 05 (11.7.69) splits "inactive for the engine" and "overridden downstream" into separate AC rows: one implementation can pass either and fail the other.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX002-0003 | xw-codex.tsv | docs/lab/paper/argument-nodes/C03.md:1-8 (anchors 6) | Codex reader / codex-wave-002 |
| CX015-0023 | xw-codex-015.tsv | docs/lab/eng-support/opportunities-d.md:46-62 (anchors 49-61) | Codex engineering reader / codex-wave-015 |
| CX007-0232 | xw-codex.tsv | docs/lab/paper/exp/posthoc_x3_levels.py:1-112 (anchors 26-45,55-85) | Codex background reader / codex-wave-007 |
| CX012-0269 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C03.json:1-196 (anchors 4,9,71-82,97-103,125-131,154-160,182-188) | experiment_reader / codex-wave-012 |
| CX012-0064 | xw-codex-011-012.tsv | docs/lab/research-review-audit/rev02-fixes-C03.md:1-33 (anchors 6,20,29-33) | Codex background reader / codex-wave-012 |
| CX007-0238 | xw-codex.tsv | docs/lab/paper/exp/x3_run.py:1-130 (anchors 3-6,85-123) | Codex background reader / codex-wave-007 |
| CX012-0008 | xw-codex-011-012.tsv | docs/lab/paper/technical-report.md:866-1310 (anchors 870-902,912-944,971-987,1037-1067,1073-1114,1144-1170,1172-1198,1223-1257,1278-1306) | Codex background reader / codex-wave-012 |
| CX015-0520 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C16.json:1-390 (anchors 4,50-53,73-78,186-188,343-344,353) | experiment_reader / codex-wave-015 |
| CX014-0179 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/answers-G1.md:1-59 (anchors 9-16,23-36,42-51) | Codex background reader / codex-wave-014 |

## DRAFT-05b: Control-to-metric sweep with a planted inert control

Split from: DRAFT-05. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** A sweep shows each control moves its target metric and leaves off-target fields alone.

**Preconditions.** 5 settings x 8 seeds x 3 presets, offline dev fixtures.

**Artifact.** A sweep report with Spearman rho per control and off-target field checks.

**Scope.** Offline harness. Out of scope: listening claims.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Complexity reaches rho >= 0.8 to its target metric. | Sweep on dev presets: rho >= 0.8. | Shuffled-setting fixture: rho < 0.8 and the test reports failure. |
| AC-2 | Off-target fields stay unchanged. | Key, tempo, metre and section count equal across settings. | A planted control that changes tempo: the test fails. |
| AC-3 | A planted inert control is caught. | Inert control fixture: flagged inert. | The inert control passing as responsive: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Artifact (sweep harness) and preconditions (multi-seed sweep) differ from 05a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| P-E-0158 | xw-eng.tsv | docs/lab/eng-support/opportunities.md:580-598 | eng-support-public |
| RR19-0025 | xw-eng.tsv | docs/lab/eng-support/opportunities-d.md:46-61 | rr-19 |

## DRAFT-05c: Preview outcomes: identical, changed, unavailable, silent

Split from: DRAFT-05. Rows: 5 crosswalk rows plus 0 reconcile rows.

**Musician action.** When previewing settings, tell identical outputs, changed outputs, unavailable settings and silent or insufficient previews apart.

**Preconditions.** Several previews of different settings or seeds.

**Artifact.** Preview chooser outcome labels per preview.

**Scope.** Each preview classified by note identity and availability, not by scalar metrics. Out of scope: per-bar diffs (05a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Different settings with byte-identical notes are marked identical. | Two settings giving the same events: "identical notes". | Shown as two competing suggestions: the test fails. |
| AC-2 | Equal metric values with different events are marked changed. | Two event streams with equal scores: "changed". | Marked identical from the scores: the test fails. |
| AC-3 | An invalid level is unavailable, not a measured zero. | Rejected setting: "unavailable". | Shown as zero change: the test fails. |
| AC-4 | A no-note preview is silent, distinct from soft notes. | A level rendering no notes: "silent". | Shown as low velocity: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Artifact (preview labels) and observable (identity classes) differ from 05a; CX007-0144 moves here from DRAFT-06.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX007-0098 | xw-codex.tsv | docs/lab/paper/exp/posthoc_x3_levels.py:1-112 (anchors 58-80) | Codex experiment reader / codex-wave-007 |
| CX008-0007 | xw-codex.tsv | docs/lab/cycles/c01_lead_pop_bands/report.json:1-1615 (anchors 610-628,1384-1402,1456-1474,1598-1613) | Codex background reader / codex-wave-008 |
| CX008-0024 | xw-codex.tsv | docs/lab/cycles/c04_sequence_stepwise/report.json:1-1105 (anchors 1-1105 (candidate ids 012-017,030-031,038-039)) | Codex background reader / codex-wave-008 |
| CX008-0046 | xw-codex.tsv | docs/lab/cycles/c08_drums_syncopation_band/report.json:1-902 (anchors 1-902) | Codex background reader / codex-wave-008 |
| CX007-0144 | xw-codex.tsv | docs/lab/paper/exp/x3_run.py:1-130 (anchors 94-115,117-123) | Codex experiment reader / codex-wave-007 |

## DRAFT-06a: Metric value unknown with reason, never zero

Split from: DRAFT-06. Rows: 5 crosswalk rows plus 0 reconcile rows.

**Musician action.** When a metric cannot be measured on a piece, see unknown with the reason and the eligible event count.

**Preconditions.** A piece lacking the material a metric needs.

**Artifact.** Per-piece metric values with status, reason and denominator.

**Scope.** Unknown and insufficient states on every per-piece metric display. Out of scope: comparisons (06b).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | No lead gives phrase_development unknown. | P005 MGL piece with no lead: unknown, reason "no lead". | Value 0: the test fails. |
| AC-2 | An empty or pitch-class-flat score gives undefined tonal evidence. | Empty score: key undefined. | A C major pass: the test fails. |
| AC-3 | Missing optional data gives unknown overlap. | Reference absent: overlap unknown. | Overlap 0: the test fails. |
| AC-4 | [11.7.69 case 06] A genuine measured zero stays 0, distinct from unknown. | Strictly stepwise melody: leap rate 0, status measured; a piece with no lead: unknown. | Both shown as unknown, or both as 0: the test fails. |

**Amendment target.** None: new item. Anchor: MG-667 (pass, registry report unknown never zero).

**Merge rationale.** Same artifact (per-piece metric value) and observable (unknown with reason).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| R-B-0035 | xw-eng.tsv | docs/lab/engineering/research/round2-backlog.json:389-410 | eng-register-b |
| CX015-0122 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e04.md:1-123 (anchors 18-26 development and planted calibration; 33-51 recall refusal sensitivity; 65-77 missing sources, addendum; 82-85,122-123 untested full matrix; 108-115 optional zero score) | Codex engineering reader / codex-wave-015 |
| CX008-0170 | xw-codex.tsv | docs/lab/paper/evidence/literature/C06.json:1841-2340 (anchors 1842-1846,1894-1899,1916-1922,2036-2038,2208-2212,2244-2248,2272-2279,2303) | experiment_reader / codex-wave-008 |
| CX014-0255 | xw-codex-013-014.tsv | docs/lab/paper/evidence/literature/C06.json:2036-2310 (anchors 2036?2038 criteria evolve; 2209?2212 in-loop judge and human ratings; 2245?2248 deterministic verifier defect; 2270?2279 abstract-only MIDI rerank; 2303 gameable metrics and late code pin) | experiment_reader / codex-wave-014 |
| CX005-0003 | xw-codex.tsv | docs/lab/paper/v2/rp031-report-v2.md:1-130,131-260,261-386 (anchors 4,110-121,141-163,229,362-380) | Codex background reader / codex-wave-005 |

## DRAFT-06b: Comparison verdict undefined, never a tie

Split from: DRAFT-06. Rows: 7 crosswalk rows plus 1 reconcile rows.

**Musician action.** When comparing takes or arms, see undefined with its reason and the effective sample count, never a measured tie.

**Preconditions.** A comparison with missing, all-tied or empty arms, or an edit that removes applicability.

**Artifact.** Comparison verdicts with status, reason and effective n.

**Scope.** Undefined and insufficient states in comparisons and before/after edits. Out of scope: per-piece metrics (06a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | All-tied input gives undefined tau-b with reason. | All pairs tied: undefined, reason all-tied. | tau-b 0: the test fails. |
| AC-2 | Both arms with zero accepted songs give undefined. | Two empty arms: undefined. | Verdict "tie": the test fails. |
| AC-3 | Ten tied pairs versus two changed pairs show the effective n. | Effective n 2 shown. | n 12 shown: the test fails. |
| AC-4 | An absent requested lead is reported missing. | Arm missing its lead: "missing". | Counted as an improvement: the test fails. |
| AC-5 | [11.7.69 case 06] A fully missing pair is excluded and listed missing, distinct from a pair of two zeros (a tie) and from an unavailable metric. | Three pairs: (0, 0) tie counted; (value, unavailable) undefined with reason; one pair absent: listed missing, n excludes it. | The missing pair counted as a tie or the unavailable value as 0: the test fails. |

**Amendment target.** None: new item. Related pending: MG-1136 (research summary only).

**Merge rationale.** Same artifact (comparison verdict) and observable.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| codex-wave-009:101 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S118.json:1-21 | Codex engineering reader |
| codex-wave-010:44 | xw-codex-009-010.tsv | docs/lab/research-review-audit/lanes/t1-t2-analysis-plan-deviation-001.md:1-135 | Codex background reader |
| codex-wave-009:491 | xw-codex-009-010.tsv | docs/lab/paper/evidence/literature/C13.json:1811-2260 | experiment_reader |
| CX003-0003 | xw-codex.tsv | docs/lab/paper/v2/decision-rules.md:1-130 (anchors 65) | Codex reader / codex-wave-003 |
| CX007-0141 | xw-codex.tsv | docs/lab/paper/exp/stats.py:1-133 (anchors 16-53,77-114) | Codex experiment reader / codex-wave-007 |
| CX015-0133 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e17.md:1-129 (anchors 22-43 dev all-zero differences/undefined interval; 49-60 note identity and separation scope; 72-80 boundaries, transition_counts not emitted; 114-119 local parity) | Codex engineering reader / codex-wave-015 |
| CX008-0096 | xw-codex.tsv | docs/lab/research-review-audit/after-t6/rp213-deviation-003.md:1-13 (anchors 5-9) | Codex background reader / codex-wave-008 |
| RC-0120 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S118.json | cites codex-wave-009:101 |

## DRAFT-06c: Request usage unknown when not reported

Split from: DRAFT-06. Rows: 1 crosswalk rows plus 0 reconcile rows.

**Musician action.** A request whose response carried no usage block is recorded as usage unknown.

**Preconditions.** A provider response without a usage block (mock transport).

**Artifact.** The usage record in the request log and budget view.

**Scope.** Unknown usage state. Out of scope: budget policy.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | No usage block gives usage unknown. | Mock response without usage: record unknown. | Record 0 tokens: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Distinct artifact (usage record).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| codex-wave-010:56 | xw-codex-009-010.tsv | docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-002.md:1-127 | Codex background reader |

## DRAFT-07a: Similarity alert shows matched passages, reference set and threshold

Split from: DRAFT-07. Rows: 7 crosswalk rows plus 2 reconcile rows.

**Musician action.** When a similarity alert fires, see both passages, the matched feature, the reference set with its coverage, the threshold and the detecting stage.

**Preconditions.** A song checked against a reference set.

**Artifact.** The similarity alert record (studio, originality_screen.json).

**Scope.** Alert contents. Out of scope: reprise marks (07b), local detection (07c), common-idiom labels (07d), calibration.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A planted 9-interval copy names the reference, both bar ranges and the feature. | Planted copy: reference, bars and "melody, transposed" named. | An alert with only a score: the test fails. |
| AC-2 | An empty reference set prints "no reference". | No references: "no reference". | "original": the test fails. |
| AC-3 | The alert names the stage and representation that supplied the evidence. | Alert lists detector stage and representation. | An alert without them: the test fails. |

**Amendment target.** None: new item. Anchors: MG-746 (pass), MG-085 (pass).

**Merge rationale.** Same artifact (alert record) and observable (its contents).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| R-B-0005 | xw-eng.tsv | docs/lab/engineering/research/register/sources/S046.json:13-17 | eng-register-b |
| CX007-0094 | xw-codex.tsv | docs/lab/paper/evidence/literature/candidates/scout-contra/C19.json:1-60 (anchors 15-28,44-57) | Codex experiment reader / codex-wave-007 |
| CX012-0248 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/screening-C19.csv:1-61 (anchors 22-30,34-47,51-61) | experiment_reader / codex-wave-012 |
| CX014-0218 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave2/law.md:1-266 (anchors 51-88,98-118,140-152,162-198) | Codex background reader / codex-wave-014 |
| CX013-0272 | xw-codex-013-014.tsv | docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule-v2.md:1-197 (anchors 25-51,55-96,127-156,167-189) | Codex background reader / codex-wave-013 |
| CX007-0033 | xw-codex.tsv | docs/lab/engineering/autocreator.md:2521-2961 (anchors 2523-2589,2837-2865) | Codex engineering reader / codex-wave-007 |
| CX012-0046 | xw-codex-011-012.tsv | docs/lab/research-review-audit/r14-audit-rules.md:1-650 (anchors 35-60,139-175,177-273,275-305,345-371,373-395,546-565,597-635) | Codex background reader / codex-wave-012 |
| RC-0046 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S046.json | cites R-B-0005 |
| RC-0047 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S046.json | cites R-B-0005 |

## DRAFT-07b: Mark an intended reprise

Split from: DRAFT-07. Rows: 4 crosswalk rows plus 1 reconcile rows.

**Musician action.** Mark a flagged pair as an intended reprise so it is not flagged again, while claimed reprises are still checked against the notes.

**Preconditions.** A flagged pair in a song or album.

**Artifact.** Reprise marks stored in the project and the alert re-run result.

**Scope.** Musician reprise marks and their effect on re-runs. Out of scope: alert contents (07a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A marked pair is no longer flagged; an unmarked copy elsewhere still is. | Mark pair A, re-run: A clear, planted copy B flagged. | B cleared too: the test fails. |
| AC-2 | A claimed reprise with displaced notes is reported against the notes. | Mark bars 17-20, actual return at 21-24: reported. | Accepted from the mark: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Different action (marking) and artifact (stored marks).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| codex-wave-010:239 | xw-codex-009-010.tsv | docs/lab/paper/evidence/literature/C18.json:1046-1460 | experiment_reader |
| codex-wave-010:200 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S1105.json:1-26 | Codex engineering reader |
| CX011-0603 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/candidates/scout-music/C18-R4.json:1-54 (anchors 15-18,41-46) | experiment_reader / codex-wave-011 |
| CX015-0534 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C18.json:1061-1410 (anchors 1077?1082;1105?1108;1121;1153?1158;1185;1365?1368;1388) | experiment_reader / codex-wave-015 |
| RC-0651 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S1105.json | cites codex-wave-010:200 |

## DRAFT-07c: Local and transformed copies detected under the global threshold

Split from: DRAFT-07. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** A short distinctive motif shared inside otherwise different songs, or a tempo-changed copy, is reported with its matched run.

**Preconditions.** Two long songs sharing a short motif, or a nonadjacent copy with changed tempo.

**Artifact.** Local-match entries with maximum run and positions.

**Scope.** Local-window detection beside the global score. Out of scope: global thresholds.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A shared 2-bar motif is reported with its run. | Global similarity under threshold, shared motif: local entry with run length. | No entry: the test fails. |
| AC-2 | A tempo-changed nonadjacent copy is detected. | Copy at 0.8x tempo two songs apart: detected. | Not detected: the test fails. |
| AC-3 | [11.7.69 case 07] Eight disjoint eight-note matches and one contiguous 64-note match are reported differently. | Both fixtures match 64 notes: the contiguous one reports maximum run 64; the disjoint one reports maximum run 8 in 8 places, total 64. | Both reported only as "64 matched notes" or with the same score: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Different observable (detection of local copies).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX008-0196 | xw-codex.tsv | docs/lab/engineering/research/register/sources/S046.json:1-24 (anchors 11-18) | Codex engineering reader / codex-wave-008 |
| CX015-0535 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C18.json:1411-1680 (anchors 1464?1466;1491;1534?1535;1589;1653?1655;1670?1672) | experiment_reader / codex-wave-015 |

## DRAFT-07d: Common idioms labelled common, apart from near-copies

Split from: DRAFT-07. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** A common genre pattern is labelled common with its source, separately from a near-copy.

**Preconditions.** Genre-idiom negative controls and contrasting distinctive motifs.

**Artifact.** Alert classification (common pattern / near-copy).

**Scope.** Common-pattern labelling with source. Out of scope: legal claims.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A genre idiom is labelled common. | Twelve-bar blues bass: "common pattern" with source. | A near-copy alert: the test fails. |
| AC-2 | A real near-copy is not hidden as common. | Planted copy of a distinctive motif: near-copy. | Labelled common: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Different observable (classification).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX012-0047 | xw-codex-011-012.tsv | docs/lab/research-review-audit/r14-audit-rules-redteam.md:1-284 (anchors 34-65,88-155,157-202,208-236,240-284) | Codex background reader / codex-wave-012 |
| CX012-0247 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/screening-C18.csv:1-42 (anchors 2-15,18-35,36-42) | experiment_reader / codex-wave-012 |

## DRAFT-08a: Output or tool limit keeps the last verified draft

Split from: DRAFT-08. Rows: 4 crosswalk rows plus 0 reconcile rows.

**Musician action.** When generation stops at an output or tool-step limit, reopen to the last verified playable draft with the stop reason.

**Preconditions.** A generation stopped by an output or tool-step limit (mock transport).

**Artifact.** The draft checkpoint and stop reason in the session.

**Scope.** Checkpoint and stop reason for limit stops. Out of scope: continuation policy (MG-1128).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | An output-limit stop leaves the last verified draft openable with its reason. | Mock plan stopped at the output limit: draft opens, reason "output limit". | No draft: the test fails. |
| AC-2 | A tool-step limit after two applied edits keeps both and lists the unfinished step. | Two edits then the limit: both present, step 3 listed. | Edits lost: the test fails. |

**Amendment target.** CX015-0174: amend MG-1128 (pending). Other rows: new item.

**Merge rationale.** Same precondition (limit stop) and artifact (draft checkpoint).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX007-0087 | xw-codex.tsv | docs/lab/paper/evidence/literature/candidates/scout-contra/C12.json:1-31 (anchors 15-28) | Codex experiment reader / codex-wave-007 |
| CX015-0174 | xw-codex-015.tsv | docs/lab/engineering/rounds/round6/x38/run-plan.md:1-174 (anchors 19-50 historical harness and two distinct fallback policies; 68-103 fullsong windows, production stages; 131-137 and 152-174 direct and tool results) | Codex engineering reader / codex-wave-015 |
| CX015-0258 | xw-codex-015.tsv | docs/lab/paper/archive/review-wave2/citation-health.json:22177-23659 (anchors 22301,22373,22525,22549,22701,22779,22855,23255,23331) | Codex background reader / codex-wave-015 |
| CX007-0199 | xw-codex.tsv | docs/lab/paper/assertionoutline.md:1-78 (anchors 7,15-22,32-45,50-59,68-76) | Codex background reader / codex-wave-007 |

## DRAFT-08b: Per-stage completion statuses

Split from: DRAFT-08. Rows: 3 crosswalk rows plus 0 reconcile rows.

**Musician action.** See which stage completed (plan, render, export), so a valid plan behind a failed song is recoverable.

**Preconditions.** A run that failed at some stage.

**Artifact.** The per-stage status record.

**Scope.** Distinct statuses per stage; recoverable plan offered. Out of scope: limit stops (08a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Zero exit without MIDI is not success. | Exit 0, no MIDI: "render failed". | Status success: the test fails. |
| AC-2 | A valid plan with a failed render is offered for offline realisation. | Plan valid, render failed: plan offered. | Plan not offered: the test fails. |
| AC-3 | [11.7.69 case 08] A failure after a valid draft is saved but before export keeps the saved draft and reports export failed. | Draft saved (hash H) then export fails on a planted write error: reopen shows draft H as saved and stage export failed. | Song marked failed with the draft hidden, or export marked done: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Artifact (stage status) differs from 08a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX008-0169 | xw-codex.tsv | docs/lab/research-review-audit/agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md:1-500 (anchors 9-12,84-104,141-167,260-295,369-398,420-436,466-480) | Codex background reader / codex-wave-008 |
| CX007-0226 | xw-codex.tsv | docs/lab/research-review-audit/rc1-supplement-block-checks.md:1-492 (anchors 77-92,113-119,434-465,478-492) | Codex background reader / codex-wave-007 |
| CX015-0385 | xw-codex-015.tsv | docs/lab/research-review-audit/steer13/s1-rc1-evidence.md:1-119 (anchors 40-54,61-75) | Codex background reader / codex-wave-015 |

## DRAFT-08c: Interrupted archive write keeps the last export

Split from: DRAFT-08. Rows: 1 crosswalk rows plus 0 reconcile rows.

**Musician action.** An interrupted archive write leaves the previous verified export intact and reports the failure.

**Preconditions.** An archive write interrupted mid-copy.

**Artifact.** Export files and write status.

**Scope.** Atomic export write. Out of scope: generation.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | An interrupted write keeps the last verified export. | Kill mid-copy: previous export hash unchanged, failure reported. | A truncated export: the test fails. |

**Amendment target.** None: new item.

**Merge rationale.** Distinct precondition (write failure).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX014-0197 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/systems.md:1-209 (anchors 17-54,58-82,84-107,109-145,201-209) | Codex background reader / codex-wave-014 |

## DRAFT-08d: Restart recognises incomplete and completed takes

Split from: DRAFT-08. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** After restart, a take whose output is missing shows incomplete, a completed take is recognised, and nothing is resent.

**Preconditions.** A session reopened after a crash.

**Artifact.** Take history status after reopen.

**Scope.** Restart reconciliation of take records. Out of scope: automatic resend (never allowed).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A result row with its output file absent is incomplete. | Row present, file deleted: incomplete. | Completed: the test fails. |
| AC-2 | Reopening never resends an uncertain request. | Mock transport: zero sends on reopen. | Any send fails the test. |

**Amendment target.** None: new item. Anchors: MG-341, MG-559 (pass, no auto-resend).

**Merge rationale.** Distinct precondition (restart).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX004-0004 | xw-codex.tsv | docs/lab/paper/v2/rc1-operational-rules.md:1-26 (anchors 8) | Codex reader / codex-wave-004 |
| CX015-0499 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C12.json:1181-1725 (anchors 1217?1221;1393?1419;1542?1544;1555?1557;1572?1575;1582;1628?1642;1651;1713?1718) | experiment_reader / codex-wave-015 |

## DRAFT-09a: Take lineage kind: replay, re-render, fresh draw, selection

Split from: DRAFT-09. Rows: 7 crosswalk rows plus 0 reconcile rows.

**Musician action.** Tell whether a repeated take replays the plan, re-renders it with another seed, is a fresh model draw, or a best-of-N selection.

**Preconditions.** Several takes from one brief.

**Artifact.** Take history with lineage kind, plan hash, engine seed and trial label.

**Scope.** Record and filter lineage kinds. Out of scope: drift checks (09b).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | Same plan and seed on the same build: byte-identical MIDI, labelled replay. | Replay: identical, "replay". | Labelled fresh draw: the test fails. |
| AC-2 | A different engine seed is labelled re-render with the seed change. | Seed 1 to 2: "re-render". | Labelled replay: the test fails. |
| AC-3 | An identical prompt under two trial labels gives two fresh draws. | Two trials: two "fresh draw". | Labelled replay: the test fails. |
| AC-4 | [11.7.69 case 09] A captured plan replayed and then re-rendered with a new engine seed keeps the plan hash and is labelled re-render, with no provider send. | Captured plan P: replay seed 1 byte-identical ("replay"); seed 2: "re-render", plan hash P, 0 sends on the mock transport. | Seed 2 take labelled fresh draw, or a send counted: the test fails. |

**Amendment target.** None: new item. Anchors: MG-670 (pass), MG-892 (pass).

**Merge rationale.** Same artifact (lineage label) and observable.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX005-0009 | xw-codex.tsv | docs/lab/paper/v2/rc1-limitations-draft-check.md:1-83 (anchors 35-59,68-83) | Codex background reader / codex-wave-005 |
| CX007-0193 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:2536-2799 (anchors 2601-2605,2622-2628,2649,2675-2682,2690-2693,2719-2723,2740-2752,2769-2789) | experiment_reader / codex-wave-007 |
| CX007-0227 | xw-codex.tsv | docs/lab/research-review-audit/rc1-supplement-spend-plan.md:1-218 (anchors 72-90,92-119,126-151,153-169,210-218) | Codex background reader / codex-wave-007 |
| CX015-0388 | xw-codex-015.tsv | docs/lab/research-review-audit/steer13/s5-methods-validity.md:1-138 (anchors 13-19,37-50,61-76,91-103) | Codex background reader / codex-wave-015 |
| CX015-0358 | xw-codex-015.tsv | docs/lab/research-review-audit/agents-1210b/b95/rr-plan.md:1-149 (anchors 38-42,54-63,76-82,118-124) | Codex background reader / codex-wave-015 |
| CX015-0551 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C20.json:2751-2943 (anchors 2794-2809;2819-25;2855-56;2909-37) | experiment_reader / codex-wave-015 |
| CX008-0038 | xw-codex.tsv | docs/lab/paper/evidence/literature/C03.json:2061-2500 (anchors 2094,2132-2137,2205-2208,2235-2238,2270-2271,2315-2321,2419,2437,2487-2497) | experiment_reader / codex-wave-008 |

## DRAFT-09b: Re-render drift against the saved version

Split from: DRAFT-09. Rows: 2 crosswalk rows plus 0 reconcile rows.

**Musician action.** Re-rendering a saved song reports any difference from the saved notes and keeps them unless accepted.

**Preconditions.** A song saved before an engine or build change.

**Artifact.** A drift notice with the first differing event.

**Scope.** Re-render compared with saved notes. Out of scope: lineage labels (09a).

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | An engine change gives "re-render differs" with the first event, saved notes kept. | Saved before a cadence change: notice shown, saved notes kept. | Silent overwrite: the test fails. |
| AC-2 | An identical re-render gives no notice. | Same build: no notice. | A spurious notice fails the test. |

**Amendment target.** None: new item.

**Merge rationale.** Different precondition (saved song, changed build).

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| RR13-0008 | xw-eng.tsv | docs/lab/engineering/rounds/round7/equivalence/e58.md:3-5;20;51 | rr-13 |
| CX015-0544 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C20.json:391-778 (anchors 453?457;600?602;625?629;691?695;712) | experiment_reader / codex-wave-015 |

## DRAFT-10a: Chord fit split at chord boundaries by sounding duration

Split from: DRAFT-10. Rows: 4 crosswalk rows plus 0 reconcile rows.

**Musician action.** A held or tied note is judged against every chord it sounds over, weighted by duration.

**Preconditions.** A melody note sustained across a chord change.

**Artifact.** Chord-fit details per note segment.

**Scope.** Sustained notes split at chord boundaries. Out of scope: frozen MG-623 values.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A held E across C to G is split and each half scored against its chord. | Held E: two segments, judged against C and G. | One onset-only score: the test fails. |
| AC-2 | Count-based and duration-based fit are both reported. | Long suspension against many short chord tones: both values. | Only the count: the test fails. |

**Amendment target.** None: new item. Anchor: MG-623 (pass, onset-based).

**Merge rationale.** Same artifact (per-segment fit) and observable.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX013-0050 | xw-codex-013-014.tsv | docs/lab/engineering/rounds/round6/metric-cards/song.melody_chord_tone_time.md:1-48 (anchors 11-16;22-26;32-40;46-48) | Codex engineering reader / codex-wave-013 |
| CX002-0028 | xw-codex.tsv | docs/lab/research-review-audit/rev12-construct-checks.md:1-482 (anchors 429) | Codex reader / codex-wave-002 |
| CX007-0146 | xw-codex.tsv | docs/lab/songs/fit.py:1-60 (anchors 18-31,41-55) | Codex experiment reader / codex-wave-007 |
| CX015-0214 | xw-codex-015.tsv | docs/lab/engineering/rounds/round6/style-bands.md:1-82 (anchors 16-44,59-82) | Codex engineering reader / codex-wave-015 |

## DRAFT-10b: Non-chord tones classified by position and resolution

Split from: DRAFT-10. Rows: 4 crosswalk rows plus 0 reconcile rows.

**Musician action.** Passing, neighbour and suspended notes are classified with the reason, not flagged as wrong.

**Preconditions.** A melody or bass with non-chord tones.

**Artifact.** Per-note classification with the chord judged against.

**Scope.** Classification by metric position and resolution. Out of scope: style rules beyond documented ones.

**Acceptance rows.**

| AC | check | passing fixture | failing fixture (test must reject) |
|---|---|---|---|
| AC-1 | A resolving suspension is advisory; an unresolved wrong pitch is flagged. | Resolving suspension: advisory; wrong pitch: flagged. | Both flagged: the test fails. |
| AC-2 | Walking-bass passing tones are classified. | Walking versus root-fifth bass over the same harmony: passing tones classified. | Counted as failures: the test fails. |
| AC-3 | [11.7.69 case 10] A suspension sustained across the chord boundary and resolving after it is classified as a suspension on the first chord and fits the second. | C held from a C major bar into a G major bar (a fourth over G) and resolving down to B inside the G bar: the C-chord segment fits; the G-chord segment is "suspension, resolves to B"; no clash flag. | The split segment flagged as a clash, or the resolution missed because only the onset is checked: the test fails. |

**Amendment target.** None: new item. Related pending: MG-1054 (R8F13-AC06 key-level chromaticism).

**Merge rationale.** Different observable (classification) from 10a. Case 10 (11.7.69) needs the duration split of 10a and the classification of 10b together; it is kept in 10b and depends on 10a.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| codex-wave-009:498 | xw-codex-009-010.tsv | docs/lab/paper/evidence/literature/C15.json:1-165 | experiment_reader |
| CX007-0206 | xw-codex.tsv | docs/lab/paper/assertionoutline.md:781-919 (anchors 781-804,807-826,833-855,860-877,881-917) | Codex background reader / codex-wave-007 |
| CX008-0010 | xw-codex.tsv | docs/lab/cycles/c02_bass_common_practice/brief.json:1-15 (anchors 5-14) | Codex background reader / codex-wave-008 |
| CX015-0259 | xw-codex-015.tsv | docs/lab/paper/archive/review-wave2/citation-health.json:23660-24678 (anchors 23684,23834,23910,24087,24577,24625,24649) | Codex background reader / codex-wave-015 |

