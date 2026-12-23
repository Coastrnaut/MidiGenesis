# Research: MG-4428

## 1. Is the fault real?

Yes, and in the opposite direction from the first suspicion. `candidateModel` (candidate_flow.cpp:95-101) says "a model's work" only for a
candidate with a `provider` parameter or the source `ai_verb`. Both ways of editing keep the child with the source `tool`, the tool
`person.edit` and only the parameter `surface`. `apply` (candidate_flow.cpp:526) then stores no provider, and `AuthorshipTracker::update`
reads a person's version without a provider as the person's. `aiProvenanceMark` finds no model.

A second look at the other ways in which a person changes a proposal before accepting it: accepting parts of a draft (MG-508) and the
composer's exact accept keep the provider; the note-by-note walk (`applyChangeWalk`) has no caller in the product.

## 2. Where are the person's notes recorded?

**Decision**: in the kept child's record, as an optional field.
**Rationale**: `WorkspaceService::revisionMetadata` refuses a version record with a field that it does not know ("unknown field in the
commit record", service.cpp:1189-1190). A new field there would make a song look damaged to an earlier build. A kept candidate's record may
have more fields. An applied candidate can't be discarded, and a discarded one stays stored.
**Alternatives**: a field in the version record (rejected, see above); two versions, the model's and then the person's (rejected: one Apply
would need two Undo steps and show a version that nobody approved); comparing with the parent when the marks are read (rejected: the parent
can be discarded, and a chain of edits would lose who wrote what).

## 3. How does a reader know that a version came from an edited candidate?

**Decision**: the provider profile `candidate.edited`.
**Rationale**: the profile is a free label that MG-4146 already uses to say where a model's work came from. Without it, a record that can't be
read would silently make the person's notes the model's.

## 4. Which notes count as changed?

**Decision**: the rule of the note marks (`sameNote` in authorship.cpp), offered as one function.
**Rationale**: a second rule could disagree with the marks. Locks and release loudness are no change there.

## 5. Merges

On this base a merged draft's notes all take the author of the merge. MG-4329 repairs that by reading the merged branch version by version.
Its reader and this one meet in `AuthoredVersion` and in the step that gives a version's own notes their author.
