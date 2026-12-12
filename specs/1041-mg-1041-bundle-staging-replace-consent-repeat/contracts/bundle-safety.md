# Contract: MG-1041
- `exportBundle(..., opt)`: opt.replace=false refuses an existing target with `bundle.exists`; true replaces after the
  new bundle is complete; failure restores the old bundle (`bundle.swap`).
- `midigenesis export <project> --dir D --name N [--no-audio] [--replace]`.
- Studio: prompt text and buttons per spec Clarifications answer 4.
- manifest.json gains `identity` (Clarifications answer 5).
- `recoverInterruptedBundle(parentDir, name, waitMs)` (amendment 001): puts back the one complete previous bundle when the
  target is missing; returns `BundleRecovery`. Errors: `bundle.unsafe_name`, `bundle.no_parent`, `bundle.io`,
  `bundle.interrupted`, `bundle.busy`, `bundle.swap`. `exportBundle` does the same first, before staging.
- CLI: one line `bundle_note: <sentence>` per note on success; on an error the sentence is part of the message.
- `midigenesis studio export --format package --json`: `notes` (list of sentences) only when there is one.
- `existingBundle(parentDir, name)` (amendment 002): `None`, `Bundle` (manifest schema `midigenesis.bundle`), `EmptyFolder` or
  `Other`. `exportBundle` gives `bundle.exists` for `Other` whatever `replace` says.
