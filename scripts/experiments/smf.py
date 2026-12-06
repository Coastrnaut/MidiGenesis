"""A small Standard MIDI File reader (and writer) for the experiment analyses (E01, E07, E58, E64); standard library only.

read(data) -> {"format", "ppq", "tracks": [{"name", "events": [(tick, kind, values...)]}]} with absolute ticks.
Event kinds: ("on", ch, pitch, vel), ("off", ch, pitch), ("tempo", usec), ("metre", num, den), ("meta", type, bytes hex),
("ctl", status, data hex). A note-on with velocity 0 is an "off".
notes(song) -> sorted (track, onset, pitch, duration, velocity, channel); tempo_map / metre_map -> sorted lists.
first_difference(a, b) -> None or {track, track_name, event_index, tick, a, b} (bytes read with read()).
write(song) -> bytes: the inverse of read() (events in list order, ticks absolute, must not decrease; an "off" is
written as 0x80 velocity 0; end of track added). read(write(read(x))) == read(x). Used by E02 RT-C17-1 and E64.
"""


def _varlen(b, i):
    v = 0
    while True:
        c = b[i]
        i += 1
        v = (v << 7) | (c & 0x7F)
        if not c & 0x80:
            return v, i


def read(data: bytes) -> dict:
    if data[:4] != b"MThd":
        raise ValueError("not a Standard MIDI File")
    hlen = int.from_bytes(data[4:8], "big")
    fmt, ntrk, ppq = (int.from_bytes(data[8 + 2 * k:10 + 2 * k], "big") for k in range(3))
    i, tracks = 8 + hlen, []
    while i + 8 <= len(data) and len(tracks) < ntrk:
        size = int.from_bytes(data[i + 4:i + 8], "big")
        body, i = data[i + 8:i + 8 + size], i + 8 + size
        if data[i - size - 8:i - size - 4] != b"MTrk":
            continue
        j, tick, status, events, name = 0, 0, 0, [], ""
        while j < len(body):
            delta, j = _varlen(body, j)
            tick += delta
            if body[j] & 0x80:
                status, j = body[j], j + 1
            if status == 0xFF:
                kind, j = body[j], j + 1
                n, j = _varlen(body, j)
                payload, j = body[j:j + n], j + n
                if kind == 0x51:
                    events.append((tick, "tempo", int.from_bytes(payload, "big")))
                elif kind == 0x58:
                    events.append((tick, "metre", payload[0], 2 ** payload[1]))
                elif kind != 0x2F:
                    if kind == 0x03 and not name:
                        name = payload.decode("latin-1")
                    events.append((tick, "meta", kind, payload.hex()))
            elif status in (0xF0, 0xF7):
                n, j = _varlen(body, j)
                events.append((tick, "ctl", status, body[j:j + n].hex()))
                j += n
            else:
                hi, ch = status & 0xF0, status & 0x0F
                width = 1 if hi in (0xC0, 0xD0) else 2
                d, j = body[j:j + width], j + width
                if hi == 0x90 and d[1] > 0:
                    events.append((tick, "on", ch, d[0], d[1]))
                elif hi in (0x80, 0x90):
                    events.append((tick, "off", ch, d[0]))
                else:
                    events.append((tick, "ctl", status, d.hex()))
        tracks.append({"name": name, "events": events})
    return {"format": fmt, "ppq": ppq, "tracks": tracks}


def notes(song: dict) -> list:
    out = []
    for t, tr in enumerate(song["tracks"]):
        open_ = {}
        for ev in tr["events"]:
            if ev[1] == "on":
                open_.setdefault((ev[2], ev[3]), []).append((ev[0], ev[4]))
            elif ev[1] == "off" and open_.get((ev[2], ev[3])):
                on, vel = open_[(ev[2], ev[3])].pop(0)
                out.append((t, on, ev[3], ev[0] - on, vel, ev[2]))
    return sorted(out)


def tempo_map(song: dict) -> list:
    return sorted({(e[0], e[2]) for tr in song["tracks"] for e in tr["events"] if e[1] == "tempo"})


def metre_map(song: dict) -> list:
    return sorted({(e[0], e[2], e[3]) for tr in song["tracks"] for e in tr["events"] if e[1] == "metre"})


def first_difference(a: bytes, b: bytes):
    """The first event that differs between two SMF files (None when every event is equal)."""
    sa, sb = read(a), read(b)
    if sa["ppq"] != sb["ppq"] or sa["format"] != sb["format"]:
        return {"track": None, "track_name": "header", "event_index": None, "tick": 0,
                "a": [sa["format"], sa["ppq"]], "b": [sb["format"], sb["ppq"]]}
    for t in range(max(len(sa["tracks"]), len(sb["tracks"]))):
        ea = sa["tracks"][t]["events"] if t < len(sa["tracks"]) else []
        eb = sb["tracks"][t]["events"] if t < len(sb["tracks"]) else []
        for k in range(max(len(ea), len(eb))):
            x, y = (ea[k] if k < len(ea) else None), (eb[k] if k < len(eb) else None)
            if x != y:
                name = (sa["tracks"][t] if t < len(sa["tracks"]) else sb["tracks"][t])["name"]
                return {"track": t, "track_name": name, "event_index": k, "tick": (x or y)[0],
                        "a": list(x) if x else None, "b": list(y) if y else None}
    return None


def _vl(v):
    out = [v & 0x7F]
    while v > 0x7F:
        v >>= 7
        out.insert(0, (v & 0x7F) | 0x80)
    return bytes(out)


def _event(e):
    kind = e[1]
    if kind == "on":
        return bytes([0x90 | e[2], e[3], e[4]])
    if kind == "off":
        return bytes([0x80 | e[2], e[3], 0])
    if kind == "tempo":
        return b"\xff\x51\x03" + e[2].to_bytes(3, "big")
    if kind == "metre":
        return bytes([0xFF, 0x58, 4, e[2], e[3].bit_length() - 1, 24, 8])
    data = bytes.fromhex(e[3])
    if kind == "meta":
        return bytes([0xFF, e[2]]) + _vl(len(data)) + data
    if e[2] in (0xF0, 0xF7):
        return bytes([e[2]]) + _vl(len(data)) + data
    return bytes([e[2]]) + data


def write(song: dict) -> bytes:
    """A Standard MIDI File from read()'s structure; each track's events are written in list order (absolute ticks,
    which must not decrease) and closed with an end-of-track event."""
    out = b"MThd" + (6).to_bytes(4, "big") + b"".join(x.to_bytes(2, "big") for x in
                                                       (song["format"], len(song["tracks"]), song["ppq"]))
    for tr in song["tracks"]:
        body, last = b"", 0
        for e in tr["events"]:
            if e[0] < last:
                raise ValueError(f"event ticks decrease in track {tr.get('name')!r}: {e[0]} after {last}")
            body += _vl(e[0] - last) + _event(e)
            last = e[0]
        body += b"\x00\xff\x2f\x00"
        out += b"MTrk" + len(body).to_bytes(4, "big") + body
    return out
