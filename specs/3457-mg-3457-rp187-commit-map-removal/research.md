# Research: Delete the RP-187 commit map

- **Decision**: Close with a proof of absence.
  **Rationale**: The status record of RP-187 says the map was read from a folder outside the repository and was not copied; history shows no such file.
  **Alternatives considered**: Deleting the feature-id map `id-map.json`: rejected, it is a different file with live readers.

- **Decision**: Leave the pages that mention the map as they are.
  **Rationale**: They say in words that the map was deleted on 2026-12-05 and name no file.
  **Alternatives considered**: Adding "(git history)" marks: rejected, the map is not in git history, so the mark would be false.
