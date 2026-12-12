# Research: MG-1246

- Decision: `pmath::sqrt(x)` returns `std::sqrt(x)`. Rationale: IEEE 754 requires a correctly rounded square root, so
  the bits are already identical on every conforming platform; wrapping keeps the call rule exception-free and changes
  no output. Alternative: leave sqrt direct (rejected: the acceptance names sqrt).
- Decision: `pmath::log2(x)`: exact exponent for powers of two (frexp mantissa 0.5), else `pmath::log(x) * kInvLn2`
  with kInvLn2 = 1.4426950408889634 (binary64 of 1/ln 2). Rationale: deterministic, about 2 ulp. Alternative: port a
  musl log2 polynomial (rejected: more code, no musical gain at these magnitudes).
- Decision: convert every listed site; verify with the Windows X1 census (132 outputs), the goldens and the X8 table
  written before conversion. Rationale: any moved bit at a rounding tie shows up as a hash change. If a hash moves, the
  rule of the spec clarifications applies (versioned table or the site stays and is listed).
- Decision: the check is a C++ `mg_repo_check` check (tooling is C++, CLAUDE.md), with a comment stripper for `//`
  and `/* */` and a token rule (name preceded by a non-identifier, non-`.`, non-`::`-qualified-by-pmath character).
- Decision: X8 census as a CMake script like X1 (standard CMake only, portable). Presets progressive_trance,
  synthwave, ambient; seeds 1-3; any preset that has no lead role is replaced by the next preset that has one
  (recorded in the driver header).
