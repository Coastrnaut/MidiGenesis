# Data model: MG-4149

| Entity | Field | Rule |
|---|---|---|
| Name list file | place | beside the settings file of the window; else `MIDIGENESIS_NAME_LIST` (`none`: no list); else `name-list.txt` in the settings folder |
| Name list file | size | at most 256 KiB |
| Name list file | text | UTF-8, a mark at the start is skipped, one name per line, `#` starts a remark, names of one character are skipped |
| Match | words | between the words of a name: blanks, tabs, no-break spaces and underlines, in any number; straight and curly apostrophes are the same |
| Name list (in memory) | present | a file was there |
| Name list (in memory) | names | the entries; never written |

States: no file at the usual place → not present, no names. File readable → present, 0 or more names. File not readable, or named by the
environment and missing → error `ws.name_list.unreadable` with the path and the cause.
