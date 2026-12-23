# Research: MG-3938

## D1: a declaration with each request, not a guess from its kind

- **Decision**: `ChangeRequest::listeningAids`, `Strict` by default. The service honours `Allowed` only when the caller is the person, the
  program is interactive, and the kind is manual edit, lock change, undo, redo or restore.
- **Rationale**: the kind alone does not tell who made the change. The command line, `studio run --atomic` and several flows
  that store a prepared result also use the person's name with the kinds manual edit and restore. With a declaration they stay strict
  without being changed, and so does every writer that is added later.
- **Alternatives considered**: by kind and caller (relaxes the flows above); a new kind of change (would be stored in every folder and shown
  in every list of versions for no gain).

## D2: the bridge of the studio holds the setting

- **Decision**: `DocumentBridge::setListeningAids`, called by `StudioDocument` where it opens a folder and where it switches the branch.
  `edit`, `editSequence`, `undo`, `redo` and `restoreTo` pass it on; `approve`, `commitEnvelope`, `commitCompiled`, `merge`, `promote` and
  `acceptPartial` do not.
- **Rationale**: the check before the edit reads the same setting, so both checks agree (FR-005).

## D3: storing on the writer thread

The delayed store opens a bridge of its own on the writer thread. The job therefore carries the setting. Without this, a mute would be
accepted, shown, and taken back half a second later.

## D4: lock changes

One step of the person can set a lock and mute another, locked track (one edit of the whole song). Such a step has the kind lock change. The
classic song accepts it, so the folder does too.

## D5: what does not change

- Merges compare on their own before they ask the service, so applying an edit again over another writer's version stays strict.
- The classic approval of a workbench proposal goes through the person's edit path. The proposal has passed the strict check before it can be
  approved (MG-3933), so a mute is refused there.
- Section and region locks do not cover mute, solo and group.
