# Data model: MG-5293

## Plan attempt (stored)

| State | Kept text (`localOnlyDraft`) | Can be repaired by the person |
|---|---|---|
| refused | as today; new: a reply without a line "MGL 1", whole; the beginning of one over 64 KiB; the first plan when such a reply answers a repair request | yes |
| failed | new, optional: what came, or the plan that arrived whole before a failed repair | when there is one |
| proposed, offline | none | - |

Written in the save of the result. Rules of refused plans: local draft, at most 64 KiB, not in a portable archive unless asked for. A failed attempt
stays failed until a repaired text is valid; then it is proposed, marked as repaired by the person. `keptPart` is stored only when the text
isn't the whole last answer: `beginning` or `earlier_plan` (a whole plan; a first reply without a plan has no mark). Never kept: a reply that a safety
check denied, a part that the same checks refuse, a server's raw reply.

## What the plan question still holds after its result (memory only)

| Case | In the box |
|---|---|
| usable plan | nothing |
| all words are in the kept text | nothing |
| over 64 KiB | the whole reply |
| denied or raw reply | the reply, with the parts before it |
| failed or unusable repair with some words, first plan kept | the words of the second answer |
| a part that the checks refuse | that part |
| two replies without a plan, the second is kept | the first reply |

## Unused role answer (memory only)

`role`, `text`, `held` (the song's record of the run has it), whether a safety check refused it, whether it is a server's raw reply. Made when the role's outcome is a fallback, or the run stopped at the role, and
its last answer brought text. It joins MG-5292's answer at the end of the run and lives and ends with the box.
