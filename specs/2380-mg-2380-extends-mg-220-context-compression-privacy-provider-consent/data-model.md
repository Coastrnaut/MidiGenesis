# Data model: MG-2380 part 1

**OutputHeadroom**: window (optional tokens; absent or <= 0 = not stated), estimatedInput, requestedOutput, left
(optional; max(0, window - input)), fits (optional; unknown when the window or the output limit is not stated),
shortfall (max(0, requested - left), 0 when unknown), line (Clarifications formats).
