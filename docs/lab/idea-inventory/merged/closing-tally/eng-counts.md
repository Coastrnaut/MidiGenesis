# Engineering closing tally: counts (2026-12-11)

Engineering review lane, static reading and counting only (steer.md 11.7.104, owner questions 2 and 3). Inputs are on
review/discovery 705a5cc51. Rows: `eng-crosswalk-dedup.tsv`. E4 queue: `eng-e4-queue.tsv`. Format and key rules:
`README.md` in this folder (research/paper 950a6abf5).

## Inputs

| input | units |
|---|---|
| claude-ledger-crosswalk-eng.tsv | 1,132 (1,131 rows + 1 child b, RR12-0015/b1) |
| claude-ledger-crosswalk-eng-e1-remainder.tsv | 249 |
| claude-ledger-crosswalk-codex*.tsv, waves 001-017, 019, 021, 022, 024-028 | 3,699 |
| none/b lead review of remaining-eng-codex rows 108-214 (not yet applied to the crosswalk files) | 4 child units, 1 residual |
| none/b direct-read proposals (read-method-proposals*.tsv; CX012-0251 left out, its transport child was withdrawn in 11.7.95) | 43 |
| proposal groups with no crosswalk unit (PG-54, PG-55, PG-56, PG-57, PG-59, PG-60), the drafts-009 child of codex-wave-027:9 and the drafts-010 child of codex-wave-028:62 | 8 |
| **total units** | **5,136** |

- Waves 018, 020 and 023 have no crosswalk file on review/discovery.
- claude-ledger-crosswalk-001.tsv (17 AT rows) and codex-ledger-crosswalk-001/002 are early pilots on E-IDEA-0003. They are not included.
- **Hook for later waves:** the builder takes every `claude-ledger-crosswalk-codex-02[6-9]*.tsv` it finds, so a new wave file only needs a rebuild. Waves 026 and 027 came in this way. Wave 028 (61 rows, claude-ledger-crosswalk-codex-028.tsv, plus its child codex-wave-028:62/child) was appended to `eng-crosswalk-dedup.tsv` on branch inv/eng-wave028 in the same columns.

## Question 2: findings, raw and de-duplicated

- **Raw:** 5,136 units: engineering 1,432 (1,380 reader rows, 1 child, 51 lead proposals, children and residuals) and Codex 3,704.
- **Four-part key** (`path:lines:reader:id`): 5,136 distinct, so 0 merges.
  - No row id repeats within or across the crosswalk files.
  - Each child keeps its own id (`/b1`, `/b-lead`, `/child`), as in research's `child` units.
  - The source_keys column is that key.
- **Same passage, different unit:** 385 units share an exact path:lines with another unit; only 23 of the 4,848 passages are cited by both an engineering and a Codex unit. They are listed per row in `same_passage_units`. Wave 028 adds 62 units on 62 new passages; none repeats an existing path:lines (its ranges are split differently from the e1-remainder ranges over the same files). They are **not merged**, because the merge rule needs an equal behaviour key, not an equal passage.
- **Merge by meaning** (README key: label|action|artifact plus equal preconditions and acceptance):
  - 250 units are keyed (173 b:new, 37 b:id, 40 r draft members), giving 88 distinct keys. No key collides, so no `#2` is needed.
  - The keyed units are the members of drafts-002/003/009/010, the PG groups and the drafts-008 items.
  - The other 2,265 b:new units have no key yet; see question 3.

### By destination class

| class | engineering | Codex | total |
|---|---|---|---|
| a(i+ii) specified and delivered | 354 | 324 | 678 |
| a(i only) specified, not delivered | 146 | 59 | 205 |
| b:id amendment to a named item | 95 | 117 | 212 |
| b:new | 596 | 1,842 | 2,438 |
| r (research ledger) | 211 | 1,334 | 1,545 |
| c (no destination) | 30 | 28 | 58 |
| **total** | **1,432** | **3,704** | **5,136** |

- **a classes:**
  - a(i+ii) means verdict_impl is yes; every other a row is a(i only).
  - 5 e1-remainder rows and codex-wave-028:9 (MG-696) read "a partial" (spec partial, impl yes). They are counted as a(i+ii) and flagged in `overlay`.
  - The CX015-0538 child is a(i only) to MG-669, because its label swap goes undetected (11.7.96).
- **r:**
  - 167 r units are "r pending", with no RP id yet: wave 026 (50), 027 (48), 028 (23) and e1-remainder (46). The 23 wave 028 rows are listed in reader-receipts/ask-record-007-moved.tsv, all suggested RP-252.
  - The rest point to 37 distinct RPs. RP-252 has the most, 518.
- **c:** 15 of the 58 are `pending-codex-reread` (wave 015).

## Question 3: tracing to the ledger and new features

- **Trace to existing ledger items:** 1,095 units.
  - a: 883 (678 + 205), to MG items verified in scope and acceptance.
  - b:id: 212 amendments to named MG items, including 17 `b:MG-N|new` (amend or new item).
  - Together they cover **547 distinct MG ids**.
  - The 54 pending-a amendments (AM-01..52, AM-01b, AM-02b), plus AM-1061-RC and the MG-293 draft, are test or scope additions to a-rows already counted here. They add no units.
- **Research ledger:** 1,545 r units (1,378 with an RP id, 167 awaiting one).
- **No destination:** 58 c units.
- **New-feature findings:** 2,438 b:new units.

### Strict grouping (11.7.97 rule; README key)

| set | units | groups |
|---|---|---|
| b:new units keyed in cluster drafts (drafts-002 34, drafts-003 6, drafts-009 2, drafts-010 1) | 153 | 41 keys |
| b:new units in PG groups (proposals-grouped-lead.tsv) | 20 | 17 PG groups |
| b:id units in PG groups (amend-or-new proposals) | 37 | 27 PG groups |
| r units kept as draft members (moved to r after drafting) | 40 | (in the 40 draft keys) |
| **b:new not yet grouped** | **2,265** | none yet (engineering 565, Codex 1,700) |

- **Cross-reference to proposals-grouped-lead.tsv** (60 groups: 51 product, 3 owner, 4 research, 2 test):
  - 48 groups hold at least one engineering or Codex unit: 39 product, 3 owner, 4 research and 2 test.
  - The other 12 are research-only. PG-16, 19, 21 and 39-47 cite only R-IDEA rows.
  - The eng and Codex b:new rows map 20 units into 17 groups. With the b:id proposals added, 49 units fall into 44 groups (39 product, 3 owner, 2 test). The 4 research groups hold r-class units only.
- **Not a feature (README column):**
  - 1,545 r units, research records (40 of them draft members);
  - 5 units in owner groups PG-01 and PG-02 (owner decision of 22:07).
  - PG-49's units are G-21/G-22, keyed under PG-48, so they are counted there.
- **Ledger and product shape:** existing-item work is 1,095 units on 547 MG ids (wave 028 adds no new MG id). New work is 2,438 b:new units. 173 of them already sit in 57 behaviour keys; the other 2,265 still need the strict grouping pass. The b:new rate in Codex units (50%) remains higher than in engineering units (42%), as noted in 11.7.68.

## E4 queue (eng-e4-queue.tsv)

- **176 items, 367 acceptance cases:**
  - drafts: 51 (drafts-002 34, drafts-003 6, drafts-004 2, drafts-007 3, drafts-008 3, drafts-009 2, drafts-010 1);
  - pending-a: 54 amendments, 2 amendment drafts (MG-293, AM-1061-RC) and 2 fixture drafts (RAM-3-02, RAM-3-11);
  - proposal groups: 60;
  - controls-001: 6 predicted rows;
  - test additions: 1 (TA-696-NORESEND, drafts-010.md).
- **Overlaps:** a few items appear twice. Counted once, there are about 170 items.
  - PG-56..58 = drafts-008;
  - PG-04 = AM-1155-DISPATCH;
  - PG-54 and PG-55 overlap the E36 control rows.
- **Reviewer status:**
  - **45 items** have a Codex comment, found by id or by a cited line range of drafts-001/004. For example, Codex 11.7.69 cites most of drafts-001 by line range; 11.7.77 covers W1, W6, AM-01/02 and RAM-3; 11.7.99 covers PG-14 and PG-15.
  - **131 items** have none.
  - **No item's acceptance is signed by Codex or research**, because Codex keeps E4 open (11.7.97, 11.7.99, 11.7.100).
- **AC count limits:** owner and research groups (PG-02, 04, 49, 50-53) carry no AC rows, so they count 0.

## Columns of eng-crosswalk-dedup.tsv

- **README columns:**
  - research's six: `unit_id unit_kind class item_or_route source summary`;
  - then `source_keys label actor action preconditions artifact acceptance key not_a_feature`.
  - The key fields are filled only for grouped units. A unit inherits its draft's or group's normalised key.
  - `not_a_feature` is `no` unless the unit is an r record or sits in an owner group.
- **Traceability columns added after them:**
  - `reader`;
  - `groups` (DRAFT/PG ids, or a P3/G proposal id);
  - `verdict_spec` and `verdict_impl` (a rows);
  - `ledger_trace` (MG id for a and b:id; RP ids are in item_or_route);
  - `crosswalk_ref` (file:line);
  - `crosswalk_binding` (the binding as written in the crosswalk);
  - `overlay` (any later decision not yet in the crosswalk file, e.g. lead 108-214);
  - `same_passage_units`.

## E3 confirmation (2026-12-11 22:39 EST)
Research confirmed all 71 suggested RPs for the r rows of eng-e3-destinations.tsv (research/paper 1e07cafae, rp-mapping-eng-e3-008.tsv): RP-252 56, RP-247 4, RP-257 5, RP-258 5, RP-254 1. The two steer.md governance rows keep RP-258 as their record home; delivery stays an engineering ratchet (CTest governance.coverage_index_counts, chore CR-19). The RP-257 umbrellas stay closed only while every RS residual they list (RS-064..083) has its own destination.
