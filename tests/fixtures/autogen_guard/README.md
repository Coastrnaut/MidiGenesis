# Code-generation scanner fixtures (MG-639)

Inputs of `build.autogen_guard` (tests/cmake/autogen_guard_test.cmake). They are never compiled: each file only
exercises `mg_sources_need_autogen` (tests/cmake/MidiGenesisTestRunners.cmake).

| File | Expected |
|---|---|
| plain.cpp | no generation needed |
| comment_only.cpp | no generation needed (mentions QObject, no macro) |
| qobject.cpp | needed (Q_OBJECT) |
| gadget_header.cpp | needed (Q_GADGET in the same-name header gadget_header.h) |
| moc_include.cpp | needed (includes a generated .moc file) |
| ui_include.cpp | needed (includes a generated ui_ header) |
| namespace.cpp | needed (Q_NAMESPACE) |
