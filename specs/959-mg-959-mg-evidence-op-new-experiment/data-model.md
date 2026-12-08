# Data Model: op new-experiment/freeze (MG-959)

Experiment folder docs/lab/experiments/NAME/ (name `^[a-z0-9][a-z0-9-]{0,63}$`):
- prereg.md: `# Experiment NAME (draft preregistration)`, blank, instruction line, blank, then `- **<field>**: ` for each
  of the 23 PREREG_FIELDS, final newline.
- run.py: RUN_TEMPLATE with `{name}` filled (doubled braces become single).
- fixtures.json: `{"fixtures": []}` indent 2; entries `{path, sha256}` added by the researcher.
- results/.
- prereg.lock.json (mg.r6.experiment.lock/1): name, prereg_sha256, run_sha256, fixtures_sha256, lint [{rule, file, line}].

New-experiment result: {name, folder (root-relative posix), files ["prereg.md", "run.py", "fixtures.json", "results/"],
fields 23}. Freeze result: the lock object.
