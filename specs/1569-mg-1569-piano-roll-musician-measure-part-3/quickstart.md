# Quickstart: MG-1569

After the shared build: `ctest --test-dir <build> -C Release -R "^(backlog\.cap_0200\.ac03_listening_note_links|orchestration\.listening_note)$" -V`. Expected: both pass; the plants (note with no links, reopen at head) are reported as caught.
