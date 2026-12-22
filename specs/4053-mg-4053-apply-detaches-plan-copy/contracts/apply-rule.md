# Contract: applying music to a version (MG-4053)

Applies to: applying a kept candidate (studio kept candidates panel, `CandidateFlow::apply`), re-importing a candidate,
a MIDI or MusicXML re-import, and `change.stage` / `change.commit` with a `score` parameter (command line, MCP).

Input: the head version, the new score, a reason.

1. Locked material changed: refused with `ws.envelope.locked`, nothing stored (unchanged; not for change.* which the
   service checks at commit as today).
2. Plan attached, music changed: the new version is detached with the reason; its score has no `mgl.plan` entry.
3. Plan attached, music the same: the new version stays attached; its score keeps `mgl.plan`.
4. Plan detached: the new version is detached with its first reason; its score has no `mgl.plan` entry.
5. No plan: nothing changes; no `mgl.plan` is added.
6. A stale base is refused by the service as today.

The result is the same as the studio edit path (`envelopeWithScore`) for the same base, score and reason.
Workbench after case 2 or 4: status "The plan is detached (<reason>) ..." and no plan proposals.
