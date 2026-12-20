# Data Model: Cross-platform MIDI hashes (MG-1733)

- **Cell key**: `<song>/s<seed>/<arm>` (songs lofi_hiphop, pop, rnb, rock, trap; seeds 1, 20261203; arms default,
  boundary-aware). 20 keys.
- **Hash kind**: `notes` | `identity` | `smf` (new). `smf` = lowercase hex SHA-256 of the SMF bytes.
- **Pin**: map `<cell>~<kind>` -> 64 hex chars. 60 entries; equality required (pin count = hash count).
- **Receipt row**: `<cell>\t<kind>\t<hash>`; header rows `platform`, `compiler`, `commit`. Valid kinds now include `smf`.
