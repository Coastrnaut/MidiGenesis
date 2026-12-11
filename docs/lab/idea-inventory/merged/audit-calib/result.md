# Calibration slice: unblinded result (Codex 11.7.77 item 2)

## Design

- **Strata:** the 18 workflow x evidence strata that the matched packet (`../audit-matched/design.md`) could not match. The strata rules, readers, verdict sources and path exclusions are the same as there.
- **Sample:** 45 rows, 3 from each of the 9 largest strata and 2 from each of the other 9. In each stratum the reader x verdict cells were shuffled (seed 20261211) and taken round-robin, so readers and verdicts are spread but not balanced. The rows of both earlier packets were excluded.
- **Source version:** each passage is read from one commit, shown in the packet as `@sha`. The commit is research/paper feb9b2842 when the file exists there, otherwise main df11201c3 (key column `source_version`, as path@sha:lines).
- **Candidates:** the same rules as the matched packet: items named by the row's own reader, items named by another reader on overlapping lines, and 2 title-search items. 203 candidates in total, 2 to 32 per block.
- **Answer options:** a, b, c, abstain, plus `none` (no action found). The prior readers had no `none` option, so the comparisons with the prior verdict count `none` as c.
- **Readers:** two fresh general-purpose subagents, briefed the same way. Each read only its own scratchpad copy of packet.md (sha256 identical to the copy here) and was told not to open any other file.
- **Seals:** the key is held outside the repository, and its sha256 was written in SEAL.txt before review. Both score files were sealed by sha256 (SEAL.txt) before the key was opened. The key's sha256 was checked against SEAL.txt when it was opened.

This is a diagnostic of 2 or 3 rows per stratum. **No rate here is projected to the corpus.**

## Per stratum

Prior verdicts: res is research Claude, eng is engineering Claude, Codex is Claude's crosswalk of the rows Codex found.

| Stratum | Blocks | Prior (reader: verdict) | Reader 1 | Reader 2 | R1 = R2 | R1 = prior | R2 = prior |
|---|---|---|---|---|---|---|---|
| eng-plans-records/code-tool | K28 K43 | Codex: c, Codex: b | c, c | c, c | 2/2 | 1/2 | 1/2 |
| eng-plans-records/literature | K20 K27 | Codex: b, eng: b | none, none | none, none | 2/2 | 0/2 | 0/2 |
| eng-plans-records/run-record | K01 K06 | Codex: a, Codex: c | b, none | b, none | 2/2 | 1/2 | 1/2 |
| eng-plans-records/spec-plan | K07 K15 K29 | Codex: a, eng: a, eng: c | b, a, b | b, a, b | 3/3 | 1/3 | 1/3 |
| eng-research-register/literature | K02 K32 K37 | Codex: a, Codex: c, eng: c | a, b, b | a, b, b | 3/3 | 1/3 | 1/3 |
| eng-support/code-tool | K21 K23 | Codex: c, Codex: b | none, none | none, b | 1/2 | 1/2 | 2/2 |
| eng-support/run-record | K04 K08 K18 | eng: a, eng: c, eng: b | a, b, b | a, b, b | 3/3 | 2/3 | 2/3 |
| eng-support/spec-plan | K22 K42 | eng: c, eng: a | b, a | b, a | 2/2 | 1/2 | 1/2 |
| experiment-rounds/code-tool | K09 K10 K17 | Codex: b, res: a, res: c | a, a, none | a, a, none | 3/3 | 2/3 | 2/3 |
| experiment-rounds/run-record | K16 K44 | res: a, res: b | none, none | a, none | 1/2 | 0/2 | 1/2 |
| experiment-rounds/spec-plan | K05 K24 K30 | Codex: c, Codex: b, res: a | a, a, a | a, a, a | 3/3 | 1/3 | 1/3 |
| paper/code-tool | K36 K45 | res: a, res: b | none, none | none, none | 2/2 | 0/2 | 0/2 |
| paper/literature | K26 K39 K40 | Codex: b, Codex: c, Codex: a | none, none, none | none, none, none | 3/3 | 1/3 | 1/3 |
| paper/run-record | K13 K31 K34 | res: c, Codex: a, eng: b | b, none, a | b, none, a | 3/3 | 0/3 | 0/3 |
| reference-design/code-tool | K03 K19 K25 | Codex: c, res: b, res: c | none, none, c | none, none, c | 3/3 | 2/3 | 2/3 |
| reference-design/run-record | K14 K33 | Codex: b, Codex: c | none, none | none, none | 2/2 | 1/2 | 1/2 |
| reference-design/spec-plan | K11 K35 K38 | res: c, res: a, Codex: a | none, none, none | none, a, none | 2/3 | 1/3 | 2/3 |
| research-review/code-tool | K12 K41 | Codex: c, res: b | a, c | a, c | 2/2 | 0/2 | 0/2 |


Totals:
- The two readers agree on 42 of 45 blocks (exact verdict, `none` kept apart). They also name the same best candidate on all 11 blocks where both say a.
- They disagree on 3 blocks: K23 (none / b), K16 (none / a) and K35 (none / a). In each case reader 1 found no action.
- Agreement with the masked prior verdict: reader 1 16/45, reader 2 19/45.
- Neither reader abstained.

## Against the prior verdict

**Reader 1** (rows: prior verdict; columns: blind verdict)

| Prior | a | b | c | none | abstain |
|---|---|---|---|---|---|
| a | 6 | 2 | 0 | 6 | 0 |
| b | 3 | 1 | 2 | 8 | 0 |
| c | 2 | 6 | 2 | 7 | 0 |

**Reader 2** (rows: prior verdict; columns: blind verdict)

| Prior | a | b | c | none | abstain |
|---|---|---|---|---|---|
| a | 8 | 2 | 0 | 4 | 0 |
| b | 3 | 2 | 2 | 7 | 0 |
| c | 2 | 6 | 2 | 7 | 0 |

| Prior reader | Blocks | R1 = prior | R2 = prior |
|---|---|---|---|
| research-claude | 13 | 5 | 7 |
| eng-claude | 10 | 4 | 4 |
| codex | 22 | 7 | 8 |

## Rows where neither reader finds an action (18)

| Block | Stratum | Prior | Source (pinned) | Reader 1 ask | Reader 2 ask |
|---|---|---|---|---|---|
| K03 | reference-design/code-tool | Codex c no destination yet (research script) | `docs/lab/params/tables.py:1-40` @feb9b2842 | none | none |
| K06 | eng-plans-records/run-record | Codex c no destination yet | `docs/lab/engineering/rounds/round7/equivalence/e43.md:1-40` @feb9b2842 | none | none |
| K11 | reference-design/spec-plan | res c [c-none] | `docs/lab/reference/guides/build.md:17-27` @feb9b2842 | none | none |
| K14 | reference-design/run-record | Codex b proposed: new item; owner decision pending | `docs/lab/mg621-sentence/results.json:2-41` @feb9b2842 | none | none |
| K17 | experiment-rounds/code-tool | res c [c-none] | `docs/lab/round6/tools/build_proposal.py:1031-1037` @feb9b2842 | none | none |
| K19 | reference-design/code-tool | res b:new | `docs/lab/mg621-sentence/reference_recurrence.py:2-9` @feb9b2842 | none | none |
| K20 | eng-plans-records/literature | Codex b proposed: new item; owner decision pending | `docs/lab/engineering/rounds/round6/style-bands-sources.json:2-43` @feb9b2842 | none | none |
| K21 | eng-support/code-tool | Codex c no destination yet | `docs/lab/eng-support/tools/check_opportunities.py:102-175` @feb9b2842 | none | none |
| K26 | paper/literature | Codex b proposed: new item; owner decision pending | `docs/lab/paper/evidence/literature/C09.json:923-962` @feb9b2842 | none | none |
| K27 | eng-plans-records/literature | eng b proposed: new item; owner decision pending | `docs/lab/engineering/rounds/round6/style-bands-sources.json:561-578` @feb9b2842 | none | none |
| K31 | paper/run-record | Codex a verified coverage: MG-1111 | `docs/lab/paper/v2/deviation-log.md:1-40` @feb9b2842 | none | none |
| K33 | reference-design/run-record | Codex c no destination yet | `docs/cli/schema/evidence-results.schema.json:2-24` @feb9b2842 | none | none |
| K36 | paper/code-tool | res a:MG-798 | `docs/lab/paper/exp/x567_run.py:1-9` @feb9b2842 | none | none |
| K38 | reference-design/spec-plan | Codex a verified coverage: MG-1069 (pending) via R8 | `docs/lab/promoted.json:1-40` @feb9b2842 | none | none |
| K39 | paper/literature | Codex c no destination yet | `docs/lab/paper/evidence/literature/candidates/scout-repro/C20-R3.json:12-21` @feb9b2842 | none | none |
| K40 | paper/literature | Codex a verified coverage: MG-1054 (pending) via R8 | `docs/lab/paper/evidence/literature/C13.json:428-467` @feb9b2842 | none | none |
| K44 | experiment-rounds/run-record | res b:new | `docs/lab/cycles/c05_arpeggio_register/report.json:3-42` @feb9b2842 | none | none |
| K45 | paper/code-tool | res b:new | `docs/lab/paper/exp/x12_run.py:42-56` @feb9b2842 | none | none |

The prior verdicts on these 18 rows: 4 a, 7 b and 7 c. They include all 5 literature-source records (style-bands sources and the paper's literature JSON) and 9 data, result, schema or script files.

## Reading (diagnostic)

- **The two blind readers agree closely, but the prior readers do not match them.** Agreement with the prior verdict is low in most strata.
- **Most of the gap is ask against record.** 18 of 45 passages read as information only to both readers, and the prior readers had mapped 11 of those to a or b. This is the same a/c boundary as in the matched audit, and it is stronger here in literature records, result files and scripts.
- **The other direction:** 8 prior c rows were read as b by reader 1 (6) or a (2). In these, the readers saw an engineering ask that the prior reader had left without a destination: K05, K12, K08, K22, K29, K32, K37 and K13.
- **Joint coverage:** two prior b rows (K09 and K24) and one prior c row (K05) got a from both readers, from a candidate the prior reader had not used. Reader 1 noted that the scheme has no "covered jointly" option.
- **Caveat:** both readers are the same model with the same brief, so their agreement is an upper bound on independent agreement. It is not evidence that they are right. Many passages were cut at 40 lines (for example K01, K05, K07, K31), so the readers judged part of a slice.

## Files

- `packet.md`: the blinded packet (45 blocks, K01..K45).
- `review-r1.tsv`, `review-r2.tsv`: the two readers' answers (sealed).
- `SEAL.txt`: sha256 of the key, the packet and both score files.
- Key: `C:/GIT/MidiGenesis-tmp/sealed-keys/audit-calib-key.tsv`, outside the repository. It is unblinded now, but is still not to be shown to future reviewers of this packet.
- Builder: a scratch script adapted from the matched-packet builder, not committed, as before.
