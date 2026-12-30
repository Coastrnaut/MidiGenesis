# Quickstart: MG-5336

Build `mg_studio_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "instrument_preview|soundfont_check_at_use|global_transport|playback|ux_capability|dock_consolidation"
```

Expected: all pass. At the commit "MG-5336 test" test_instrument_preview is red: the button doesn't exist. The cases with a planted missing
device stand in the commit of the code, because they use a function that comes with it. No test opens a real device.

By hand, for a person with a device: View > Instrument preview, press Check sound device, listen, read the report. See
[contracts/sound-device-check.md](contracts/sound-device-check.md).
