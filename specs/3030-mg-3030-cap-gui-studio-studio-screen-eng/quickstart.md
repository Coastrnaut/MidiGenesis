# Quickstart: MG-3030

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(governance\.panels_docked.*|backlog\.cap_3030\..*|governance\.ia_catalogue.*|docs\.panel_reference.*|ux\.capability_map.*|core\.shell_layout|core\.shell_levels|gui\.menu_letters_free)$" -j 8
```
Expected: all pass; the check prints 0 findings.
