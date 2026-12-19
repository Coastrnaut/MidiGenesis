# Contract: section texture (MG-1467)

```text
std::vector<SectionTexture> sectionTexture(const Composition& song);
std::vector<PartTrajectory> partTrajectories(const Composition& song);
std::string sectionTextureText(const std::vector<SectionTexture>& rows);   // one line per section, LF-terminated
std::string partTrajectoryText(const std::vector<PartTrajectory>& rows, const Composition& song);
```

Section line: `<label> (bar <startBar+1>, <bars> bars): <count> roles | in: +<role> ... | out: -<role> ...`
(`in: none` / `out: none` when empty). Role names from `roleName` (lower case as stored).

Trajectory line: `<part> (<role>): <marks> | enters: <labels> | drops: <labels>` with one mark per section (`#`
sounding, `.` silent) and `none` for an empty list.

Pure and read-only; namespace `mg::analysis`; mg_core.
