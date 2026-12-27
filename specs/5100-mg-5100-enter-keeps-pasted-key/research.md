# Research

Read in the source; nothing was run.

## D1: is there a fault left to repair?

- **Decision**: no product change. MG-5007 took "preset" from every button of the page (one function makes them all, also MG-4855's new one)
  and lets the settings window ignore Enter.
- **Rationale**: two guards stand between Enter and "Replace key". The planted fault has to remove both.
- **Alternatives considered**: a question before a key is replaced. That is a new window and new words; the button's name says what it does.

## D2: how the test looks

- **Decision**: the program's real settings window, all fields of the AI page, both Enter keys; the store counts each write and removal.
- **Rationale**: which button Qt would press depends on the window and on what has the focus; a page on its own wouldn't show it.
- **Alternatives considered**: comparing the buttons' properties only. MG-5007's test presses keys as well, but with an empty key field.
