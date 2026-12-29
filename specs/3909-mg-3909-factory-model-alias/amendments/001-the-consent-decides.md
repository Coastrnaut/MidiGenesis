# MG-3909 amendment 001: the stored consent decides about a model change

Status: draft, 2026-12-26; taken over by meaning onto newer code on 2026-12-29, not built or run yet. Sources: sweep X-5 (AC-3), ruling 294 (a file that guards money, consent or approval is never guessed), the lead's
agreement with MG-5006 on 2026-12-26. Defaults, reversible. This amendment does not edit spec.md, plan.md, tasks.md or the contracts; where
it differs, it counts.

## Clarifications

- Q: What counts as the person's acceptance of a model change? → A: Only the stored `consent.json`. A mark in `model-resolved.json` without
  a consent of the same time or later accepts nothing; a consent that names the change is enough when the mark is missing.
- Q: What happens when `model-resolved.json` can't be read, is damaged, or is gone although songs were answered? → A: The run pauses before
  the next send and names the file. The person's next `factory consent` makes the record again from the cells; a file that is there is kept
  under another name first.
- Q: What happens when the record can't be written while songs are made? → A: The run stops after the songs under way and names the file.
- Q: Who decides what, MG-5006 or MG-3909? → A: One behaviour for both: no further song is started, the text that came is kept, and the
  person decides. The table says which feature owns which part.

## MG-5006 and MG-3909

| What came | Owner | The song | The batch | How it goes on |
|---|---|---|---|---|
| An answer that the plan doesn't allow (`cli.model_swap`): another model than a fixed id, a model outside the alias's family, or two models in one answer | MG-5006 | failed; its text is kept, but not as a song | stops, exit 5, `factory.model_swap` | the person starts it again; a song is sent again only by `factory rerun` |
| An answer that the plan allows, from another model of the alias's family than before | MG-3909 | delivered, marked with `model_boundary` | pauses, exit 4, `factory.model.resolved_changed` | only after a new `factory consent` that names the change |

MG-3909 adds no second rule for `cli.model_swap`: such an answer is not counted, sets no model and draws no boundary. When both come in one
batch, the stop of MG-5006 is shown, and the change still waits for the consent at the next start.

## Acceptance scenarios (User Story 2)

Scenario 4 (two models in one answer, `cli.model_swap`) gains: the batch also stops, MG-5006.

5. **Given** a pending boundary, **When** the consent can't be stored, **Then** `factory consent` fails, the boundary stays pending and the
   next `factory run` sends nothing.
6. **Given** a stored consent that names the boundary and a `model-resolved.json` still without the mark, **When** `factory run` is started,
   **Then** the remaining cells are sent.
7. **Given** answered cells and a `model-resolved.json` that is damaged, a folder, or missing, **When** `factory run` or `factory rerun` is
   started, **Then** it pauses with exit 4 and `factory.model.record_unreadable`, names the file, sends nothing and leaves the file as it is;
   **When** the person then runs `factory consent`, **Then** the record is made again from the cells, a damaged file is kept beside it, and
   the next run sends the remaining cells. A folder in its place is cleared away by the person first.
8. **Given** a run whose `model-resolved.json` can't be written after cell 1, **When** cell 1 is answered, **Then** its song is kept, the run
   stops with `factory.model.record_unsaved` and cell 2 is not sent.
9. **Given** a first start with no answered cell and no `model-resolved.json`, **Then** it works as before.
10. **Given** a pending boundary and, in the same batch, an answer with `cli.model_swap`, **When** the batch is started again, **Then** it
    pauses for the boundary and sends nothing.

## Requirements

- **FR-015**: A boundary counts as accepted only when `consent.json` stands for it: it names the boundary, or it is at least as new as the
  mark. `factory consent` MUST store the consent before it marks anything; if the consent can't be stored, it fails and the boundary stays
  pending. Each new consent MUST name again every boundary that has no valid mark. A boundary that stands only in a cell's record is pending.
- **FR-016**: When `model-resolved.json` can't be read, is damaged, or is missing although a cell was answered, no cell is sent: the run
  pauses with `factory.model.record_unreadable` and names the file. Only `factory consent` makes the record again, from the cells' records:
  it names the reason in `consent.json` (`model_record_rebuilt`), records the decision `rebuild_from_cells` in
  `model-resolved.json.decisions.jsonl`, keeps a file that is there as `model-resolved.json.unreadable-N`, and says so in its output.
- **FR-017**: When `model-resolved.json` can't be written during a run, the run MUST stop with `factory.model.record_unsaved` before the next
  cell and name the file.

- **FR-018**: When `factory consent` has stored the approval and then can't keep the damaged file or make the record again, it MUST fail with
  `factory.model.record_unsaved`, say that the approval is stored, and not say that nothing was changed. Nothing is sent while the file
  can't be read; when it reads again (another program had it open), the stored approval stands.

New field of a cell's record: `model_counted`, true when the answer was compared with `model-resolved.json`; from then on that file must exist.

## Words (defaults, for the owner)

- "the record of the model that answered [path] can't be read ([why]), so nobody can tell whether the model changed; nothing was sent. Read the
  cells and approve again with `factory consent --run DIR --plan-sha256 SHA`: the record is then made again from the cells, and a damaged file is
  kept under another name. If a folder has this name, move it away first" (missing: "... is missing, although earlier records show that it was there, so nobody ...")
- `factory consent`: "[the reason]; it was made again from the records of the cells"
- "the record of the model that answered could not be written ([path]); no further song is sent"
- `factory consent` that fails after the approval was stored (FR-018): "your approval is stored, but [path] could not be made again ([why]).
  Nothing is sent while it can't be read. Close other programs that use it, or move it away, and approve again"

## Tasks (ticked only from a build or test log)

- [ ] A001 FR-015 in src/ai/factory/factory_run.cpp: consent first, then the mark; the consent decides; a boundary from a cell's record
- [ ] A002 FR-016 in src/ai/factory/factory_run.cpp (through include/midigenesis/core/guard_file.h) and src/cli/factory_batch_cli.cpp
- [ ] A003 FR-017 in src/ai/factory/factory_run.cpp
- [ ] A005 A change that stands only in the receipt of a stored answer (MG-1373 amendment 001) waits as well; the next run writes a mark
  that an earlier consent could not write
- [ ] A004 Tests in tests/core_standalone/factory_model_alias_check.cpp and tests/cli/factory/test_factory_model_alias.cpp, scenarios 5 to 10
- [ ] A006 FR-018 and its test (a folder in the file's place; a decision that can't be recorded)

Red on main: factory_model_alias_check uses names that main does not have, so main fails to compile it, which proves nothing. The fault on old
code is shown by `factory_model_alias` (tests/cli/factory/test_factory_model_alias.cpp), which runs the real program: a damaged file loses the
change (scenario 7). Scenarios 5, 6, 8 and FR-018 have no run on old code that shows their fault.
