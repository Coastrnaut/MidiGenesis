# Research: MG-4286

Read on 240aa7fc49. The red tests are to prove each finding by a run before the fix.

## R1 Which of the reported places are real?

| Place | Read in | Finding |
|---|---|---|
| Compose | `src/gui/mainwindow.cpp:1788` → `ModelManager::claudeConfig`, `src/gui/panels.cpp:1209` | real: `makeAccountCredentialSource` (`src/qt/keyfile.cpp:46`) gives the Credential Manager key when the pool is empty |
| Composer session | `src/gui/mainwindow.cpp:546` → the same | real |
| Provider studio status check | `src/gui/provider_studio.cpp:994` → the same | real |
| Provider studio batch: send, results, stop | `src/gui/provider_studio.cpp:481` → the same | real |
| Retry | `src/gui/ai_connection.cpp:516` | real, and wider: it always reads the stored key, also when the chosen account is in order. It asks for the model list only, which is not billed, but it uses the other account's key |
| Replace key | `src/gui/ai_settings_page.cpp:213` | real: the key is stored, the choice stays, and the page does not say so |

Two more faults of the same kind in the same function: `resolveKeySelection` (`src/ai/keys/keyfile.cpp:227`) goes on to the file's
first account when the chosen account is not in the file, and when the chosen Credential Manager key is gone. The gate then sees a
usable key.

## R2 Where is the rule applied?

- **Decision**: in `ModelManager`: the selection leaves no account active when the choice cannot be used, the gate gives MG-4281's
  reason, and the configuration takes MG-4281's key source.
- **Rationale**: all four pages take their configuration there, so one change serves them and a later page.
- **Alternatives**: a check in each page (five copies); a change of `makeAccountCredentialSource` (it knows the pool, not the choice,
  and the validation tools use it on purpose without a stored key).

## R3 The rule function `resolveKeySelection`

- **Decision**: it stays as it is; the panel overrides its fall-through.
- **Rationale**: its tests describe the order of precedence, and its note names what was missing.

## R4 Retry

- **Decision**: the window asks for a new checker at every press, on its own thread. The checker takes the reason and MG-4281's key
  source with it to the worker.
- **Rationale**: the account can change between two presses, and the reason reads fields of the panel.
- **Alternatives**: keep the checker made at the start of the window: it would announce an old reason.

## R5 The announcement of a refused Retry

- **Decision**: one failure code for "the chosen account cannot be used"; the status machine then says "was not asked" with the reason.
- **Rationale**: the announcement of a missing credential reads "did not accept the key", which would be false.

## R6 Replace key

- **Decision**: as Connect with a pasted key (MG-4281 R5): the Credential Manager key becomes the choice where a file or an account was
  chosen. The file stays loaded.
- **Alternatives**: only say that another key is used: honest, but the person entered a key to use it.

## R7 A save in AI settings brings back an old account

- **Decision**: a save takes the key file and the account from the stored settings. Replace key saves the settings as just read, with
  only the account changed, and the page goes on with them.
- **Rationale**: the page reads the settings once and writes them all; a choice made in the Models panel since was undone. Replace key
  saved nothing before this feature, so it must not bring back an old limit, model or provider.
- **Not repaired**: the pinned model and the local connection wrote the page's whole copy before this feature too.

## R8 Neighbouring branches

- `fix/mg-4279-local-only-claude-code` and `feat/mg-4260-3939-one-answer-rule` touch some of these files. Checked with
  `git merge-tree` after the code is written.
