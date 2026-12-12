# Contract: licence classes in the evidence release

| Class | Terms (README text) | Assembly rule |
|---|---|---|
| `code_mit` | MIT licence of the MidiGenesis repository (LICENSE) | every other file |
| `model_output` | the model provider's terms of use for generated output | file below a `model-outputs/` folder |
| `soundfont_render` | the licence of the SoundFont used for the render | `.wav`, `.flac`, `.ogg`, `.mp3` |

README section (after "## Contents"):

```text
## Licence classes

Every released file has one class in the manifest's `licences` map:

- `code_mit`: MIT licence of the MidiGenesis repository (LICENSE)
- `model_output`: the model provider's terms of use for generated output
- `soundfont_render`: the licence of the SoundFont used for the render
```

Check defects: `licence_missing` (`<file>: no licence class`), `licence_unknown` (`<file>: unknown licence class
<class>`), `licence_extra` (`<file>: licence class for a file that is not released`), `licence_readme` (`<class>: not
listed in README.md "## Licence classes"`).
