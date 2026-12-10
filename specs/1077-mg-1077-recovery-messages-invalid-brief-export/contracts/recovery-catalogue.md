# Contract: recovery catalogue (MG-1077)

`include/midigenesis/shell/recovery.h` (namespace mg::shell, Qt-free)

- `RecoveryMessage recoveryMessage(std::string_view code, const RecoveryFacts& facts = {})`
- `const std::vector<std::string_view>& knownRecoveryCodes()` - every catalogue code (FR-001 list).
- `std::string recoveryText(const RecoveryMessage& m)` - "<cause> <action>".

Rules (checked by core.shell_recovery):
- every known code: non-empty cause and action, each one sentence ending in ".", no "." inside an id-like token
  (no internal code text), no '/' or '\\' (no paths), at most 160 characters each;
- brief codes: focus = brief_field; export codes: focus = command;
- unknown code: generic = true, cause "The action did not finish." or for export prefixes "The export did not finish.",
  action "Nothing was changed. Try again, or choose another folder." (export) / "Nothing was changed. Check the brief
  and try again." (brief).

Example sentences (exact text fixed in implementation, checked by the test):
- `shell.simple.tempo`: "The tempo <value> is outside the range <range> beats per minute." / "Choose a tempo in that range."
- `production.exists`: "A folder named <name> is already there, so nothing was replaced." / "Choose another folder or name."
- `production.io`: "The export stopped while writing; nothing was left behind and the song is unchanged." / "Check free space and permissions, then export again."
