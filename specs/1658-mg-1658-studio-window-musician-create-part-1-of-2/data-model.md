# Data model: Audio level per bar

**BarAudioLevel**: `bar` (0-based), `dbfs` (>= -96), `silent` (RMS at or below the floor).
**AudioLevelMeasurement**: `backend` (name recorded for the render), `soundFont` (name, sha256, licence), `options`
(sample rate, master gain, limiter, tail; respectMute false), `bars` (one per bar from 0 to the last bar holding a note
or the end of the last section, whichever is later).
