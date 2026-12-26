# Research: Enter in a window

## D1: how Enter reaches a button

- **Decision**: treat a button as reachable by Enter when it is preset, or when it is a push button of a window that Qt may choose by itself.
- **Rationale**: in a dialog, Qt lets every push button take part in that choice unless it is taken out by name. The first one in the window is then pressed by Enter in a field.
- **Alternatives considered**: looking for preset buttons only (rejected: misses Qt's own choice).

## D2: Compose

- **Decision**: while the AI plan is ticked, the window itself takes Enter and does nothing with it.
- **Rationale**: OK stays preset for the plan made on this computer, which costs nothing.
- **Alternatives considered**: no preset at all (rejected: changes the free case); a question before the send (rejected: consent is a step of its own).

## D3: settings

- **Decision**: the window takes Enter from fields, and the buttons of the AI page are taken out of Qt's choice.
- **Rationale**: the pages are built in several files, so one rule at the window covers later pages too.
- **Alternatives considered**: each button by name in all pages (rejected: the next one is forgotten).

## D4: storage and keys

- **Decision**: leave both windows as they are and guard them with a test.
- **Rationale**: Enter presses "Apply budget" there, or "Refresh". Neither removes anything.
- **Alternatives considered**: taking all buttons out (rejected: no fault to repair).

## D5: the list of windows

- **Decision**: compare it with the source, as MG-4864 does for question boxes, and compare each reason "no button is preset" with the file that builds the window.
- **Rationale**: research found that such a reason could become untrue unseen.
- **Alternatives considered**: opening all windows in the test (rejected: many need a whole song and a device, and can neither send nor delete).
