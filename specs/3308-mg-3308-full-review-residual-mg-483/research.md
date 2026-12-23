# Research: MG-3308

## R1 Readers and their error codes
- `referencesFromJson` (list): a member's error is returned as is (`profile.json`, `profile.kind`, `profile.id`,
  `profile.secret`, `profile.secret_field`); one bad member refuses the list.
- `parseProviderChoice` (stored choice, schema `mg.composer.provider/1`): wraps reference errors as
  `composer.provider.reference` keeping the message.
- `parseQuickStart` (new-song draft, schema `mg.composer.quickstart/1`): returns the reference error as is.

## R2 Matrix outcomes (inputs on the reference object)
| input | list | choice | draft |
|-------|------|--------|-------|
| valid | ok | ok | ok |
| unknown id (well-formed, unconfigured) | ok | ok | ok |
| tampered id | profile.id | composer.provider.reference | profile.id |
| secret field name (`api_key`) | profile.secret_field | composer.provider.reference | profile.secret_field |
| secret text in model | profile.secret | composer.provider.reference | profile.secret |
| wrong type (kind is a number) | profile.json | composer.provider.reference | profile.json |
| unknown extra key | ok | ok | ok |

Decision: these are the fixed outcomes the test asserts; the first implementation run confirms them against the
product, and any disagreement is a finding (the product changes only where MG-483's spec is unambiguous).

## R3 Planted substitution
- The oracle takes a resolver function; the real one (`reg.find(ref.id)`) passes; a planted one returning the first
  profile of the same kind fails on the different-model case.

## R4 Archive
- `storeNewSongDrafts(service, "main", draft)` on a SQLite store, `exportArchive` with `sqliteStoreOpener()`,
  `importArchiveAsNewWorkspace` into a fresh folder, then `latestDrafts(service, "main").get(kProviderDraftKey)`.
