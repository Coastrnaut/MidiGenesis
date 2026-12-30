# Contract: the sound device check

Panel Instrument preview, button **Check sound device**. Every report starts with "Sound device check: ".

| Case | Rest of the report |
|---|---|
| no device | no audio output device was found. Connect or turn on an audio output, then check again. |
| the device took the sound | NAME took the sound. If you heard nothing, check its volume and whether it is the device you listen to. |
| found, took no sound, reason known | NAME was found, but it took no sound (REASON). Check that it is on and that no other program holds it. |
| found, took no sound, no reason | NAME was found, but it took no sound. Check that it is on and that no other program holds it. |
| something is playing | not done, because something is playing. Stop it, then check again. |
| the window plays without a device | not done, because this window plays without an audio device. |

While it runs: "a short sound is played now." The button is off until the report is there.

Unchanged: Play says "no audio output device"; Preview instrument says "Preview rendered; playback unavailable: no audio output device".
