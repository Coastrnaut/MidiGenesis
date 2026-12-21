# Data model: MG-1856

- **Command block**: page, line, info words (`mg-verify`, `mg-usage`, `host=`), lines.
- **Host list**: one or more of `windows`, `linux`, `macos`, comma separated, no spaces.
- **Defect classes**: `HOST`, `UNVERIFIED`, `USAGE`, `NETWORK` (new); `DRIFT`, `EXIT`, `FOREIGN` and the others unchanged.
- **Scope pages** (`--scope commands`): README.md, docs/guides/quickstart.md, engines.md, ai-composer.md, professional.md.
