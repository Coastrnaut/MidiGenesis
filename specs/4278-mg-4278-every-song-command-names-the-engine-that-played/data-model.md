# Data model: Every song command names the engine that played (MG-4278)

## Swap

As in MG-4274 (`gen::EngineSwap`): part, section, first and last bar, asked engine, engine that played (empty = silent), code, reason. No new field.

## Where the list travels

| Holder | Set when | Without a swap |
|---|---|---|
| `ws::CompileRequest::engineSwaps` (pointer to a list) | the plan compiled; emptied first, and empty after a refusal | empty |
| `StudioDocument::engineSwaps()` | a plan was committed; emptied at the start of the next one | empty |
| `wb::Preview::engineSwaps` | the proposal could be applied to a copy | empty |
| `ChangePreview::engineSwaps` | a transaction or a plan revision was staged | empty; also for revert, lock and constraint changes |
| `SessionProposal::engineSwaps` | the proposal was merged, and again when it is staged on a newer version | empty |
| `Attempt::engineSwaps` | the attempt compiled | empty |
| `FixPreview::engineSwaps`, `StagedRegisterFix::engineSwaps` | the corrected plan compiled | empty |
| `IterationRound::engineSwaps`, `ArmRound::engineSwaps`, `BibleArmSongResult::engineSwaps` | the round or song made notes | empty |
| `ContrastReport::engineSwaps`, `DirectionReport::engineSwaps` | the measured plan compiled | empty |
| `ReproCheck::engineSwaps`, `BatchOutcome::engineSwaps` | the song was made | empty |
| `LegacyRead::engineSwaps` | a plan was read as a song; its warnings say the same in words | empty |

## Record of a song flow

| Field | Type | Rule |
|---|---|---|
| `engine_swap_count` | whole number | written once, in the step that makes the notes; absent in older records |
| `engine_swaps` | list | present when the number is above 0 |

## Caller entry (`tests/mgl/engine_callers.txt`)

One line: `file | number of calls | kind | remark`. Kinds:

- `tells`: the file must hold one of the words of the shared list.
- `told by <file>`: that file must hold one of the words of the shared list.
- `warns`: the file hands on what the compiler or the generator reports, in the words of before the shared list.
- `source`: part of the compiler or the generator, where a swap is found.
- `nobody`: the remark says why.
- `off`: another engine is not allowed there, so a failing engine is an error.
- `other work`: the remark names the feature that is changing the file.
- `other function`: a function of the same name that makes no notes from engines.
