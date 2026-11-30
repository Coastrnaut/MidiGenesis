# Quickstart: MG-163 MGL schema tooling

```powershell
cmake --build --preset windows-msvc-debug --target midigenesis test_mgl_schema mgl_core_check
ctest --preset windows-msvc-debug -R "test_mgl_schema|cli.mgl_schema|cli.mgl_examples|core.mgl_standalone"
build\windows-msvc\Debug\midigenesis.exe mgl schema --out schema.json
build\windows-msvc\Debug\midigenesis.exe mgl examples
```

Expected: tests pass; `schema.json` equals docs/mgl/mgl-1.schema.json (ignoring line endings). To change the schema: edit the
field table, bump `kMglSchemaRevision`, update both pinned hashes and regenerate docs/mgl/ with the commands above.
Contract: [contracts/schema-tooling.md](contracts/schema-tooling.md).
