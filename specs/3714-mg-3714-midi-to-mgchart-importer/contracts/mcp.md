# MCP: chart.import_midi

Input: `{"midi_base64": string (<= 16 MiB encoded), "dialect"?: "funk"|"industrial"}`
Output: `{"chart": string, "chart_sha256": string, "report": object}`; refusal: tool error
`chart.import.<code>: <message>`. Read-only, capability mgl.read, no paths, no files. Same bytes as the CLI.
