# Quickstart: MG-4478

After gate 6, build `mg_core_tests` through the build token, then
`ctest --preset agent-ninja-release -R "^core\.r6_studio_album$" -V --timeout 900`.

| Case | Expect |
|------|--------|
| ALB-S1 | one byte of `01-*.mid` changed; `--overwrite`: exit 7, the file named, every file unchanged |
| ALB-S2 | no change; `--overwrite`: exit 0, files as before |
| ALB-S3 | the same change with `--replace-changed <name>`: exit 0, the file is the export's again |
| ALB-S4 | the old manifest without that file's entry: exit 7, the file named and kept |
