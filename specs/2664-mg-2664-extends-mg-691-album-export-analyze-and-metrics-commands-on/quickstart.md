# Quickstart: MG-2664

1. Build `midigenesis_ws` (through the build token).
2. `ctest --preset agent-ninja-release -R "^cli\.(album_export_contracts|r6_studio_analyze)$"` - both pass; the log
   prints the id count, both key-flow values and the export runs compared.
