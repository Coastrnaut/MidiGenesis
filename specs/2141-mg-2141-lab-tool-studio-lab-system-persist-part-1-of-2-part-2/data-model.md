# Data model

**Depth bound**: `kOracleMaxDepth = 128`. The document is level 0; each list or object adds one. A value at level 129 is refused.

No stored data changes. The fuzz report keeps its format `mg.toolsafety.fuzz`, version 1.
