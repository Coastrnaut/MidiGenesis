# Data model: MG-3808

- **Chosen reference**: the `ScreenSource` of MG-3807: `label` (unique, 1 to 128 bytes), `provenance` ("original" or
  "approved:<name>"), `approvedBy`, `version`, `identity` {`file`: name without folder, `sha256`}, `lines`, `score`.
- **Result**: the report, and the song it was made from. It is old when the song on screen differs.
- **Table columns**: Name, Version, Approval, Approved by, File.
