# Quickstart (MG-653)

```bash
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_energy_response|cli\.r6_param_integrity)"   # Total Tests: 2
R6RX='^^(core\.r6_energy_response^|cli\.r6_param_integrity)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Manual: `midigenesis preview contour_arch --param density=2.5` warns `cli.param_rounded`; add `--strict` -> exit 5;
`midigenesis preview drums_rock --param energy=0.1` and `energy=0.4` print different sha256 values.
The transcript is `build/windows-msvc/tests/r6_param_integrity.log` (see contracts/cli-param-integrity.md).
