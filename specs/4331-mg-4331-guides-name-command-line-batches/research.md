# Research: The guides name the batches that Offline doesn't stop (MG-4331)

## 1. What the two modes stop (read on 2026-12-23, base e16ba99584)

- In the studio both modes are asked before and during every send of Claude Code, also for a batch (`src/gui/factory_ask_view.cpp:427`,
  `src/gui/studio_shell.cpp:1116`).
- The command line gives the runner no such question (`include/midigenesis/qt/factory_cli_route.h:24-32`: "Unset (the command line): no check").
- `studio critique` with a local model asks for a stored **Offline** (`src/cli_ws/studio_host.cpp:644`). It isn't a batch.
- `factory stop` writes the file `STOP` into the run folder; the runner looks for it before each start (`src/ai/factory/factory_run.cpp:830`).

- **Decision**: the sentence speaks of song batches from the command line only and names `factory stop`.
- **Alternatives considered**: refusing such a batch while a mode is stored: would stop batches that are running today, not asked for.

## 2. Where the guides speak of the modes

| Place | Today |
|---|---|
| `docs/guides/ai-composer.md`, **Offline** and **Local only** | "nothing leaves this computer"; no exception |
| `docs/guides/privacy-security.md`, "How to stop" | no exception |
| `docs/guides/privacy-security.md`, "Local server on this computer" | the exception in one sentence, without a way to stop |
| `docs/cli/README.md`, song factory | nothing about the modes |

- **Decision**: the sentence in the first, second and fourth place; the third keeps its own.
- "Nothing leaves this computer" becomes "the studio sends nothing".
