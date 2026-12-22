# Data Model: MG-2497

`GuideRegion.keyChangeBar` (int, scale regions only): -1 = the song's key; otherwise the stored 0-based bar of the key change that starts the region. Not stored in any file; derived each draw.
Key source text: "Key <label>, the song's key" | "Key <label>, from the key change at bar <keyChangeBar + 1>".
