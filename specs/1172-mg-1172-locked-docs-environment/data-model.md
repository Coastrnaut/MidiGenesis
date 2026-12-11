# Data model: Locked docs environment

## Lock entry (`manual/_env/docs-lock.txt`)
- package (text), version (one exact version), hashes (one or more sha256 values), kind (direct or transitive, from a
  trailing comment).
- Rules: exactly one version; at least one hash; package names unique.

## Python pin (first line of the lock)
- major.minor (default 3.12). The command compares major and minor only.

## Licence row (`manual/_env/licences.tsv`)
- package, version, licence, source, status (`accepted` or `reviewed`), note (required when `reviewed`).
- Rules: one row per lock entry, same version; no row without a lock entry; licence outside the accepted list needs
  `reviewed` and a note.

## Lock finding
- file, package, rule (unpinned, unhashed, hash-mismatch, no-licence-row, orphan-licence-row, unreviewed-licence,
  python-version, missing-wheel), plain message.
