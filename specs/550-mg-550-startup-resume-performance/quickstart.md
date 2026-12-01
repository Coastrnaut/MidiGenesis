# Quickstart: MG-550 Startup/resume performance

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "open_progress|startup_resume|studio_recovery|document_workspace"
build\windows-msvc\Release\startup_resume_bench.exe --out .autonomy\evidence\MG-550\startup.json
python -I scripts\startup_resume_check.py .autonomy\evidence\MG-550\startup.json --record
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-release -j 16; ctest --preset windows-msvc-core-release -R open_progress
```
