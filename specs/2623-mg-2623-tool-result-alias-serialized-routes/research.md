# Research: MG-2623

## Decision 1: serialize with the routes' own builders
- **Decision**: `buildMessagesBody` and `buildChatCompletionsBody`, the functions the adapters and the payload preview
  use for the bytes they hand over.
- **Rationale**: AC-1 asks for the serialized request, not the request object MG-660 checked.

## Decision 2: real tools through the real tool loop
- **Decision**: `runToolLoop` + `orch::songClientTool` on a `CompositionState` snapshot; scripted model.
- **Rationale**: the source finding was about the tools' real answers; planted text cannot prove their scope.

## Decision 3: the Claude Code program route
- **Decision**: assert its refusal of tool turns (`cli.unsupported_request`, nothing started).
- **Rationale**: it never carries tool answers, so there are no bytes to inspect.
