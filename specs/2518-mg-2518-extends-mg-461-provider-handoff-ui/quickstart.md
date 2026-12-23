# Quickstart: validate MG-2518

Prerequisites: a configured `windows-msvc-ninja` slot; build tokens per CLAUDE.md. No provider, no network, 0 USD.

1. Build `mg_core_tests` and the studio CLI target through the token.
2. Run `ctest --preset agent-ninja-release -R "^(backlog\.r8_245\.ac0[12]|cli\.r8_245_handoff_show)$"`. Expected: pass.
   - `ac01`: planted session (done, running, queued bass tasks; route A), handoff to B, continue through
     `launchAssignedTask` for every task: done and running refused, queued sent once to B, A's send count 0; an
     unresolved task refused; unconfigured route refused with no fallback; planted case reading the old route fails.
   - `ac02`: one approval with the exact scope and hash; the moved task's first candidate carries profile B, the
     approval id, version and hash; the old profile appears nowhere in its provenance; launch under a superseded
     approval refused; a task launched without a handoff has byte-identical pre-feature provenance.
3. Regression: `ctest -R "^(core\.provider_handoff|backlog\.cap_0003\.ac01_fail_middle_role_handoff_offline)$"`.

See [contracts/handoff-launch.md](contracts/handoff-launch.md) and [data-model.md](data-model.md).
