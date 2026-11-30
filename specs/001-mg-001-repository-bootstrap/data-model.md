# Data Model: MG-001 Repository bootstrap

Build-graph entities (no runtime data model in this feature).

| Target | Kind | Links | Owner responsibility |
|---|---|---|---|
| `mg_core` | static lib | none (STL only) | music data, MIDI, algorithms, export |
| `midigenesis` | exe | `mg_core` | headless CLI |
| `mg_qtsupport` | static lib | `mg_core`, Qt Core/Network/Sql/Multimedia/Concurrent | optional Qt services |
| `mg_gui` | static lib | `mg_qtsupport`, Qt Widgets/Gui | studio widgets |
| `midigenesis_studio` | WIN32 exe | `mg_gui` | desktop studio |
| `core_standalone_check` | exe/test | `mg_core` | boundary + smoke |
| `test_*` | QtTest exe | `mg_core` (+qt/gui per folder) | unit/integration tests |

Validation rules: `mg_core` link interface must contain no `Qt6::*` (checked by the core-only preset
whose CMake cache contains no Qt entries).
