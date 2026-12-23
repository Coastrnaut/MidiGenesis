# Data model: MG-4318

No new setting and no new key. The existing groups:

| Group | Holds | Stored by |
|---|---|---|
| Provider settings | provider, models, addresses, 3 limits, switches, pin, local values, key file, account | AI settings, Models panel, provider parameters, Connect AI, local offer |
| Network settings | mode, approved hosts, approved servers | Models panel, Connect AI, local offer |
| Provider studio settings | demo mode, price row, 3 limits, transcripts, sharing, payload view | Provider studio |
| Provider parameters, per provider kind | what the model reported, the person's overrides, the derived values | provider parameters, Connect AI, local offer |

## One save

1. **Changed settings**: compare the page's fields with what it showed as stored (its copy). A value that was chosen or typed again counts as changed.
2. **Read** the stored group.
3. **Change** only those settings in it.
4. **Check** as today. A refused value stores nothing.
5. **Store** the group.
6. **Show**: the copy becomes what was stored. A field with text the person has not saved keeps it.

## Rules

- An override that equals the automatic value is removed, as today.
- A limit of the provider settings takes the value of a parameter when the person changed that parameter, or when the limit still equals
  the parameter's old value. Reset and Connect AI set all of them.
- A model or an address belongs to the provider the panel showed when the person typed it.
- A list entry is found by its host and port, not by its place in the list.
- The retention is written only by its own control. A stored retention that cannot be read is neither written nor taken as "off".
- The fields of the price row belong together: while one of them differs from what was last shown as stored, none is replaced.
