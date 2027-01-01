# Sources of the RP-178 journey (MG-2721)

One person's session goes through the seven fixes in this order, on one song in one workspace. Each step expects what the feature
behind it promised. When such a promise changes on purpose, change the step together with the new MG id.

| Step | Feature | Its own test | Fixture or helper used here | Plant |
|---|---|---|---|---|
| offer | MG-828 | `core.r6_online_offer_withdraw` | none (`tests/core_standalone/r6_online_offer_withdraw_check.cpp`) | P1: the cancel isn't carried out |
| markers | MG-830 | `core.r6_smf_import_markers` | `tests/r6/midi_fidelity/smf_builder.h` | P2: the markers are taken out before the import |
| locks | MG-829 | `core.r6_lock_by_track_id` | the song of the step markers (two parts named Piano) | P3: the lock goes by name |
| validate | MG-831 | `unit.r6_mcp_validate_matches_cli` | `tests/r6/mgl_parity/corpus/undef_theme.mgl` | P4: the tool's lines are one off |
| cancel | MG-832 | `core.r6_cancel_is_per_request` | `tests/r6/provider_cancel/slow_provider.h` | P5: the cancel stays at the provider |
| spend | MG-833 | `core.r6_role_request_journalled` | the prices and answer of `tests/r6/spend_safety` | P6: no limit is set |
| promote | MG-834 | `core.r6_approval_provenance` | the session of `tests/core_standalone/session_mode_fixture.h`, the plan of `tests/r6/drafts_provenance` | P7: the draft's head replaces main |

- Every provider is scripted. No object that can open a connection is made, so nothing goes out and nothing is spent.
- `midigenesis_ws` has no command that checks a plan. The command compared with the tool is therefore `midigenesis mgl validate`;
  `midigenesis_ws` makes the workspace that the MCP host serves.
- The song lives in the memory store. Only the MCP host's own empty workspace is on disk, in the test's work folder.
- The studio window's texts (nothing found on this computer, cost panel, promotion dialog) stay with the `gui.*` tests.
