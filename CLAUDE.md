# MidiGenesis — agent runbook

Authoritative scope: `autocreator.md` (301 cumulative; 165 active round-2 features, MG-137..MG-301; 136 historical records preserved). Constitution: `.specify/memory/constitution.md`.
Execution ledger: `.autonomy/ledger.json` (validate with `python scripts/ledger.py validate`).
After every ledger update regenerate `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write` (CTest `governance.owner_review` fails when stale).

## Hard rules
- **No co-author or AI attribution anywhere**: no `Co-Authored-By:` trailers, no "Generated with
  Claude Code" lines in commits, PRs, docs or code.
- Native Windows x64 only: MSVC + CMake presets + Qt 6 (msvc20xx_64). No WSL, MinGW, Python GUI.
- `mg_core` (src/core, midi, theory, generators, analysis, evolution, export) must never link Qt.
- Offline default: zero outbound connections unless user explicitly enables a provider. Permit configured Claude HTTPS and approved compatible HTTPS LLM endpoints, and localhost HTTP (LM Studio/Qwen). Enforce TLS, host/redirect allowlists, consent, minimized payload, secure Windows credential storage, redacted logs, rate/time/token/cost limits and cancellation. No silent remote fallback, telemetry, automatic downloads, unauthorized spending or unsupported consumer-account automation. Mocks never count as real models.
- No specialized neural music models, training, tokenizer expansion or distillation in active scope. Preserve historical specs/evidence; remove obsolete runtime candidates and paths with migration tests (MG-138). Claude via official API or local stdio MCP, local Qwen optional. Core remains Qt/network-free.
- Research primary literature and official APIs; record source, claims, limitations, provenance and independent fixtures in docs/research/round2-musical-intelligence.md and the source register. No copied music/corpora or fabricated listening.
- Implement MGL, musical tool registry/MCP, 20 role profiles, localized critique, >=250 strategies and >=100 metrics. Enforce track/chord/note locks, transactional changes and user approvals. Preserve historical fixture hashes or version changes explicitly.
- Preserve the MIT license. No artist imitation, no copied songs.
- **Commit regularly: one scoped commit after each completed task** (not batched at the end).
- **Work autonomously with best judgement**: resolve routine and reversible decisions (including
  `/speckit-clarify` questions) with documented defaults; stop only for real blockers (rights, credentials,
  spend, tags/releases/publication, destructive operations, human-only validation).
- No force pushes or destructive git operations; commit per feature with evidence.
- **Push to GitHub regularly** (`git push origin main` right after every merge commit and every ledger/record
  commit, not batched); owner-authorized. Pushing does not disturb a running gate, so never hold commits back for
  one; check `git log origin/main..main` at every agent notification. Never force-push; no tags or releases
  without separate authorization.
- **Use multiple agents in parallel to go faster**: fan out independent work (disjoint files) to
  subagents; keep native builds, gate runs, ledger updates and commits serialized in the main thread.
  Tune for throughput: run about 6 worktree agents at once on disjoint subsystems and start the next batch
  as soon as one is merged. Agents check each feature with a build plus the feature's own tests
  (`ctest -R ...`) and the core-only build; the lead merges a batch and runs ONE full gate on clean main
  for the whole batch, recording every ID of the batch from that manifest.
  **Keep all ~6 slots full at all times**: when an agent finishes, launch its replacement in the same turn
  BEFORE merging or gating its work; keep a ready queue of next features with briefs; an unrecorded predecessor
  is not a blocker (disjoint files plus a divergence note); gates and CI never hold a slot empty. Check the
  running agent count at every notification.
- **Gates skip the Debug tests**: always use
  `scripts/run-gates.ps1 -Steps "configure,build-debug,build-release,test-release,core-configure,core-build,core-test"`
  (Debug is still built). Test presets run ctest in parallel (`jobs` 16); mark any test that shares
  files with others `RUN_SERIAL`.
- **Keep CI green**: GitHub Actions (`windows-ci`) must keep building and passing on main. After pushes, check
  `gh run list --branch main` at the next natural checkpoint and fix failures in a scoped commit; never wait or
  block on CI before continuing work.
- **Clean up after agents**: once an agent's branch is merged into main, remove its worktree
  (`git worktree remove`) and delete its branch (`git branch -d`), after verifying it is merged and clean.

## Build
```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```
Qt-free core proof: `cmake --preset windows-msvc-core` + `windows-msvc-core-debug` build/test presets.

## Spec Kit
Spec Kit 1.2.4, Claude integration, Python scripts (`.specify/scripts/python`). Skills:
`/speckit-specify`, `-clarify`, `-plan`, `-checklist`, `-tasks`, `-analyze`, `-implement`,
`-converge`. One `specs/NNN-mg-XXX-slug/` directory per feature.
**Run the full Spec Kit skill workflow for every feature**: bind it (`python -I scripts/speckit_feature.py MG-XXX`),
then invoke all eight skills in order — specify, clarify, plan, checklist, tasks, analyze, implement,
converge — before gating. Never substitute scripts that write spec artifacts directly.

## Resume
Read `.autonomy/ledger.json` → `current` feature and `next_action`, the latest
`.autonomy/checkpoints/*.md`, `git log`, then continue that feature.
