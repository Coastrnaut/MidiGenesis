# Proposed sentences for the papers (R95)

Written 2026-12-23. Nothing is applied. `pairs.py` tries them on scratch copies.

**1. RP-382 (recount of RP-606), `manuscript.md`**

```text
OLD: cells should not change its stream (untested), while renaming a track or section changes its notes. A decompiler turns
NEW: cells should not change its stream (not tested on this build; on a later build, a9fe87a1e0, not gated, an exploratory check changed the TENSION of one section in 23 songs, and the notes of all 189 seed-dependent cells in the other sections stayed the same; `research-review-audit/named-follow-ups.md`), while renaming a track or section changes its notes. A decompiler turns
```

**2. RP-382 (recount of RP-606), `manuscript.md`**

```text
OLD: That edits to other track-section cells leave a cell's random stream unchanged is untested (Section 3.2)
NEW: That tools help a model diagnose or repair a score is untested (Section 7.2)
```

**3. E06 and RP-397, `manuscript.md`**

```text
OLD: 56 invalid edits are range checks; all controls ran before any lock existed, so false refusals are unmeasured; and
NEW: 56 invalid edits are range checks; all controls ran before any lock existed, so X4 does not measure false refusals under locks (RC1 entry E06 did later for one-note edits, 0 of 300; an exploratory check on another build found one command, `auto revise`, that wrongly refused all 28 songs when the lock was on another part; technical report Section 9.2, limitation 6); and
```

**4. E06, `technical-report.md`**

```text
OLD: one kind of valid edit. All controls ran before any lock existed, so false refusals under locks are untested. Scope:
NEW: one kind of valid edit. All controls ran before any lock existed, so X4 does not test false refusals under locks (RC1 entry E06 did later for one-note edits; Section 9.2, limitation 6). Scope:
```

**5. E06, RP-397 and RP-679, `technical-report.md`**

```text
OLD:    nothing about how often valid work is refused.
NEW:    nothing about how often valid work is refused. RC1 entry E06 later measured one narrow case: 0 of 300 allowed one-note edits beside a region lock were refused (Section 7.1). Two exploratory checks on another build (a9fe87a1e0, not gated; 28 made-up songs) add two cases. With a lock on another part, `auto revise` was wrongly refused on all 28 songs (fixed later). With the option `--merge-stale`, 53 of 53 late edits that shared no note with the first edit were accepted; without it, late edits were refused as designed (`research-review-audit/rp397-rp399-rp679-edits-and-diff.md`). Other edit kinds with a lock on another part were not tested.
```
