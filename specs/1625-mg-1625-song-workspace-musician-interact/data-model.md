# Data model: MG-1625

- **ConflictAudition** (not stored): audible, reason, region (bars), sides (current, incoming, base when allowed).
- **LibraryEntry.linked** (stored in the library JSON as "linked", optional): the location the person relinked to; only
  honoured while it is one of the sighted locations of the identity.
- **DuplicateChoice** (not stored): identity, facts per location (path, head version number, versions, branches, last edit).
- **LibraryEmpty** (not stored): reason, action id, action label.
