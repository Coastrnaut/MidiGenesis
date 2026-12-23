# Research: MG-2441

## Where the plan screen reads the plan
- Decision: extend `ws::planViewOf` (all screens read it) and print in `studio plan show`.
- Rationale: one core function; CLI is the testable plan screen; MCP (`src/mcp/workspace.cpp` status) and Qt
  (`StudioDocument::planStatus`) read the same view and can show the fields in a follow-up.
- Alternatives: store an updated plan in the envelope on each section edit (rejected: writes plan data the person did
  not compile, against MG-328's "detached reference stays as it was").

## Matching sections
- Decision: by name (compiler writes plan section name as song section label; section edit keeps labels).
- Alternatives: by position (rejected: inserted or removed sections would shift every match).

## Validity of the updated text
- Decision: semantic check of the edited copy; leave the text out when it fails (list still shown).
- Rationale: never offer a plan the compiler would refuse.

## Planted fault
- Decision: the test's scenario check runs on a view whose new fields are cleared (what MG-328 returned) and must
  report the failure, so a revert is caught.
