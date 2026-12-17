# Acceptance Requirements Quality Checklist: MG-3628

**Purpose**: Requirements quality for independent acceptance and the stage-4 sound decision (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

## Thresholds and identity

- [x] CHK001 Are the pass thresholds stated numerically, including how exact ties are treated? [Clarity, Spec FR-2, Edge cases]
- [x] CHK002 Is it explicit that both gains are measured against both the step and the trusted original? [Completeness, Spec FR-2, Scenario 2]
- [x] CHK003 Are the identity rules (hook intervals and timing, 15 ms non-hook limit, attack identity) stated with numbers? [Clarity, Spec FR-3]
- [x] CHK004 Is independence defined (separate process, files on disk, recorded contract only)? [Clarity, Spec FR-1]

## Sound decision

- [x] CHK005 Are the audibility thresholds of decision 110 written out? [Completeness, Spec FR-5]
- [x] CHK006 Is the outcome with missing host evidence defined as pending, distinct from pass and measured failure? [Consistency, Spec FR-6, SC-3]

## Records and coverage

- [x] CHK007 Are the separate title states named and is the installed state protected? [Completeness, Spec FR-7, SC-3]
- [x] CHK008 Are each non-pass verdict and its cause covered by a named fixture? [Coverage, Spec SC-1, SC-2]
- [x] CHK009 Is the one-ID rule and the handling of corrections stated? [Clarity, Spec FR-4]
- [x] CHK010 Are dependencies on MG-3621, MG-3624, MG-3625, MG-3607, MG-3627, MG-3608 and F27 documented? [Dependencies, Spec Assumptions]

## Re-run 2026-12-16: owner decisions 128 and 130-136 (known deviation)

- [x] CHK011 Is FR-3 consistent with decision 128 (hook and lead re-pitch, register, timing and length allowed; timing-only gains count), so that exact hook intervals and the 15 ms limit are no longer blocking conditions? [Conflict, Spec FR-3]
- [x] CHK012 Is the hook identity check defined as report-only (decision 136: a lead rewrite that loses the hook still counts)? [Consistency, Spec FR-3]
- [x] CHK013 Is the term-set rule of decision 134 stated precisely: the full `analyze --all` known set of the final file equals O's, and which other comparisons (scorer CHART and MIDI sets against the parent) must also match? [Clarity, Gap]
- [x] CHK014 Are the byte rules defined: comment-only rewrites never block (130), TAKE lines restating existing notes are allowed (132), and a V3's recorded spans authorise its own edits (133)? [Completeness, Gap]
- [x] CHK015 Is the listening scope (eligible and suppressed counts) defined as report-only (131)? [Completeness, Gap]
- [x] CHK016 Is the receipt trigger defined as a velocity below the parent's or O's lane minimum (decisions 108 and 110), with zero receipts needed otherwise? [Clarity, Spec FR-5]
- [x] CHK017 Are the four reference reproofs (146-s002, 073-s002, 060-s003, 154-s006, all strict pass) named as acceptance, with private evidence committed only as hashes? [Coverage, Gap]
- [x] CHK018 Is a multi-step chain covered (final against the immediate parent and against O, no summing of step deltas)? [Coverage, Spec FR-2]
- [x] CHK019 Are "inconclusive" and "error" distinguished (unreadable or stale inputs versus a lost or incomparable metric)? [Clarity, Spec Edge cases]
- [x] CHK020 Is the delivery form consistent with owner decision 109 (Python only under scripts/experiments) and with the plan's command? [Consistency, Plan]
