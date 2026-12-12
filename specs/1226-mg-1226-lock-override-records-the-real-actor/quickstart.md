# Quickstart: Lock override records the real actor

Build (slot root, through the build token) and run:

```text
ctest --preset agent-ninja-release -R "core\.workspace_(lock_override_actor|service_standalone)|cli\.studio_edit|workspace_qt" -j 8 --timeout 900
```

Expected: `workspace_lock_override_actor_check: OK` (three drivers record three labels; agent and unflagged
command-line combined clear-and-edit commits refused with the head unchanged; a person's restore accepted).

Manual: `studio lock remove --kind track --track <id> --allow-lock-override` piped from a script records
`script:lock-override` in `studio history list --json`; the same from an agent's shell records
`agent-session:lock-override`.
