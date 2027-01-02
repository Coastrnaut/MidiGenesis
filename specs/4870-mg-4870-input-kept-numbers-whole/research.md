# Research: MG-4870

- **Decision**: extend `compareFiles`; no second helper. **Rationale**: MG-4755's `outputClash` already calls `isSameFile`, which already asks
  the file system. **Alternatives**: `platform::fileIdentity` (MG-4218) opens regular files only and gives no answer for a folder.
- **Decision**: "not known" refuses only in places that guard a file. **Rationale**: the studio's port export asks before replacing files
  that differ from the chosen one; counting "not known" as the same file there would drop the question.
- **Decision**: the network path needs no special text rule. **Evidence**: R286 rows `UNC localhost`: every command that asks the file system
  refused it; only the text comparison in `mgl registers` let it pass.
- **Decision**: the folder rule walks up the existing folders of the output. **Rationale**: a new file has no identity, but its folder has.
- **Decision**: digits only for whole numbers, `std::from_chars` with a range. **Alternatives**: `wholeOption` (MG-653) rounds 1.5 down with a
  warning; that rule stays for `generate`, where it is documented.
- **Decision**: a number is read with the shared `parseNumber`: plain decimal text, whole, finite.
