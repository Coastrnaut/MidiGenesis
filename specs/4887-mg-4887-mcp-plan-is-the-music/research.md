# Research: MG-4887

**Decision**: use `mgl::decompile(song, plan)` as the test for "the plan gives the song".
**Rationale**: it compiles the plan with the song's stored seed and guard and compares everything; `midigenesis mgl decompile` uses it too.
**Alternatives**: comparing the plan text before and after an edit (says nothing about notes); a second rule here (two rules drift apart).

**Decision**: keep `mgl` and add the notes beside it.
**Rationale**: the plan holds the form and the engines; the notes hold the music. An assistant may need both, and older clients read `mgl`.
**Alternatives**: replacing `mgl` by the notes (loses the form without a word).

**Decision**: refuse calls on the project, let calls on drafts through with a notice.
**Rationale**: the old project has no owner any more, the file is the person's; a draft is work of the session and exists nowhere else.
**Alternatives**: reloading on every call (the revision would change under the assistant); a notice only (the edit still lands on old music).

**Decision**: compare by content hash, then by revision.
**Rationale**: times and sizes miss changes on some file systems; the revision ignores layout.
**Alternatives**: file time only.
