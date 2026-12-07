# Research: MG-984

- **Token scan vs regex** — Decision: identifier token scan after literal/comment stripping, map lookup per token.
  Rationale: ~350 files x ~60 patterns with std::regex is slow on MSVC; the token scan is linear. Alternative: a
  compiler-based include-what-you-use run (rejected: no Linux compiler or IWYU on this host).
- **Which names** — names whose headers MSVC pulls in transitively and libstdc++/libc++ do not guarantee; excluded
  `std::size_t`, `std::initializer_list`, `std::begin/end/size/data` (standard makes them available via container and
  C-library headers). Exploratory review (Python, scratch only, not committed) found 27 sites in part 1.
- **Platform macros** — allowlist build_provenance.cpp (MSVC /fp mode probe with portable `#else`), portable_math.cpp
  (MSVC/Clang pragmas with `STDC FP_CONTRACT` fallback), package.cpp (MSVC compiler name in the environment block,
  nothing elsewhere). The seam header include/midigenesis/core/platform.h is out of scope (MG-986).
- **Pins** — exact.mgl is generator-free; reference.mgl exercises generators (its notes depend on part 2 too, which is
  fine for a Windows identity pin). Format fixtures give canonical text. Pins compared on every platform: a Linux
  mismatch is a finding for MG-985/MG-994..999, never a pin change.
