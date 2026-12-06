# Contract: replay (MG-670)

## Core (include/midigenesis/mgl/replay.h; Qt-free, no I/O)
- `Replay replayPlan(std::string_view source, std::uint64_t seed)`; `ok()` iff the plan compiled.
- `std::vector<ReplayTrack> smfTrackHashes(const std::vector<std::uint8_t>& smf)` (empty when not an SMF).
- `std::vector<TrackMismatch> compareTracks(recorded, replayed)`.
- `std::string buildMatch(compiler, fpMode, buildType, engineVersion of the recording, const BuildProvenance& now)`.

## Studio: `studio reproduce [--mgl FILE] [--seed N] [--recorded FILE.mid] [--expect-sha256 H] [--revision ID]`
Result: see data-model.md (Report). Outcomes: reproduced, not_reproduced, not_compared (exit 0).

| case | code | exit |
|---|---|---|
| plan file > 1 MiB / missing | studio.usage.mgl / studio.io.mgl | 2 / 3 |
| plan does not parse / invalid | studio.parse.mgl / studio.validation.mgl | 4 / 5 |
| no --mgl and no attached plan | studio.usage.plan | 2 |
| --expect-sha256 not 64 hex | studio.usage.expect_sha256 | 2 |
| recorded file unreadable / not SMF | studio.io.recorded / studio.parse.recorded | 3 / 4 |
| malformed revision id | ws.service.revision | 2 |

## MCP: `plan.replay`
Input `{source, seed?, expect_sha256?}`; output `{ok, plan_sha256, seed, smf_sha256, tracks, outcome, diagnostics}`;
read_only, capability mgl.read.
