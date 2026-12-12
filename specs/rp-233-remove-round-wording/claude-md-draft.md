# RP-236 draft: CLAUDE.md "Research lead" section (draft only; CLAUDE.md not edited)

To be applied, if confirmed in the lead session with the owner's words (CLAUDE.md change rule), in its own commit that
touches only this section. Owner basis (2026-12-10, PM relay, verbatim): 18:14 "its needs to remove all mentions of
rounds and things from tests and source code and documentation. we dont work in rounds anymore, its just current
engineering work and the feature backlog, that is a big part of the refactor and simplification"; 18:15 "All live
files; frozen kept (Rec.)".

Lines that change (current text -> proposed text); all other lines of the section stay as they are:

1. "Proposals stay backlog until the owner starts the next round." ->
   "Proposals stay in the feature backlog until the owner schedules them."
2. "hand each verified, actionable finding to the engineering session right away as a task: ... and a suggested
   placement (chore now, new Round 6 MG id, or owner decision). Add Round 6 items to the plan generator too, ..." ->
   "... and a suggested placement (chore now, new MG id in the feature backlog, or owner decision). Add new backlog
   items to the plan generator too, ..."
3. "(paper narrative, Round 7 draft, reproduction plan, limitation wording, literature)" ->
   "(paper narrative, backlog drafts, reproduction plan, limitation wording, literature)"
4. "(lesson 2026-12-06: a generator rule change dropped recorded predecessors of MG-728 and failed gate BL)" -> unchanged
   (dated lesson, no round word).

Kept on purpose: `docs/lab/round6/paper-code-mismatches.md` (a path; RP-234 lists it as not movable).

Check: the emulation finds no live planning "round" in the proposed lines; the only remaining hit in the section is
the path above.
