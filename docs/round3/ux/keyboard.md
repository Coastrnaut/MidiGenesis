# Keyboard action map (MG-527)

Reference for every keyboard-bound command of the studio window. Default keys are in portable text, so they are the same on every platform. The keyboard path lists the command's key, then its access-key path through the menus. CTest `test_keyboard_action_map` (referenceTableMatchesLiveMap) compares this table with the live window and fails on any difference. Feature notes and sources: [specs/527-mg-527-keyboard-action-map](../../../specs/527-mg-527-keyboard-action-map/spec.md), [research note](../research/keyboard-action-map.md).

## Conventions

- Windows conventions (S490, S491, S495): Ctrl+N/O/S/Z/Y, Alt+letter access keys that are unique in each menu and in the menu bar, F6/Shift+F6 for moving between panes (MG-528), and F10 to activate the menu bar.
- Scopes: `window` commands work everywhere in the studio. A `panel:<dock>` shortcut works only while focus is inside that panel. A panel key must not equal a window key or Alt plus a menu-bar access key. The same key may be used in two different panels.
- Reserved keys, refused in the editor: Tab, Shift+Tab, Esc, F6, Shift+F6, F10, Alt+F4, Ctrl+Tab and Ctrl+Shift+Tab. Alt plus any menu-bar access key is refused as well.
- Editing: Tools > Keyboard shortcuts (Alt+T, K) shows every command and lets you assign a key, clear it or reset all keys. A conflicting key is refused, and the message names the other command. Clearing a key always leaves the menu path. Changes are stored per user, as overrides only, in the settings group `keymap/`. They are never stored in a song.
- Fixed baseline conflicts: Transport moved from Alt+T, which it shared with Tools, to Alt+N. The Generators export shortcut moved from Alt+E, which hid the Edit menu, to Alt+X. Twelve panels gained View > Panels commands. Quit gained Ctrl+Q, because Windows defines no standard Quit key.
- Not covered here: piano-roll note creation and selection without a pointer (MG-530). Track switching works by keyboard: in the Tracks panel, move to a row with the arrow keys and press Enter.

## Bindings

| Id | Command | Scope | Default key | Keyboard path |
|---|---|---|---|---|
| `actionNew` | File > New | window | Ctrl+N | Ctrl+N or Alt+F, N |
| `actionOpen` | File > Open... | window | Ctrl+O | Ctrl+O or Alt+F, O |
| `actionSave` | File > Save | window | Ctrl+S | Ctrl+S or Alt+F, S |
| `actionExportBundle` | File > Export bundle... | window | none | Alt+F, B |
| `actionExportProductionMidi` | File > Export production MIDI... | window | none | Alt+F, M |
| `actionQuit` | File > Quit | window | Ctrl+Q | Ctrl+Q or Alt+F, Q |
| `actionUndo` | Edit > Undo | window | Ctrl+Z | Ctrl+Z or Alt+E, U |
| `actionRedo` | Edit > Redo | window | Ctrl+Y | Ctrl+Y or Alt+E, R |
| `actionCompose` | Generate > Compose... | window | Ctrl+G | Ctrl+G or Alt+G, C |
| `actionRegenerate` | Generate > Regenerate selection | window | Ctrl+R | Ctrl+R or Alt+G, R |
| `actionMakeVariations` | Generate > Make variations | window | none | Alt+G, V |
| `actionExtensions` | Tools > Extensions... | window | none | Alt+T, E |
| `actionGenerateExtension` | Tools > Generate into selected track (extension) | window | none | Alt+T, G |
| `actionKeyboardShortcuts` | Tools > Keyboard shortcuts... | window | none | Alt+T, K |
| `actionPlay` | Transport > Play/Pause | window | Space | Space or Alt+N, P |
| `actionStop` | Transport > Stop | window | . | . or Alt+N, S |
| `actionThemeLight` | View > Light theme | window | none | Alt+V, L |
| `actionThemeDark` | View > Dark theme | window | none | Alt+V, D |
| `actionThemeHighContrast` | View > High contrast | window | none | Alt+V, H |
| `actionReducedMotion` | View > Reduce motion | window | none | Alt+V, M |
| `actionInstrumentPreview` | View > Instrument preview | window | none | Alt+V, I |
| `actionComposerWorkbench` | View > Composer workbench | window | none | Alt+V, W |
| `actionSaveLayout` | View > Save layout | window | none | Alt+V, Y |
| `actionShowTracks` | View > Panels > Tracks | window | none | Alt+V, P, T |
| `actionShowChords` | View > Panels > Chords | window | none | Alt+V, P, C |
| `actionShowQuality` | View > Panels > Quality | window | none | Alt+V, P, Q |
| `actionShowVariations` | View > Panels > Variations | window | none | Alt+V, P, V |
| `actionShowModels` | View > Panels > Models | window | none | Alt+V, P, M |
| `actionShowEvaluation` | View > Panels > Evaluation | window | none | Alt+V, P, E |
| `actionShowMgl` | View > Panels > MGL plan | window | none | Alt+V, P, G |
| `actionShowGenerators` | View > Panels > Generators | window | none | Alt+V, P, N |
| `actionShowComposerSession` | View > Panels > Composer session | window | none | Alt+V, P, S |
| `actionShowProviderStudio` | View > Panels > Provider studio | window | none | Alt+V, P, P |
| `actionShowJobs` | View > Panels > Jobs | window | none | Alt+V, P, J |
| `actionShowLibrary` | View > Panels > Library | window | none | Alt+V, P, L |
| `actionAbout` | Help > About | window | none | Alt+H, A |
| `generators.preview` | Generators panel: Preview | panel:dockGenerators | Alt+P | Alt+P |
| `generators.keepA` | Generators panel: Keep as A | panel:dockGenerators | Alt+K | Alt+K |
| `generators.keepB` | Generators panel: Keep as B | panel:dockGenerators | Alt+B | Alt+B |
| `generators.apply` | Generators panel: Apply | panel:dockGenerators | Alt+A | Alt+A |
| `generators.export` | Generators panel: Export MIDI... | panel:dockGenerators | Alt+X | Alt+X |
| `generators.reset` | Generators panel: Reset parameters | panel:dockGenerators | Alt+R | Alt+R |
| `generators.find` | Generators panel: Find strategy | panel:dockGenerators | Ctrl+F | Ctrl+F |

Automated evidence only. The table shows that the key paths exist and work in Qt. It is not evidence that any person can use them comfortably.
