# Data model: MG-1002

Review file (`mg.r8.integration/1`, JSON):
- `schema`: "mg.r8.integration/1" (required)
- `allowed_paths`: non-empty array of strings; `dir/` = folder prefix, otherwise exact repo-relative path (required)
- `pin`: commit (optional; enables drift and SEMANTIC)
- `restricted_ref`: ref name (optional; enables RESTRICTED, UNAUTHORIZED, UNPICKED)
- `authorized_picks`: array of {`sha`: full or abbreviated commit, `note`: non-empty string} (optional)

Finding: `CODE subject detail`. Blocking: OUTSIDE, REWRITTEN, BASE-NOT-MERGED (printed `base not merged`), RESTRICTED,
UNAUTHORIZED. Informational: SEMANTIC, UNPICKED, drift line.
Exit: 0 no blocking finding, 1 blocking finding, 2 usage error (missing argument, unresolvable ref, bad review file).
