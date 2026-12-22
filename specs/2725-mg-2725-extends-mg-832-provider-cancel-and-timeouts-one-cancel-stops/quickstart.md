# Quickstart: validate MG-2725

Prerequisites: a configured `windows-msvc-ninja` slot; build tokens per CLAUDE.md. No provider, no network, 0 USD.

1. Build the needed targets through the token: `mg_core_tests` and the studio CLI target.
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.r8_452\.ac0[1-3]|cli\.r8_452_budget_verify)$"`.
   Expected: all pass.
   - `ac01`: a 3-round offline loop (rounds 1 and 3 kept) has revision counts 1, 1, 2; note diffs equal MG-498 diffs;
     rendered fingerprints equal independently exported MIDI hashes; a planted MG-374-era record reads and resumes.
   - `ac02`: three planted uncertain calls → one completed, one not sent, one held; the scripted provider's send count
     stays 0; a second run writes no event.
   - `ac03`: 50 mutes during a blocked scripted send, each < 100 ms; main keeps the mute; the result is a candidate.
3. Regression: `ctest -R "^core\.(durable_critique_standalone|r6_cancel_is_per_request|r6_role_late_answer_kept|provider_budget_standalone)$"`.
4. Planted faults (inside the check program): removing the new fields, reconciling without proof, or holding a write
   across the send each make the matching case fail.

See [contracts/cancel-aftermath.md](contracts/cancel-aftermath.md) and [data-model.md](data-model.md).
