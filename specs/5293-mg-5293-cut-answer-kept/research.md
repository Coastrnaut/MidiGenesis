# Research: MG-5293

Read in the code at 35bed319c2; nothing was run.

## Does an existing id cover it?

| Id | What it covers | Verdict |
|---|---|---|
| MG-4273 (open) | the AI actions on a selection | another place; stays its own item |
| MG-4969 | an answer of another model | plan kept (only the beginning over 64 KiB); a role's words not kept |
| MG-624, MG-1980 | a refused plan's MGL text; the rejected turn of a repair | not a failed attempt, not a reply without a plan |
| MG-1128 | one code per stop, one continuation | text dropped |
| MG-4802, MG-4260, MG-5231, MG-4046 | Generate > Compose, the verbs panel, the brief | other places |
| MG-4205, MG-4363 | the command line | done there |

## Decisions

### D1: a failed plan keeps its status and gets a text
- **Decision**: `provider_failed` with the optional field of a refused plan.
- **Rationale**: counts, the retry after a rate limit, the command line and the research records read the status and code.
- **Alternatives considered**: status `refused`, as MG-4969 does: it would change those readers, and "refused by the checks" would be untrue.

### D2: a switch, on in the window only
- **Decision**: `setKeepUnusedText`.
- **Rationale**: MG-4131 FR-014 says that the song of a command line run keeps only the facts of a cut reply; its messages and tests say so.
- **Alternatives considered**: always on (breaks a passed promise).

### D3: 64 KiB stay the limit in the song
- **Decision**: the beginning in the song, all of it in the box.
- **Rationale**: MG-624's bound, and "Check again" takes no longer text. A plan of that size is a mistake of the model in nearly every case.
- **Alternatives considered**: a larger bound (changes a passed requirement).

### D4: after a failed repair the whole first plan is the kept text
- **Decision**: the plan that arrived whole; what came of the second answer goes into the box.
- **Rationale**: the first can be repaired by hand; a fragment can't.
- **Alternatives considered**: the newest text, as MG-4969 does for another model's whole answer. Here it is only a part.

  When the second answer comes whole but holds no plan that can be kept, the first stays too (first reading, A2).

### D7: a part is stored only after the safety checks
- **Decision**: size, hidden characters and instruction text are checked on the joined part; refused: box only (ruling 501).
- **Rationale**: the checks run for whole answers only (`response_isolation.cpp`, `if (!resp.ok)`), so a part would get past them.
- **Alternatives considered**: never store a part (the plan that was cut off would be lost with the window).

### D5: a role's words aren't written
- **Decision**: window only, with the question before they go.
- **Rationale**: `refused_answer.h`, MG-4131 and MG-4969 promise that the words aren't kept. The owner can decide otherwise later.
- **Alternatives considered**: kept among the refused answers.

### D6: the text travels with the provenance
- **Decision**: `Provenance::unusedAnswer`, handed on only for a fallback outcome.
- **Rationale**: only the role knows whether it used the answer, and every role reports through its provenance. A hook at the provider sees every reply but
  not its fate.
- **Alternatives considered**: a list in `RunProviderGate`.

## Facts

- `setContinuation` has no caller in the program: the window ends a plan that was cut off at once.
- `src/qt/llm.cpp`: a body that can't be read, or that broke off, gives the program no text at all. Out of scope.

- `receive()` has the cut-off part in `ask.cutText` and drops it on every failure. `replyHash` of a cut plan is stored.
- `checkLlmPlanReply` returns before it fills `mgl` for a reply over 64 KiB, an empty one and one without a line "MGL 1".
- `history()` reads the draft field for each result event, whatever its status. Older versions of the studio do the same and show nothing for a
  failed attempt, so a song written by this version opens there.
- `durable_tool_loop.cpp:434`: with `openWithoutAnswer` a reply without an answer from the model isn't recorded, and nothing is reported.
- In a run that can be resumed the song's record holds the words of every answer that came through (`BlobKind::Response`, not encrypted). The privacy guide's list "Text
  that is kept without transcripts" doesn't name that. Older than this feature; for the lead.
- `StructuredResponse::refusedText` is commented "never written to a record". The comment gets this feature's exception, beside MG-4969's.
- A server's body reaches `refusedText` only without streaming, in `src/qt/claude.cpp`. It can hold the model's reasoning; MG-4260 shows it as it came.

## Risks

- More boxes: a run with several failed roles now ends with one box and one question. That is the purpose; a role that worked shows nothing.
- `test_ai_song_flow` and `test_composer_session` read messages of failed attempts. Their stand-ins mostly fail without text, so most stay as they are.
