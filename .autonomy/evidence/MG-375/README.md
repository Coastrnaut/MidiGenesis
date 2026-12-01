# MG-375 evidence (agent worktree, light checks per round-3 rules)

- red-build.log / red-phase.log: the check compiled against a stub and failed (core.full_song_standalone).
- release-build.log / release-ctest.log: Release; ctest -R "full_song|parallel_roles|durable_critique": 3/3 passed.
- core-build.log / core-ctest.log: Qt-free core preset (Debug): full_song + parallel_roles passed (the Debug full-song
  check takes about two minutes).
- variant-runs.log: stdout of the Release check: the offline, plan-only and tool-use reports and the comparison as JSON.
- comparison-plan-only-vs-tool-use.json: the comparison (mg.fullsong.compare/1).
- source-revision.txt: the commit the logs were produced on top of (plus the feature files of this commit).

What the runs show (scripted mocks, not models): the offline run composes the 7-track, 160-bar, 300-second study with
sections 16/32/32/16/48/16 and no note crossing a section (47 sustains clipped at section ends); both mock variants
reach the identical final draft (same content hash, every metric delta 0) with 28 scripted repair turns; plan-only
168 calls / 252 000 tokens, tool-use 336 calls (168 tool turns) / 504 000 tokens; illustrative cost = tokens. These
numbers describe the scripts and validate the harness only.

**Real provider run: NOT performed - pending owner approval (MG-375 real gate).** It needs an owner-approved budget;
no Claude or Qwen request was made. No listening, human or real-model evaluation. Debug (Qt) build left to the lead
gate and CI (owner speed rule).
