# Contract: composer view next action (MG-1684)

| Journey state | Song has notes | Primary button | Alternative | Create song |
|---------------|----------------|----------------|-------------|-------------|
| Empty | any | none | none | disabled |
| Ready | any | Create song (default) | none | enabled |
| Created | yes | Listen | Open in Edit | enabled |
| Listened | yes | Open in Edit | none | enabled |
| Created or Listened | no | becomes Ready or Empty (rows above) | | |

Status line on the return: the Ready or Empty sentence of the journey.
