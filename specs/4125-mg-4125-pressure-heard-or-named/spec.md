# Feature Specification: The sound library plays pressure or says that it can't, and analyze is tested for it

**Feature Branch**: `fix/midi-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-4125: fluidsynth.cpp:382 drops pressure without telling the person; no test runs analyze and reads the pressure and MPE counts (main.cpp:1045-1046). AC-1 rendering a song with pressure names the number of unheard events, or they reach the synthesiser [planted: today's silent skip]; AC-2 analyze on the guide's example gives 1 zone, 2 voices, 2 bends, 1 timbre, 3 pressure [planted: the two lines removed]; AC-3 a plain song has no such key."

## Background (read at the branch tip)

Source: the re-check of MG-1393 (2026-12-22).

1. When the Studio, an audio preview or `studio listen packet` plays a song with the FluidSynth library and an approved
   SoundFont (src/export/fluidsynth.cpp, FluidSynthBackend::render), the program changes, controllers and pitch bends of
   each track reach the synthesiser, but channel pressure and key pressure are dropped at line 382
   (`default: break; // pressure messages are not part of the bound table`). A swell written with `PRESSURE` is not heard,
   and nothing says so.
2. MG-1393 added `PRESSURE` to MGL and a count of pressure and MPE events to `midigenesis analyze`
   (src/cli/main.cpp:1052-1053, the `expression` entry). The counts are tested in the library only; no test runs the
   command and reads `expression`, so taking those two lines out fails nothing.
3. The built-in oscillator (the sound used when no SoundFont is set up) plays notes only: no controller, bend or pressure
   reaches it. That is documented behaviour of the sketch sound and outside this feature.

## Clarifications

### Session 2026-12-22

- Q: Play the pressure or name it? → A: Play it. The FluidSynth programming interface has a call for channel pressure and
  one for key pressure, and MidiGenesis already refuses libraries older than version 2. Both calls are required from the
  library like the other calls the player uses; a library without them is refused with their names, by the check that
  already names a missing call, and the person is told before anything plays (FR-003).
- Q: Which channel and key? → A: Those of the track the event belongs to: the channel the player gives that track (its own
  channel, or the one it gets when tracks share a channel, MG-3544) and, for key pressure, the key of the event.
- Q: Which example does AC-2 use? → A: The MPE example of the MGL guide (docs/mgl/README.md, "Pressure and MPE"),
  compiled with `midigenesis mgl compile`, then read with `midigenesis analyze`.
- Q: How does the stand-in library answer pressure, so that "heard" can be measured? → A: It multiplies the level of the
  voices of a channel by (1 + value) / 128 after channel pressure, and of one key after key pressure (value 127 = as
  before). Pressure 0 therefore lowers a held note by about 42 dB; SC-001 asks for at least 6 dB.
- Q: Which way of playing is "the person's way" in the tests? → A: The library is opened by the loader the Studio and the
  audio previews use (the run-time loader with the stand-in library and an approved test SoundFont), then the song is
  played through it; the level is the RMS of the left channel over each bar after its first 10 ms.
- Q: What is the planted output of AC-2? → A: The command's real JSON with the `expression` entry taken out by the test
  script; the same checks must fail on it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pressure is heard (Priority: P1)

A person writes a swell with `PRESSURE` and plays the song with the FluidSynth sound. The swell changes the sound, as it
does in a DAW.

**Why this priority**: today the person hears no change and is not told why.

**Independent Test**: the sound library stand-in used by the loader tests (tests/tools/fake_fluidsynth.cpp) plays a held
note softer after channel pressure 0; the song is played through the loader the Studio uses.

**Acceptance Scenarios**:

1. **Given** a song with one held note and channel pressure 0 at bar 2, **When** it is played with the FluidSynth sound,
   **Then** bar 2 is quieter than bar 1, and quieter than bar 2 of the same song without the pressure event.
2. **Given** a song with key pressure on the held key, **When** it is played, **Then** that key changes and another
   held key does not.
3. **Given** the planted player that skips pressure as today, **When** it plays scenario 1, **Then** bar 2 is as loud as
   without the pressure event, and the test shows that the real player differs.
4. **Given** a library that lacks the pressure calls, **When** the person chooses the FluidSynth sound, **Then** it is
   refused with the names of the missing calls, as for any other missing call.

---

### User Story 2 - analyze shows the expression counts (Priority: P1)

A person compiles the guide's MPE example and runs `midigenesis analyze` on it. The output lists one MPE zone with its
voices, bends, timbre and pressure.

**Why this priority**: the command is the only way to see the counts, and nothing tests it.

**Independent Test**: the guide's example compiled and analysed by the command; the JSON is read.

**Acceptance Scenarios**:

1. **Given** the guide's MPE example, **When** `midigenesis analyze` reads it, **Then** `expression` has 3 channel
   pressure events, 0 key pressure events and one MPE zone on channel 1 with 2 voices, 2 notes, 2 bends, 1 timbre event
   and 3 pressure events.
2. **Given** the planted output without the `expression` entry (the two lines removed), **When** the test reads it,
   **Then** it fails.
3. **Given** a plain song without pressure or MPE, **When** analysed, **Then** the output has no `expression` key.

### Edge Cases

- A muted track's pressure is not played, like its notes (the player's mute and solo rule).
- Tracks that share a channel and are given channels of their own (MG-3544): the pressure goes to the channel of its track.
- Two tracks on one channel that both set channel pressure, to different values while both sound, would change each
  other's sound: the second gets a channel of its own, as when both set one controller differently (MG-3544). A track
  that sets no pressure shares the channel as before.
- Pressure on a track without notes reaches the channel like its controllers do.
- Key pressure for a key that is not sounding changes nothing audible; it is still sent.
- The same song played twice gives the same sound (the player stays deterministic).
- A song without pressure sounds as before: no event is added.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Playing a song with the FluidSynth sound MUST send each channel pressure event of a heard track to the
  synthesiser at its time, on the channel of its track, with its value (0 to 127).
- **FR-002**: It MUST send each key pressure event the same way, with its key and value.
- **FR-003**: A sound library that lacks the channel pressure or key pressure call MUST be refused with the names of the
  missing calls, like a library that lacks any other call the player needs; nothing is played with it, and the Studio
  falls back to the oscillator and says why, as for every other refusal of the library (no silent switch).
- **FR-004**: A song without pressure events MUST give the same sound as before: no pressure call is made, and the other
  calls are the same in the same order.
- **FR-005**: `midigenesis analyze` MUST be tested on the guide's MPE example (counts as in US2 scenario 1) and on a plain
  song (no `expression` key).
- **FR-006**: Each test MUST reject its planted fault: the player that skips pressure (FR-001, FR-002), a table that
  treats the pressure calls as optional and accepts a library without them (FR-003), a player that also sends a pressure
  for a song without any (FR-004), the output without the `expression` entry (FR-005), and, for the plain song, an
  output that has the key (FR-005, AC-3).

### Key Entities

- **Pressure event**: a track, a time, a value and, for key pressure, a key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the stand-in library (Clarifications), the RMS of bar 2 of the scenario-1 song (after its first 10 ms)
  is at least 6 dB below that of bar 1 and below bar 2 of the same song without pressure; the planted player (today's skip, which
  plays the song as if it had no pressure events) gives the same level (within 0.1 dB) as without pressure and makes no
  pressure call.
- **SC-002**: `midigenesis analyze` on the guide's example gives exactly the counts of US2 scenario 1; the plain song gives
  no `expression` key; the planted output fails the test.
- **SC-003**: All existing tests of the FluidSynth player, the loader and the stand-in library pass unchanged.

## Assumptions

- The real FluidSynth library has had both calls (`fluid_synth_channel_pressure`, `fluid_synth_key_pressure`) since its
  version 2.0, and MidiGenesis refuses libraries below version 2 (kMinFluidMajor), so no library accepted today is refused
  by FR-003. The stand-in library gets the two calls; the in-process table without them shows FR-003. On a real library
  this is checked by the opt-in real FluidSynth run (label real-fluidsynth), which binds the whole table before it plays.
- No real FluidSynth or SoundFont is needed by the tests; listening on a real library is not claimed.
- The oscillator sound stays as it is (Background 3).
- The CHART and the metrics read the song, not the audio of the FluidSynth player; no metric changes.
