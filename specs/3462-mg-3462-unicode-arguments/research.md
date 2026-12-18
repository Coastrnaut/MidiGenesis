# Research: MG-3462

## R1. How the programs should receive their arguments

- **Decision**: application manifest with `activeCodePage UTF-8` (the file mg_repo_check already uses, MG-3448), shared
  from cmake/.
- **Rationale**: Windows then converts the command line to UTF-8 for the narrow `main`, and every narrow file-name
  conversion inside the program (C runtime `fopen`, `std::ifstream(std::string)`, `std::filesystem::path(std::string)`)
  also reads UTF-8. src/cli/main.cpp builds three paths straight from `argv` with `fs::path(argv[i])` (lines ~2619,
  2647, 2689) and passes `argc/argv` to about twenty command handlers; a wide entry point alone would hand those UTF-8
  strings that the narrow conversions still read in the old code page, so it would need every such site changed. No
  source change is needed with the manifest, and ASCII arguments give the same bytes as before.
- **Alternatives considered**: `wmain` converting to UTF-8 (the midigenesis_ws pattern, named in the ledger scope):
  correct only where every later conversion uses `pathFromUtf8`; it is not so in src/cli/main.cpp, and it would change
  four entry points of large programs. Recorded as a lead decision: same acceptance, smaller change, one proven pattern
  already in the repository.

## R2. Windows versions

- **Decision**: rely on Windows 10 1903 or later (the supported platform). Older versions ignore the setting and keep
  today's behaviour (clarification 3).

## R3. Test inputs

- **Decision**: generate with the cli.generate arguments; export the committed chart fixture funk-002.mgchart; probe the
  visual host with a missing library (no projectM in tests); check-package on a planted empty folder. All files live
  under the test's build folder.
