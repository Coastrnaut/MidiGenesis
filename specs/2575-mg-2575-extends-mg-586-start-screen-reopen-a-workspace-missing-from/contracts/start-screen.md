# Contract: start screen additions (MG-2575)

```text
StartItem openOtherItem();
std::vector<StartItem> startChoices();        // startItems() + openOtherItem()
OpenTarget classifyOpenTarget(std::string_view path);
```

Messages: NotFound "No song was found at <path>."; NotASong "<path> is not a MidiGenesis song (no song workspace or project file)."
