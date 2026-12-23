# Data Model: MG-2461

## mg.archive.description/1 (`description/archive.json`)
- `schema`: "mg.archive.description/1"
- `written_by`: {product_version, engine_version, system, toolchain}
- `database`: {schema_version, tables: [{name, meaning, columns: [{name, meaning}]}]} - meaning "no description yet" when
  not on the product list
- `entries`: [{pattern, role, format}] - roles: manifest | snapshot_manifest | database | asset | render_midi |
  render_notes | render_index | description | readme
- `formats`: [{id, name, definition}] - ids: smf1, json, sqlite3, utf8_text, container_stored, deflate (only when the archive was written with --compact)
- Rule: every archive entry name matches exactly one pattern; every entry's format id is in `formats`.

## RenderPresence (in-memory)
- `heads`: [{branch, revision, state: present | missing | empty_song | over_limit}]
- `descriptionPresent`: bool

No stored workspace data changes.
