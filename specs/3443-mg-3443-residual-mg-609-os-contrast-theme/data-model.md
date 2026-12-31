# Data Model: MG-3443

- studio_themes: list, exactly ["dark", "high-contrast", "light"].
- os_contrast: {observed: bool, on: bool | null, scheme: string | null (a name only: the last component of what Windows reports, never a path; only when `on` is true; "custom" when it is not one of Windows' own names), source: "SPI_GETHIGHCONTRAST" | "unavailable", reason: string (required when observed is false)}.
- Both appear in capture.json, plan.json and manifest.json, or neither (manifests recorded before this feature).
