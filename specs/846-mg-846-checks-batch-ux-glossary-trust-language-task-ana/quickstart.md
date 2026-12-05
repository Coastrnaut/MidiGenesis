# Quickstart: MG-846

```sh
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 8 --target mg_repo_check
ctest --preset windows-msvc-release -R "^(ux\.glossary|ux\.trust_language|ux\.task_analysis|governance\.keyboard_journey|usability\.|governance\.r6_repo_check_batch_parity)" -j 8
build/windows-msvc/Release/mg_repo_check.exe ux-trust render   # regenerates the trust-language.md section
```
Expected: every listed test passes; `git ls-files scripts/*_check.py` lists none of the five ported scripts.
