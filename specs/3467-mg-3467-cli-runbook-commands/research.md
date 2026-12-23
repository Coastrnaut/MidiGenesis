# Research: MG-3467

## R1 Help source
- Decision: print `optionNamesFor(command)` per command. Rationale: the same set refuses unknown options (MG-1078), so a
  page option accepted by the check is accepted by the client. Alternative: hand-written help (drifts).

## R2 Running the client from a test
- Decision: the cmake script runs `mg_real_run --help` only. The tier manifest refuses tests whose command executable is
  mg_real_run; here the command is cmake and `--help` returns before the share, authorization or any chain.
- Alternative: parse the C++ source table in CMake (fragile, not "the --help text" the AC names).
