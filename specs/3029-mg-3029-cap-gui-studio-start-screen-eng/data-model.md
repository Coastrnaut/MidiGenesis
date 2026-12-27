# Data Model: MG-3029

## Last draft record (studio settings, not the song)
- key: `ui/startScreen/lastDraft`
- value: lines `<location>\t<draft name>`; at most 8; newest first; a location appears once
- rules: decode drops lines without a tab or with an empty part; locations over kMaxRecentLocationChars are dropped

## Compose page mode
- New (default) | Revise{song name, draft name}
- Revise -> New by "New song instead" (after the unsaved-changes question)
