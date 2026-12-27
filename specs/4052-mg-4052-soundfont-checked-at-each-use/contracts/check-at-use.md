# Contract: the SoundFont is checked at each use

| Use (studio) | Checked before | After a replacement of the approved file |
|---|---|---|
| Instrument preview (Preview) | the transport is claimed | oscillator; banner "not approved" with the new fingerprint; status names the oscillator |
| Song play, paused load | the song is rendered | oscillator; banner; Play status names the oscillator and the cause (MG-2300) |
| Mixer meters | the stems are rendered | oscillator |
| Key audition, instrument browser audition | the note is rendered | oscillator; banner |
| Export with audio | the bundle is written | audio by the oscillator; no preview.wav.soundfont.json; the record names neither the old fingerprint nor its licence |

The export assistant takes its backend through the same panel call, so it is checked the same way.

File put back as approved: FluidSynth again at the next use. File deleted: soundfont.missing, oscillator.
Unchanged settled file: no new full read.

Tests:

| Registered test | Slot | Checks |
|---|---|---|
| backlog.mg_4052.ac01 | replacedFileNotPlayed | approve, Apply, preview (FluidSynth); replace with the window open; Preview, Play, key audition, instrument audition each use the oscillator with the banner shown before the transport changes; putting the file back gives FluidSynth again |
| backlog.mg_4052.ac02 | exportNamesOnlyRenderedSoundFont | after the replacement the bundle export with audio has no SoundFont record and never names the old fingerprint or licence; unchanged file: the record names it |
| backlog.mg_4052.ac03_planted | keptResultPlanted | the oracle reports an observation made from the result kept before the replacement |
| backlog.mg_4052.ac04_missing | deletedFileMissingAndSettledCost | a deleted approved file gives soundfont.missing at the next preview; an unchanged settled file is not read again |
