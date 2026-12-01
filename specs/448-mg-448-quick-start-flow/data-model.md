# Data model: MG-448

**QuickStartDraft** (`mg.composer.quickstart/1`, canonical JSON): `title` (<= 128 bytes, no control characters),
`brief` (an MG-447 brief object), `provider` (MG-483 profile reference object; default the offline reference),
`parent` (<= 1024 bytes; may be empty before the location step), `plan_now` (bool, default true). Unknown keys refused;
secret-looking provider fields refused by the MG-483 parser.

**Provider choice** (`mg.composer.provider/1`, draft key `composer.provider`): `{"schema", "reference": {id, kind,
origin, model}}`.

**LocationCheck**: `folder` (proposed or given name), `path` (parent + `\` + folder), `problems` (code + message;
`composer.location.relative`, `.empty`, `.chars`, `.reserved`, `.too_long`, `.occupied`, `.workspace_exists`),
`warnings` (`composer.location.network_share`, `.sync_folder`), `ok()` = no problems.

**ProviderOption**: `id`, `label`, `kind`, `model`, `remote`, `isDefault` (offline only).

**QuickStartFlow** steps: Brief -> Provider -> Location -> Review; states Editing, Created, Cancelled. Next on Brief
needs a non-empty valid brief and a title (empty title allowed: "Untitled song"); on Provider a resolvable reference; on
Location `ok()`; Create only from Review.
