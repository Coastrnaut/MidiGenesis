# Research: The approval of a batch names what a restart costs (MG-4397)

## 1. What happens at a restart (read on 2026-12-23, base e16ba99584)

`src/ai/factory/factory_run.cpp:745-757` chooses the songs of a start:

- A normal start takes only songs with no attempt (`lastAttempt(...) == 0`). Every other state has an attempt: finished, held, refused, failed,
  uncertain. None of these is sent.
- A rerun takes exactly one song and needs an earlier attempt. It sends the frozen request of the plan as attempt K+1. The command line accepts
  a finished song too; the window offers held, failed, refused and uncertain ones (`src/gui/factory_run_page.cpp:413-425`).
- A song whose program ended without an outcome is recorded as uncertain at the next start and is not sent.
- A song that the safety check stopped is not rerun with the same text (`factory.safety_stop_unchanged`).
- The same songs planned in another folder are a new plan with its own approval and send every song. A folder that is in use refuses a new plan.
- An approval holds 24 hours unless set otherwise and covers reruns of its plan.

- **Decision**: the text names the three cases.
- **Rationale**: "starting it again costs again" (ledger row) is untrue for the first case and true for the other two.
- **Alternatives considered**: the short sentence "restarting sends songs again and costs again": it would keep people from continuing a stopped batch,
  which costs nothing for songs already tried.

## 2. Where a person approves

| Place | Text today |
|---|---|
| Window **Make a batch of songs** (`src/gui/factory_ask_view.cpp:162`) | "Worst case: ... each; nothing is resent" |
| Tab **Song factory**, Run (`src/gui/factory_run_page.cpp:331-343`) | fingerprint, limits, warning |
| `factory ask` (`src/cli/factory_batch_cli.cpp:135`) | "worst case: ... each; nothing is resent" |
| `factory plan` and `run --dry-run` (same file, the dry run block) | label, fingerprint, songs, first request |
| `factory interleave --dry-run` | order, one fingerprint for each run |
| `factory consent` | "consent recorded: this exact plan is approved ..." |
| `factory` help | the commands |

- **Decision**: one line of its own in each place, after the fingerprint or the worst case, before the first line that asks for the approval. In
  `factory consent` it follows the sentence that the approval is recorded.
- **Rationale**: programs that read these outputs look for `plan sha256`, the cell lines and the lines of dashes. A line of its own disturbs none.

## 3. Why approved plans stay valid

The text is not part of the plan, so it can't make an approval invalid. An older rule still applies: an approval also names the program file
(`consentStale`, src/ai/factory/factory_run.cpp:466), so every new program, with or without this text, asks once more for a Claude Code run.

- The approval file holds the plan's fingerprint, the time, the program and the login (`src/ai/factory/factory_run.cpp:511-529`), not a text of the
  window. The plan holds the requests' fingerprints. The new text enters neither.
- **Decision**: the text is not stored anywhere.
