# Quickstart: Proof E window (MG-3603)

Captured replies only: no provider, no paid or CLI calls; the scripted mock is labelled "mock, not a real model".

## Try it in the studio

1. Type a sentence in the main text box, for example "a funk song at 104 BPM with a slap bass and a long horn break".
2. Press **Brief**. The AI verbs panel shows the brief as Band, Feel, Form and Sound. Each field has its mark as text
   (said, inferred or unresolved with the reason). The cost line says what Write costs. Nothing is sent.
3. Edit any field from the keyboard. An edited field is marked said, and the brief gets a new hash whose parent is the
   old one.
4. Press **Write from brief** (or Write in the panel).
   - With an AI connected, the writer request and its cost are shown first. **Send once** sends it. Each repair request
     is shown in a dialog, and it is sent only on Yes.
   - With no AI connected, the local engines write the song from the brief. This is announced in the panel. The result
     is labelled OFFLINE and lists the brief mismatches (the industrial profile's "rock" stand-in). Nothing is sent.
5. The chart check and the brief comparison appear beside **Apply**.
   - **Apply** commits the kept chart to main as you, byte for byte, with a `proof_e.apply` event.
   - **Discard the result** leaves main unchanged.
   - If the brief is edited after the result, or main moves after it, Apply is refused `candidate.stale`.

## What ran (2026-12-15, slot-6, Release, Ninja)

- `core.proof_e_flow` passed. It adds the Apply, stale-Apply, Cancel and offline cases.
- `test_proof_e_gui` passed (offscreen, TIMEOUT 300). It covers the editor's keyboard and marks, AI brief, Write and
  Apply, the repair confirm with Discard, a declined repair, a stale edit, and the announced offline Write.
- `test_ai_verbs_gui`, `core.ai_verbs`, `core.chart_repair` and `core.chart_repair_loop` passed.
- `agent-ninja-product`: 2186 of 2191 passed. The 5 failures were the UX inventory, capability map and IA catalogue checks for the new controls. They were fixed in e8b51f256 (rows added, inventory regenerated), and those 29 ux/ia/gui tests then passed.
