# Contract: part clip (Qt-free export)

- makePartClip(song, request, renderOptions) -> PartClip or an error; pure, the song is only read.
- writePartClip(clip, folder) writes "<safe name>.mid" (compositionToSmf of the clip, sequence name = clip name) and
  "<safe name>.wav" (16-bit PCM) and returns both paths; any write failure is an error.
- Frame count of the WAV = round(leadIn * rate) + round(sectionSeconds * rate) + round(tail * rate).
