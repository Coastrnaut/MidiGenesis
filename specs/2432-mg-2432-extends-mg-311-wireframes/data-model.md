# Data model: MG-2432

- **Kept-drag check** (editor, per refresh): inputs are the shown song's in-scope tracks (id, notes, locked), the shown scope token and time map, and the same of the new song. Keep when the gesture is pressed and all three are equal; else end (MG-421).
- **Solo visibility check** (test only): for each track row r at size s: the rectangle of the Solo cell widget in viewport coordinates, the viewport rectangle, enabled state; pass when contained and enabled.
