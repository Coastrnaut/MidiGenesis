# Data model: Section clips by command and in the window

| Item | Content | Rule |
|---|---|---|
| Clip request | name, first bar (from 1), number of bars | at least one bar, inside the song, folder not used by another clip |
| Clip of a section | the request made from a section | name of the section or `section`; a number from 2 on when the folder is taken; sections of zero bars give none |
| Choice in the window | `sectionClips`, yes or no, default no | setting `export/assistant/sectionClips`, stored after an export |
| `clips[]` in `stems.json` | unchanged (format 3) | an empty array without clips, as before |
