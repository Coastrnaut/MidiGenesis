# Data model: MG-1467

- `SectionTexture { std::string label; int startBar; int bars; int count; std::vector<TrackRole> roles, entered, exited; }`
  - `count == roles.size()`; lists in TrackRole order; `entered`/`exited` relative to the previous section (first
    section: entered = roles, exited empty).
- `PartTrajectory { std::string part; TrackRole role; std::vector<bool> sounding; std::vector<std::string> enters, drops; }`
  - `sounding.size() == sections`; `enters` holds a section label for each silent-to-sounding change (the first
    section counts as preceded by silence); `drops` for each sounding-to-silent change.
- No sections: both lists empty.
