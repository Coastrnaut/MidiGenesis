# What exists for AI song and album production (map, main at a52136ad)

Research map (2026-12-02), compiled by reading the source; paths for engineering to verify. Inputs to the
[production strategy](production-strategy.md) and the [engineering plan](engineering-plan.md).

Note (2026-12-12, RP-288): two paths in the first list item below have moved on main since a52136ad. The role
profiles are now in `src/orchestration/roles/role_tools.cpp`, and the generated `role-toolsets.md` page now lives in
engineering's plan archive under `docs/lab/engineering/` (find it with `git ls-files "*role-toolsets.md"`). The map
itself is kept as written.

## Roles and tools
- 20 role profiles (`src/orchestration/role_tools.cpp`, generated doc `docs/round4/role-toolsets.md`):
  - **Planning (3):** lead_composer, form, genre.
  - **Generation (10):** music_theorist, melody, harmony, rhythm, bass, percussion, counterpoint, orchestrator,
    expression, transition.
  - **Analysis (4):** independent_critic, harmonic, rhythmic, mix_texture; read-only.
  - **Offline (3):** revision_specialist, reviewer, coordinator.
- Each role gets 7-13 curated tools (at most 20). `song_check_draft` checks a draft, and `song_propose_change`
  stages a change.
- Each of the 17 provider roles can be routed to Claude or Qwen (`orchestration/routing.h`).
- **Gap:** the coordinator's runnable list (`src/orchestration/coordinator.cpp:29-36`) holds 9 roles: lead_composer,
  the 3 analysts, music_theorist, transition, independent_critic, revision, reviewer. The melody, bass, rhythm,
  percussion, orchestrator, counterpoint, expression, form and genre specialists never run in the AI song flow.
  Per-track role generation exists only in the MG-375 `full_song_workflow.h`, which works in 8-bar windows.

## Song flow
- The flow runs Brief → Plan → Review → Generate → Approve (`composer/ai_song_flow.h`).
- The LLM writes the MGL plan with one repair turn (MG-593).
- Tool loops are durable (MG-494); resume needs a person to trigger it.
- Staged proposals go to an approval inbox.
- Guided, collaborative and autonomous modes exist; autonomous works on a draft branch and the person promotes it.
- The studio uses Guided mode with 32 provider calls shared across roles.
- MG-607 `aisong` (`tests/tools/real_validation.cpp`) runs: brief → model plan (no fallback) → validate → Guided
  session → compile → coordinator (16 steps, 32 calls) → approve all proposals → commit.

## Providers and budget
- **Claude:** pasting the key picks the newest Opus; the key is stored in Windows Credential Manager.
- **Parameters:** derived from model metadata; output is capped at 8192 tokens for Claude and 32768 for a local
  reasoning model.
- **Consent and spending:**
  - Consent is required before any cloud connection.
  - A worst-case budget check runs before each send, with the reservation made in one transaction.
  - 429, 402 and 529 errors pause the work; the person decides what happens next.
  - The offline fallback is offered, never automatic.
- **LM Studio:** detected on loopback 127.0.0.1:1234.
- **Real runs** (evidence in `.autonomy/evidence/`):

  | Run | Requests and tool use | Result | Cost |
  |---|---|---|---|
  | MG-607 Claude Opus 5.5 | 23 requests, 6 roles, about 34 tool calls | 1 proposal applied, **20 bars** | 0.53 USD |
  | MG-607 Qwen 3.8-27b | 10 requests, 0 tool calls | 30 bars | free |
  | MG-375 tool-use variant | 455 requests | full song | 21.72 USD |

  Cumulative Claude spend is about 62.24 of the 71.71 USD cap.

## Multi-song
- `batch` and `campaign` run offline only, with checkpoints and resume; no LLM is involved.
- The CLI never contacts a model.
- **No album, setlist or collection concept exists.**
- Workspaces, a library index and `.mgarchive` portable archives exist. Export covers bundles, MIDI with
  articulations and lanes, and audiovisual packages.

## Evaluation
- **Critique:**
  - Localized critique per bar, track and phrase (MG-272).
  - A symbolic independent critic.
  - Bounded and durable critique loops.
- **Listening and preferences:**
  - Blind A/B packages (MG-284) exist, but no study has been run.
  - A Bradley-Terry preference model.
  - Per-task preference feedback.
- **Ranking:**
  - Pareto ranking.
  - 1-8 variants per task.

## Gaps that matter for strong songs
1. Generation specialists are not run in the main flow, so AI songs come out at 20-30 bars.
2. No album layer.
3. Some plan constructs are not generated: ENERGY TO, VARIATION, DEVELOPMENT, VOICING, CADENCE.
4. THEMEs loop blindly against the harmony.
5. Metrics are gameable, and `theme_recurrence` reads 0 for MGL songs.
6. The benefit of tool use for song quality is unmeasured.
7. No path saves a .mid from MCP.
8. Listening is owner-only, and preferences are not yet fed back into ranking.
