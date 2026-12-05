# Quickstart: validate MG-742

Prerequisites: MG-728 reported done (reference `check` command on main); slot prepared; Release preset configured.

1. Build (below normal, 8 jobs, through the build token):
   `cmake -P cmake/build_token.cmake -- cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'`
2. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_voice_consistency)"`
   -> `Total Tests: 2`.
3. Run: `R6RX='^^(core\.r6_theory_voice_checkers^|core\.r6_theory_voice_consistency)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'`
   Expected lines: `r6_theory_voice_checkers_check: OK passages=<n> findings=<m> label_defects=<k> oracle=ran passages=<n>`
   and `r6_theory_voice_consistency_check: OK songs=24 comparisons=96 perturbations=3`.
4. Full Release ctest (no regressions: metric values and goldens unchanged).
5. Evidence under `.autonomy/evidence/MG-742/` (command, exit code, log sha256, revision).

See [contracts/voice-checker-api.md](contracts/voice-checker-api.md) and [data-model.md](data-model.md).
