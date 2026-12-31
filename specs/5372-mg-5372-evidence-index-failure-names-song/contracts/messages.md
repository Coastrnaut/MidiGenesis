# Contract: the messages

`{song}` is the place in the songs folder (`A/u1_s7.mid`), `{code}` the code of the append.

## mg_evidence run (exit 5, result `not_run`)

| Case | Reason in result.json and on the screen |
|---|---|
| the rows can't be written | technical_failure: songs/index.csv could not be written ({code}); the song {song} is kept but not listed |
| the song can't be copied | technical_failure: the song {song} could not be copied into the songs folder |
| a file beside the song (its plan or project) can't be copied | technical_failure: the file {file} could not be copied into the songs folder |

## real_validation (exit 3)

| Case | On the screen, at once |
|---|---|
| the rows can't be written | real.record_write: index.csv: could not be written ({code}); the song {song} is kept but not listed |
| the row of a file beside the song can't be written | real.record_write: index.csv: could not be written ({code}); the file {file} is kept but not listed |
| the run folder can't be made | real.record_write: {folder}: the songs folder could not be made; the song {song} is not kept |

The last line of the run, as before, with the song or the file behind what wasn't written:

| Case | Last line |
|---|---|
| the rows can't be written | real.record_write: not written: index.csv (song {song}); no further request was sent after that; free disk space ... |
| the row of a file beside the song can't be written | real.record_write: not written: index.csv (file {file}); no further request was sent after that; free disk space ... |
| the run folder can't be made | real.record_write: not written: {folder} (song {song}); no further request was sent after that; free disk space ... |
