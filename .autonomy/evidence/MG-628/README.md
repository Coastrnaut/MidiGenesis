# MG-628 evidence: songwriter guide in role prompts

Branch `feat/mg-628-songwriter-guide-prompts` (warm slot 3), base main `450e5a69`. Spec:
`specs/628-mg-628-songwriter-guide-in-role-prompts/`.

## What was built

- Ten new entries in the MG-625 prompt catalogue (`src/orchestration/prompt_kit.cpp`, the single prompt store),
  adapted from the research songwriter guide (docs/lab/songwriter-guide.md, EP-18): `songwriter.guide` v1,
  `mgl.reference.songwriting` v1 (theme length, register layout, avoid list), five part excerpts
  `songwriter.role.<role>` v1, `role.commentary.system` v1 (the MG-206 inline text, byte for byte) and v2 (with the part
  excerpt), `plan.system` v3 (v2 rules plus rule 10).
- `composedPlanSystemPrompt(version)`: v1/v2 unchanged; v3 = plan.system v3 + guide + MGL model reference + songwriting
  rules. The planner accepts `PlanPromptOptions::version = 3` (`kPlanPromptVersionGuide`); the default stays 2.
- The AI song flow specialist stage consults form, melody, bass, rhythm and orchestrator with `role.commentary.system`
  v2 and their excerpt; every other commentary caller keeps v1 (same bytes as before).
- Plan-quality A/B protocol (v2 control vs v3 guide), status "defined, not run", with owner-capped runs listed
  separately: `specs/628-mg-628-songwriter-guide-in-role-prompts/contracts/ab-protocol.md`, checked by
  `scripts/songwriter_guide_ab_check.py` (CTest `docs.songwriter_guide_ab_mg628`, negative `docs.songwriter_guide_ab_negative`).

## Hash record

No existing hash changed. Unchanged (verified by the tests): all 19 MG-625 catalogue pins, `mgl::kModelReferenceSha256`
`45b0aa17ae6bba93dce61b12814b6bca6720a5b4f4ec3d37ccc722e608404460`, and the full planner system prompts:

| prompt | version | sha256 | bytes | status |
|---|---|---|---|---|
| composed.plan.system | 1 | `8913feade4c9f515524624bc4f03eb893484454852b4cb2bd378db624d52cf44` | 6,253 | unchanged (red phase on main) |
| composed.plan.system | 2 | `62eb61837e2cb8cb3fb48a5821f77393d9c82c65405730329622edf9f91086d5` | 8,045 | unchanged (red phase on main) |
| composed.plan.system | 3 | `05248d71745409d7ea74a0affbfb645ff5fe4f88a1a14b63dfca984d9435272b` | 11,946 | new |

New catalogue entries (pinned in `tests/core_standalone/prompt_kit_check.cpp`):

| id | version | sha256 |
|---|---|---|
| mgl.reference.songwriting | 1 | `3037ce480695aaa82e712dee5f4fe6e1a759d290652fe4229d6814e88d3ee552` |
| plan.system | 3 | `d8d71f15eed309a9f54149f6ab36262041650dc05dc328abed695b501c7c76e3` |
| role.commentary.system | 1 | `4f19ae45f11ab80d8f7500a5a9c14849d2d900e3a41d1c9c07e9a05d9782d1d4` |
| role.commentary.system | 2 | `e4b135076cffb2594fd1c2bd36fcce832975e89905ccb36b78a6dfc3d3f56304` |
| songwriter.guide | 1 | `e7b3109021899f937ef478b51b9ae3120f02bba8c1d7f8647d6f9acbc3e04151` |
| songwriter.role.bass_specialist | 1 | `b407554918eec8b17e985643a37feed2218cc3d6f90f9bfcf1f84af2bf37eeec` |
| songwriter.role.form_specialist | 1 | `e306f70ab2a002452913d79077deee5a6098cb72c4b077d421c8eeac737d734e` |
| songwriter.role.melody_specialist | 1 | `4ee461112a5aee857e7ab8fb3ac5ade611021d20599dd6202f8c278cb5e73033` |
| songwriter.role.orchestrator | 1 | `9e561fe5496ec22e57749420d8d795e769f19530622dd9a4937eacf5110b4107` |
| songwriter.role.rhythm_specialist | 1 | `73c5417206e274989c75e7d1caeddafecdd9becf7803893bf38898be18655434` |

Request digests that change: only the provider requests of the five generation specialists in the AI song flow (their
system text now carries the excerpt). Planner requests (default v2) and every other role request are byte-identical.

## Logs and results

- `red-phase.log`: the new test on the unchanged product sources (main 450e5a69 + spec docs), failing with the captured
  v1/v2 composed hashes.
- Builds: `configure-release.log`, `build-red.log`, `build-green.log`, `build-release.log` (full Release, 0 warnings),
  `build-release-converge.log`, `configure-core.log`, `build-core-release.log` (Qt-free core Release, 0 warnings).
- `ctest-targeted.log`: 8/8 (core.songwriter_guide 6 scenarios at that point, core.prompt_kit, core.prompt_kit_plan,
  docs A/B checks of MG-625 and MG-628, Qt body test).
- `ctest-regression.log`: 96/96 Release (prompt kit, planner, refused plan, specialists, roles, orchestration, providers,
  audit, AI song flow, critic, theorist, lead composer, coordinator, privacy, MGL).
- `ctest-governance-docs.log`: 107/107 `^(governance|docs)\.`.
- `ctest-core-release.log`: 28/28 on the Qt-free core Release preset.
- `ctest-targeted-converge.log`: 12/12 after the converge task T018 (core.songwriter_guide 7 scenarios).
- `ab-check.log`: protocol checker (6 briefs, 2 arms, 2 providers, 3 seeds, 17 metrics, 7 pinned prompts, 4 capped
  runs, 0 defects) and self-test 16/16 mutations detected.

## Limitations

- No provider was contacted; all provider tests use recording or scripted mock providers (isMock). No real run, no
  listening, no benefit claimed. The A/B and the optional role-prompt comparison need an owner cap (none exists).
- The guide's effect on plans or specialist commentary is unmeasured; the planner default stays v2.
- The MCP model-reference resource and the CLI `mgl examples` text are unchanged (follow-up after MG-627).
- Predecessor divergence: MG-627 (MCP usability) is in progress on disjoint files (src/mcp); this feature was built
  before it is recorded and does not depend on it.
