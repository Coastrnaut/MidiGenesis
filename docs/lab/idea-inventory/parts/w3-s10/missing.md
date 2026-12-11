# Missing and partly done ideas: part w3-s10

Pin: f91f77541. Source folder: docs/lab/research-review-audit/agents-1210b/ (b88 to b99 and h1-staging).

## Workflow: generate

- R-IDEA-11003 (partly done): `--tool-turns N` exists for the gen-t census path, but the full-song route has no
  bound on tool calls per window and does not record one (MG-1133).
- R-IDEA-11008 (missing): `--role-tool-turns N` and `--role-tools off` exist only on a reserve build; the main
  build gives the musician no per-role control of tool turns.
- R-IDEA-11010 (missing): the F16 brief grammar (seeded choices, checks V1-V9) is a hand procedure; no command makes
  or checks such briefs.

## Workflow: edit

- R-IDEA-11009 (partly done): the effective pitch range of each role comes from several files that disagree; no single
  table or command shows the range a role will really use. Briefs can carry role_ranges (MG-1054).

## Workflow: recover

- R-IDEA-11006 (missing): result.json of a resumed run folder lists only the last process's wire results, so a
  resumed song's full request history is not in its result file.

## Workflow: other

- R-IDEA-11005 (missing, audit): aisong writes no per-song cells file, so song outcomes must be rebuilt from
  result.json and logs.
- R-IDEA-11007 (missing, audit): bench cell rows lack the effort and tool-iteration limit actually used.
- R-IDEA-11011 (missing, record integrity): roots_record.py and models_page.py do not refuse to run when edited.
- R-IDEA-11014 (missing, timing): the per-request wall-time timer includes the credential read.
