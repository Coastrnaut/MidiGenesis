# RP-236: proposed wording for CLAUDE.md's research section

Research draft, 2026-12-10 (EST). **Proposal only**: CLAUDE.md was not edited and nothing was committed. The research
lead applies it in its own commit (CLAUDE.md alone, research section only) after RP-233 is recorded done, and the
change is confirmed in the lead session per the CLAUDE.md change rule.

Drafted against research/paper commit `aae322e6076004ca575487186bb9f6723419a1eb`. If the section's text at apply time
differs from that commit, redraft first.

Owner basis (verbatim, PM relay):
- O-18:14 (2026-12-10 18:14 EST): "its needs to remove all mentions of rounds and things from tests and source code and
  documentation. we dont work in rounds anymore, its just current engineering work and the feature backlog, that is a
  big part of the refactor and simplification"
- O-18:15 (2026-12-10 18:15 EST): "All live files; frozen kept (Rec.)"

## 1. Proposed text

Replace everything from the heading "## Research lead" up to (not including) "## Resume" with:

```markdown
## Research lead (owner, 2026-12-02; this section is owned by the research session)
- Section ownership (owner, 2026-12-03): CLAUDE.md serves both sessions. The research session edits only this
  section; engineering edits every other section. Each change is a small commit touching CLAUDE.md alone, reaching
  main between gates. A change needed in the other side's section goes to that session as a message.
- A separate research lead session studies how AI (in-app Claude API and local Qwen, and Claude Code over MCP/CLI)
  uses MidiGenesis to make strong songs and albums as MIDI. It develops strategies and plans for engineering to
  implement, including the full-song and album production strategy with Claude and Qwen.
- Research never implements product changes (no src/, CMake, presets, tests, specs or MG IDs). It runs the existing
  binaries, writes measuring scripts, MGL test songs, listening sets and write-ups under `docs/lab/` (large audio in
  the gitignored `out/`), and sends proposals with evidence and acceptance criteria to the engineering session.
  Proposals stay in the feature backlog until the owner schedules them.
- Research uses parallel subagents for independent experiments, commits and pushes its docs per task, spends no
  provider budget without a new owner-approved cap, and leaves in-flight engineering files and LM Studio runs alone.
- Blind A/B listening: randomized order, answer key kept outside the listening folder, metrics treated as guards
  rather than quality judgements.
- Keep research agent slots full (owner, 2026-12-03): run every independent research ledger feature in parallel
  (one agent per claim, disjoint files), refill at every agent notification, and never sit idle while
  `docs/lab/paper/ledger.json` has open features. Doc-only research agents are not bound by the engineering
  build-slot cap.
- Offload findings to engineering (owner, 2026-12-04): as research runs and new findings arise, hand each verified,
  actionable finding to the engineering session right away as a task: the finding, evidence (file:line, numbers, report
  path on research/paper), the proposed change, an acceptance test and a suggested placement (chore now, a new MG id
  in the feature backlog, or owner decision). Add the new items to the plan generator too, and reflect landed commits
  in the paper's post-pin table and `docs/lab/round6/paper-code-mismatches.md`. Research still never implements
  product changes.
- Stay busy while waiting (owner, 2026-12-06: "stay busy, start work on other things while waiiting"): when a task
  waits on engineering shas, gates or the candidate SHA, list what is blocked and start the next unblocked research
  task in the same turn (paper narrative, feature backlog drafts, reproduction plan, limitation wording, literature).
  Never end a turn only to wait. Pick up pending verifications when their shas arrive. Freeze, no-peek and role limits
  still hold.
- Before asking engineering to merge research commits that touch the plan generator or other governed docs, run the
  governance and docs tests (the same test command the engineering gate rule above runs after each merge; it becomes
  engineering's named command from MG-1164 when that exists) against the merged result (lesson 2026-12-06: a generator
  rule change dropped recorded predecessors of MG-728 and failed gate BL). Run it only through the build token, at
  below-normal priority (owner 2026-12-06: "tell research not to run governvnsce and doc checks eithout taking  b build
  token"): wrap the test command as `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c
  "start /belownormal /wait /b <test command>"`, with `-DMODE=try` to keep doing doc work while every token is taken.
- PDF cache (owner 2026-12-06): `docs/lab/pdf` holds all cached PDFs (and their text extracts) in one flat folder,
  no subfolders; tools write there flat (`downloads.py` by basename; `build_sources.py` refuses a nested folder).
  Give new files unique names (a claim or topic prefix in the name, not a folder), and update references when a
  file moves. A private copy of the PDFs is kept in the private GitHub repo MG-doc.
- Steering through the PM (owner 2026-12-08): all steering runs through the PM session under steer.md §10. Research
  reports to the PM (owner 2026-12-09: "resume full working with 6 to 8 agents", doc-only agents, no builds or tokens during the runs). It keeps its own verdicts: certificate B on the exact
  candidate SHA, the FZ rulings and the run-readiness matrix. Approvals are still relayed verbatim with the time.
```

## 2. Change table

Bullets are numbered 1-11 in order. Bullets 1, 2, 4, 5, 6, 10 and 11 are unchanged.

| Bullet | Current wording (place) | New wording | Reason |
|---:|---|---|---|
| 3 | last sentence: proposals wait until the owner starts the next round | "Proposals stay in the feature backlog until the owner schedules them." | live planning round word; owner's term "the feature backlog" |
| 7 | suggested placement list: a new MG id named after a round | "a new MG id in the feature backlog" | live planning round word |
| 7 | "Add ... items to the plan generator too", items named after a round | "Add the new items to the plan generator too" | live planning round word |
| 8 | example list: a draft named after the next round | "feature backlog drafts" | live planning round word |
| 9 | the governance and docs test command typed in full, with a test-selection pattern | named in words, pointing to the engineering gate rule's command and to MG-1164's named command | no typed pattern (owner, 2026-12-10 18:11 EST) |
| 9 | wrapper command ending in "ctest ..." | same wrapper with `<test command>` | follows the row above; no pattern |

Bullet count: 11 before, 11 after. No rule added or dropped.

## 3. Kept names (historical, not live planning)

| Text | Kind | Reason |
|---|---|---|
| `docs/lab/round6/paper-code-mismatches.md` | path | file name; RP-233's allow-list keeps it (gated-spec name); renames are RP-234's job |
| dated owner quotes in bullets 8, 9 and 11, kept word for word with their spelling | quote | dated owner words (O-18:15 "frozen kept") |

No other round word remains in the proposed text.

## 4. Draft commit message (for the research lead)

```text
CLAUDE.md research section: feature backlog terms, no typed test pattern (RP-236)

Rewords the research section only. Live round wording becomes the feature backlog or a new MG id; the governance and
docs test step names the tests in words and points to the engineering gate rule's command (MG-1164's named command
later). Dated owner quotes and the round6 mismatches path stay. 11 bullets before and after.

Owner basis (PM relay, 2026-12-10):
18:14 EST: "its needs to remove all mentions of rounds and things from tests and source code and documentation. we dont work in rounds anymore, its just current engineering work and the feature backlog, that is a big part of the refactor and simplification"
18:15 EST: "All live files; frozen kept (Rec.)"
```

No attribution lines (CLAUDE.md hard rule).

## 5. Apply check list

- [ ] RP-233 recorded done; its allow-list still keeps the round6 mismatches path.
- [ ] The section at apply time matches commit `aae322e60`; otherwise redraft.
- [ ] The commit touches CLAUDE.md alone, and only lines between "## Research lead" and "## Resume" change.
- [ ] The commit message quotes 18:14 and 18:15 word for word.
- [ ] The lead session confirms the change; record the time.

## 6. Note for engineering (not part of this change)

Engineering's sections of CLAUDE.md have 46 lines with a round word at the drafting commit. They belong to B30
(engineering, no MG id yet); this file does not propose wording for them.
