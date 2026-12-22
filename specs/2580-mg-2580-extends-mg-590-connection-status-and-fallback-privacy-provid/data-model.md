# Data Model: MG-2580

## ConnectionCause (extended)
- New value `Timeout`; name `timeout`; short text "no answer in time"; announcement "<label> did not answer in time".
- Set only for a non-local provider and `FailureKind::Timeout`. State Error, offlineFallback true, retryAvailable true.
- Local provider: Timeout stays LocalSlow, Network stays LocalUnavailable (MG-2299). Remote Network stays Network.

## Transitions
- Connected/Connecting --failed(Timeout, remote)--> Error(Timeout), announcement assertive, Retry offered.
- Error(Timeout) --retryRequested--> Connecting, action CheckConnection of the same provider; nothing resent.
