# Contracts: MG-634

## Core (Qt-free, `include/midigenesis/generators/preset_alias.h`)

```cpp
namespace mg::gen {
inline constexpr const char* kPromptFallbackPreset = "progressive_trance";
struct PresetAlias { std::string phrase, preset, origin; };
struct PresetResolution { std::string preset, matchedPhrase; std::size_t wordIndex = 0; bool fallback = false;
                          std::vector<std::string> alsoMatched; std::string announcement; };
std::string normalizePromptWords(std::string_view text);           // R2, words joined by single spaces
const std::vector<PresetAlias>& presetAliases();                   // sorted by phrase
PresetResolution resolvePromptPreset(std::string_view prompt);     // pure, deterministic
}
```

## Analysis (`include/midigenesis/analysis/analysis.h`)

```cpp
struct WeightProfile { std::string name; std::map<std::string,double> weights, targets; std::string basis = "authored"; };
const std::vector<WeightProfile>& presetWeightProfiles();          // one per catalogued preset
Result<WeightProfile> weightProfileFor(const std::string& name);   // authored, else preset table, else score.unknown_profile
```

## Shell

`Result<gen::ComposeRequest> simpleRequest(std::string_view prompt, const SimpleSettings& s, gen::PresetResolution* resolution = nullptr);`
When `s.genre` is set the resolution is left with `preset = s.genre`, no announcement of fallback.

## Command line

- `midigenesis aliases` -> lines `phrase<TAB>preset<TAB>origin`, last line `<N> aliases`; exit 0. Extra positional
  arguments -> usage, exit 2.
- `midigenesis aliases --resolve TEXT` -> JSON `{"prompt_words":..., "preset":..., "matched":..., "fallback":bool,
  "alsoMatched":[...], "announcement":...}`; exit 0.
- `midigenesis generate --prompt TEXT ...` -> before the `wrote` line, `prompt preset: <id> (matched "<phrase>")`
  [`; also matched: a, b (not used)`] or `notice: <announcement>`; with `--preset` given:
  `prompt preset: <id> overridden by --preset <id2>`.
- `midigenesis analyze FILE [--weights NAME]` -> `composite` gains `basis`, `source` (`explicit`/`project`/`default`);
  `profileNote` when `source` is `default`; unknown explicit -> `compositeError` and no `composite`; exit 0.
