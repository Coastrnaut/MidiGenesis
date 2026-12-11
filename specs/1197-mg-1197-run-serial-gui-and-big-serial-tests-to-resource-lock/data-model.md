# Data Model: MG-1197

- **Test registration**: name (unchanged), RUN_SERIAL (removed for converted tests), RESOURCE_LOCK (adds `qt-offscreen`;
  other locks such as `temp_leak_<name>` kept), all other properties unchanged.
- **Serial set**: names with RUN_SERIAL true in `ctest --show-only=json-v1`; before 172, after 74.
- **Serial wall**: sum of CTestCostData averages over the serial set (slot build, same file before and after).
