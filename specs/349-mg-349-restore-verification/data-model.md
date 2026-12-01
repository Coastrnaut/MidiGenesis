# Data model: MG-349 Restore verification

No migration. A restored workspace is a normal workspace folder `<target>/workspace.sqlite` with one additional event:

| Event kind | Subject | Payload |
|---|---|---|
| `workspace.restored` | none | `{"actor":"system","backup":"<backup id>","backupCreatedAt":"<UTC>"}` |

Staging: `<parent of target>/.restoring-<target name>-<8 hex>/` (removed on failure; renamed to the target on success).

Checks in order: target absent → manifest readable and schema 1..kSchemaVersion → MG-347 folder verification → every
version decoded → copy → hash equal → writable open (migrations) → event → integrity report → close → rename.
