# MCP: chart.import_midi

Input: `{"midi_base64": string (at most 1048576 characters, the registry's limit for an input string: MIDI files up to 768 KiB; larger files use the command), "dialect"?: "funk"|"industrial"}`
Output: `{"chart": string, "chart_sha256": string, "report": object}`; refusal: tool error
`chart.import.<code>: <message>`. Read-only, capability mgl.read, no paths, no files. Same bytes as the CLI.
