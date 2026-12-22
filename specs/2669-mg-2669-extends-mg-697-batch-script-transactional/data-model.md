# Data model: MG-2669

- Request parameter `require_build` (boolean, optional, default false) on `studio replay`.
- Error `studio.replay.build` (exit 7, refused): message "the transcript was recorded by another build (recorded compiler X, this build Y); nothing was replayed".
- Transcript header `build` (unchanged, from MG-697): compared whole with the running build's identity; absent counts as different.
