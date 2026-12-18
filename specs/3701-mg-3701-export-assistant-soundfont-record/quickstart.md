# Quickstart: MG-3701

1. Build Release (agent-ninja-release) through the build token.
2. Run `ctest --preset agent-ninja-release -R "^core\.(soundfont_record|export_assistant|audio_integration)|^backlog\.cap_017[47]\." -j 8 --timeout 900`.
   Expected: all pass. `core.soundfont_record` covers: plan lists N records after N previews with a SoundFont mock; every
   written record passes the check against its preview; a record checked against another preview fails with
   `soundfont_record.mismatch`; an oscillator backend plans no record.
3. Manual (optional, owner machine with FluidSynth): Studio > Export assistant with a SoundFont instrument source and audio
   previews: the list shows a `.soundfont.json` line under each preview.
