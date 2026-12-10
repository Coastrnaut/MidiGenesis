# Research: MG-1093b

## R1 Device-name set

- **Decision**: `CON PRN AUX NUL COM0-9 LPT0-9 COM¹²³ LPT¹²³ CONIN$ CONOUT$`, base before the first `.`, trailing spaces
  removed, ASCII case ignored.
- **Rationale**: Windows' documented reserved names (Naming Files, Paths, and Namespaces) include COM0-9/LPT0-9 and the
  superscript digits; `CONIN$`/`CONOUT$` open the console. The import rule already treats trailing spaces as part of the
  device test; the export rule must match it (MG-1093 finding 3).
- **Alternatives**: keep two lists (rejected: the cause of finding 3); add `CLOCK$` (rejected: not a device on current
  Windows; MG-1093 informational row).

## R2 Whole-character cut

- **Decision**: after cleaning, if over 100 bytes, step back from byte 100 over UTF-8 continuation bytes (10xxxxxx) to
  the last lead byte whose whole sequence fits, cut there, then trim trailing `_ . space` again and test device names.
- **Rationale**: the input is valid UTF-8 at that point (FR-005 runs first), so a backward scan of at most 3 bytes is exact.
- **Alternatives**: cut by code points (rejected: the limit is in bytes for the file system).

## R3 Dangling links

- **Decision**: walk the absolute, lexically normal target from the first component below the folder's existing part;
  for each existing component that is a link (`symlink_status`), follow its chain (at most 40 hops); if the chain ends
  at a path that does not exist, answer outside. Otherwise keep today's `weakly_canonical` comparison.
- **Rationale**: `weakly_canonical` stops at the first missing component and appends the rest lexically, which turns a
  dangling link into an "inside" answer (finding 1). Judging outside without guessing is the conservative answer
  (clarification 1).
- **Alternatives**: resolve the link target and compare it (rejected: the target may be created later anywhere).

## R4 Invalid UTF-8 and DEL in export

- **Decision**: one validation pass maps each byte not part of a valid sequence, and 0x7F, to `_` before the other steps.
- **Rationale**: the import refuses both (FR-006); `_` runs are already collapsed.
