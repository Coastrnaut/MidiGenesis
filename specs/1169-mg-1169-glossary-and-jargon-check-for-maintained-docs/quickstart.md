# Quickstart: validating MG-1169

1. `ctest --preset windows-msvc-release -R "^docs\.jargon_check(_negative)?$"` passes.
2. Planted cases: an undefined abbreviation, a README opening with `-R "^core\."`, and a missing listed path each make
   `mg_repo_check jargon --root tests/docs/jargon/planted` print the file and line.
3. Add a line to maintained-docs.txt naming an existing doc: the next run covers it with no other change.
4. Open any listed README: the first section has `What this is:` and `How to run it:`.
