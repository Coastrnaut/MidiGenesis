# Quickstart: MG-5346

Build `mg_core_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "export\.bundle_safety|output_never_input|shell_recovery"
```

Expected: all pass. At the commit "MG-5346 test" export.bundle_safety is red in the line replace_mac_files (refused with bundle.other_files); the
lines replace_mac_foreign_files, replace_mac_name_own_content and replace_mac_name_folder are green before and after. See
[contracts/system-files.md](contracts/system-files.md).
