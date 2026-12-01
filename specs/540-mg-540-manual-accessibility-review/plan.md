# Implementation Plan: MG-540 Manual accessibility review

**Branch**: worktree branch (spec dir `540-mg-540-manual-accessibility-review`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Prepare the owner's Narrator and high-contrast walkthrough as a review document with scripts, an expected-announcement
table, record forms and a limitations list; keep it honest and current with two automated checks: a GUI test that
compares the expected-announcement table with the live studio, and a Python structure checker (with a negative
self-test) that refuses performed results without records, compliance claims and an empty limitations list.

## Technical Context

Docs plus one GUI test (C++20 /W4 /WX, Qt 6 Widgets/Test offscreen) and one Python 3 standard-library checker. No
product behaviour change, no core change, no network. The test reads the document from `MG_DOCS_DIR`.

## Design

1. **Review document** `docs/round3/evaluation/accessibility-review.md`:
   - Header: status (all pending), evidence class owner-walkthrough, how to start Narrator (Ctrl + Windows logo key +
     Enter, S411) and contrast themes (Settings > Accessibility > Contrast themes or left Alt + left Shift + Print
     Screen, new sources), MG-315 links (W7, A3, A4, A5, A6, A8).
   - Scripts `NR1` first song (MG-539), `NR2` tracks and layered roll note list (MG-530/531), `NR3` proposal review in
     the workbench (W3 subset), `NR4` alerts (MG-537), `NR5` keyboard reference (MG-538); `HC1` studio High contrast
     theme, `HC2` Windows contrast theme while running, `HC3` contrast theme with 200 % text size (MG-535). Each with
     `**Preconditions:**`, `**Steps:**` (numbered), `**Expected:**`, `**MG-315:**`, `**Features:**`,
     `**Evidence class:** owner-walkthrough`, `**Status:** pending`.
   - `## Expected announcements` table: `| Object name | Shell | Role | Accessible name | Scripts |`.
   - `## Automated evidence relied on` (labelled automated): MG-533 contrast audit, MG-532 non-colour cues, MG-528
     focus traversal, MG-529 naming, MG-539 first-run journey, this feature's announcement test.
   - `## Record form` (MG-315 fields plus Script, Windows build, Narrator version/voice) and naming rule.
   - `## Remaining limitations` table `| ID | Category | Limitation | Owner feature |`, categories automated-finding,
     platform, design.
   - `## Evidence status`.
2. **Test** `tests/gui/test_accessibility_review.cpp` (RUN_SERIAL): parse the table from the document; build the
   studio (studio2 and classic); open the keyboard reference (actionKeyboardReference) when rows need it; for each row
   whose shell matches, find the widget by object name, query its accessible interface, compare role (QAccessible::Role
   key name) and name; report every mismatch; require >= 20 rows and every script id NR1..NR5 used.
3. **Checker** `scripts/accessibility_review_check.py`: scripts NR1..NR5 and HC1..HC3 present with all fields; status
   `pending` unless a record `docs/round3/evaluation/records/<ID>-YYYY-MM-DD.md` exists with Status performed,
   Performer role `owner` or `P<n>` (+ `C<n>`), ISO date and hex revision; records validated even when not referenced;
   forbidden claim patterns (compliance, verification, MG-315 forbidden wording) outside the forbidden-wording section;
   limitations table has >= 1 row per category; MG-315 IDs referenced. `--self-test` builds bad fixtures in a temp
   folder and requires each to fail. CTest `governance.accessibility_review` and
   `governance.accessibility_review_negative`.
4. **Protocol link**: one line in `docs/round3/evaluation/protocol.md` pointing W7/A5/A6/A8 at the review document (no
   result change); records README names the NR/HC files.

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Red phase: checker and test run before the document exists. |
| VI Honest claims | Pass: everything pending; checker enforces it. |
| VII Provenance/privacy | Pass: sources S783/S784 (+S411); no personal data. |
| II Qt-free core | Pass: no core change. |

Post-design re-check: pass.

## Project Structure

```text
docs/round3/evaluation/accessibility-review.md
docs/round3/evaluation/protocol.md, records/README.md
scripts/accessibility_review_check.py
tests/gui/test_accessibility_review.cpp
tests/CMakeLists.txt (RUN_SERIAL, MG_DOCS_DIR, governance tests)
docs/round3/research/mg-540-manual-accessibility-review.md
```
