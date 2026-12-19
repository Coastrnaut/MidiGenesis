# Contract: session roles (MG-1589)

- `coordinatorRoles()` lists 19 runnable step roles: the 14 earlier ones plus `harmony_specialist`,
  `percussion_specialist`, `counterpoint_specialist`, `expression_specialist`, `genre_specialist` (proposal stage,
  after `music_theorist`, before `form_specialist`).
- `defaultSessionRoles()` and `aiSongSessionRoles()` are unchanged.
- `validateSessionConfig` accepts every id of `builtinRoleProfiles()`; `coordinator` adds no step.
- Each of the five runs its review offline (provider commentary only when the session gives a provider and budget) and
  logs `finding` entries ("N finding(s): codes") or a `note` "no finding".
- `aiSongRoleChoices()`: 20 entries; `aiSongRolesFor(set)`: ordered list or `orch.roles.empty`.
- Studio: `AiSongFlow::setChosenRoles`, `chosenRoles()`; panel object names `roleChoice_<id>`; approval refuses an
  invalid set with the coordinator's reason and starts nothing.
