# Contract: Stop, Pause and Resume

## Runner

Before each song, in this order, at the start of the checks and once more directly before the attempt is recorded:

| Look | State | Code |
|---|---|---|
| STOP file present, or its presence can't be examined | stopped | `factory.stop_file` |
| stop requested in the window | stopped | `factory.stop_asked` |
| PAUSE file present, or its presence can't be examined | paused | `factory.pause_file` |
| pause requested in the window | paused | `factory.pause_asked` |

The Claude Code route looks at all four rows once more, right before the program starts (MG-4562's last look). A song held there is
recorded as refused with `factory.run_stopping`: "nothing was sent; read why the run stopped, then factory rerun --cell N; factory run
goes on with the cells that were not sent". The run ends with the code of the table.

A wait for a usage reset looks at the same four. A run without a request object uses the files alone.

The window says that Stop or Pause was asked before it writes the mark, so a slow folder doesn't delay the words.

## Making a held song on the Run page

For a folder that the batch window planned, the Run page takes the batch's own two files and reads the usage before every send. The
person's own two file names are back when another folder is chosen; there the usage figures are typed in, as before.

## Marks

`factory.mark_not_written` and `factory.mark_not_removed` name the mark, its full path and the reason. The command line prints them with
exit code 2, as every refusal of these commands.

## Words in the windows (defaults, for the owner)

- "Stop asked. No further song is sent until you press Resume. It waits for 8 songs that have already started; these can still cost."
- "Pause asked. No further song is sent until you press Resume." with the same second sentence
- with one song: "It waits for 1 song that has already started; this song can still cost."; with none: "No song is under way."
- the number goes down as songs end; a wait counts at most the songs made at once
- "The batch is stopped. No further song is sent until you press Resume." and the same with "paused"
- added when the mark failed: "It holds in this studio only: [reason with the full path]. Another program doesn't see it. Try Stop
  again, or keep the studio open." (after Pause the last
  sentence is "Keep the studio open until you want to go on.", because the button reads Resume once the round has ended)
- Resume: "[factory.mark_not_removed] The PAUSE file [path] could not be removed ([reason]). The batch stays held; nothing more was
  sent. Close the program that uses the file, then press Resume again."
- Continue during a run: "Pause and stop cleared. If this run still ends, press Start to go on with the cells that have no outcome."
- Songs held right before Claude Code: "8 songs were held right before Claude Code started. Nothing was sent for them, and Resume doesn't make
  them. To make such a song, choose the folder of this batch in the Song factory, press Continue on the Run page, choose the song and press
  Rerun this cell." (one song: "1 song was held ... for it, and Resume doesn't make it."; without a file that describes the AI: "To make
  such a song, use the command factory rerun.")
