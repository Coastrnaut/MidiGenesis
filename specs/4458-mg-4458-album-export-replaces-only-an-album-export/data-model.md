# Data Model: MG-4458

- **Leftover folder**: name `<T name>.mgold-<16 hex>` or `<T name>.mgtmp-<16 hex>` in T's parent; kind (set-aside or
  temporary); never changed except the single put-back of R3.
- **Export lock**: name `album-<32 hex>`; held from the start of the command to its end; wait at most 10 s.
- **JSON additions**: `leftover_folders` (array of full paths, sorted; present only when not empty), `restored_folder`
  (string, the folder that was put back; present only after a put-back).

State: T missing + one unchanged `.mgold-` → (put back) → T present → MG-4721 flow.
