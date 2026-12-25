# Quickstart: check MG-4598

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "shell_header|guide_wording" -j 8`
3. Expected: the header case finds the approved sentence and `Exempt` as the default; the old guide sentences are gone.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4598-header-asks-first.patch (header says every send asks first): the header case turns red. This plant waits for the owner's text; the loopback-default and page-wording plants of tasks T012 run before it.
