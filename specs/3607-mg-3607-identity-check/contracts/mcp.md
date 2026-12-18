# Contract: MCP tool `chart.identity_check`

- Read only, permission `mgl.read`; reads no files and contacts nothing.
- Input: `parent` and `candidate` (MG Chart texts), `dialect` (`funk` or `industrial`), `anchors` (the anchors object of
  data-model.md).
- Output: the same report object as the CLI for the same chart texts (`first_failure` is `{}` when nothing blocks, as
  the output schema types it). MIDI inputs are CLI only.
- Refusals: malformed anchors as `chart.identity.anchors`; a chart that does not compile as `chart.identity.chart`.
