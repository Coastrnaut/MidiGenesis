# Data model: MG-1563

View and audio state only, nothing stored.
- Key voice: pitch, velocity, sample position, release state (sounding, fading, off). One at a time.
- Key-sample cache: per instrument (program, channel, source) a map pitch -> short PCM sample; filled in the background, cleared when the instrument changes.
