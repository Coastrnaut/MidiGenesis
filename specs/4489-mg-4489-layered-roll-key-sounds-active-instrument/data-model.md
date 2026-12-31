# Data model: key sound track

No stored data changes.

| Thing | Holds | Rule |
|---|---|---|
| Key sound request | pitch, velocity, track (optional) | absent track: the auditioner's own question; 0: piano on channel 0 |
| Sounding key | pitch, velocity, track | a press equal in all three keeps it; any difference ends it and starts a new one |
| Roll's active track | one per roll | the layered roll's output asks the layered roll; the single-track strip asks the single-track roll |
