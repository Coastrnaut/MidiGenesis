# Quickstart: The guides name the batches that Offline doesn't stop (MG-4331)

Stand-ins only; nothing is sent to a provider.

```powershell
ctest --preset agent-ninja-release -R "^(docs\.command_line_batches|cli\.factory_auto_usage)$"
```

Expected: both pass. The planted faults: `planted-4331-sentence-missing.patch` (one guide loses the sentence) fails the first,
`planted-4331-command-line-follows-mode.patch` (the command line follows the stored mode) fails the second.
