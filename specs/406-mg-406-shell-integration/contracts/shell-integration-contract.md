# Contract: shell integration (MG-406)

- `chooseShell({})` -> default (`studio2` when `kStudio2IsDefault`), fromFlag false.
- `chooseShell({"--shell=classic"})`, `chooseShell({"--shell", "classic"})` -> classic, fromFlag true.
- `chooseShell({"--shell=CLASSIC"})` -> classic (case-insensitive).
- `chooseShell({"--shell=classic", "--shell=studio2"})` -> studio2 (last wins).
- `chooseShell({"--shell=foo"})` -> default, unknown true, requested "foo"; `unknownShellMessage` names "foo",
  "classic" and "studio2".
- `chooseShell({"--shell"})` (no value) -> default, unknown true, requested "".
- Other arguments (`--workspace x`, `--smoke-test`) are ignored by the choice.
- `dockStateKey("classic") == "window/state"`, `dockStateKey("studio2") == "window/studio2/state"`.
- `preferenceRule("keymap/actionSave")->shared`; `preferenceRule("window/state")` per shell.
- Startup: the studio opens the default shell; `--shell=classic` the classic studio; the status bar names an unknown
  value.
