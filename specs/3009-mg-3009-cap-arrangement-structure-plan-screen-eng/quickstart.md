# Quickstart: MG-3009

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(core\.section_edit|backlog\.cap_3009\.ac01_.*|test_section_edit_panel|backlog\.mg_2936\..*|gui\.menu_letters_free)$" -j 8
```
Expected: all pass. By hand: open a song with a chorus, Section inspector, choose the chorus, Move before the verse, Preview (the notices name the pickups), then Alt+R and Play: A "now" and B "after the edit" from one bar before the chorus.
