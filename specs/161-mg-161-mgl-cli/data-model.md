# Data model: MG-161 MGL CLI

- **CliExit**: Ok = 0, Usage = 2, Io = 3, Parse = 4, Validation = 5, Generation = 6.
- **Classification** (`cliExitCode(diagnostics)`, first matching rule over error diagnostics, highest code wins):
  Parse — `mgl.lex.*`, `mgl.parse.*`, `mgl.schema.*`, `mgl.migrate.*`, `mgl.tx.schema.*`, `mgl.decompile.midi`;
  Generation — `mgl.compile.engine_failed`, `mgl.compile.invalid_score`, `mgl.compile.too_large`, `mgl.fmt.unrepresentable`;
  Validation — every other error code; Ok — no errors.
- Inputs: PLAN (text/JSON), PROJECT (.mgproj composition), PATCH (JSON, MG-159), MIDI (.mid).
