# Quickstart: MG-4186

Build (after the gate): `--target mg_core_tests mg_studio_tests mg_qt_tests midigenesis_ws`.
Run: `ctest --preset agent-ninja-release -R "^backlog\.mg_4186\."`.

| AC | test | planted fault |
|---|---|---|
| tab lists the readable ones and names the damaged | backlog.mg_4186.ac01_tab_names_damaged | reload returns at the first bad record |
| a good one applies; the damaged one cannot | backlog.mg_4186.ac02_damaged_not_applied | damaged row buttons enabled |
| nothing deleted | backlog.mg_4186.ac03_nothing_deleted (core check) | reading drops the record |
| cannot be fetched (corrupt or missing blob); restore refuses; child of a damaged parent listed | backlog.mg_4186.ac03_nothing_deleted (`fetchAndRestore`) | `#define MG_PLANT_4186_FETCH`, then `#define MG_PLANT_4186_RESTORE`, at the top of src/orchestration/candidates/candidate_flow.cpp |
| command line | backlog.mg_4186.ac04_command_line_names_damaged | command without the damaged list |
