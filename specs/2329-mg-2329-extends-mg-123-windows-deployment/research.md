# Research: MG-2329

## R1 How to be "without GL" on any host
- Decision: a start switch that makes the probe skip every OpenGL call, plus a context-attempt counter.
- Rationale: the gate host has a GL driver, so a real machine without GL cannot be assumed. The switch gives a repeatable proof that the deployed roll needs no OpenGL. It is also a real escape hatch for a person with a broken driver.
- Alternatives: removing GL DLLs from a package copy (Qt6OpenGLWidgets is linked when found, so the start would fail to load: that tests the loader, not the roll); `QT_OPENGL=software` (needs opengl32sw.dll, which the package must not ship). Both rejected.

## R2 Reason precedence
- Decision: `gl_turned_off` before `preference_off`.
- Rationale: the person's switch is the stronger statement (spec Edge Cases), and the status should say why acceleration cannot be turned on.

## R3 The song shown
- Decision: a small built-in song in main.cpp's smoke code, never saved.
- Rationale: there is no product demo song, and the start must not write a file.
