# Data model: MG-1968

- **BriefForm**: key (optional KeySignature), tempo (optional BPM > 0), meter (optional pair n/d), sectionsMin,
  sectionsMax (optional ints >= 0, min <= max), lengthSeconds (optional > 0), lengthToleranceSeconds (optional >= 0;
  default 10% of lengthSeconds).
- **BriefFormField**: field (`key` | `tempo` | `meter` | `sections` | `length`, in that order), status (`pass` | `fail` |
  `not_stated`), requested, delivered (text).
- **BriefFormVerdict**: status (`pass` | `fail`), fields, tempoChanges (count of tempo events after the opening).
