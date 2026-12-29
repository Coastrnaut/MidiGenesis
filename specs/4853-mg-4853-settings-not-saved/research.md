# Research: MG-4853

- **Decision**: test before writing, put back after a failure. **Rationale**: Qt keeps keys that could not be written and writes them with the next change of any
  setting, so a looser value would be stored later without a choice; a sticky error would also make every later open look damaged (MG-4379). **Alternative**: only look
  at `status()` after `sync()`; refused for both reasons.
- **Decision**: values in force are applied in the loaders. **Rationale**: the settings are read in many places (requests, live checks, Claude Code's hold, budgets);
  one place cannot be forgotten. **Alternative**: each page keeps its own copy; refused, other windows would use the stored value.
- **Decision**: kept per settings file, for the life of the program. **Rationale**: the spec's FR-003; tests use their own files.
- **Decision**: no retry by a timer. **Rationale**: the person decides; the next change stores it (FR-006).

## Other places that write settings without looking at the result

Guarded settings, all covered here: panels.cpp (network, provider), provider_studio.cpp (preferences, retention answers), ai_settings_page.cpp, ai_connection.cpp,
claude_connect_service.cpp, provider_parameters.cpp, the migration in providersettings.cpp.
Not covered: provider_profiles.cpp (names of connections, permits nothing); consent.cpp (removes old grants that were taken over once; the consent file itself is checked);
mainwindow.cpp at closing (marks that only make a later loss visible); usersettings.cpp (damaged files, MG-4379). Layout, theme, sound, shortcuts and drafts guard nothing.
