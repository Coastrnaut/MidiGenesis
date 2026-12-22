# Research (MG-3838)

- Decision: `fcntl(fd, F_FULLFSYNC)` then `fsync` on failure. Rationale: Apple's fsync(2) man page states that fsync does not force the
  drive to write its cache to the media and names F_FULLFSYNC for that; some file systems (network, FAT, some external disks) refuse
  F_FULLFSYNC, so a fallback keeps the save working there. Alternatives: `F_BARRIERFSYNC` (orders writes but does not empty the cache;
  rejected), fsync only (today; the finding).
- Decision: count calls in the platform layer for the test. Rationale: the result of a flush cannot be observed without cutting power;
  counting the calls is the observable part. Alternative: dtrace/dtruss on the Mac (needs root; rejected).
- Decision: cut-off write with RLIMIT_FSIZE in the test process (soft limit lowered, SIGXFSZ ignored, limit restored). Rationale: makes the
  write fail with EFBIG in a portable POSIX way. Alternative: a child process (heavier; not needed since the limit is restored).
