# Quickstart: validating MG-1152

Prerequisites: a Release build with tests (`mg_evidence`, `mg_evidence_poll`, `mg_real_run`); MG-1127, MG-1133,
MG-1144, MG-1145 and MG-1147 merged. All runs are mock (0 sends). Never run these during a quiet window (E06, E13, E29,
E41, E46, E49) and never against the frozen bin-root, the freeze worktree, the reserve-build binaries or the
MidiGenesis-out run folders.

## 1. Automated checks (agents and gates)

```text
ctest --preset agent-ninja-release -R "^(evidence\.r8_f0b4_receipt|qt\.real_f0b4_path_mock)$"
```

Expected: both pass. The receipt test covers SC-001 (4/4 pass, exit 0, spy 0), SC-002 (5/0 fail naming `gen`, exit 5,
receipt written), SC-003 (39 paths, uncommitted domain, modified domain: exit 7, no receipt) and SC-004 (two runs
byte-equal apart from `run_utc`), plus the usage, quiet-marker, protected-root and existing-out refusals.

## 2. The real F0b-4 receipt (lead, after this feature passes; outside this feature)

On the study build, in a non-quiet window, from a checkout where research has committed the domain and scripts:

```text
mg_evidence f0b4-receipt --mock --domain <committed domain> --ceiling-micro-usd <C from F0 exit>
  --price-table <dated table> --study-binary <study mg_real_run> --census <MG-1145 census>
  --out <new receipt path> --protected-root <frozen bin-root> --protected-root <freeze worktree>
  --protected-root <reserve-build folder> --protected-root <MidiGenesis-out>
```

The command also reads the protected roots listed in `.claude/worktrees/build-tokens/protected-roots.txt` of the main
checkout (one absolute path per line); the `--protected-root` options add to that list. A present
`.claude/worktrees/build-tokens/quiet-window` marker refuses the run (exit 7).

Expected: exit 0 (G1 pass) or 5 (G1 fail naming the arm); `spy_sends_total` 0; the receipt names the domain commit.
Committing the receipt and handing it to RT are separate lead steps. See [contracts/](contracts/) for options and the
receipt schema.
