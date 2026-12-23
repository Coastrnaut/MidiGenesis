# Proposed sentences for the papers (R94)

Written 2026-12-23. Nothing is applied. `pairs.py` tries them on scratch copies.

**1. E08, `manuscript.md`**

```text
OLD: 5 journal and checkpoint tests), not by experiments here. The mechanisms are standard
NEW: 5 journal and checkpoint tests), not by experiments on the pinned build. On the RC1 build, E08 stopped processes during commits and merges and lost no accepted revision (Section 6.2); autosave, promotion and a power cut were not tested. The mechanisms are standard
```

**2. E08, `technical-report.md`**

```text
OLD: recovery, archive and crash tests and 5 journal and checkpoint tests), but not by experiments in this paper. The design
NEW: recovery, archive and crash tests and 5 journal and checkpoint tests), but not by the experiments X1-X8. The design
```

**3. E08, `technical-report.md`**

```text
OLD: Section 3.4 gives the fuller rationale. No experiment here tests recovery, restoration, branching or transfer.
NEW: Section 3.4 gives the fuller rationale. None of X1-X8 tests recovery, restoration, branching or transfer. Later, RC1 entry E08 tested commits and merges with stopped processes (Section 7.1), and an exploratory check on a later build (49b6103a98, not gated) read back all 377 stored versions of 25 made-up song folders, from the folder and from a restored backup (`research-review-audit/rp545-rp457-saved-versions.md`).
```

**4. E08, `technical-report.md`**

```text
OLD: Persistence (C09) is designed, not measured. For role
NEW: Persistence (C09) was designed, not measured, at the first revision; RC1 entry E08 later measured stopped processes only (Section 7.1). For role
```

**5. RP-582, `technical-report.md`**

```text
OLD: at an error rate we did not measure. But see Velardo
NEW: at an error rate that X1-X8 did not measure (made-up pairs were measured later; Table T11, RQ19). But see Velardo
```

**6. RP-582, `technical-report.md`**

```text
OLD: Screening exists in the core but was not tested here.
NEW: Screening exists in the core but was not tested in X1-X8.
```

**7. RP-582, `technical-report.md`**

```text
OLD: must not become a revision target. The screen was not tested here.
NEW: must not become a revision target. The screen was not tested in X1-X8; a later exploratory check on made-up pairs is in Table T11 (RQ19).
```

**8. RP-318, `technical-report.md`**

```text
OLD: MusicXML exports tempo and key changes and reports what it cannot write in `quality_report.json` and as CLI `musicxml_not_exported:` lines.
NEW: MusicXML exports tempo and key changes and reports most of what it cannot write in `quality_report.json` and as CLI `musicxml_not_exported:` lines; on a later build (c1605ffea8) church-mode key signatures and notes after the last section were still lost without a notice (Section 10).
```

**9. Two neighbouring rows of Table T2, `technical-report.md`**

```text
OLD: Still open: MODULATE key changes and a MIDI overlap report (item 10) |
NEW: MODULATE key changes and a MIDI overlap report came later (the row for the rest of item 10) |
```

**10. RP-606, `technical-report.md`**

```text
OLD: (the goal chord is voiced with the target on top and the root at the bottom); goldens re-pinned;
NEW: (the goal chord is voiced with the target on top and the root at the bottom; in an exploratory check on a later build (a9fe87a1e0, not gated), CADENCE AUTHENTIC changed no engine-part note in 11 of 28 songs, and in 8 of them the compiler gave no warning, `research-review-audit/rp601-rp606-rp214-seed-spread.md`); goldens re-pinned;
```

**11. RP-741, `technical-report.md`**

```text
OLD: A fix and an end-to-end refusal test were planned after the pin; their status is not reported here.
NEW: A partial fix is on main since then; an agent with shell access can still pass the option that clears a lock (manuscript limitation 11).
```

**12. E36, `manuscript.md`**

```text
OLD: 8. **Untested:** the direct-notes path, 11 of 20 roles and every human-facing property;
NEW: 8. **Untested:** the direct-notes path, the musical work of 11 of 20 roles (E36 only checked, with mocks, what the 17 roles that have tools may change) and every human-facing property;
```

**13. E36, `technical-report.md`**

```text
OLD: 11. **The direct-notes path and 11 of the 20 roles are untested** in any experiment here.
NEW: 11. **The direct-notes path and the musical work of 11 of the 20 roles are untested** in any experiment here. RC1 entry E36 only checked, with mocks, what the 17 roles that have tools may change.
```

**14. RP-400, `manuscript.md`**

```text
OLD: Known losses are same-key overlaps and velocity clamping; the reader is project code.
NEW: Known losses of notes are same-key overlaps and velocity clamping; for one made-up song with 37 kinds of content, 17 changed on the way out and back on a later build (5a4c65af3e), and the export report named one of them (`research-review-audit/rp398-400-once-and-losses.md`); the reader is project code.
```

**15. E08, RP-543 and RP-545, `manuscript.md`**

```text
OLD: accept legal edits and recover every committed revision? | Candidate; 0 USD |
NEW: accept legal edits and recover every committed revision? | Candidate; 0 USD. Parts have exploratory answers: stopped processes (E08), built pairs of edits (RP-543, Section 3.5) and reading stored versions back (RP-545); a power cut and real disk errors do not |
```

**16. RP-401, RP-640 and RP-641, `manuscript.md`**

```text
OLD: Apart from these made-up pairs, every metric check so far used the system's own outputs, with no outside reference material.
NEW: Apart from these made-up pairs and a few songs written by hand for later exploratory checks (RP-401, RP-640, RP-641), every metric check so far used the system's own outputs, with no outside reference material.
```
