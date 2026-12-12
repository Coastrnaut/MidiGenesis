# Research: MG-2766

- **Decision**: ids from the scripts' opening descriptions, not git history (clarification 3). Git order: E59's
  entry landed first (e590c3d30, 2026-12-07); research's list sets which five come first, the ids MG-930..934 record
  the order. **Alternative**: commit dates (rejected: shallow CI clones, and landing order is not the planned order).
- **Decision**: "first Round 7 id" = first `MG-93`/`MG-94` id in the opening description. Checked on the tree: the
  five name 930..934; the other 37 name 935..949. **Alternative**: any id (rejected: shared-command ids MG-909/917..920
  appear first in some scripts).
- **Decision**: string(FIND)/string(SUBSTRING) and list splitting on lines only; no regular expressions (CLAUDE.md
  readability rule).
