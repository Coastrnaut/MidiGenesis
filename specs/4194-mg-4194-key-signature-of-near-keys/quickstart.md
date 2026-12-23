# Quickstart: MG-4194

1. `ctest -R "^core\.mg4194\.|^cli\.mg4194\.|^core\.midi_|^core\.smf|^cli\.midi_export"` from the combined drop.
2. core.mg4194.key_signature: 276 keys at version 3 against the rule computed from the interval list; versions 1 and 2
   equal to the rule before the change; the notes of each export equal those of the same song in C major; a file built
   by hand with three sharps beside "mg:key A minor_pentatonic" reads back as A minor_pentatonic.
3. cli.mg4194.key_signature: `midigenesis midi-export` of A minor_pentatonic and A blues projects; the song file holds
   FF 59 02 00 01; stderr names "(A minor, no sharps or flats)". AC-2: the notes of each song.mid equal those of the same
   song exported in A minor.

AC-1 and AC-2 are tested through the command. AC-3 (the list of changed files) is not something a command shows: it is
checked by the listing of research.md R3 and T009.

Planted faults:

- PF-1 the present choice (AC-1): the core check also runs its comparison on the rule before the change and requires it
  to fail on exactly the five changed scales; the CLI script feeds the bytes FF 59 02 03 00 to its own check and
  requires a refusal.
- PF-2 a moved note (AC-2): the core check and the CLI script each move one note in a copy and require the note comparison to
  fail; planted-4194-notes-moved.patch moves the notes of these keys in the writer.
- PF-3 a lost old key (FR-006): the core check reads the old file with the text removed and requires A major back.
