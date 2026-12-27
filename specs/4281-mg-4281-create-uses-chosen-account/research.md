# Research: MG-4281

Read on main 496b67fb6a.

## R1 Is the fault real?

- **Decision**: yes.
- **Evidence**: `src/gui/ai_connection.cpp:278-284` reads the Credential Manager key and gives the provider
  `makeCredentialSource(store_, {})`. It never looks at the key file or the chosen account. Compose uses
  `makeAccountCredentialSource` with the account pool (`src/gui/panels.cpp:1209`).
- **Reach**: `build()` serves the Create page, Vary, Regenerate, Revise with AI and the API session of the verb panel.

## R2 Why not take Compose's key source as it is?

- **Decision**: a stricter source: the key-file account when one is chosen, else nothing; the Credential Manager key only when
  it is the choice.
- **Rationale**: `makeAccountCredentialSource` (`src/qt/keyfile.cpp:46`) falls through to the Credential Manager key when the
  pool is empty, which is the case for a missing file. That is the silent fallback the spec forbids. The account pool and the
  selection rule (`resolveKeySelection`) are reused, not copied.
- **Alternatives**: change `makeAccountCredentialSource` for everybody: it would change Compose, the composer session and the
  status check, which are outside this feature (reported to the lead).

## R3 A source that follows the choice, or a new chain per choice?

- **Decision**: one source that reads the present choice at every send.
- **Rationale**: a new chain starts the counts of the limits again, so switching accounts would get round a limit (FR-005).

## R4 When is the problem checked?

- **Decision**: before a kept chain is handed out, and before a kept API session is handed out.
- **Rationale**: otherwise a chain built while the account was usable would hide the reason, and the person would only read
  "no Claude API key is available".

## R5 Connect with a pasted key

- **Decision**: `applyProfile` stores the Credential Manager token as the choice when a key file or an account was set. The
  existing undo restores all provider settings.
- **Rationale**: up to now the pasted key was used by the Create page only because it ignored the key file. The Models panel
  reads the settings again after a connect; it must also apply the choice.
- **Alternatives**: ask the person: one more question right after they entered a key. Rejected.

## R6 Neighbouring branches

- fix/mg-4227-layer2 inserts a line before `o.entry = entry;` in `build()`; feat/mg-4260-3939-one-answer-rule changes other
  parts of `ai_connection.cpp`. Checked with `git merge-tree` after the code is written.
