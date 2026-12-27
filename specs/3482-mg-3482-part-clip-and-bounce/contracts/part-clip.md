# Contract: part clip (Qt-free export)

- makePartClip(song, request, renderOptions) -> PartClip or an error; pure, the song is only read.
- writePartClip(clip, folder) writes "<safe name>.mid" (compositionToSmf of the clip, sequence name = clip name) and
  "<safe name>.wav" (16-bit PCM) and returns both paths; any write failure is an error and leaves neither file.
- Frame count of the WAV = round(leadIn * rate) + round(sectionSeconds * rate) + round(tail * rate).
- Entry point (T008): `midigenesis part-clip SONG --part NAME|ID (--section LABEL | --start-bar N) [--lead-in S] [--tail S]
  --dir DIR` prints `part_clip name="<name>" notes=N section_seconds=S audio_frames=F` and the two paths. Exit 2 malformed
  option, 3 DIR is not an existing folder, 4 song not readable, 5 export.part_clip.part / .section / .bad_time (nothing
  written), 6 export.part_clip.write. Gate test: cli.part_clip.
