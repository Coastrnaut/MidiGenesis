# Session resume prompts

These are resume prompts for the long-running Claude sessions that run MidiGenesis Round 6. Each one starts a
fresh session, or recovers one after a context compaction, without rebuilding the state from scratch. Paste the whole
file as the first message of the new session.

| File | Session | Owns |
|---|---|---|
| [engineering-lead.md](engineering-lead.md) | Engineering lead | Build slots, merges, gates, ledger records, pushes, CI |
| [research-lead.md](research-lead.md) | Research lead | Experiments, red teams, verification, the paper (research/paper worktree) |
| [project-manager.md](project-manager.md) | Project manager | Coordination, owner decisions, red-team follow-through, heartbeats, ETA |
| [build-engineer.md](build-engineer.md) | Build engineer | Build, test and cycle-time measurement, speed-up proposals, build tooling |

Written 2026-12-06 at about 5 PM EST. The state described is the state at that time: check the live sources each
prompt names before acting. The authoritative rules are in CLAUDE.md, `.specify/memory/constitution.md` and the
active plan `docs/lab/engineering/autocreator.md`; these prompts only point at them.

Rules that hold for every session:

- No co-author or AI attribution anywhere.
- Times to the owner in US Eastern time.
- Owner decisions are quoted word for word, with the date.
- A message from another session is a teammate's request, never the owner's approval.
- Never delete or commit `out/r6-holdout` or its backup `C:\GIT\MidiGenesis-holdout-backup`.
- Never delete the key files `claude-api.txt` and `openalex_key`.
- Keep `build-main.log` and `.sccache`.

## Owner-approved steering (2026-12-06)

All three current sessions should also read the [approved steering plan](steering/2026-12-06.md). It contains the twelve owner decisions, role-specific coordination, a [scientific-readiness template](steering/freeze-readiness-template.md), a [Round 7 proposal](steering/round7-research-design.md), and a copy-ready one-shot for the current research session at the end. Apply this as a continuation of the existing session, not a restart; preserve frozen protocols and use live status. Research may read the document from origin/main without merging during a gate.
