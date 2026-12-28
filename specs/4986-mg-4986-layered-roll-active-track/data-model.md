# Data model: MG-4986

No stored data changes.

| Name | Where | Value |
|------|-------|-------|
| Roll in front | StudioShell | the shown edit tab's roll; for another tab, the roll tab shown last (layered roll at start) |
| Active track of a roll | each roll | layered: `layers().active()`; single-track: `track()`; 0 when none |
| activeTrackInFront | MainWindow | the shell's answer, or the single-track roll's track without a shell |

Rule: a command reads the track once, when it starts. Record arm keeps the armed track until disarmed.
