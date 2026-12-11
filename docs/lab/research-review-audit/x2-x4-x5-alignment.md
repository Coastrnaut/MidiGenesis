# X2, X4 and X5 alignment with experiments.md (2026-12-09)

Reference: `docs/lab/paper/experiments.md` at research/paper d0266fbfe (sections 4.2-4.5 and 9).

## Facts checked against the cited sources

| Fact | Source checked | Result |
|---|---|---|
| X4: control, stale and locked edits change one note's velocity by a random non-zero delta in -20..+20, kept within 1-127 | `exp/x4_run.py` lines 123-129 (`velocity_edit`), called at lines 204, 218, 256 | Matches |
| X4: invalid edits make no velocity delta; each injects one of 10 faults | `exp/x4_run.py` lines 132-165 (`apply_invalid`), called at line 233; `INVALID_TYPES` lines 45-48 | Matches. Note: two of the 10 faults (`velocity_0`, `velocity_128`) set the velocity field to an out-of-range value. That is the fault, not a velocity edit, so "no velocity change" holds in the sense used |
| X2: B12 asked for the default `progressive_trance`, so 5 of 23 non-default names recognised | `exp/briefs.json` line 118 (12th brief, the only `progressive_trance`); `archive/review-wave2/fact-audit-C.json` line 324 and `fact-audit-D.json` line 164 (B12 among the 6 prose matches) | Matches |
| X5: 22 of 24 generated projects lost events, 2,505 of 57,529 (4.4%); 57,529 is all 24 projects | `archive/review-wave2/fact-audit-C.json` lines 484-492 (C-043) and `fact-audit-D.json` lines 456-464 (D-041) | Matches (2,505 / 57,529 = 4.35%) |

The code and records agree with experiments.md. No disagreement found.

## technical-report.md edits

| Location (by content) | Before | After |
|---|---|---|
| Section 6.5 X5, first paragraph | "That is 2,505 of their 57,529 canonical note events (4.4%)" | "That is 2,505 of the 57,529 canonical note events of all 24 projects (4.4%)" |

Reason: "their" could be read as the 22 affected projects (they hold 56,403 events). The fact audit D-041 flagged it.
The next line was reflowed to keep the wrap width. LF line endings kept.

Checked and already correct, no edit:
- Section 6.4 X4 opening paragraph ("each changed one note's velocity by a random nonzero amount (-20 to +20, drawn
  per case and kept within 1-127). Invalid edits made no velocity change. Instead they injected one of 10 field or id
  faults"). Table T4 and the "Stale" bullet ("one velocity change") agree.
- Deviation 12 (X2 genre fallback), the material paragraph in section 5 ("mapped 18 of the 23 non-default genre
  names"; "19 of the 24 seed-1 prose projects"), Table T2 row "5 of 23 non-default", the section 6.2 post hoc genre
  paragraph (B12), and limitation 2. 18 + 5 = 23 and 18 + 1 (B12) = 19 are consistent.
- Section 6.5 Table T5 and the "What is lost" paragraph (2,521 total; 16 in `02_long_watch`; 2,521 - 16 = 2,505).

The earlier pointer to a "line 1985" X4 wording does not resolve: technical-report.md has 1,859 lines, and no X4
wording that conflicts with the code was found by content search ("same operation", "only difference", velocity
wording). The only "same operation" text left is the harness docstring quoted in experiments.md.

## manuscript.md fixes pending (not edited; another agent owns the file)

Line numbers are from manuscript.md at d0266fbfe. Locate by the quoted text.

1. Section 5.5 X5, line 549.
   - Find: `in 22 of 24 generated projects: 2,505 of 57,529 note events (4.4%), 24 to 302`
   - Replace: `in 22 of 24 generated projects: 2,505 of the 57,529 canonical note events of all 24 projects (4.4%), 24 to 302`
   - Reason: same ambiguity as the technical report ("57,529" is all 24 projects, not the 22 affected).

2. Section 5.4 X4, lines 527-528.
   - Find: `stale and locked edits each changed one note's velocity by a random nonzero amount (-20 to +20, drawn per case); the`
     `invalid edits injected one of 10 field or id faults instead.`
   - Replace: `stale and locked edits each changed one note's velocity by a random nonzero amount (-20 to +20, drawn per case and`
     `kept within 1-127); the invalid edits made no velocity change and injected one of 10 field or id faults instead.`
   - Reason: states the 1-127 bound and the "no velocity change" fact as experiments.md and the code do. The current
     text is not wrong, only less complete.

Checked and already correct in manuscript.md, no fix needed:
- Line 355 (Table, "18 of 23 non-default names in X2"), Table 3 line 500 ("5 of 23 non-default"), lines 504-506 (B12;
  "recognised 5 of the 23 non-default genre names"), line 744, line 747 ("22 of 24 projects"), line 870, line 1013
  ("19 of 24 pieces on one preset"), line 1031.
