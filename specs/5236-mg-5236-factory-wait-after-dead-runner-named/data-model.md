# Data model: MG-5236

No stored form changes. The lock file keeps Qt's form (process id, program name, computer name, one per line).

| State of the lock file | How it is recognised | What a waiting program does on Windows |
|---|---|---|
| none | no file | takes the lock |
| owned, alive | readable owner, program alive | waits |
| owned, dead | readable owner, program gone | takes the lock (as today) |
| without owner, held | no readable owner, removal refused by Windows | waits |
| without owner, young | no readable owner, below 10 seconds | waits until 10 seconds |
| without owner, old | no readable owner, 10 seconds or more, held by nobody | takes the lock |
| without owner, time ahead | no readable owner, file time in the future | watches 5 seconds, then takes the lock |
