# Helping the AI write MG Chart: tools, checks and repairs (research proposal, 2026-12-14)

Research lead. A proposal for engineering's backlog; the owner decides what starts. Nothing here is implemented by
research. All experiment results are exploratory (one model, development prompts), not evidence.

## 1. What we know

### From the experiments (rulings §245 to §248, §250)

| # | Finding | Number |
|---|---|---|
| E1 | Offering tools beat writing notes directly, on plan acceptance (a process outcome, not music quality). | RR-1 +0.30 (90% CI 0.16 to 0.43); P3 +0.33 (0.24 to 0.42); T1 replicated |
| E2 | On the benchmark, most direct-writing failures named a harmony the plan had not declared (86 of 114). **Limit (§250.6):** on the product's song path no first reply had that fault; there the first-reply faults were range against role (29 of 230), unknown instrument (9) and syntax (3). | §246; §250 |
| E2b | Long answers get cut: 69 of 230 first song replies hit the output limit. Repairs tend to write a new plan rather than edit the old one; 9 repaired plans still had a fault, some of them new. | §250.3, §250.4 |
| E3 | Tool sessions failed when they ran out of tool calls, not because the tools misled them. | every failed tools cell stopped at the limit of 6; at 12, 1 of 90 failed; T1b: "12 supports a default change" |
| E4 | Long single answers get cut off. | most of protocol F's failures were plans cut at the output limit |
| E5 | Giving the later roles more tools did not show a difference. | O vs O-min: every interval includes 0 |
| E6 | Untested so far: whether located repair feedback beats a bare verdict, and whether scoped edits beat whole rewrites. | RP-240 rule 13; RP-241 rules 1, 9 |
| E7 | Effort: plans accepted on the same 30 briefs were low 19, medium 28, high 30 (effort mixed with time). | songwriter-guide.md:137 |
| E8 | Plan stops come from briefs, not seeds: with an 8,192-token plan limit, 32 of 136 songs stopped, 26 of them from 5 of 20 briefs. Role answers at 1,500 tokens failed less than at 400 (failed share 0.45 lower), but T2's own rule was not met. | songwriter-guide.md:138, 145-146 |
| E9 | Cost: tools 0.393 against 0.190 USD per accepted plan (54/60 against 35/60). A finished AI song costs about 0.70 USD (0.77 with failed tries). | songwriter-guide.md:140, 151 |
| E10 | RP-031: the role route (arm C) beat one plan with one repair (A) and a 2-turn tool loop (B). Against the best of ten plans at about the same cost (D), no difference was shown (20 of 30 briefs tied; the test was weak). | v2/rp031-report-v2.md:431-455 |
| E11 | Melody craft (offline trial): first AI drafts were arpeggios; THEMEs loop blindly over the harmony; registers must be planned across the whole mix. | songwriter-guide.md:287-300 |
| E12 | Metric guards: the key check reads a song with no notes as C major; melody metrics read only the first LEAD track; composites are gameable; analyze without --weights uses the wrong preset. | songwriter-guide.md:109-127 |
| E13 | Not measured at all: CLI arm against API arm (no CLI cell ran in RC1; the 400 chart songs have no API twin), and located critique against a bare verdict. | closing records §1d; RP-241 rule 9 |
| E14 | Rules for designing any such study: roles (RP-239), plan versus direct notes (RP-240), repair (RP-241), tool grounding (RP-242). | docs/lab/paper/rules/RP-723-rules.md#rp-239 (sections 2.1 to 2.4) |

### From the MG Chart album pipeline (Claude Code CLI, 400 songs, no API spend)

| # | Finding | Source |
|---|---|---|
| C1 | All 400 songs were delivered. 4 were held first: 3 for unreadable or uneven lines (5, 14 and 74 lines) and 1 for a main riff too close to an earlier song (likeness 86%). | funk and industrial `cli/status.tsv`, `factory.log` |
| C2 | Each song is one long answer in one turn: 42k to 57k output tokens and about 400 to 575 s (funk pilot). The critic revision also asks for the complete song again. | funk `NOTES.md`; industrial `PROMPT-REVISION.md` |
| C3 | The model drifted into readings the grammar did not define: chords in brackets inside `N`, a mark after an `M` length, `O` in drum grids. The builders were made lenient instead of refusing. | funk `NOTES.md` 20:36, 21:07 |
| C4 | The recurring error class is bookkeeping: whole bars per line, as many notes as hits, all bars covered. The revision prompt asks the model to check exactly these by itself. | industrial `PROMPT-REVISION.md` |
| C5 | Some repairs were made outside the model by scripts (bends, lengths); 3 industrial replies were repaired before delivery. | industrial `fix_bends.py`, `fixlen.py`; `reply-original.txt` count |
| C6 | MidiGenesis can now read MG Chart itself. It gives diagnostics with line and byte spans, expands to notes and checks parity, and MG-3573 keeps untouched text when one occurrence is edited. The AI has no chart tool yet: only `studio chart manifest`, `corpus` and `parity` exist. | MG-3570 to MG-3574 on integ/build-1000 |

## 2. What they say together

1. The chart errors (C4) are the kind that a checker finds exactly and the model finds unreliably. E1 says that
   checking with tools helps. So the model should get the checker, not a reminder to check.
2. Writing a 50k-token song in one answer (C2) is the setting where E4's cut-off risk is highest. Rewriting the whole
   song for a revision repeats that risk and can change bars nobody asked to change.
3. MG Chart has `KEY` but no declared chords per section, so nothing checks that the bass and the sequencer follow the
   chords, as the revision prompt asks. The undeclared-harmony fault (E2) is benchmark-only, so this rests on C4, not on
   a measured product benefit. Range against role and unknown names are the faults on the product path, and F1 must check them first.
4. The model's own variants (C3) are predictable. Accepting them silently in one builder makes the language
   depend on who builds it.
5. A tool loop needs room (E3); more tools for later roles did not help (E5). So keep a small set of tools and give
   them enough calls.

## 3. Proposed features (for engineering, new ids; the owner decides)

| # | Feature | Kind | Grounded in |
|---|---|---|---|
| F1 | **Chart check tool** (`chart_check`, MCP and `studio chart check`): read-only. Returns every located problem (line, span, code, wording), range against lane and unknown names first (E2 limit) and a per-pattern count of hits against notes and bars filled. Also a short summary: sections and bars, lanes used, chords per bar where declared. | read, analyse | C4, C6, E1 |
| F2 | **Located repair loop**: check, then a repair turn that sends only the failing lines and their codes, then check again. At most 2 repair turns. Keep the best version. Record the diagnostics sent each turn. Uncertain requests are never resent. | workflow | C4, E6, RP-241 rules 6, 7, 10 |
| F3 | **Scoped chart edits** (`chart_patch`, propose-only): replace one `PAT` block or one `SECTION` block through MG-3573's occurrence-local edit. The result is a staged proposal with the lock checks, which the person accepts. Revisions send the changed blocks instead of the whole song. | propose | C2, E2b, E4, MG-3573 |
| F4 | **Declared harmony** (lower priority; no measured product benefit, §250.6): an optional `CHORDS` line per section (bar ranges and chords). F1 then checks that the bass and sequencer lanes sit on chord tones where they land on strong beats. This is a new dialect version; the frozen dialects that the 400 songs use stay unchanged for parity. | language, check | C4 (E2 is benchmark-only) |
| F5 | **Named variants**: the three lenient readings become documented, versioned grammar. A formatter (`chart_format`) rewrites any other known variant into the canonical form and lists each change it made, so nothing is fixed silently. The bend and length fixes move into it as reported normalisations. | language, tool | C3, C5 |
| F6 | **Analysis through MGL**: expand a chart into the workspace so that the existing read-only tools (harmony, sections, metrics, likeness to earlier songs) can critique it. A likeness check runs before delivery. | read, analyse | C1 (likeness hold), C6 |
| F7 | **Tool-call budget of 12** for chart sessions, under the pending owner decision on the default (MG-1812). The run record states the limit and how many sessions stopped at it. | setting | E3, RP-242 rule 4 |

What not to do, from the experiments:
- Do not add per-role persona prompts or more tools for later roles; E5 and RP-239 rule 7 show no gain.
- Do not let a check tool judge the music. Every outcome below is a process outcome.

## 4. How to test it (offline first; no spend without the owner)

1. **Baseline, free.** After the gate, MG-3574's corpus run gives `raw_first_pass` for all 400 songs: how many raw
   replies rebuilt the delivered music without any repair. Research reads it and fixes it as the baseline before any arm runs.
2. **Planted faults, free.** Plant the C3 and C4 error kinds into copies of 20 delivered charts. F1 must locate every
   planted fault with no false alarm on the untouched copies.
3. **Small CLI study, only on the owner's start** (Claude Code CLI arm, under the 2026-12-11 and 12-13 conditions;
   its own arm, never pooled with API cells). There are three arms on the same briefs, model, effort and call
   budget:
   - (a) one answer, as the factory does;
   - (b) one answer plus F1 and up to 2 located repair turns (F2);
   - (c) for critic revisions, F3 scoped edits against a whole rewrite.

   The primary outcome is the share of songs that pass F1 with no human or script repair. Beside it: tokens and time
   per accepted song, repair turns used, and for (c) the bars changed outside the named blocks. Equal budgets, paired
   by brief, intervals as in §246; no music-quality or listening claim.

## 5. Decisions for the owner

1. Put F1 to F7 into engineering's backlog as new ids. Suggested order: F1, F5, F2, F3, then F4, F6, F7.
2. Allow the free steps 4.1 and 4.2 after the gate.
3. Whether step 4.3 runs, and in which lane (the Jan 1 lane or later). This needs the owner's start and a cap.
