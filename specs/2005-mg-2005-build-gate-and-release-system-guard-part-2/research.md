# Research

- **Decision**: walk the include graph in the source text. **Rationale**: the check runs in every preset without a
  build and sees code of all platforms. **Alternatives**: compiler dependency files (need a build, one platform, and
  they lack headers behind other platforms' conditions); the configure-time guard (only `mg_core`, only links).
- **Decision**: resolve an include as the compiler would (folder of the file, `include/`, `src/`), then by path end over
  `include/` and `src/` for quoted includes. **Rationale**: a few targets add their own include folders
  (`studio_core.h`); following all matches can only find more. **Alternative**: read the include folders from the build
  files; more code for a handful of headers.
- **Decision**: files of the layer itself are start points only. **Rationale**: their includes are judged directly, so
  a second report would repeat it.
- **Decision**: unwrap `$<...:x>` to `x` whatever the condition. **Rationale**: a link that exists in one configuration
  is a dependency. Before, every item starting with `$<` was skipped.
- **Finding (prototype, 2026-12-21)**: on 24cd157a13 the walk without the approved exceptions finds no indirect
  include violation in any of the 10 rules. The exceptions of `src/cli_ws/studio_host.cpp` bring in further service headers.
