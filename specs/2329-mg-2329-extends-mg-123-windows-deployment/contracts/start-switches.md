# Contract: start switches

- `--no-gl`: no OpenGL context for the whole start; the roll draws in software with the reason "OpenGL turned off at start".
- `--smoke-roll`: shows the window, Edit workspace, built-in song. Waits up to 5 s for a frame. Prints
  `piano roll: software (OpenGL turned off at start), frames <n>, contexts <k>` and exits 0 when the path is software and n >= 1. Otherwise it exits 1.
- Package launch plan: `midigenesis_studio.exe --smoke-roll --no-gl`, expected 0, GUI (left out with `--no-gui`).
