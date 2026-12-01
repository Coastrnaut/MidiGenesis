# Quickstart: MG-549 Render fallback

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "render_fallback|layered_roll_accel|accessible_alerts"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R render_fallback
```

Expected: drag across a simulated context loss commits the same note position as the raster control; selection,
viewport and the accessible note list unchanged; remote-session reader flip -> software (remote_session) within the
2 s check; one alert per transition, none with the preference Off. Simulated, labelled; real GPU/RDP owner-pending.
