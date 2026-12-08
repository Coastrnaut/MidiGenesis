# Contract: mg_r7_converted_test()

```cmake
mg_r7_converted_test(
    NAME <ctest name or pattern>
    PROGRAM <program name> RUNNER <mg_core_tests|mg_qt_tests|mg_studio_tests> SOURCES <src>...   # C++ form
    # or: SCRIPT <repo-relative cmake -P script>                                                  # script form
    SUBJECT_HEADERS <hdr>...  SUBJECT_LIBS <lib>...
    ALLOW_INCLUDES <hdr>...   ALLOW_LINKS <lib>...
    FIXTURES <dir>...  OLD_HARNESS <path|none>  SUBPROCESS_SCRIPTS <path>...)
```

- C++ form: calls `mg_test_program(<RUNNER> <PROGRAM> <SOURCES>)`, `target_link_libraries(<PROGRAM> PRIVATE
  mg_test_harness <ALLOW_LINKS>)`, `mg_apply_flags(<PROGRAM>)` and adds tests/harness to its include path.
- Records the registration in the global property `MG_R7_CONVERTED_TESTS` (for diagnostics only; the governance check
  reads the source text).
- Fails at configure time when both or neither form is given, or ALLOW_INCLUDES / ALLOW_LINKS keywords are missing.
- Does not call add_test: the caller keeps its `add_test` / `set_tests_properties` text (T2).
