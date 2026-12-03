# Research: MG-614 Specialist roles in the AI song flow

No external sources were needed; decisions rest on the lab evidence and the existing code.

## Evidence

- docs/lab/engineering-plan.md EP-1: the generation specialists never run in the AI song flow; acceptance asks each named
  role to run at least once and proposals to still need approval.
- .autonomy/evidence/MG-607/real-claude-aisong and real-local-aisong READMEs: 6 provider roles, 22 (Claude) and 9 (Qwen)
  role calls of the 32-call budget, 1-2 proposals.
- docs/lab/p1/RESULTS.md: C1 critics staged no proposals; no role fixed missing bass, missing REGISTER or the looping hook.

## Decisions

1. **Role per slot** - Decision: rhythm/percussion → `rhythm_specialist`, form/genre → `form_specialist`. Rationale: the
   task plan (`roleForTaskKind`) already maps these kinds, so the adopted durable session has tasks for exactly these
   roles and MG-611 loop records land on them. Alternatives: all seven profiles (more steps and calls, two roles fighting
   over the drum track and the plan); percussion/genre (no task in the adopted session).
2. **Default session unchanged** - Decision: specialists are runnable but opt-in by role list. Rationale: CLI, MCP,
   Composer Session and existing fixtures keep their behaviour. Alternative: add to the default (changes every session
   log and budget split).
3. **Stage and order** - Decision: proposal stage after the theorist, order form, melody, bass, rhythm, orchestrator
   (task prerequisites). Alternative: a new "generation" stage (enum and persisted stage names would change).
4. **Per-track windows like MG-375** - Decision: one (track, section) window per role, disjoint. Rationale: MG-375 shows
   one track per task avoids merge conflicts; whole-song rewrites would conflict with each other (first wins).
5. **Provider use** - Decision: reuse `detail::providerCommentary` with a brief carrying the assignment and guard facts.
   Rationale: it already runs the MG-611 tool loop when tools are attached, validates and redacts output, and keeps
   provenance. Changes the model wants are made with the role's propose tool (staged like every proposal).
6. **Guard facts** - Decision: per-track symbolic numbers matching the P0/P1 guard table (range, stepwise, interval
   entropy, strong-beat chord tones, register overlap, length). Labelled as guards. Alternative: full metric registry
   (larger prompt; MG-620/621 own new metrics).
7. **Fallback proposal** - Decision: deterministic `regenerate_phrase` of the window when the specialist API returns no
   candidate. Rationale: every role with an unlocked track has output to judge; still only a proposal.
