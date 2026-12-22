# Data model: MG-2579

**DispatchRecord** (existing): adds `origin` (string). Set when the profile was found; empty for offline routes and for
`routing.profile_missing` and `routing.unknown_role`. JSON key `origin`, next to `profileId`.
`responseModel`: the answer's model as reported; empty when the answer names none; never the requested id.
