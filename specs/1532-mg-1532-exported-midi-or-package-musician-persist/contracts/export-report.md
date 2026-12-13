# Contract: export report

`studio export --format mid|musicxml --export-report` writes `song.<format>.export_report.json` beside the file. With `--format package` the package's own
`export_report.json` gets the same addition:

```json
"revision": {"id": "...", "token": "..."}
```

The token depends on the music only. The id names the version in a project; with `--input FILE` it is new in every run.

The other fields are those of `export_report.json`. The file is listed in the manifest like every exported file. `--export-report` with another format is refused with `studio.usage.export_report`, exit 2.
