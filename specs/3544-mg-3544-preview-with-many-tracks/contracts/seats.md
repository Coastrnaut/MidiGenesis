# Contract: seats of the SoundFont player

- Input: the tracks in song order. Output: for each track a player number from 0 and a channel from 0 to 15.
- A track without notes, or not heard: player 0, its own channel.
- A heard track stays on its own channel of player 0 when every heard track already there has the same program, and at most one side has controllers, bends or program changes.
- Otherwise: the next free channel that no track of the song names, channel 9 left out, on player 0, 1, 2, ...; a drum track: channel 9 of the next player.
- With at least one moved track and a highest sample above 0.9, all samples are multiplied by 0.9 divided by it, before the soft limiter.
- Error codes stay: `fluidsynth.settings_failed`, `fluidsynth.synth_failed`, `soundfont.load_failed`.
