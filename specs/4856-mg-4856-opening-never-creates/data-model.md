# Data model: MG-4856

Nothing new is stored. States of a folder that a person or a program opens:

| State | How it is told | Answer |
|---|---|---|
| no folder | the folder does not exist | `ws.open.no_folder` |
| no song file | the folder has no file `workspace.sqlite` | `ws.open.no_song_file` |
| unfinished | the file has 0 bytes, no tables, or no song record; or is another program's database | `ws.open.unfinished` |
| finished, or in doubt | a song record was found, or the file can't be judged without writing | the normal open |
