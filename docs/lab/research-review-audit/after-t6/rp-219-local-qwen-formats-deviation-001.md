# RP-219 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any prompt slot was filled and before any call.
Doc-only research record.

- Applies to: `after-t6/rp-219-local-qwen-formats.md`, first committed in b1e5f72cf and byte-identical at e5f633a17,
  blob sha256 e8061cd3e5b9bd6ef6d5669d2651c7c1bf67aba003c5fe51e600d805e9590692.
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §6 (219-1..219-6) and §10 (X-1).
- Precedence: where this note and the protocol differ, this note governs. The protocol is not edited. Because §4's
  slots are still empty, the protocol at e5f633a17 and this note are drafts; the protocol is fixed only by the
  deviation 002 commit described in 219-1.
- Outcome-blind: the author did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log, any run
  folder or output, or any per-prompt result of RC1, T1 or any DEV run, and opened, listed or searched no held-out
  path. No model was called. Nothing was built or sent. 0 USD.

## 1. Fixes

### 219-1 (major): the 12 prompt slots fixed by a stated selection rule before the first call

Replaces §4's "12 DEV prompt ids from the lead's DEV tuning list, filled in before the commit".

1. The lead sends only three facts: the path of the DEV tuning prompt list file, the commit it is read at, and its
   blob sha256. The lead names no ids.
2. Research takes the first 12 prompt ids in that file's order, top to bottom. An id that belongs to an excluded set
   (holdout content, E63 held-out phrasings, the held-out part of the R6-141 set, the 400 USD study briefs) is skipped
   and the next id is taken; each skip is listed with its reason.
3. If fewer than 12 ids remain, the missing slots take the fixed briefs below in order (N1 first), each written as
   "Write a <style> piece in <key>, <meter>, <bars> bars, for <parts>". No brief is chosen by looking at any output.

   | Brief | Style | Key | Meter | Bars | Parts |
   |---|---|---|---|---|---|
   | N1 | pop | C major | 4/4 | 16 | piano, bass, drums |
   | N2 | folk | G major | 3/4 | 16 | guitar, melody |
   | N3 | jazz | F major | 4/4 | 12 | piano, bass, drums |
   | N4 | rock | E minor | 4/4 | 16 | guitar, bass, drums |
   | N5 | ambient | D minor | 4/4 | 24 | pad, piano |
   | N6 | electronic | A minor | 4/4 | 16 | synth lead, bass, drums |
   | N7 | waltz | B flat major | 3/4 | 24 | strings, bass |
   | N8 | blues | A major | 4/4 | 12 | piano, bass, drums |
   | N9 | hymn | E flat major | 4/4 | 16 | choir pad, organ |
   | N10 | march | D major | 2/4 | 16 | brass, snare, bass |
   | N11 | ballad | C minor | 4/4 | 16 | piano, strings, melody |
   | N12 | dance | G minor | 4/4 | 32 | synth lead, bass, drums |
4. The filled §4 table (12 slots, each with its id or brief and its source line) is committed as
   `rp-219-local-qwen-formats-deviation-002.md` before the first call, with a line stating that the person applying
   the rule had not seen any per-prompt result of RC1, T1 or any DEV run. That commit is the protocol sha; e5f633a17
   and this note are drafts.

### 219-2 (major): equal admission checks across formats

Adds a common outcome. For every format, each call reports two columns: "more than 0 notes" (as in §2) and "passes
MGL-level checks". "Passes MGL-level checks" means the notes the format yields are fed to the same released check and
realise path as MGL and pass its range checks, compile and realise more than 0 notes. For MGL the two columns use the
same path. C-FMT (Q3 vs Q1, Q4 vs Q1) is written on "passes MGL-level checks" only; "more than 0 notes" is reported
beside it, descriptive. If a format's converter cannot hand its notes to that path, its "passes MGL-level checks"
column is `not_run (no common check path)` and no C-FMT comparison is written for it.

### 219-3 (minor): closed list of rejection stages

`rejected (stage)` takes one stage from this closed list, in this order: envelope, parse, resolve, range, compile,
realise. A Q2 reply whose JSON envelope cannot be unwrapped (not one JSON object, or no single string field carrying
the payload) is `rejected (envelope)`. ABC and JSON replies use the same stages, with "parse" meaning the converter's
read.

### 219-4 (minor): fixed call order

Calls run prompt by prompt (slot 1 to 12); within a prompt, seed 11 then seed 12; within a prompt and seed, the cells
run in an order rotated by prompt: slot 1 Q1 Q2 Q3 Q4, slot 2 Q2 Q3 Q4 Q1, slot 3 Q3 Q4 Q1 Q2, slot 4 Q4 Q1 Q2 Q3,
then repeating from slot 5. A cell that is `not_run` is skipped in place; the order of the others does not change.

### 219-5 (minor): approximate interval and per-prompt counts

The Wilson interval per cell is labelled "approximate (12 prompts x 2 seeds, not independent)". Each cell also reports
admitted counts per prompt (0, 1 or 2 of 2).

### 219-6 (minor): restart and scope changes

- A quantisation change stops the run. Calls made before it stay under the first quantisation. The run restarts only
  under a new dated deviation that records the new quantisation; calls under it go in a separate table, never pooled
  with the first.
- A converter that ships after the protocol sha enters only by a dated deviation committed before any of its cells
  run; until then its cells stay `not_run (no released converter)`.

### X-1 (minor, cross-cutting): Report header commit rule

Replaces the header line "Protocol sha (research lead's commit of this file)". For RP-219 the header names: (1) the
protocol draft, commit e5f633a17 with the blob sha256 above; (2) the commit that adds this note, with its blob sha256;
(3) the deviation 002 commit (219-1), with its blob sha256, which is the protocol sha; (4) every later dated deviation
commit with its blob sha256. No edit to any of these files is allowed between the last of these commits and the first
call; a later change is a new dated deviation committed before the calls it governs, and calls already made keep the
versions they used.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 219-1 | major | fixed (selection rule now; the filled slots are committed as deviation 002 before the first call, owner research lead, input the lead's file path, commit and sha256) | §1, 219-1 |
| 219-2 | major | fixed | §1, 219-2: common "passes MGL-level checks" outcome for C-FMT |
| 219-3 | minor | fixed | §1, 219-3 |
| 219-4 | minor | fixed | §1, 219-4 |
| 219-5 | minor | fixed | §1, 219-5 |
| 219-6 | minor | fixed | §1, 219-6 |
| X-1 | minor | fixed | §1, X-1 (deviation 002 is the protocol sha) |

Counts: 6 findings (2 major, 4 minor) plus the shared X-1; 7 fixed; 0 rejected.
