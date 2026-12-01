# Research: MG-524 Export assistant

Sources: S606 (Windows confirmation guidance) and S607 (Windows wizard guidance). Notes are in docs/round3/research/mg-524-export-assistant.md.

## D1: One dialog, not a wizard

- **Decision**: a single dialog. It shows four choices, the destination and a plan list of every file, and its commit button is labelled Export.
- **Rationale**: S607 recommends lighter forms when the choices do not have to be made in sequence. It also asks for commit buttons that name the action, and for a summary of what will be written when that is not obvious from the choices.
- **Alternative considered**: a multi-page QWizard. Rejected because the four choices are independent.

## D2: Confirm only real overwrites, name the files, default to cancel

- **Decision**: ask only when a planned file already exists. The prompt lists those files, its buttons are "Replace files" and "Cancel", and Cancel is the default.
- **Rationale**: S606 says to confirm actions that are risky or cannot be undone, to give the information needed to decide, and to make the safe choice the default for risky actions. Routine confirmations are discouraged, so there is no prompt when nothing would be replaced.

## D3: Reuse MG-295 unchanged through a staging parent

- **Decision**: run `exportProductionMidi` into `<folder>/.<name>.assistant-<token>/`, then copy the selected files into place, writing each one atomically.
- **Rationale**: the production export intentionally refuses an existing destination. Wrapping it keeps that behaviour and gives byte-identical output, and the assistant adds the explicit, confirmed replacement on top.
- **Alternative considered**: adding an overwrite flag to the production export. Rejected because it would change MG-295's contract.

## D4: Audio previews

- **Decision**: render the song, then each non-empty track soloed, with the selected backend, and encode as 16-bit WAV (`audio::encodeWav16`).
- **Rationale**: this reuses the bundle export's audio path (`exportBundle` uses the same backend selection).
