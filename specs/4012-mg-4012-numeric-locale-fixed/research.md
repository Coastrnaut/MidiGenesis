# Research: MG-4012

## R1 Reader
- Decision: `std::from_chars` for double after a character check.
- Rationale: never looks at the locale; already compiled on Windows, Linux and macOS CI (src/core/json.cpp:253).
- Alternatives: strtod_l/_strtod_l (two spellings per platform); an istringstream imbued with the classic locale (slower,
  accepts leading spaces unless checked).

## R2 Set the format back
- Decision: `setlocale(LC_NUMERIC, "C")` right after the application object, as Qt's QCoreApplication documentation
  (Locale Settings) recommends; only LC_NUMERIC, so messages and collation keep the person's settings.

## R3 Which reads move
- Decision: money, caps and limits (Clarifications). Other numbers are fixed by the call; moving all 102 reads is a larger
  change with no money at stake.

## R4 Test without a comma locale
- Decision: exit 77 with "not run: no comma locale", SKIP_RETURN_CODE 77, so CTest lists it as Skipped; MG_REQUIRE_COMMA_LOCALE=1
  in the Linux CI job turns that into a failure. The plain `midigenesis` program is not used for AC-1 (no Qt object).

## R5 The ledger's first clause
- The ledger asks to run AC-1 without the fix first. That run is T002; if it passes, AC-1 is closed as refuted for the CLI
  and the call is kept as the guard. AC-6 stands either way, since the reader is locale-free by itself.
