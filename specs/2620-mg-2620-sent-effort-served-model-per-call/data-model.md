# Data Model: MG-2620

- **StructuredResponse.sentEffort** (string): "" = none sent or not handed over; Claude: low|medium|high|xhigh|max;
  local: off|low|medium|high. Never serialised to a provider, hashed or shown as model text.
- **AuditRecord.effortSent** (string): copied from the answer, at most 16 printable ASCII characters (longer or
  non-printable values are cut/replaced); JSON `effort_sent`: the string, or null when empty. Reader: absent or null ->
  "".
