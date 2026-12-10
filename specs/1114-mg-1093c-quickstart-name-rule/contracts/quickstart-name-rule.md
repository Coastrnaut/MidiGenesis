# Contract: quick-start device-name handling (MG-1093c)

Amends the MG-448 quick-start contract (`specs/448-mg-448-quick-start-flow/contracts/quickstart.md`) only in which names
count as device names.

- Device name: exactly `mg::isReservedDeviceName` (MG-1093b contract `file-name-rule.md`).
- `proposeFolderName(title)`: if the cleaned, cut title is a device name, the result is `stem + " song" + ext` (stem =
  part before the first period, ext = the rest), cut to `kMaxFolderChars` code points.
- `checkLocation(parent, folder, facts)`: problem `composer.location.reserved` when `folder` is a device name (and passes
  the character rule), or when any parent component other than the drive part is a device name; message texts unchanged.

| Input | Result |
|-------|--------|
| proposeFolderName("COM0") | `COM0 song` |
| proposeFolderName("lpt0") | `lpt0 song` |
| proposeFolderName("CONIN$") | `CONIN$ song` |
| proposeFolderName("CONOUT$.mid") | `CONOUT$ song.mid` |
| checkLocation("C:\Music", "CONIN$") | `composer.location.reserved` |
| checkLocation("C:\COM0\x", "Song") | `composer.location.reserved` |
| checkLocation("C:\Music", "COM10") | no reserved problem |
