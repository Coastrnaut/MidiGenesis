# Research: safe answers

## D1: name the preset and the Escape answer in the code

- **Decision**: every risky question calls for its harmless answer explicitly.
- **Rationale**: without a preset, Qt picks a button by its role and by the system's button order, so the result can differ by platform.
- **Alternatives considered**: relying on Qt's choice where it happens to be harmless (rejected: unseen and platform-dependent); a
  shared question helper (rejected: rewrites about 45 places and collides with six open branches).

## D2: answer the real question, not an injected one

- **Decision**: the test leaves every answer hook unset and presses keys on the window that opens.
- **Rationale**: sweep W found that the existing tests inject the answer, so a wrong preset or a swapped return value stays green.
- **Alternatives considered**: a check of the preset only (rejected: it does not see what the caller does with the answer).

## D3: the list is compared with the source

- **Decision**: the test reads the program's source folder, finds each question box and compares file, title and preset with its list.
- **Rationale**: a question that no test opens is otherwise invisible. The scan is a guard on completeness, not proof of behaviour.
- **Alternatives considered**: a run-time registry of questions (rejected: product code that only a test reads).

## D4: a key press goes to the widget with the focus

- **Decision**: Enter and Escape are sent to the focused widget of the open question, or to the question when none has the focus.
- **Rationale**: this is the way the window system delivers them; the preset button and the Escape button then act by Qt's rules.
- **Alternatives considered**: calling the button that `defaultButton()` returns (rejected: this would test the setter, not Enter).

## D5: what was found harmless is recorded

- **Decision**: a planted fault removes each repair again; if the test stays green, the finding is reported as harmless as built.
- **Rationale**: the sweeps derived the behaviour and never ran it.
- **Alternatives considered**: none.
