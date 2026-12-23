# Contract: drift on `studio song create --resume --regenerate`

- No drift: as MG-3361; no `drift` key.
- Drift without `--accept-drift`: error `studio.song.drift`, exit 7; message "re-render differs from take N at track T
  event E (tick K): saved notes kept; pass --accept-drift to save the new notes"; the error result holds `drift`;
  nothing written. When the head was edited since take N the message reads "re-render differs from the notes edited
  since take N at track T event E (tick K): ..." with the same ending.
- With `--accept-drift`: success; the new take has `lineage` `re_render`, `drift_accepted` true and `drift`.
- `--accept-drift` without `--regenerate`: `studio.usage.regenerate`, exit 2.
- MCP `studio.song.create`: parameter `accept_drift`; the refusal is the tool error with the same code and result.
