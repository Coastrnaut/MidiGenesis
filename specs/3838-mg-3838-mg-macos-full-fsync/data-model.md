# Data model (MG-3838)

`DurableFlushCounts { fullAsked, fullRefused, plain }` (unsigned 64-bit, process-wide, monotonic; Windows and Linux: fullAsked and
fullRefused stay 0; Windows: plain stays 0 too because its flush path is not counted).
