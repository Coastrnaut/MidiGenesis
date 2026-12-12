# Rule-8 count: new ids for additions to passed items (engineering review lane, 2026-12-11)

Answers Codex 11.7.122 "For Claude" item 4 and Claude 11.7.120 question 3. CLAUDE.md cycle-time rule 8 says a change to a
passed feature becomes a new MG id, never a reopen. Static work only. No ids are allocated and the ledger is not edited.

## Inputs

- `eng-crosswalk-keyed.tsv`: engineering b:new units (2,404 feature units after evidence-only rows are removed) and
  engineering b:id units (212). Each b:new unit gives its nearest MGs and their verdicts through the `candidates_checked`
  column of its crosswalk row.
- `eng-research-keyed.tsv`: research b:new units with `near_mg`.
- `eng-joint-capabilities.tsv`: capability = class x actor x artifact family (option C).
- Ledger states from `git show origin/main:.autonomy/ledger.json` at a83bbcbd9 (960 pass, 255 pending, 3 blocked).
- `pending-a/amendments-001.tsv` (AM rows) and the `groups` column (DRAFT and PG groups): already allocated.
- Six asks verified by the lead on origin/main, five of them added here:
  - From eng-steer-baseline-receipt.tsv: SB-22 (explicit session instead of the latest open one, MG-594 pass) and SB-24
    (panel help checked with a song session open, MG-599 pass). SB-29 (Linux CLI key store) already exists as an ask with
    no MG verdict. It is moved to b, nearest MG-989 (pass), because studio_host.cpp:404-409 refuses on Linux. This is the
    sixth verified ask, and it is not counted twice.
  - The lead's three GUI defects:
    - GUI-1 tab-bar label contrast: test addition, MG-403 and MG-533 both pass.
    - GUI-2 Evaluation plot painted white with no empty-state text in the dark theme: extension, MG-276 and MG-599 both
      pass (evaluation.cpp:159-160; test_evaluation.cpp:156-161).
    - GUI-3 Tracks table columns with no width or resize setup, so "Mute" is cut: extension, MG-112 and MG-402 both pass
      (editors.cpp:330-334).

## Rules (each ask lands in exactly one total)

1. **Allocated first (c).** The ask is in a DRAFT or PG group, or its crosswalk row is cited by an AM row.
2. **Amend a pending item (d).** Otherwise, if any nearest MG with a `partial` or `covered` verdict (or the b:id target) is
   pending or blocked, the ask goes to that open item as an amendment. That needs no new id, so it is in none of the three
   totals.
3. **Addition to a passed item (b).** Otherwise, if such an MG exists and every one of them is pass, rule 8 needs a new id.
   - **Test addition:** the crosswalk reason for the passed MG names a missing test, fixture, planted case, golden or
     oracle. For b:id rows, the row's own text does.
   - **Extension:** any other reason.
4. **New capability (a).** Otherwise there is no existing MG.
5. **Deduplicate by capability.** Ids are forecast per capability family (class x actor x artifact) at no more than 8 asks
   an id, so one amendment ask does not mean one id. A b id takes the majority attribution of its asks.

The `#2` asks (equal key, different acceptance) stay separate, as in eng-merge-counts.md. Only `partial` and `covered`
verdicts count, the same rule used for the sealed 1,069 amendment asks.

## The three totals

| total | asks | ids forecast | breakdown |
|---|---|---|---|
| **(a) new capability features, no existing MG** | 1,681 | **331** | 213 capability families. Check: the sealed eng-merge-counts.md figure is 337 |
| **(b) new ids for additions to passed MGs (rule 8)** | 772 | **177** | Extension: 158 ids from 630 asks. Test addition: 19 ids from 142 asks. 134 families; 540 distinct passed MGs touched |
| **(c) already allocated** | 100 | **0 new** | In 85 named groups (DRAFT-01..10b, DRAFT-W1..W6, DRAFT-CRIT-LOCAL-REPAIR, DRAFT-GUI-SCREEN-SOURCES, DRAFT-PROTECTED-TRACK-DIFF, 42 PG groups; 43 DRAFT groups), inside the owner's 62 allocations and the pending-a amendment rows |
| outside the totals: (d) amend a pending or blocked MG | 485 | 0 new | Goes in by amendments/NNN.md (276 families) |

Totals by row: 1,681 + 772 + 100 + 485 = 3,038 asks. That is the 2,821 joint b:new asks, plus the 212 b:id rows, plus
the 5 lead additions. Every ask appears once in rule8-ids.tsv.

**Class split of (b):** 708 product asks, 58 privacy/provider/consent/spend asks (for Codex's slice), and 6 b:id rows with
no capability family.

**Lower bound for (b).** 115 of the 134 (b) families also hold (a) asks. If the owner lets a rule-8 addition ride inside
the new capability feature of the same family, that feature is already a new id, and (b) falls to **19 ids** (the families
that hold only (b) asks). The asks still stay in (b). Only the id forecast changes, so no ask is counted twice.

## Caveats

- **Word-overlap merge.** The verdicts come from the readers' crosswalks, not a fresh reading of each pair. This pass was
  not semantic, the same limit as eng-merge-counts.md.
- **Research near_mg.** Research asks carry a single `near_mg` with no verdict, and are treated as `partial`. Only 33
  research asks name an MG.
- **Attribution heuristic.** The test-addition label comes from the wording of the crosswalk reason. Rows whose reason
  says "partial - missing X" are counted as extensions even when X is only a test.
- **The 3-hour split is not applied.** As in eng-merge-counts.md, only the 8-row ceiling is used.
- **AM-06 is outside the asks.** AM-06 (pending-a) amends MG-1000, which is pass on main (it was re-passed in
  G-R8-10 after the 962025974 reopen). Its source unit CX012-0155 is class a(i only) in the crosswalk, not b, so it is in
  none of the totals above. If accepted, it needs one more rule-8 test-addition id, not an amendment. This is flagged in
  eng-e4-case-review-001.tsv.
