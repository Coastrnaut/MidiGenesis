# Data model: MG-4853

**Result of a save**: `stored`; `lines`: setting, value in force, stored value; `others`: something that protects nothing was not kept either.
A line is written for each protective setting whose wanted value or value in force differs from the stored one.

**Value in force** (memory, per settings file) = the stricter of the stored value, the value in force before, and the value the person wanted.

| setting | stricter |
|---|---|
| network mode | Offline, then Local only, then Approved remote; never chosen before: Offline |
| allowed hosts, approved local servers | the entries that are in both lists |
| provider | Offline |
| output tokens per request; requests per session; session token budget; request, token and cost limit | the lower; 0 is no limit |
| consent for servers on this computer; payload preview | asked; shown |
| batch route; sending without a price; sharing of title, track names | off |
| key file | none, with the account chosen then |
| Claude model, local model, local address | none (removed) |
| transcript retention | off; any other time that was not saved has no effect |

A lost value (MG-4379) stays lost. Every other value of the pages (timeout, prices, effort, other addresses) keeps the stored value.
