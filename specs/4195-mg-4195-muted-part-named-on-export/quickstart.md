# Quickstart: MG-4195

1. `ctest -R "^core\.mg4195\.|^cli\.mg4195\.|^cli\.midi_export|^cli\.export|^governance\.r6_test_honesty$|^docs\.jargon_check$|^governance\.r6_cli_docs$|^docs\.r6_cli_cookbook_runs$"`
   from the combined drop. Any other test that compares the whole printed output of `export` or `midi-export` for a
   song with muted parts is named in T010.
2. core.mg4195.muted_part: the lines of a song with Lead, Pad (muted, 1 note), Bass and Sketch (muted, no notes), with
   and without leaving them out; no line for a song without muted parts; a part without a name is named by its role.
3. cli.mg4195.muted_part: the same song through `midigenesis export --no-audio` and `midigenesis midi-export`, with and
   without `--exclude-muted`; the two lines each time; the written MIDI files without the option equal those of the same
   song with no part muted.

Planted faults:

- PF-1 silent (AC-1): the driver gives its line check the output with the `muted_part:` lines removed and requires a
  refusal; the core check requires two lines where the code before printed none.
- PF-2 a changed file (AC-2): the driver compares every written .mid file with the unmuted song's; the core check is not
  needed for it.
