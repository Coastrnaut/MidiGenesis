# Quickstart: MG-1055

1. Reconfigure (`cmake --preset windows-msvc-ninja`) after adding the test cmake fragment; build through the token.
2. `ctest --preset agent-ninja-release -R "^core\.(inspector_findings|shell_inspector)$"`.
3. `ctest --preset agent-ninja-release -R "^cli\.(adherence|r6_studio_adherence)$"` - flag cases and byte-identity
   without the flag.
4. `ctest --preset agent-ninja-release -R "^(governance|docs)\."` (studio catalogue docs).
