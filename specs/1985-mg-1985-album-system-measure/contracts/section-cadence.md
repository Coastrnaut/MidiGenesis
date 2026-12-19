# Contract: section-end cadence reading (mg.section_cadence/1)

```cpp
namespace mg::analysis {
SectionCadenceReport sectionCadences(const Composition& c);
Json sectionCadencesJson(const SectionCadenceReport& r);  // canonical, sorted keys
bool sectionCadenceCloses(const std::string& subtype);    // PAC, IAC, HC
}
```

Rules (FR-001..FR-004), offsets from the local tonic t:
- final window = the section's last beat; penultimate = nearest earlier beat in the section whose chord (root,
  quality) differs. Either window unlabelled: `unknown` (`silent` when nothing sounds, else `unlabelled`); no
  different chord: `unknown` / `no_change`.
- authentic: final root t with the tonic quality (maj in major, min in minor) and penultimate root t+7 (maj or dom7)
  or t+11 (dim, dim7, hdim7): `PAC` when both in root position, the penultimate is not the leading-tone chord and the
  top note's pitch class is t; else `IAC`.
- `DC`: penultimate t+7 (maj/dom7) and final t+9 (major key, min) or t+8 (minor key, maj).
- `PC`: penultimate t+5 (maj in major, min in minor) and final the tonic chord.
- `HC`: final root t+7 quality maj in root position.
- otherwise `none`.

JSON: `{"schema": "mg.section_cadence/1", "sections": [{"index", "label", "first_bar", "last_bar", "key", "key_source",
"final": {...}|null, "penultimate": {...}|null, "top", "subtype", "reason"}]}`; key as "C major".
