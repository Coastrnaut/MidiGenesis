# Research: MG-1012

## R1 Path trimming on MSVC
- Decision: `/d1trimfile:<root>` for the source and binary roots, under an opt-in option.
- Rationale: removes the root prefix from `__FILE__`-style strings that the compiler embeds. It is undocumented; the
  WIN localisation confirms it on MSVC 19.5x. A documented `/pathmap` is checked then, not assumed.
- Alternatives: fixed build root (junction/subst) for study builds only (post-X06, agreed by the lead); always-on flags
  (rejected: would change Windows outputs during the paid window).

## R2 PDB path
- Decision: `/PDBALTPATH:%_PDB%` only in configurations that link debug information (Debug, RelWithDebInfo).
- Rationale: Release links without /DEBUG, so no CodeView record carries a path; adding the flag there changes nothing.

## R3 GCC/Clang
- Decision: `-ffile-prefix-map=<src>=.` and `-ffile-prefix-map=<bin>=build`, binary map last.
- Rationale: GCC applies the last matching map; the binary root lies under the source root.

## R4 Qt version from the folder
- Decision: read Qt6Core's build string "Qt X.Y.Z (" with `file(STRINGS ... REGEX ... LIMIT_COUNT 1)`.
- Rationale: the version of the library actually shipped (slot tree: "Qt 6.11.1 (x86_64-little_endian-llp64 shared
  (dynamic) ..."), not the configure cache. Files tried: Qt6Core.dll, libQt6Core.so*, QtCore.framework binary.

## R5 Manifest format
- Decision: header `release_manifest qt <v> (sha256  size  path, sorted)`, entries "sha256  size  path" with two
  spaces, lower-case sha256, byte-order sort, "\n". The bin-root format (header `bin_root <path> (...)`) is accepted
  by `check` and `parse`.
- Rationale: matches the recorded bin-root manifest except the header, which must not carry an absolute root, or two
  folders could never compare equal.

## R6 Excluded files
- Decision: skip *.pdb, *.ilk, *.exp, *.lib, *.iobj, *.ipdb, *.obj, *.log, *.map, *.txt and Testing/.
- Rationale: build by-products and logs; the shipped bin-root contains only .exe and .dll files.

## R7 Exit codes
- Decision: 0 pass, 1 difference/refusal, 2 usage error; `cmake_language(EXIT)` on 3.29+, FATAL_ERROR otherwise
  (as cmake/lab_bin_drop.cmake).
