# Quickstart: MG-831

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(unit\.r6_mcp_validate_matches_cli|core\.r6_mgl_pickup_sounds|docs\.r6_model_reference_pickup)"   # Total Tests: 3
R6RX='^^(unit\.r6_mcp_validate_matches_cli^|core\.r6_mgl_pickup_sounds^|docs\.r6_model_reference_pickup)' \
  cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Manual check: `build/windows-msvc/bin/Release/midigenesis mgl validate tests/r6/mgl_parity/corpus/huge_sections.mgl` exits 5 and
MCP `mgl.validate` on the same text returns `ok:false` with `mgl.arr.too_many_tracks`. `midigenesis mgl compile` of the
`pickup_melody` example then `mgl decompile` shows `NOTE F4 AT BAR 0 BEAT 4`.
