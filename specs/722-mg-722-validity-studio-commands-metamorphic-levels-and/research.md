# Research: MG-722

- **Decision**: batch = list parameters in one call plus the request envelope. **Rationale**: `studio run --script`
  is MG-697 (pending, not a predecessor); a script line is a request envelope, which this command already accepts.
  **Alternatives**: a validity-specific script reader (rejected: a second batch mechanism, review finding 2).
- **Decision**: the canary is a core function beside the harness. **Rationale**: the CLI must not compile test
  headers; the planted bug is the harness's own self-check and is named as such. **Alternatives**: a hidden registered
  metric (rejected: it would enter the registry count, cards and catalogs).
- **Decision**: `levels` checks label consistency (hash, level-0 identity, level rule) rather than recounting.
  **Rationale**: the recount lives in MG-717's test program; repeating it in the CLI would be a second measurement.
- **Decision**: preset null in the manifest. **Rationale**: the binary does not know its preset; MG-769's
  evidence-build.json records it per tree and the runner joins it. Binary sha256 likewise (informational, runner-side).
- **Decision**: `--cases` parsed by the handler. **Rationale**: every bad option value maps to one `studio.usage.*`
  code and exit 2.
- Basis: Chen et al. 2018 metamorphic testing survey, doi:10.1145/3143561 (relations as test oracles);
  Claessen and Hughes 2000, doi:10.1145/351240.351266 (seeded generation and shrinking, via MG-711).
