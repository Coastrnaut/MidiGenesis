# Cluster drafts 001 (E4 prep)

Ten MG feature drafts, labelled DRAFT-01..10, with no ids allocated and no ledger edits. Each cluster gathers b rows that share the same musician action and the same observable acceptance, compared by meaning. Rows come from reader-receipts/claude-ledger-crosswalk-eng.tsv, claude-ledger-crosswalk-codex*.tsv and claude-reconcile-001.tsv. Ledger scope and acceptance were read from origin/main .autonomy/ledger.json, with R8Fnn-ACnn text from docs/lab/engineering/backlog.md Part B. Each acceptance row is meant to be testable offline on development or synthetic fixtures, with no provider contact and no holdout. The row-to-draft map is in drafts-001-index.tsv.

Selection: candidate themes were found by searching all 3,037 b rows by subject. Membership was then checked by reading each row, and the ten largest checked clusters are drafted here. A row belongs to exactly one draft. Reconcile rows (RC-) are listed under the draft of the crosswalk row they cite.

## DRAFT-01: Track-attributed seam review

Rows: 27 crosswalk rows plus 0 reconcile rows.

**Musician action.** At a section boundary, a musician sees which track caused each seam measurement, including changes in velocity only, and can solo or mute that track to hear the join.

**Scope.** Per-boundary seam rows (pitch jump, density step, velocity step, cadence) gain the source track and role of each measured event; velocity-only transitions are reported as their own kind; the studio and CLI show these rows with track/bar ranges for audition (solo/mute of the named track). Out of scope: changing the seam metrics or the E17 frozen definitions, automatic repair, listening claims.

**Acceptance.**

- AC-1: On a fixture with a drum fill that keeps pitches unchanged and a pitched riser on another track, each seam row names the track and role that produced its pitch-jump and density-step events; the riser track is named for the pitch jump, the drum track for the density step.
- AC-2: A boundary whose only change is velocity is listed as a velocity-only transition with its track, not as "no change".
- AC-3: For each seam row the output gives the bar/beat range and track id needed to solo or mute that track; a scripted solo/mute of the named track over that range changes the measured row while muting an unnamed track does not.
- AC-4: The 24 e17-transition-variants plans (README.md:14-20 material) produce rows whose named transition track matches the plan's declared transition track.
- AC-5: Existing seam values for every boundary are byte-identical to `studio lab seam-table` (MG-921) output; only the attribution fields are added.

**Amendment target.** None: new item. Nearest: MG-921 (pass, per-boundary seam rows without track attribution), MG-756 (pass, seam metrics frozen before E17). Passed MGs are not reopened.

**Merge rationale.** Every row asks for the same thing: name the track behind a measured seam so the musician can hear and fix that join. CX007-0105..0128 are Codex test material for CX007-0103 itself; CX015-0185 and CX013-0044 ask for the same per-track/per-role attribution of seam flags and density steps.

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

## DRAFT-02: Brief read-back with field sources before generation

Rows: 31 crosswalk rows plus 0 reconcile rows.

**Musician action.** After typing a brief, the musician sees each value the system will use (tempo with beat unit, key and mode, metre, length, sections, genre/preset) marked as stated, inferred or default, and can correct any of them before notes are generated.

**Scope.** A read-back step on the offline and AI routes (studio, CLI `--json`, MCP) listing every brief field with its value, source (explicit text span, inferred, preset default, fallback), the original phrase, and unresolved or unmatched terms; the musician edits a value and generation uses the edited value. Out of scope: new parsing grammar beyond reporting what the parser does, post-generation adherence checking (DRAFT-03), provider calls.

**Acceptance.**

- AC-1: Brief "a lazy ninety beats a minute groove in D minor": read-back shows tempo 90 from the text span, key D minor explicit; metre, length and sections are shown as preset defaults with the preset named.
- AC-2: Brief "bare G" with no mode: tonic G is shown as explicit and mode as default or unknown; it is never shown as an explicit G major request.
- AC-3: An unmatched genre ("slow reggaeton love song" on a build without that preset) is listed as unmatched with the fallback preset named; no silent substitution.
- AC-4: Tempo carries its beat unit: "72 dotted quarters" reads back as 72 with dotted-quarter unit and renders three bars with the same elapsed time as 108 quarters.
- AC-5: Editing one field in the read-back (key D minor -> E minor) changes that field in the plan and nothing else; the other fields keep their sources.
- AC-6: Two meaning-equivalent phrasings (deterministic paraphrase fixtures) give the same values and sources.
- AC-7: The read-back is produced with no provider contact (offline fixture, zero sends).

**Amendment target.** None: new item. Related pending: MG-1054 (R8F13-AC02 labels default/inferred tempo and AC05 handles ambiguous requests, both after generation in findings); MG-799 and MG-817 are research runs. Anchors: MG-886 (pass, prose tempo parsing), MG-716 (pass, paraphrase robustness).

**Merge rationale.** All rows ask that the musician see what the brief was read as, and where each value came from, before generating, so a parser default is never mistaken for an explicit request. RR13-0001 is the Claude row many Codex rows cite as their duplicate.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| RR05-0021 | xw-eng.tsv | docs/lab/engineering/rounds/round3/research/human-ai-guidelines.md:50 | rr-05 |
| RR07-0015 | xw-eng.tsv | docs/lab/engineering/rounds/round5/research/prompt-aliases.md:22-25;136 | rr-07 |
| RR12-0010 | xw-eng.tsv | docs/lab/engineering/rounds/round6/round6-plan.md:535 | rr-12 |
| RR13-0001 | xw-eng.tsv | docs/lab/engineering/rounds/round7/equivalence/e42.md:19-21;38-43 | rr-13 |
| codex-wave-009:17 | xw-codex-009-010.tsv | docs/lab/prompt-kit/03-s0-song-spec.md:1-76 | Codex background reader |
| CX011-0001 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:1-120 (anchors 4,11-14,18-33,38-42) | Codex background reader / codex-wave-011 |
| CX011-0015 | xw-codex-011-012.tsv | docs/lab/paper/experiments.md:1-1022 (anchors 175-186,303-343,377-425) | Codex background reader / codex-wave-011 |
| CX011-0589 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/review-round5-C01.json:1-374 (anchors 53,65,77,89,101,113-149,160,196,231-264,286,307-312,325-352) | experiment_reader / codex-wave-011 |
| CX012-0014 | xw-codex-011-012.tsv | docs/lab/paper/manuscript.md:791-1040 (anchors 842?855, 889?913, 942, 975?1017) | Codex background reader / codex-wave-012 |
| CX012-0230 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/screening-C01.csv:1-80 (anchors 15-21,26-40,50-59,63-80) | experiment_reader / codex-wave-012 |
| CX012-0250 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/review-round15-stats.json:1-176 (anchors 44-55,97-106,111-140,154-158) | experiment_reader / codex-wave-012 |
| CX012-0252 | xw-codex-011-012.tsv | docs/lab/paper/exp/x8-results.json:1-2951 (anchors 2-25,28-79,104-155,185-192,194-301,303-1648,1943-2024,2238-2721,2934-2949) | Codex experiment reader / codex-wave-012 |
| CX012-0256 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:551-975 (anchors 560-578,648-670,716-733,793-810,843-863,910-929,948-954) | experiment_reader / codex-wave-012 |
| CX012-0258 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:1341-1700 (anchors 1401-1404,1437-1440,1509-1512,1545-1548,1582-1585,1666-1671,1688-1692) | experiment_reader / codex-wave-012 |
| CX014-0186 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/decisions.py:1-67 (anchors 3-11,19-32,34-45,54-67) | Codex background reader / codex-wave-014 |
| CX014-0226 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave2/fact-audit-C.json:1-1391 (anchors 319-395,484-539,550-637,682-714,792-836,880-935,979-1023,1056) | Codex background reader / codex-wave-014 |
| CX015-0403 | xw-codex-015.tsv | docs/lab/research-review-audit/rev16-finish-log.md:1-107 (anchors 23-29,80-88) | Codex background reader / codex-wave-015 |
| CX002-0035 | xw-codex.tsv | docs/lab/paper/assertionoutline.md:1-16;40-44 (remaining ranges open) (anchors 7) | Codex reader / codex-wave-002 |
| CX007-0014 | xw-codex.tsv | docs/lab/engineering/autocreator.md:903-1282 (anchors 956,962,978,984,998,1014) | Codex engineering reader / codex-wave-007 |
| CX007-0069 | xw-codex.tsv | docs/lab/engineering/backlog.md:1647-1864 (anchors 1651-1656,1691-1710,1753-1766,1773) | Codex engineering reader / codex-wave-007 |
| CX007-0101 | xw-codex.tsv | docs/lab/paper/exp/posthoc_genre.py:1-111 (anchors 58-79,82-103) | Codex experiment reader / codex-wave-007 |
| CX007-0138 | xw-codex.tsv | docs/lab/paper/exp/briefs.py:1-44 (anchors 19-37) | Codex experiment reader / codex-wave-007 |
| CX007-0139 | xw-codex.tsv | docs/lab/paper/exp/briefs.json:1-247 (anchors 7-24,127-134,147-174,197-204) | Codex experiment reader / codex-wave-007 |
| CX007-0142 | xw-codex.tsv | docs/lab/paper/exp/x12_run.py:1-97 (anchors 37-58,61-89) | Codex experiment reader / codex-wave-007 |
| CX007-0165 | xw-codex.tsv | docs/lab/paper/exp/x8-results.json:1-302,303-1648,1649-2721,2722-2826,2827-2951 (anchors 2-25,28-79,104-155,185-192,194-301,303-1648,1943-2024,2238-2721,2934-2949) | Codex experiment reader / codex-wave-007 |
| CX007-0189 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:876-1130 (anchors 911-919,927-929,948-954,986-993,1020-1025,1063-1069,1105-1109) | experiment_reader / codex-wave-007 |
| CX007-0190 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:1131-1670 (anchors 1171-1177,1195,1251-1255,1337-1339,1401-1405,1437-1440,1545-1548,1582-1585,1667-1670) | experiment_reader / codex-wave-007 |
| CX007-0228 | xw-codex.tsv | docs/lab/paper/exp/briefs.json:1-247 (anchors 6-25,76-95,126-135,166-175,196-205,226-245) | Codex background reader / codex-wave-007 |
| CX007-0229 | xw-codex.tsv | docs/lab/paper/exp/briefs.py:1-44 (anchors 18-38) | Codex background reader / codex-wave-007 |
| CX007-0231 | xw-codex.tsv | docs/lab/paper/exp/posthoc_genre.py:1-111 (anchors 58-80,82-103) | Codex background reader / codex-wave-007 |
| CX007-0237 | xw-codex.tsv | docs/lab/paper/exp/x12_run.py:1-97 (anchors 37-69,72-91) | Codex background reader / codex-wave-007 |

## DRAFT-03: Requested-versus-realised map per plan construct

Rows: 19 crosswalk rows plus 2 reconcile rows.

**Musician action.** After a song is generated, the musician sees for each requested construct (key, metre, sections and lengths, energy ramp, tension, cadence, hook, instrument) whether it reached the notes, where, and why not when it did not.

**Scope.** A per-construct realisation map: requested value, encoded plan value, realised evidence from the notes with bar range and role, and a reason when unrealised (unsupported, no effect, overridden, fallback). Out of scope: brief read-back before generation (DRAFT-02), aesthetic judgement, repair.

**Acceptance.**

- AC-1: A plan with a validated ENERGY ramp that changes no notes reports the ramp as unrealised with reason "no effect" and the bar range, not as satisfied.
- AC-2: A brief "in D minor" with plan KEY F major gives a parse-stage finding; a plan KEY D minor whose notes estimate as F major gives a realisation-stage finding (two distinct findings).
- AC-3: A section planned 8 bars that realises 12 bars is listed with both lengths.
- AC-4: A requested hook that never appears in the notes is listed as unrealised with the sections searched.
- AC-5: Two accepted plans that differ only in a no-effect construct give byte-identical notes and the map names that construct as no-effect.
- AC-6: Each realised entry cites bars and roles from the notes, not plan headers; a plan header change alone never turns an entry realised.

**Amendment target.** Amendment to MG-1054 (pending; F13-a finding type, location format and actual-event checks; acceptance R8F13-AC01..AC06: key metadata trap, tempo/meter trap, role/register, form, ambiguous request, chromaticism). MG-1054 covers key, tempo/metre, role and form against actual notes; this amendment adds energy, tension, cadence and hook constructs and the per-construct reason when unrealised. Anchor: MG-637 (pass, each directive realised or warned as no-effect).

**Merge rationale.** Every row asks the same question about a finished song: did each thing I asked for reach the notes, and if not, why. Rows differ only in which construct they name.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| RR21-0007 | xw-eng.tsv | docs/lab/engineering/rounds/round7/round7-plan.md:317-319 | rr-21 |
| codex-wave-010:81 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S807.json:1-26 | Codex engineering reader |
| codex-wave-010:196 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S1101.json:1-27 | Codex engineering reader |
| CX011-0016 | xw-codex-011-012.tsv | docs/lab/paper/experiments.md:1-1022 (anchors 218-267,435-445,521-562,798-803,853-881) | Codex background reader / codex-wave-011 |
| CX011-0073 | xw-codex-011-012.tsv | docs/lab/engineering/research/round2-iteration-1.md:1-122 (anchors 15–37,39–64,66–109) | Codex engineering reader / codex-wave-011 |
| CX012-0062 | xw-codex-011-012.tsv | docs/lab/research-review-audit/rev02-fixes-C01.md:1-31 (anchors 6-9,14,27-31) | Codex background reader / codex-wave-012 |
| CX012-0257 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C01.json:976-1340 (anchors 986-993,1019-1026,1063-1069,1105-1111,1171-1177,1216-1223,1251-1257,1337-1339) | experiment_reader / codex-wave-012 |
| CX013-0294 | xw-codex-013-014.tsv | docs/lab/paper/archive/reread-audit/fixes-C17.md:1-31 (anchors 9-10,17-20,30) | Codex background reader / codex-wave-013 |
| CX014-0188 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/agents.json:1-409 (anchors 41-98,101-140,141-180,233-248,273-331,333-356,393-409) | Codex background reader / codex-wave-014 |
| CX015-0154 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e57.md:1-93 (anchors 11-22 planted corpus and hints; 41-47 exclusions; 55-60 parsed vs realised attributes; 67-79 random plans and proposed comparison; 85-93 shuffled controls) | Codex engineering reader / codex-wave-015 |
| CX015-0438 | xw-codex-015.tsv | docs/lab/paper/evidence-register.json:5509-5643 (anchors 5509-5562,5563-5616,5617-5643) | Codex background reader / codex-wave-015 |
| CX015-0451 | xw-codex-015.tsv | docs/lab/research-review-audit/rev04-x8-disclosure.md:1-321 (anchors 45-68,89-104,121-160,164-175,266-294) | Codex background reader / codex-wave-015 |
| CX015-0525 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C17.json:1-380 (anchors 4,49-54,186-193,218-223,315-321) | experiment_reader / codex-wave-015 |
| CX002-0001 | xw-codex.tsv | docs/lab/paper/argument-nodes/C01.md:1-45 (anchors 19) | Codex reader / codex-wave-002 |
| CX002-0021 | xw-codex.tsv | docs/lab/p1/RESULTS.md:1-185 (anchors 156) | Codex reader / codex-wave-002 |
| CX002-0033 | xw-codex.tsv | docs/lab/paper/exp/x8-results.md:1-135 (anchors 32) | Codex reader / codex-wave-002 |
| CX007-0025 | xw-codex.tsv | docs/lab/engineering/autocreator.md:1591-2160 (anchors 1726,1732,1744,1774,1782) | Codex engineering reader / codex-wave-007 |
| CX007-0059 | xw-codex.tsv | docs/lab/engineering/protocol/prompts/tuning.json:1-247 (anchors 8-88,112-152,168-240) | Codex engineering reader / codex-wave-007 |
| CX007-0243 | xw-codex.tsv | docs/lab/paper/exp/x8-results.json:1-2951 (anchors 2-80,104-192,194-302,303-1648,1649-2236,2237-2721,2722-2951) | Codex background reader / codex-wave-007 |
| RC-0529 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S807.json | cites codex-wave-010:81 |
| RC-0647 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S1101.json | cites codex-wave-010:196 |

## DRAFT-04: Located export and round-trip loss report

Rows: 17 crosswalk rows plus 0 reconcile rows.

**Musician action.** When a musician exports (SMF, MusicXML, DAW pack) or re-imports, every lost or changed event is listed with its track, bar and beat and the reason, separately from metadata-only changes.

**Scope.** Export and round-trip reports list each dropped, moved, shortened or merged event (track id, bar, beat, pitch, before/after) with a diagnostic id, the first divergent event and cumulative drift, and separate metadata/notation-only differences from sounding changes; a pre-export preview shows events at risk. Out of scope: new exporters, host-DAW automation (MG-1088/1090), lossless fixes themselves (MG-665).

**Acceptance.**

- AC-1: Export a song, move one note by one beat in a copy, compare: the report lists 1 lost and 1 added note at the right bar and track.
- AC-2: A same-pitch overlap and an unequal-duration unison exported to MusicXML: each affected event is listed with track and bar; a no-loss file reports an empty list.
- AC-3: A metadata-only change (writer name, track order) is reported as metadata-only with zero sounding changes.
- AC-4: A mid-song tempo change that shifts later events reports the first divergent event and the cumulative drift per bar.
- AC-5: An overrun measure or dangling tie is warned before export with its bar.
- AC-6: Every listed loss carries a diagnostic id that also appears in the export manifest.

**Amendment target.** None: new item. CX008-0057 alone is proposed as an amendment to MG-1088 (pending; DAW report schema 2, exact comparator); this draft covers product export/round trip outside the DAW host. Anchors: MG-648 (pass, package export fidelity report), MG-665 (pass, lossless decompile), MG-917 (pass, smf diff first event).

**Merge rationale.** All rows ask that a loss during export or re-import be located on the actual event and track, not reported as a count or a pass.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| P-E-0183 | xw-eng.tsv | docs/lab/eng-support/cli-scriptability.md:128,335,350 | eng-support-public |
| RR19-0030 | xw-eng.tsv | docs/lab/eng-support/tools/rp169_report.py:95-95,200-200 | rr-19 |
| RR21-0001 | xw-eng.tsv | docs/lab/engineering/rounds/round7/round7-plan.md:212-215 | rr-21 |
| CX011-0006 | xw-codex-011-012.tsv | docs/lab/paper/counterarguments.md:239-355 (anchors 268-294) | Codex background reader / codex-wave-011 |
| CX011-0607 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R3.json:1-28 (anchors 14-16) | experiment_reader / codex-wave-011 |
| CX011-0608 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/candidates/scout-repro/C08-R4.json:1-80 (anchors 15-18,41-44,67-70) | experiment_reader / codex-wave-011 |
| CX014-0183 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/answers-G5.md:1-60 (anchors 10-23,41-52) | Codex background reader / codex-wave-014 |
| CX014-0216 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave2/daw.md:1-282 (anchors 36-43,88-108,121-145,158-195) | Codex background reader / codex-wave-014 |
| CX014-0274 | xw-codex-013-014.tsv | docs/lab/paper/evidence/literature/C08.json:1-290 (anchors 4,24?30,49?54,73?79,134?138,160?164,187?190,212?216,237?241) | experiment_reader / codex-wave-014 |
| CX015-0125 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e07.md:1-105 (anchors 29-42 note diff/drop-report; 61-87 MIDI reader behavior; 89-98 failure class) | Codex engineering reader / codex-wave-015 |
| CX015-0460 | xw-codex-015.tsv | docs/lab/research-review-audit/rev17-leftovers.md:1-77 (anchors 8-23,27-49,54-76) | Codex background reader / codex-wave-015 |
| CX007-0099 | xw-codex.tsv | docs/lab/paper/exp/posthoc_x5_losses.py:1-120 (anchors 23-39,79-97) | Codex experiment reader / codex-wave-007 |
| CX007-0221 | xw-codex.tsv | docs/lab/paper/argument-map.md:1-187 (anchors 16-30,43-61,73-102,156-187) | Codex background reader / codex-wave-007 |
| CX007-0241 | xw-codex.tsv | docs/lab/paper/exp/x8_run.py:1-191 (anchors 82-112,117-144,150-177) | Codex background reader / codex-wave-007 |
| CX008-0057 | xw-codex.tsv | docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md:1-83 (anchors 17-35,41-48,57-68) | Codex background reader / codex-wave-008 |
| CX008-0107 | xw-codex.tsv | docs/lab/eng-support/bug-audit/area-3-midi-render.md:1-213 (anchors 12-28,32-89,92-149,152-179,184-213) | Codex engineering reader / codex-wave-008 |
| CX008-0120 | xw-codex.tsv | docs/lab/research-review-audit/after-t6/check-deviations-002.md:1-92 (anchors 25-48,65-89) | Codex background reader / codex-wave-008 |

## DRAFT-05: Control response check at a fixed seed

Rows: 15 crosswalk rows plus 0 reconcile rows.

**Musician action.** A musician moving a control (energy, density, complexity, swing, any slider) can see, at the same seed, whether the notes changed, by how much, or whether the control had no effect or was unavailable.

**Scope.** For each supported control, a response view and `--json` report over a few settings at a fixed seed: changed notes per bar, velocity and density, identical-output marking, unavailable settings, and which engine consumed the control. Out of scope: changing engine behaviour, correlation studies (E03/MG-784), listening claims.

**Acceptance.**

- AC-1: Energy 0.1 and 0.4 at the same seed: the report shows the per-bar note and velocity differences, or "identical notes" if none.
- AC-2: A control the selected engine ignores is reported as inactive for that engine, distinct from a small change.
- AC-3: Two different control settings that give byte-identical notes are marked identical; metadata-only differences do not count as a change.
- AC-4: An invalid or unsupported level is reported unavailable, not as a measured zero.
- AC-5: A planted inert control in a fixture is flagged; a planted monotone control shows a monotone response.
- AC-6: The report is deterministic: two runs give byte-identical output.

**Amendment target.** None: new item. Anchors: MG-653 (pass, parameter integrity: no-effect changes reported, energy 0.1 vs 0.4 differ), MG-919 (pass, lab controls), MG-894 (pass, ENERGY ramps). Passed MGs are not reopened; this adds the musician-facing per-control response at a fixed seed.

**Merge rationale.** All rows ask the same thing of a control: at one seed, did moving it change the notes, and is "no change" because it is inactive, identical, or unavailable.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| P-E-0158 | xw-eng.tsv | docs/lab/eng-support/opportunities.md:580-598 | eng-support-public |
| RR19-0025 | xw-eng.tsv | docs/lab/eng-support/opportunities-d.md:46-61 | rr-19 |
| CX012-0008 | xw-codex-011-012.tsv | docs/lab/paper/technical-report.md:866-1310 (anchors 870-902,912-944,971-987,1037-1067,1073-1114,1144-1170,1172-1198,1223-1257,1278-1306) | Codex background reader / codex-wave-012 |
| CX012-0064 | xw-codex-011-012.tsv | docs/lab/research-review-audit/rev02-fixes-C03.md:1-33 (anchors 6,20,29-33) | Codex background reader / codex-wave-012 |
| CX012-0269 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/C03.json:1-196 (anchors 4,9,71-82,97-103,125-131,154-160,182-188) | experiment_reader / codex-wave-012 |
| CX014-0179 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/answers-G1.md:1-59 (anchors 9-16,23-36,42-51) | Codex background reader / codex-wave-014 |
| CX015-0023 | xw-codex-015.tsv | docs/lab/eng-support/opportunities-d.md:46-62 (anchors 49-61) | Codex engineering reader / codex-wave-015 |
| CX015-0520 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C16.json:1-390 (anchors 4,50-53,73-78,186-188,343-344,353) | experiment_reader / codex-wave-015 |
| CX002-0003 | xw-codex.tsv | docs/lab/paper/argument-nodes/C03.md:1-8 (anchors 6) | Codex reader / codex-wave-002 |
| CX007-0098 | xw-codex.tsv | docs/lab/paper/exp/posthoc_x3_levels.py:1-112 (anchors 58-80) | Codex experiment reader / codex-wave-007 |
| CX007-0232 | xw-codex.tsv | docs/lab/paper/exp/posthoc_x3_levels.py:1-112 (anchors 26-45,55-85) | Codex background reader / codex-wave-007 |
| CX007-0238 | xw-codex.tsv | docs/lab/paper/exp/x3_run.py:1-130 (anchors 3-6,85-123) | Codex background reader / codex-wave-007 |
| CX008-0007 | xw-codex.tsv | docs/lab/cycles/c01_lead_pop_bands/report.json:1-1615 (anchors 610-628,1384-1402,1456-1474,1598-1613) | Codex background reader / codex-wave-008 |
| CX008-0024 | xw-codex.tsv | docs/lab/cycles/c04_sequence_stepwise/report.json:1-1105 (anchors 1-1105 (candidate ids 012-017,030-031,038-039)) | Codex background reader / codex-wave-008 |
| CX008-0046 | xw-codex.tsv | docs/lab/cycles/c08_drums_syncopation_band/report.json:1-902 (anchors 1-902) | Codex background reader / codex-wave-008 |

## DRAFT-06: Unknown and undefined kept distinct from zero and ties

Rows: 14 crosswalk rows plus 1 reconcile rows.

**Musician action.** When a musician compares takes or reads a verdict, a missing or unmeasurable value is shown as unknown with its reason, never as zero, a pass, a healthy state or a measured tie.

**Scope.** Comparison, ranking, verdict and summary outputs carry unknown/undefined/insufficient states with a reason and effective sample count, and keep all-tied distinct from unevaluable. Out of scope: the registry metric report (already unknown-not-zero in MG-667), research statistics methods.

**Acceptance.**

- AC-1: A piece with no lead reports phrase_development unknown with reason, not 0.
- AC-2: A comparison where both arms have zero accepted songs gives an undefined verdict, not a tie.
- AC-3: All-tied input gives an undefined rank correlation with reason, distinct from systematic disagreement.
- AC-4: A request with no usage block records usage unknown, not zero tokens.
- AC-5: An absent requested lead is reported missing, not as improving the comparison.
- AC-6: Ten tied pairs vs two changed pairs: the output shows the effective sample count for each.

**Amendment target.** None: new item. Anchors: MG-667 (pass, registry report labels unknown never zero), MG-1136 (pending, E31 empty-arm null; narrower, research summary only).

**Merge rationale.** All rows ask that absence of evidence never read as a value: unknown, undefined and insufficient stay visible as such in every comparison and verdict.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| R-B-0035 | xw-eng.tsv | docs/lab/engineering/research/round2-backlog.json:389-410 | eng-register-b |
| codex-wave-009:101 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S118.json:1-21 | Codex engineering reader |
| codex-wave-009:491 | xw-codex-009-010.tsv | docs/lab/paper/evidence/literature/C13.json:1811-2260 | experiment_reader |
| codex-wave-010:44 | xw-codex-009-010.tsv | docs/lab/research-review-audit/lanes/t1-t2-analysis-plan-deviation-001.md:1-135 | Codex background reader |
| codex-wave-010:56 | xw-codex-009-010.tsv | docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-002.md:1-127 | Codex background reader |
| CX014-0255 | xw-codex-013-014.tsv | docs/lab/paper/evidence/literature/C06.json:2036-2310 (anchors 2036?2038 criteria evolve; 2209?2212 in-loop judge and human ratings; 2245?2248 deterministic verifier defect; 2270?2279 abstract-only MIDI rerank; 2303 gameable metrics and late code pin) | experiment_reader / codex-wave-014 |
| CX015-0122 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e04.md:1-123 (anchors 18-26 development and planted calibration; 33-51 recall refusal sensitivity; 65-77 missing sources, addendum; 82-85,122-123 untested full matrix; 108-115 optional zero score) | Codex engineering reader / codex-wave-015 |
| CX003-0003 | xw-codex.tsv | docs/lab/paper/v2/decision-rules.md:1-130 (anchors 65) | Codex reader / codex-wave-003 |
| CX005-0003 | xw-codex.tsv | docs/lab/paper/v2/rp031-report-v2.md:1-130,131-260,261-386 (anchors 4,110-121,141-163,229,362-380) | Codex background reader / codex-wave-005 |
| CX007-0141 | xw-codex.tsv | docs/lab/paper/exp/stats.py:1-133 (anchors 16-53,77-114) | Codex experiment reader / codex-wave-007 |
| CX015-0133 | xw-codex-015.tsv | docs/lab/engineering/rounds/round7/equivalence/e17.md:1-129 (anchors 22-43 dev all-zero differences/undefined interval; 49-60 note identity and separation scope; 72-80 boundaries, transition_counts not emitted; 114-119 local parity) | Codex engineering reader / codex-wave-015 |
| CX007-0144 | xw-codex.tsv | docs/lab/paper/exp/x3_run.py:1-130 (anchors 94-115,117-123) | Codex experiment reader / codex-wave-007 |
| CX008-0096 | xw-codex.tsv | docs/lab/research-review-audit/after-t6/rp213-deviation-003.md:1-13 (anchors 5-9) | Codex background reader / codex-wave-008 |
| CX008-0170 | xw-codex.tsv | docs/lab/paper/evidence/literature/C06.json:1841-2340 (anchors 1842-1846,1894-1899,1916-1922,2036-2038,2208-2212,2244-2248,2272-2279,2303) | experiment_reader / codex-wave-008 |
| RC-0120 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S118.json | cites codex-wave-009:101 |

## DRAFT-07: Similarity alert that shows the matched passage and allows marking a reprise

Rows: 15 crosswalk rows plus 3 reconcile rows.

**Musician action.** When a duplicate or similarity alert fires, the musician sees the matched passages, the feature that matched, the reference set and threshold, and can mark an intended reprise so it is not flagged again.

**Scope.** Similarity, originality and album duplicate alerts show both passages (track, bar range), matched feature (melody, rhythm, harmony; exact, transposed, re-rhythmed), the reference set and its coverage, the threshold and representation; the musician can mark a pair as an intended reprise, recorded in the project. Out of scope: detector calibration (MG-770/792), legal claims, changing thresholds.

**Acceptance.**

- AC-1: A planted 9-interval copy against a reference gives an alert naming the reference, both bar ranges and the matched feature.
- AC-2: Marking a flagged pair as a reprise records it; re-running the check no longer flags that pair and still flags an unmarked copy elsewhere.
- AC-3: A claimed reprise whose notes are displaced is reported against the notes, not accepted from the label.
- AC-4: A short distinctive motif shared inside two otherwise different songs is reported with its maximum matched run, even when the global similarity is under threshold.
- AC-5: Every alert prints the reference set size and coverage; an empty reference set prints "no reference", never "original".
- AC-6: Genre-idiom negative controls (common patterns) are reported as common with their source, separately from a near-copy.

**Amendment target.** None: new item. Related pending: MG-1073 (F20-b panels showing duplicates by events, for variant audition, not similarity alerts). Anchors: MG-746 (pass, album near-duplicate guard with intended-reuse exemption), MG-085 (pass, originality screening).

**Merge rationale.** All rows ask the same thing of a similarity alert: show what matched against what, under which rule, and let the musician declare intended reuse.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| R-B-0005 | xw-eng.tsv | docs/lab/engineering/research/register/sources/S046.json:13-17 | eng-register-b |
| codex-wave-010:200 | xw-codex-009-010.tsv | docs/lab/engineering/research/register/sources/S1105.json:1-26 | Codex engineering reader |
| codex-wave-010:239 | xw-codex-009-010.tsv | docs/lab/paper/evidence/literature/C18.json:1046-1460 | experiment_reader |
| CX011-0603 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/candidates/scout-music/C18-R4.json:1-54 (anchors 15-18,41-46) | experiment_reader / codex-wave-011 |
| CX012-0046 | xw-codex-011-012.tsv | docs/lab/research-review-audit/r14-audit-rules.md:1-650 (anchors 35-60,139-175,177-273,275-305,345-371,373-395,546-565,597-635) | Codex background reader / codex-wave-012 |
| CX012-0047 | xw-codex-011-012.tsv | docs/lab/research-review-audit/r14-audit-rules-redteam.md:1-284 (anchors 34-65,88-155,157-202,208-236,240-284) | Codex background reader / codex-wave-012 |
| CX012-0247 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/screening-C18.csv:1-42 (anchors 2-15,18-35,36-42) | experiment_reader / codex-wave-012 |
| CX012-0248 | xw-codex-011-012.tsv | docs/lab/paper/evidence/literature/screening-C19.csv:1-61 (anchors 22-30,34-47,51-61) | experiment_reader / codex-wave-012 |
| CX013-0272 | xw-codex-013-014.tsv | docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule-v2.md:1-197 (anchors 25-51,55-96,127-156,167-189) | Codex background reader / codex-wave-013 |
| CX014-0218 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave2/law.md:1-266 (anchors 51-88,98-118,140-152,162-198) | Codex background reader / codex-wave-014 |
| CX015-0534 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C18.json:1061-1410 (anchors 1077?1082;1105?1108;1121;1153?1158;1185;1365?1368;1388) | experiment_reader / codex-wave-015 |
| CX015-0535 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C18.json:1411-1680 (anchors 1464?1466;1491;1534?1535;1589;1653?1655;1670?1672) | experiment_reader / codex-wave-015 |
| CX007-0094 | xw-codex.tsv | docs/lab/paper/evidence/literature/candidates/scout-contra/C19.json:1-60 (anchors 15-28,44-57) | Codex experiment reader / codex-wave-007 |
| CX008-0196 | xw-codex.tsv | docs/lab/engineering/research/register/sources/S046.json:1-24 (anchors 11-18) | Codex engineering reader / codex-wave-008 |
| CX007-0033 | xw-codex.tsv | docs/lab/engineering/autocreator.md:2521-2961 (anchors 2523-2589,2837-2865) | Codex engineering reader / codex-wave-007 |
| RC-0046 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S046.json | cites R-B-0005, CX008-0196 |
| RC-0047 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S046.json | cites R-B-0005, CX008-0196 |
| RC-0651 | claude-reconcile-001.tsv | docs/lab/engineering/research/register/sources/S1105.json | cites codex-wave-010:200 |

## DRAFT-08: Interrupted generation keeps the last valid draft

Rows: 10 crosswalk rows plus 0 reconcile rows.

**Musician action.** When a generation, repair or export is interrupted (output limit, tool-step limit, crash, failed write), the musician reopens to the last verified playable draft, sees the stop reason, and keeps completed work separate from the unfinished part.

**Scope.** Checkpoint the last validated, playable revision at each stage; on interruption, record the stop reason (output limit, tool limit, timeout, crash, write failure) and show completed work, the recoverable plan and the unfinished part; retry continues from the checkpoint without resending uncertain requests. Out of scope: plan-limit continuation (MG-1128), provider retry policy (MG-372/494).

**Acceptance.**

- AC-1: A mocked plan stopped at the output limit leaves the last verified playable draft openable, with stop reason "output limit".
- AC-2: A tool-step limit hit after two applied edits keeps those edits in the draft and lists the unfinished step.
- AC-3: An archive write interrupted mid-copy keeps the last verified export intact and reports the failed write.
- AC-4: A result row whose output file is absent after restart is shown as incomplete, not completed.
- AC-5: A failed final song with a valid plan offers the recoverable plan for offline realisation.
- AC-6: Reopening after a crash never resends an uncertain request (zero sends on a mock transport).

**Amendment target.** None: new item. CX015-0174 alone is proposed as an amendment to MG-1128 (pending; plan output limit and one bounded continuation). Anchors: MG-624 (pass, refused plan retention), MG-175 (pass, no partial score commit), MG-341 and MG-559 (pass, no auto-resend).

**Merge rationale.** All rows ask that an interruption never cost the musician the last good draft, and that the stop reason and finished part stay visible.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| CX004-0004 | xw-codex.tsv | docs/lab/paper/v2/rc1-operational-rules.md:1-26 (anchors 8) | Codex reader / codex-wave-004 |
| CX007-0087 | xw-codex.tsv | docs/lab/paper/evidence/literature/candidates/scout-contra/C12.json:1-31 (anchors 15-28) | Codex experiment reader / codex-wave-007 |
| CX007-0199 | xw-codex.tsv | docs/lab/paper/assertionoutline.md:1-78 (anchors 7,15-22,32-45,50-59,68-76) | Codex background reader / codex-wave-007 |
| CX007-0226 | xw-codex.tsv | docs/lab/research-review-audit/rc1-supplement-block-checks.md:1-492 (anchors 77-92,113-119,434-465,478-492) | Codex background reader / codex-wave-007 |
| CX008-0169 | xw-codex.tsv | docs/lab/research-review-audit/agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md:1-500 (anchors 9-12,84-104,141-167,260-295,369-398,420-436,466-480) | Codex background reader / codex-wave-008 |
| CX014-0197 | xw-codex-013-014.tsv | docs/lab/paper/archive/review-wave1/systems.md:1-209 (anchors 17-54,58-82,84-107,109-145,201-209) | Codex background reader / codex-wave-014 |
| CX015-0174 | xw-codex-015.tsv | docs/lab/engineering/rounds/round6/x38/run-plan.md:1-174 (anchors 19-50 historical harness and two distinct fallback policies; 68-103 fullsong windows, production stages; 131-137 and 152-174 direct and tool results) | Codex engineering reader / codex-wave-015 |
| CX015-0258 | xw-codex-015.tsv | docs/lab/paper/archive/review-wave2/citation-health.json:22177-23659 (anchors 22301,22373,22525,22549,22701,22779,22855,23255,23331) | Codex background reader / codex-wave-015 |
| CX015-0385 | xw-codex-015.tsv | docs/lab/research-review-audit/steer13/s1-rc1-evidence.md:1-119 (anchors 40-54,61-75) | Codex background reader / codex-wave-015 |
| CX015-0499 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C12.json:1181-1725 (anchors 1217?1221;1393?1419;1542?1544;1555?1557;1572?1575;1582;1628?1642;1651;1713?1718) | experiment_reader / codex-wave-015 |

## DRAFT-09: Take lineage: replay, re-render and fresh draw labelled

Rows: 9 crosswalk rows plus 0 reconcile rows.

**Musician action.** A musician repeating a take can tell whether it is a replay of the same plan, a re-render of the same plan with a different engine seed, or a fresh plan from the model, and the take history records which.

**Scope.** Each take records plan hash, engine seed, provider sample/trial label, build and settings, and a lineage kind (replay, re-render, fresh draw, best-of-N selection); re-rendering a saved song reports any drift from the saved version. Out of scope: research reproduction labels (MG-1162), evidence-kit lineage (MG-1044).

**Acceptance.**

- AC-1: Replaying a stored plan with the same seed on the same build yields byte-identical MIDI and the take is labelled replay.
- AC-2: The same plan with a different engine seed is labelled re-render and shows the seed change; a new provider plan is labelled fresh draw.
- AC-3: Re-rendering a song saved before an engine change reports "re-render differs from saved version" with the first differing event.
- AC-4: Identical prompt bytes under two trial labels are recorded as two fresh draws, not as replays.
- AC-5: The take history lists the lineage kind for every take and can filter by it.

**Amendment target.** None: new item. Anchors: MG-670 (pass, plan replay and reproduce), MG-892 (pass, pinned clock), MG-1072 (pending, variant distinctness hash).

**Merge rationale.** All rows ask the musician-facing question "is this the same music again or a new attempt", answered from plan, seed and provider identity.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| RR13-0008 | xw-eng.tsv | docs/lab/engineering/rounds/round7/equivalence/e58.md:3-5;20;51 | rr-13 |
| CX005-0009 | xw-codex.tsv | docs/lab/paper/v2/rc1-limitations-draft-check.md:1-83 (anchors 35-59,68-83) | Codex background reader / codex-wave-005 |
| CX007-0193 | xw-codex.tsv | docs/lab/paper/evidence/literature/C01.json:2536-2799 (anchors 2601-2605,2622-2628,2649,2675-2682,2690-2693,2719-2723,2740-2752,2769-2789) | experiment_reader / codex-wave-007 |
| CX007-0227 | xw-codex.tsv | docs/lab/research-review-audit/rc1-supplement-spend-plan.md:1-218 (anchors 72-90,92-119,126-151,153-169,210-218) | Codex background reader / codex-wave-007 |
| CX008-0038 | xw-codex.tsv | docs/lab/paper/evidence/literature/C03.json:2061-2500 (anchors 2094,2132-2137,2205-2208,2235-2238,2270-2271,2315-2321,2419,2437,2487-2497) | experiment_reader / codex-wave-008 |
| CX015-0358 | xw-codex-015.tsv | docs/lab/research-review-audit/agents-1210b/b95/rr-plan.md:1-149 (anchors 38-42,54-63,76-82,118-124) | Codex background reader / codex-wave-015 |
| CX015-0388 | xw-codex-015.tsv | docs/lab/research-review-audit/steer13/s5-methods-validity.md:1-138 (anchors 13-19,37-50,61-76,91-103) | Codex background reader / codex-wave-015 |
| CX015-0544 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C20.json:391-778 (anchors 453?457;600?602;625?629;691?695;712) | experiment_reader / codex-wave-015 |
| CX015-0551 | xw-codex-015.tsv | docs/lab/paper/evidence/literature/C20.json:2751-2943 (anchors 2794-2809;2819-25;2855-56;2909-37) | experiment_reader / codex-wave-015 |

## DRAFT-10: Chord fit by sounding duration and resolution

Rows: 8 crosswalk rows plus 0 reconcile rows.

**Musician action.** A musician reading a melody-chord fit or clash finding sees held and tied notes judged against every chord they sound over, and passing, neighbour and suspended notes judged by position and resolution, not flagged as wrong.

**Scope.** Chord-fit checks split a sustained note at chord boundaries and weight by sounding duration; non-chord tones are classified (passing, neighbour, suspension, pedal, intentional colour) by metric position and resolution, with the reason shown. Out of scope: changing frozen metrics (MG-623 values stay), style rules beyond the documented ones.

**Acceptance.**

- AC-1: A held E across a C-to-G chord change is split at the boundary; each half is scored against its own chord.
- AC-2: A note entirely inside the C chord and the held note get different fit details; onset-only scoring is reported as such where still used.
- AC-3: A suspension that resolves across a chord change is advisory; an unresolved wrong pitch is flagged.
- AC-4: Walking bass passing tones and a root-fifth bass over identical harmony: passing tones are classified, not counted as failures.
- AC-5: A held non-chord suspension against many short chord tones reports both count-based and duration-based fit.
- AC-6: Each flagged note shows its classification and the chord it was judged against.

**Amendment target.** None: new item. Anchors: MG-623 (pass, style- and section-aware melody-chord fit, onset-based), MG-753 (pass, located harmony and cadence checks), MG-1054 (pending, R8F13-AC06 intentional chromaticism; covers key-level out-of-key notes, not duration splitting).

**Merge rationale.** All rows ask that chord fit follow what actually sounds over each chord and how non-chord notes resolve, instead of onset-only or out-of-key counting.

**Sources.**

| row | file | source (path:lines) | reader |
|---|---|---|---|
| codex-wave-009:498 | xw-codex-009-010.tsv | docs/lab/paper/evidence/literature/C15.json:1-165 | experiment_reader |
| CX013-0050 | xw-codex-013-014.tsv | docs/lab/engineering/rounds/round6/metric-cards/song.melody_chord_tone_time.md:1-48 (anchors 11-16;22-26;32-40;46-48) | Codex engineering reader / codex-wave-013 |
| CX002-0028 | xw-codex.tsv | docs/lab/research-review-audit/rev12-construct-checks.md:1-482 (anchors 429) | Codex reader / codex-wave-002 |
| CX007-0146 | xw-codex.tsv | docs/lab/songs/fit.py:1-60 (anchors 18-31,41-55) | Codex experiment reader / codex-wave-007 |
| CX015-0214 | xw-codex-015.tsv | docs/lab/engineering/rounds/round6/style-bands.md:1-82 (anchors 16-44,59-82) | Codex engineering reader / codex-wave-015 |
| CX007-0206 | xw-codex.tsv | docs/lab/paper/assertionoutline.md:781-919 (anchors 781-804,807-826,833-855,860-877,881-917) | Codex background reader / codex-wave-007 |
| CX008-0010 | xw-codex.tsv | docs/lab/cycles/c02_bass_common_practice/brief.json:1-15 (anchors 5-14) | Codex background reader / codex-wave-008 |
| CX015-0259 | xw-codex-015.tsv | docs/lab/paper/archive/review-wave2/citation-health.json:23660-24678 (anchors 23684,23834,23910,24087,24577,24625,24649) | Codex background reader / codex-wave-015 |

