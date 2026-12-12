# Data model: MG-1262

- Seed sensitivity: `std::optional<bool>`: true (seeds 1 and 2 give different fingerprints), false (same), nullopt =
  unknown (either run refused).
- LabReport: + `seedSensitivity`: ordered map strategy id -> optional<bool> (every strategy of the cycle).
