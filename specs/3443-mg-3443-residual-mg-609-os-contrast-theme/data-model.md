# Data Model: MG-3443

- studio_themes: list, exactly ["dark", "high-contrast", "light"].
- os_contrast: {observed: bool, on: bool | null, scheme: string | null, source: "SPI_GETHIGHCONTRAST" | "unavailable", reason: string (required when observed is false)}.
- Both appear in capture.json, plan.json and manifest.json, or neither (manifests recorded before this feature).
