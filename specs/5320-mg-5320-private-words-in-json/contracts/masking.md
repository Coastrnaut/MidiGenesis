# Contract: masking inside JSON (MG-5320)

`redactText(text, policy)` for a text that holds JSON. User name "Greta", track "Velvet Lead" not shared.

| In the text | After masking |
|---|---|
| `"soft\nGreta sings"` | `"soft\n[personal] sings"` |
| `"\u0001Greta\t"` | `"\u0001[personal]\t"` |
| `"see \nina"`, user name "Nina" | `"see [personal]"` |
| `"\nVelvet Lead"` | `"\nlead 1"` (with the song's tracks) |
| `"Greta\\nova.mid"`, track "Nova" not shared | `"[personal]\\npad 1.mid"` |
| `"\nmax_velocity"`, user name "Max" | unchanged, a name of the program |
| `"\nquint@example.com"` | `"\n[email]"` |
| `"folder\tim@example.com"` | `"folder\n[email]"` |
| `"DOMAIN\\nina"`, user name "Nina" | `"DOMAIN[personal]"` |
| `"see \"C:\\Users\\quint\\a.mid\""` | `"see \"[path]\""` |
| `"\nC:\\Users\\quint\\a.mid x"` | `"\n[path] x"` |
| `"\n/home/quint/a"` | `"\n[path]"` |
| `"x\\/home/quint/a"` | `"x[path]"` |
| `"Bearer\nqqqqqqqqqqqqqqqq"` | `"[secret]"` |
| `"\\\\server\\quint\\a"` | `"[path]"` |
| `"\"tab\\there\""` (the grammar's example, whole) | unchanged |
| `"see \"tab\\there\""` (not the grammar's text) | `"see \"tab[path]\""` |
| `"soft\n\\\\nas01\\\""` | `"soft\n[path]\\\""` |
| `"\\nas01\\"` | `"[path]\\"` |
| `"api_key=\"quiet-quint\""` | the value is gone, the JSON can be read |
| `"{\"password\": \"quiet-quint\"}"` | `"{\"password\": \"[secret]\"}"` |

Same rules with twice the backslashes (JSON inside JSON), but for the grammar's own texts, which are left alone only as the tool writes them.

An answer that is sent again: `{"note":"first\nVelvet Lead is softer"}` leaves as `{"note":"first\nlead 1 is softer"}`.

The box of the revise panel: scope line, size and fingerprint of the masked text, what is included, a blank line, then the masked text and nothing after it.
