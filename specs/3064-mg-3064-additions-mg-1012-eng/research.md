# Research: MG-3064

- Decision: guard the existing manual job instead of adding a second workflow. Rationale: the job already has the shape
  AC-2/AC-3 ask for; a second workflow would duplicate a 2-4 h job and change CI. Alternative: a new
  `repro.yml` (rejected: duplicate, and the lead brief forbids changing existing jobs or triggers; adding a parallel
  one is not needed).
- Decision: a CMake script, not an `mg_repo_check` subcommand. Rationale: the MG-1012 tool and its test are CMake
  scripts; a script test needs no build, so it runs in every suite at once. Alternative: C++ in mg_repo_check (rejected:
  needs a build for a text check of four files).
- Decision: text rules, not a YAML parser. Rationale: no new dependency; the workflow is hand-written with a fixed
  2-space layout, and the planted cases prove each rule bites. Limit: a reformatted workflow (other indentation) fails
  the check with `job-missing`, which is safe (a person then updates the check).
- Decision: the equal-manifest record stays open. Rationale: only a person may start the manual run; an agent-started
  CI run is outside the brief.
