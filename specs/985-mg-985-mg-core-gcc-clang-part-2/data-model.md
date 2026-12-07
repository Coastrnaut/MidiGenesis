# Data model: MG-985

- **Cell**: song (lofi_hiphop | pop | rnb | rock | trap), seed (1 | 20261203), arm (default | boundary-aware). Key
  text `<song>/s<seed>/<arm>`; 20 cells.
- **Pin**: key `<cell>~notes` or `<cell>~identity` -> 64 lowercase hex SHA-256; 40 pins; taken on Windows x64 MSVC
  Release before part 2 edits; compared exactly.
- **Planted case**: cell `lofi_hiphop/s1/default`, first note of the first track with notes, velocity +1 (or -1 at
  127); expected: notes hash differs from the pin, identity hash equals the pin.
- **Finding** (part 2 scan): file, line, rule (win-header | msvc-construct | ms-crt | platform-macro | std-header),
  detail; as MG-984.
