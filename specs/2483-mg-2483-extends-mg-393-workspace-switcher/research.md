# Research: MG-2483

## R1 Pending project
- Decision: modelled as "nothing published" (serial 0), the state StudioShell is in when restoring at startup before a song opens.
- Rationale: commands.cpp:43 refuses needsSong commands at serial 0; workspace commands are registered with needsSong false (studio_shell.cpp:1625).

## R2 Where the GUI notice is tested
- Decision: split MG-2483-gui; the core test reproduces the startup order without Qt.
