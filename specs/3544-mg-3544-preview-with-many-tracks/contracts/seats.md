# Contract: channels of the SoundFont player

- Input: the tracks in song order. Output: for each track a channel from 0.
- A track without notes, or not heard: its own channel. It sends no program when a heard track with notes plays there.
- A heard track stays on its own channel when it may share it with every heard track already there. Two tracks may not share when both bend, or when at some time before the first of them ends both have set
  the program, or the same controller, to different values.
- Otherwise: the next free channel that no track of the song names. The tenth channel of each group of 16 is left out for tracks that are not drums; drum tracks may use every channel, with bank 128 and the channel type drum.
- The player is opened with 16 channels, or with the next multiple of 16 that holds all channels, and with 256 voices for each 16 channels.
- More than 256 channels: error `fluidsynth.too_many_sounds`, before the SoundFont is loaded.
- With at least one moved track and a highest sample above 0.9, all samples are multiplied by 0.9 divided by it, before the soft limiter.
- Recorded name: `name()`, with `+own-channels` behind it when a track was moved or a program was not sent by these rules.
- Other error codes stay: `fluidsynth.settings_failed`, `fluidsynth.synth_failed`, `soundfont.load_failed`.
