# REV-06 leftovers: change log (2026-12-09)

Scope: rows 1.2-1, 5.1-a, 5.1-b and 5.5-a of [rev18-reconciliation.md](rev18-reconciliation.md), against
[../research-review.md](../research-review.md) sections 1.2 item 1, 5.1 and 5.5. Only `docs/lab/paper/manuscript.md`
was edited. Line numbers are those of the edited file.

## Already done before this pass

| Row | What was already there | Where |
|---|---|---|
| 5.1-a (title) | Short title "MidiGenesis RC1: an internal exploratory report on a plan-to-MIDI system"; the long earlier title kept as a note | lines 3, 5-6 |
| 5.1-a (status) | "Internal RC1 exploratory research. Not for submission." banner and Status paragraph | lines 1, 8-17 |
| 1.2-1, 5.1-b (partly) | Intro paragraph "What this report answers, and what it does not", with both questions in one paragraph | old lines 74-85 |
| 5.5-a (partly) | Section 7.1 states the principal positive and negative findings side by side | Section 7.1 |

## Changes

| # | Row | Lines (new) | Old | New |
|---|---|---|---|---|
| 1 | 5.1-a | 22-24 | Abstract opened with "This is an internal exploratory report, not for submission. The registered primary question asks whether combining ..." | Abstract opens with the problem: the ways language models write music (every note, generator attributes, code, score edits, a plan expanded by engines; Section 2), and that among the sixteen systems compared these choices are rarely tested for validity, control and repeatability apart from listening quality (restates the Introduction's first paragraph). Then "The registered primary question asks whether combining ...". The "not for submission" status stays in the banner and the Status paragraph. |
| 2 | 1.2-1, 5.1-b | 30-31 | "What follows describes one system and what its deterministic substrate did with plans it was given." | "The question this internal report does answer is descriptive: what one system's deterministic substrate did with plans it was given." (open question in abstract paragraph 1, answered question in paragraph 2) |
| 3 | 5.5-a | 47-49 | Abstract paragraph 2 ended on the positive take-home ("... repeatable on one machine and build, and inspectable.") | Adds: "The main negative result stands beside it: validated is not realised. 79 of 183 replayed plans held constructs the compiler validates but does not generate, and only 2 of 24 generated projects roundtripped exactly, because the engines emit same-pitch overlapping notes (Sections 5.5 and 5.8)." Counts from Sections 5.5, 5.8 and 7.1. |
| 4 | 1.2-1, 5.1-b | 74-91 | One paragraph mixing the registered comparative question, the arm C/D contrast and the narrower answered question | "The two questions are stated apart." Three labelled items: **Answered here (descriptive)**; **Open (deferred)**, the registered primary question quoted unchanged, not answered, 400 USD study does not test it; **Registered contrast held for RC1 (exploratory)**, arm C against arm D, held in Section 6, not an answer to the open question, with the placeholder **[post-run: arm C against arm D exploratory estimate, interval, n and cost per arm, from Section 6, SLOT G.]** The literature sentence follows unchanged. |
| 5 | 5.5-a | 128-132 | Thesis paragraph stated only the positive result | New paragraph **Main negative result** beside the thesis: 79 of 183 replayed plans held constructs the compiler validates but does not generate (5.8); only 2 of 24 generated projects roundtripped exactly because of same-pitch overlaps (5.5); the rule parser fell back to its default genre for 18 of 23 non-default names (5.2). Placeholder **[post-run: any RC1 negative result of comparable weight, from Section 6, or a statement that none was found.]** |

No result was invented. Every number in the new text already appears in Sections 5.2, 5.5, 5.8 or 7.1. No new source
or citation was added. The phrase "which MIDI cannot represent" (open under REV-17) was not used.

## Constraint checks after editing

| Check | Result |
|---|---|
| CRLF kept | 1424 CR, 1424 LF (every line CRLF) |
| Exactly one "## 5. Results" | 1 |
| `r6:` / `<!--` / `[@` | 0 / 0 / 0 |
| `doi:` | 73 (unchanged) |
| `arXiv:` | 85 (unchanged) |
| New claims without a source | none |

## Status of the rows

1.2-1, 5.1-a, 5.1-b and 5.5-a: done for wording. The two `[post-run: ...]` placeholders are filled from the RC1 run
outputs at the closeout (REV-11).
