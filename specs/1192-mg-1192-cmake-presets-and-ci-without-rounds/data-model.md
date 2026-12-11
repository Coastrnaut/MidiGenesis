# Data model: MG-1192

- **IntegrationReview** (JSON read by cmake/integration_review.cmake): `schema` in {`mg.integration/2` (written),
  `mg.r8.integration/1` (read only)}, `allowed_paths` (exact path or `dir/`), optional `pin`, `restricted_ref`,
  `picks`. Any other schema value is refused with the existing usage message naming both accepted strings.
- **Match kind** (per inventory row in the four areas): 1 comment, 2 test name, 3 sub-command, 4 kept path or schema,
  5 other meaning; each kind has the rule of research R1-R5.
