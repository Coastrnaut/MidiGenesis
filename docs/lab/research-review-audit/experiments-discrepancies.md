# Experiments file discrepancies: checked at source

Research audit, 2026-12-09 (EST). Follow-up to
[experiments-inventory-draft.md](experiments-inventory-draft.md) (commit a20ebd4bc). Four discrepancies between
[../paper/experiments.md](../paper/experiments.md), [../paper/manuscript.md](../paper/manuscript.md) and the X
harness were checked at their source. Line numbers are for the research/paper worktree at a20ebd4bc.

Scope rules:
- `experiments.md` and `manuscript.md` were not edited. The fix texts below go into the draft, which replaces
  `experiments.md` at the cut.
- No folder under `out/` was opened. Run-output numbers rest on committed audit records that cite the hashed result
  files.

Summary:

| # | Discrepancy | Right source | Disposition |
|---|---|---|---|
| 1 | X4 velocity change | Harness (`exp/x4_run.py`) and manuscript line 500 | Fix `experiments.md` line 157; the draft now states it |
| 2 | X2 "5 of 23"; X5 "2,505 of 57,529 in 22 of 24" | Manuscript (both verified) | Add to `experiments.md`; the draft now states both with sources |
| 3 | `exp/briefs.json` hash | Committed blob and manifest agree | No repository fix; stale worktree copy; reader note in the draft |
| 4 | "Confirmatory" for X1-X7 | Plan (word banned) | Replace in `experiments.md` lines 15, 17, 185; draft line 29 fixed |

---

## 1. X4 velocity change

**Claim in `experiments.md` line 157:** "Every edit in every class is the same velocity change to one note, so the
classes differ only in the fault."

**Evidence (`docs/lab/paper/exp/x4_run.py`):**
- Lines 123-129, `velocity_edit`: `delta = rng.choice([d for d in range(-20, 21) if d != 0 and 1 <= old + d <= 127])`.
  The delta is drawn per case, is non-zero, lies in -20..+20, and keeps the new velocity in 1-127.
- The generator is `random.Random(20261203 + workspace index)` (docstring lines 11-12).
- `velocity_edit` is called for controls (line 204), stale edits (line 218) and locked edits (line 256).
- Invalid edits do not call it. Line 233 calls `apply_invalid` (lines 132-165), which sets one of 10 faults: pitch
  128 or -1, velocity 0 or 128, negative or zero duration, negative start, duplicate or unallocated note id, duplicate
  track id.
- The harness docstring (lines 10-11) also says "Every edit (all classes) is the same operation". The code does not
  bear that out for the invalid class.

**Which file is right:** the harness. Manuscript line 500 matches it ("by a random nonzero amount (-20 to +20, drawn
per case); the invalid edits injected one of 10 field or id faults instead"). `experiments.md` line 157 is wrong in two
ways: the change is not one fixed value, and the invalid class has no velocity change. Manuscript line 1985 repeats the
wrong wording; it is left to the manuscript owner (not edited here).

**Fix text for `experiments.md` line 157-158** (replace "Every edit in every class ... differ only in the fault."):

> Control, stale and locked edits each change one note's velocity by a random non-zero amount from -20 to +20, drawn
> per case and kept within 1-127 (`exp/x4_run.py` lines 123-129). Invalid edits make no velocity change; each injects
> one of 10 field or id faults instead (lines 132-165). So the stale and locked classes differ from the controls only
> in the fault.

**Draft:** section 3.4, X4, new bullet with the source lines; section 7 item 9 corrected.

---

## 2. Manuscript facts missing from `experiments.md`

### 2a. X2: 5 of 23 non-default genre names

**Manuscript:** line 479 (and 473, 714, 1804, 1937): the parser recognised 5 of the 23 non-default genre names.

**Evidence:**
- 6 of 24 prose briefs produced the requested preset at seed 1 (`experiments.md` line 54; `deviations.md` item 12,
  line 74).
- `exp/briefs.json` line 118: B12 asks for `progressive_trance`, the parser's default. It is the only brief with that
  preset (one match in the file). B12 counts as a hit without the genre being read.
- So 6 - 1 = 5 recognised, of 24 - 1 = 23 non-default names. The other 18 fell back.

**Which file is right:** the manuscript. `experiments.md` is not wrong, only silent on it.

**Fix text for `experiments.md`**, appended to the X2 post hoc bullet after "not genre." (line 56):

> One of the 6 hits is B12, which asked for the default `progressive_trance` (`exp/briefs.json`). So the parser
> recognised 5 of the 23 non-default genre names.

### 2b. X5: 2,505 of 57,529 events in 22 of 24 generated projects

**Manuscript:** lines 522 and 2027 (also 717).

**Evidence:**
- The fact audit recomputed it from `out/paper-exp/run1/x567_results.json` X5 rows (gen/ rows): events 57,529, lost
  2,505 (4.35%), 22 pieces with loss, minimum 24, maximum 302
  (`docs/lab/paper/archive/review-wave2/fact-audit-C.json` line 489). `fact-audit-D.json` lines 461-464 repeat it
  (median over 24 = 84.5; 1.83-6.20% of affected pieces) and note that 57,529 is the total of all 24 generated
  projects; the 22 affected hold 56,403.
- `x567_results.json` is hashed in `artifact-manifest.json` (line 58, cbe391ce...). The file was not opened here.
- Arithmetic check on committed text: 2,521 lost in total (`experiments.md` line 94, `deviations.md` item 14) minus 16
  in the fixture `02_long_watch` = 2,505 in generated projects.

**Which file is right:** the manuscript. `experiments.md` gives only the 2,521 total and the fixture and B01 counts.

**Fix text for `experiments.md`**, a new sub-bullet after line 94 ("... (16 in `02_long_watch`; 302 in B01)."):

> In the generated projects, 22 of 24 have such overlaps: 2,505 of the 57,529 canonical note events of all 24 projects
> (4.4%), 24 to 302 per affected piece.

**Draft:** section 3.4, X2 and X5 bullets now carry these sources. The X5 number is class H (recomputed from a hashed
result file), not S as the first draft said.

---

## 3. `exp/briefs.json` line endings

**First-draft claim:** the committed file matches its manifest hash only after LF normalisation.

**Evidence (run 2026-12-09 in this worktree):**

| Check | Result |
|---|---|
| `docs/lab/paper/artifact-manifest.json` line 16 | 3b1a61af473c1be0c3090b3daa37a0fc33b7ee4049acc3cdb88ad2ff5a124c72 |
| `git show HEAD:docs/lab/paper/exp/briefs.json \| sha256sum` (committed blob) | 3b1a61af... (matches) |
| `sha256sum` of the working-tree file | 6e44663ca11ef42f2f4fadb72d061c4967b72345ad0f4da223e1d29f6761f737 |
| Working-tree file with `\r` removed | 3b1a61af... (matches) |
| `git check-attr -a docs/lab/paper/exp/briefs.json` | `text: set`, `eol: lf` |
| `git ls-files --eol` | `i/lf w/crlf attr/text eol=lf` |
| `core.autocrlf` | true (system gitconfig) |

The rule is `.gitattributes` "docs/lab/paper/exp/briefs.json text eol=lf", added by commit f6e5d9cb1 (2026-12-05,
"chore(RP-180 #1): LF checkout for hashed lab MGL fixtures and paper experiment inputs"). The working-tree file dates
from 2026-12-02 23:46 EST, before the rule. Git does not rewrite an unchanged file when an attribute is added, so this
worktree kept its old CRLF copy. `exp/x12_analyze.py` is in the same state: blob 909c6c01... equals the manifest value
(line 23); the working copy is CRLF (e163b2e1...). All other files in `exp/` and `preregistration.json` are LF on disk.

**Which is right:** the committed file and the manifest agree. The first draft was wrong to say the committed file
needs normalisation. Only a stale working copy differs. No repository change is needed.

**What a reader must do to reproduce the hash:**
- On a fresh clone or a fresh checkout on any platform, `sha256sum docs/lab/paper/exp/briefs.json` gives 3b1a61af....
  The eol rule overrides `core.autocrlf`.
- In an older checkout where `git ls-files --eol` shows `w/crlf`, either hash the blob
  (`git show HEAD:docs/lab/paper/exp/briefs.json | sha256sum`) or delete the working file and restore it from git
  (`git checkout -- docs/lab/paper/exp/briefs.json`). Do not hash the CRLF copy.

**Fix text for `experiments.md`**, after the Briefs line (line 27):

> The manifest hashes the committed LF bytes. `.gitattributes` keeps `exp/briefs.json` LF in every checkout. In a
> checkout older than 2026-12-05, hash `git show HEAD:docs/lab/paper/exp/briefs.json` instead of the working file.

**Draft:** section 3.1 note and section 7 item 11 rewritten. Side note for engineering or the manifest owner (no
action taken): manifest keys for `exp/*.py` use a backslash path (`docs/lab/paper/exp\\x12_analyze.py`), so a
reader on Linux or macOS must map the separator.

---

## 4. "Confirmatory" for X1-X7

**Evidence:**
- `experiments.md` line 15: class "**Confirmatory (this paper, preregistered, offline)**" for X1-X7.
- `experiments.md` line 17 ("never confirmatory") and line 185 ("not confirmatory") use the word in negated form.
- [rev06-16-internal-paper-plan.md](rev06-16-internal-paper-plan.md) line 73 (section 2.1): "Words banned in the whole
  internal paper: "confirmatory", ...". Lines 75-77 add that registered results are reported as exploratory
  associations.
- The first draft itself used the word at line 29 ("No X1-X8 number is confirmatory").

**Which file is right:** the plan. The ban covers every use, negated ones included.

**Fix text for `experiments.md`:**
- Line 15, class cell: replace "**Confirmatory (this paper, preregistered, offline)**" with "**Exploratory and
  descriptive (this paper; fixed in an internal plan before the run; offline)**".
- Line 17, status cell: replace "; never confirmatory" with "; never a test of a claim".
- Line 185, heading: replace "(not confirmatory; one run per cell)" with "(exploratory only; one run per cell)".

**Draft:** line 29 now reads "Every X1-X8 number is exploratory and descriptive." Section 7 item 1 cites the plan line
and lists all three `experiments.md` lines.
