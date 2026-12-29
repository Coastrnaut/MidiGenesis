# Contract: which login

| Spelling | Login |
|---|---|
| variable not set or empty | the default folder |
| `C:/x/login`, `C:\x\login\`, `c:\X\.\login` (Windows) | one |
| `/x/login`, `/x/login/`, `/x/y/../login` (Linux, macOS) | one |
| a link to `/x/login` | the login of `/x/login` |
| `/x/login`, `/x/Login` (Linux, macOS) | two |
| `<home>/.claude` | the default login (Windows, Linux); its own (macOS) |

No new code or text: refusals are those of MG-4858.
