# B99: fix log for the b97 Part B blockers and majors (D-01 to D-13)

Date: 2026-12-10 (EST). Doc-only research agent for the research lead. Nothing was built, run, sent or committed.
Outcome-blind: no result file, cells.jsonl status or rulings §55 was read, and no RC1 value was inserted. Frozen
and registered files (deviations.md, v2/*, frozen.json, cited protocols) were not edited. Line endings kept
(manuscript.md CRLF; technical-report.md, b46 and b85 LF).

Files changed: `docs/lab/paper/manuscript.md`, `docs/lab/paper/technical-report.md`,
`docs/lab/research-review-audit/agents-1210b/b46-limitations-draft.md`,
`docs/lab/research-review-audit/agents-1210b/b85-r6-research-input.md`.

## Counts

| Class | In b97 | Fixed | Skipped |
|---|---:|---:|---:|
| Blocker | 2 (D-01, D-02) | 2 | 0 |
| Major | 11 (D-03 to D-13) | 11 | 0 |
| Minor | 29 | 0 (out of scope) | M-27 kept by disposition (process facts cleared by rulings §69, §72) |

Each old text below occurred exactly once in its file before the edit (checked by the edit script; it writes
nothing if any count differs from 1). 29 replacements in all.

## Dispositions applied

- D-01: "MCP tool use" for the 400 USD study -> "typed musical tool access" (6 places; no MCP wording before MG-1135).
- D-02: RR's A-D lines reported only in Slot K, never added to Slot G or item 36 rows, never pooled (RR bullet, Slot G, Table 11 row 45).
- D-03: role tools named as tools from the musical tool registry, not MCP tools (manuscript 3.5; technical report, role section near :452).
- D-04: 8.2 item 19, technical report 9.2 item 14 and b46 item 40 softened: the result file records no fallback; a coordinator
  log line carries the label only for a step's first provenance (b81 §1.2); measurement-limit conclusion kept. Section 3.5 gains
  the role-path sentence citing `src/orchestration/role.cpp:400` and `specialist_util.cpp:163-164` at the pinned build f30c9b8d
  (both lines checked with `git show f30c9b8d:<path>`).
- D-05: Section 4.5 count corrected (entries 1-22 belong to X1-X8).
- D-06: b46 item 33 placed as manuscript 8.2 item 23 (rulings §64); Table 11 row 48 points to it.
- D-07: Slot G gains the booked-versus-billed rule and the about 6.40 USD unreconciled residue (rulings §62).
- D-08: Slot K gains the 6.1 fallback suffix rule.
- D-09: E52 added to Slot E's exceptions (Slot H, p = 1 if confirmed); secondaries BH within each entry, registry governs
  (checked: `scripts/experiments/multiplicity_registry.json` has 17 per-entry `bh` families for `.secondary.` members).
- D-10: T1's protocol named (midi-lane-studies-protocol.md Section 2, frozen 0568fe356 on 2026-12-09, A1-A2 before the first
  T1 send, per its git log); plan16k cited as fixed in rulings §1 and §27 before its first send (§27: first §1 song refused at
  dry run, nothing sent); 6.4's opening sentence now allows "research ruling".
- D-11: 400 USD study stated once as a draft, not registered and not sealed; only the funding-trigger rule
  (study400-funding-triggers.md at aa9786350, amendments 001-004) is sealed; the owner's decision record can override
  "Release" (candidate-studies.md :267). Abstract and Section 9 item 24 carry the same status. b46 item 38 reworded when placed
  (8.3 item 7).
- D-12: b85 receipt 2 acceptance now names slots A-L, the U/L suffix, Table 11's "new" row and TR slots 7, 7.1, 7.2.
- D-13: b46 placed as manuscript Section 8.3 (manuscript.md:1326-1468 after the edit), 31 items renumbered: b46 items
  2-7, 38 (Design 1-7); 10, 34, 12, 39, 41, 43 (Measurement 8-13); 13, 14, 18+32, 36, 44 (Analysis 14-18); 20-23, 24+35,
  25, 26, 31, 37 (Process 19-27); 27-30 (External validity 28-31). Item 33 -> 8.2 item 23; items 1, 8, 9, 11, 19, 42 match
  8.2; 15-17 covered by Slots E/H; item 40 dropped for 8.2 item 19. [after T6] markers became **[post-run: ...]**;
  source comments, revision notes and stale cross-references (items 42-46, "item 15 lists the rest") were dropped or
  updated. b46 gets a placement note. 8.2 item 20 (SLOT J) is left as is (b46 §1 choice still pending with the lead).
- M-27: kept unchanged (E44 not run class D; E43/E63 sealed by design; E32 part 2 not run).

## Process note

While locating rulings sections by grep, two output lines from rulings-2026-12-10.md outside the sections needed
(one near line 1038, one in §27's T1b L1 line) were displayed. No value from them was recorded or used in any edit.

## Old -> new, per finding

### 1. D-01 (manuscript.md)

Old:

```text
After RC1 the owner steered its primary toward MCP tool use on full songs; that change is not decided (Section 10.3). It is planned as a pre-specified exploratory study
```

New:

```text
After RC1 the owner steered its primary toward typed musical tool access on full songs; that change is not decided (Section 10.3). It is a draft (not registered, not sealed), planned as a pre-specified exploratory study
```

### 2. D-01 (manuscript.md)

Old:

```text
its primary is being re-scoped toward MCP tool use on full songs, not yet decided (Section 10.3).
```

New:

```text
its primary is being re-scoped toward typed musical tool access on full songs, not yet decided (Section 10.3).
```

### 3. D-01 (manuscript.md)

Old:

```text
re-scoped toward MCP tool use on full songs, and that is not decided (Section 10.3).
```

New:

```text
re-scoped toward typed musical tool access on full songs, and that is not decided (Section 10.3).
```

### 4. D-01 (manuscript.md)

Old:

```text
24. That the 400 USD study's primary is decided. It is being re-scoped toward MCP tool use on full songs (Section 10.3).
```

New:

```text
24. That the 400 USD study's primary is decided. The study is a draft, not registered and not sealed; its primary is being re-scoped toward typed musical tool access on full songs (Section 10.3).
```

### 5. D-01 (manuscript.md)

Old:

```text
If its primary is re-scoped to MCP tool use on full songs, it would add
```

New:

```text
If its primary is re-scoped to typed musical tool access on full songs, it would add
```

### 6. D-01 (manuscript.md)

Old:

```text
the owner steered the study toward MCP tool use: whether the product's tools improve full MIDI songs.
```

New:

```text
the owner steered the study toward typed musical tool access: whether the product's in-process song tools improve full MIDI songs.
```

### 7. D-03 (manuscript.md)

Old:

```text
Each role gets at most 16 MCP tools that only read,
analyse or propose
```

New:

```text
Each role gets at most 16 tools from the musical tool registry (the registry the stdio MCP server also serves) that only read,
analyse or propose
```

### 8. D-03 (technical-report.md)

Old:

```text
Each role gets a curated subset of at most 16 tools from the MCP
registry (`kMaxRoleTools`).
```

New:

```text
Each role gets a curated subset of at most 16 tools from the musical tool
registry that the stdio MCP server also serves (`kMaxRoleTools`); the role tool loop runs in process, not over MCP.
```

### 9. D-04 (manuscript.md)

Old:

```text
tool changes are staged as proposals. No role gets shell, network, file or code tools.

```

New:

```text
tool changes are staged as proposals. No role gets shell, network, file or code tools. At the pinned build a role answer cut off at the output token limit is refused (`src/orchestration/role.cpp:400` at f30c9b8d), and the role's part then falls back to the offline generator (`src/orchestration/specialist_util.cpp:163-164`; Section 8.2, item 19); this role path is separate from plan validation, which refuses an invalid plan with no offline fallback (Section 3.1).

```

### 10. D-04 (manuscript.md)

Old:

```text
In the evidence build (3190b5597), a role answer that stopped at the output token limit was refused, and the product filled that role's part with its offline generator without recording it. The song still completed normally. Songs counted in the model arms may therefore contain offline-generated parts. The build kept no per-role record, so the number of affected songs is not known.
```

New:

```text
In the evidence build (3190b5597), a role answer that stopped at the output token limit was refused, and the product filled that role's part with its offline generator without announcing it. The run's result file, which the analyses read, does not record the fallback: it keeps no role provenance and no fallback reason. A coordinator log line carries the fallback label only for a step's first provenance, so a later fallback in the same step leaves no log trace; inside the workspace, a proposal from such a step names the offline engine as its author (code reading at 3190b5597 in `research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md` Section 1.2, at 375d33afd). The song still completed normally. Songs counted in the model arms may therefore contain offline-generated parts. No record the analyses read covers every fallback per role, so the number of affected songs is not known.
```

### 11. D-04 (technical-report.md)

Old:

```text
In the evidence build (3190b5597), a role answer that stopped at the output token limit was refused, and the product filled that role's part with its offline generator without recording it. The song still completed normally. Songs counted in the model arms may therefore contain offline-generated parts. The build kept no per-role record, so the number of affected songs is not known.
```

New:

```text
In the evidence build (3190b5597), a role answer that stopped at the output token limit was refused, and the product filled that role's part with its offline generator without announcing it. The run's result file, which the analyses read, does not record the fallback: it keeps no role provenance and no fallback reason. A coordinator log line carries the fallback label only for a step's first provenance, so a later fallback in the same step leaves no log trace; inside the workspace, a proposal from such a step names the offline engine as its author (code reading at 3190b5597 in `docs/lab/research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md` Section 1.2, at 375d33afd). The song still completed normally. Songs counted in the model arms may therefore contain offline-generated parts. No record the analyses read covers every fallback per role, so the number of affected songs is not known.
```

### 12. D-04 (b46-limitations-draft.md)

Old:

```text
    refuses it and the specialist falls back to the offline generator without saying so. The song still ends with
    rc 0, and no field records which parts came from the fallback. This is a measurement limit
```

New:

```text
    refuses it and the specialist falls back to the offline generator without announcing it. The song still ends with
    rc 0. The run's result file records no role provenance and no fallback reason; a coordinator log line carries the
    fallback label only for a step's first provenance (b81 Section 1.2), so the records the analyses read do not show
    which parts came from the fallback. This is a measurement limit
```

### 13. D-02 (manuscript.md)

Old:

```text
  Exploratory; not RC1. RR-1 gets a verdict on its replication criterion only; T1 and RR-1 pooled are reported with an
  interval and no verdict.
```

New:

```text
  Exploratory; not RC1. RR-1 gets a verdict on its replication criterion only; T1 and RR-1 pooled are reported with an
  interval and no verdict. RR's A, B, C and D lines are post-RC1 samples. They are reported only in Slot K, never added to Slot G's arm rows or to item 36's supplement rows, and never pooled with either.
```

### 14. D-02 (manuscript.md)

Old:

```text
| 45 | RR: a post-RC1 replication supplement on the frozen bench and the tuning briefs; exploratory, not RC1 entries, not pooled into any registered analysis | Section 6.4 |
```

New:

```text
| 45 | RR: a post-RC1 replication supplement on the frozen bench and the tuning briefs; exploratory, not RC1 entries, not pooled into any registered analysis; its A, B, C and D lines are post-RC1 samples, reported only in Slot K, never added to Slot G's arm rows or to item 36's supplement rows, and never pooled with either | Section 6.4; SLOT K |
```

### 15. D-02, D-07 (manuscript.md)

Old:

```text
  the MIDI-lane studies are not part of this slot; they are in Section 6.4.
```

New:

```text
  the MIDI-lane studies are not part of this slot; they are in Section 6.4. RR's A, B, C and D lines are post-RC1 samples. They are reported only in Slot K, never added to Slot G's arm rows or to item 36's supplement rows, and never pooled with either.
  Cost is billed USD from the wire logs, with booked but not billed USD beside it; the unreconciled residue of about
  6.40 USD between the shares and the key-ring total (rulings §62) is stated beside every cost total as "unreconciled,
  under review", never as zero, until the lead's per-send list closes it.
```

### 16. D-05 (manuscript.md)

Old:

```text
The deviations file has 22 entries: 1-7 written during the runs,
```

New:

```text
Entries 1-22 of the deviations file belong to the pinned-build work (X1-X8): 1-7 written during the runs,
```

### 17. D-06 (manuscript.md)

Old:

```text
never in the quiet window (contention disclosed as a limitation); not evidence, not RC1, not pooled | Section 6.4; SLOT K |
```

New:

```text
never in the quiet window (contention disclosed as a limitation, Section 8.2, item 23); not evidence, not RC1, not pooled | Section 6.4; SLOT K |
```

### 18. D-06, D-13 (manuscript.md)

Old:

```text
   minutes, counts only (Section 6.4). It cannot show quality, generalise to other listeners or validate any metric.

---

## 9. Claims not made
```

New: the old text plus 8.2 item 23 and the new Section 8.3 (152 lines); see manuscript.md:1320-1468.

### 19. D-08 (manuscript.md)

Old:

```text
primary estimate with its interval where the protocol has one. Filled only from verified result files.]**

```

New:

```text
primary estimate with its interval where the protocol has one. Filled only from verified result files.]** Every Slot K
row that counts or scores model output carries the Section 6.1 suffix "includes offline fallback parts where roles
were truncated (U = __, L = __)", with that line's own U and L (rulings §70).

```

### 20. D-09 (manuscript.md)

Old:

```text
holdout stays sealed (OD-R8-1) (not run / not estimable, status confirmed from the run list). E10 and E59 carry
```

New:

```text
holdout stays sealed (OD-R8-1) (not run / not estimable, status confirmed from the run list); E52, a primary, is
  reported in Slot H with no estimate and with the status and reason from its result file, and it keeps p = 1 in Holm
  if the result file confirms that no estimate exists. E10 and E59 carry
```

### 21. D-09 (manuscript.md)

Old:

```text
(`v2/decision-rules.md` rule RL-1; technical report Section 7.2), never in a single entry's row.
```

New:

```text
(`v2/decision-rules.md` rule RL-1; technical report Section 7.2), never in a single entry's row. Secondaries are
  adjusted by Benjamini-Hochberg within each entry, as the multiplicity registry
  (`scripts/experiments/multiplicity_registry.json`) sets; where one registration text says Holm, the registry
  governs, and the adjusted values stay exploratory.
```

### 22. D-10 (manuscript.md)

Old:

```text
Studies started after the freeze are not RC1. Each was fixed in its own protocol or deviation entry before its first
send,
```

New:

```text
Studies started after the freeze are not RC1. Each was fixed in its own protocol, deviation entry or research ruling
before its first send,
```

### 23. D-10 (manuscript.md)

Old:

```text
- **T1** (protocol midi-lane-studies-protocol.md, the protocol cited by item 43): frozen bench,
```

New:

```text
- **T1** (protocol `research-review-audit/midi-lane-studies-protocol.md` Section 2, frozen at 0568fe356 on 2026-12-09
  with amendments A1 and A2 before the first T1 send; the same file holds T2's protocol, which item 43 cites; T1 has
  no deviation item): frozen bench,
```

### 24. D-10 (manuscript.md)

Old:

```text
- **plan16k** (research rulings 2026-12-10 §1, §27): frozen-build songs
```

New:

```text
- **plan16k** (fixed in research rulings 2026-12-10 §1 and §27 before its first send; the first song under §1 was
  refused at its dry run with nothing sent): frozen-build songs
```

### 25. D-11 (manuscript.md)

Old:

```text
has run. A design was chosen but not registered, and its primary is being reconsidered (below). No money is committed.
```

New:

```text
has run. The study is a draft: its design and primary are not registered and not sealed, and its primary is being
reconsidered (below). What is sealed is only the funding-trigger rule (`research-review-audit/study400-funding-triggers.md`
at aa9786350, with amendments 001-004), which decides whether a paid family is funded and fixes no primary or endpoint.
No money is committed.
```

### 26. D-11 (manuscript.md)

Old:

```text
This is not decided. A
sealed primary changes only by a prospective amendment before any outcome or spend.
```

New:

```text
This is not decided. No
primary is sealed; any change is recorded in a dated amendment before any outcome is read or any study money is spent.
```

### 27. D-11 (manuscript.md)

Old:

```text
The sealed funding rule then gives "Release": under it no paid
family runs and its held money is released, because no withheld set exists. Any paid block is planned, subject to the owner's funding decision: it runs only if the
owner chooses it in the one decision record,
```

New:

```text
The sealed funding-trigger rule then gives "Release": under it no paid
family is funded by the rule and its held money is released, because no withheld set exists. The owner's one decision record can still override that outcome: a paid block runs only if the
owner chooses it there,
```

### 28. D-12 (b85-r6-research-input.md)

Old:

```text
| A-J slots and Table 11 filled from verified files only (XC-20..23);
```

New:

```text
| manuscript slots A-L, the Section 6.1 U/L suffix, Table 11's "new" row and technical report slots 7, 7.1 and 7.2 (the 20 placeholders of b97 Part B3) filled from verified files only (XC-20..23);
```

### 29. D-13 (b46-limitations-draft.md)

Old:

```text
Doc-only research agent, 2026-12-10 (EST). Draft for the research lead.
```

New:

```text
**Placement, 2026-12-10 (EST), doc-only research agent (b99).** Placed in manuscript Section 8.3 (31 items, renumbered;
items 18 and 32 merged, items 24 and 35 merged), with item 33 as manuscript 8.2 item 23. Items 1, 8, 9, 11, 19 and
42 match 8.2; items 15-17 are covered by Slots E and H; item 40 is dropped in favour of 8.2 item 19 (newer, with the
U and L bounds); item 38 was reworded to match Section 10.3. Log: `b99-fix-log.md`.

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead.
```
