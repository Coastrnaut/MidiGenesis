# MG-3630 plan

Technical context: C++20, Qt-free core (src/workspace/experiment_schedule.cpp, include/midigenesis/workspace/experiment_schedule.h). A `ResourceProbe` samples the machine (platform::hostCpuLoad, physicalMemoryBytes, filesystem space, the QUIET file); `admit` is a pure rule the MG-3629 controller calls before each wave and again after the first serial result. `AudioLease` is a named process lock. Tests use a fixed probe and a fake clock.

Constitution check: Principle II (offline, Qt-free), platform seams (no new `_WIN32`). Pass.

Tests: `core.experiment_limits` (admission table, QUIET, disk pressure mid-run, audio lease overlap, 30/90/300 s budgets at one and two workers, the 001 interruption after 53 of 54).
