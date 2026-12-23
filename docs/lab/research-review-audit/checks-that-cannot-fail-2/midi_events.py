"""A small MIDI file reader of our own, used by parity.py and hooks.py."""
import struct


def tracks(b):
    """ppq and, for each track, a list of (tick, event bytes); running status is written out."""
    assert b[:4] == b'MThd'; ppq = struct.unpack('>H', b[12:14])[0]; at, out = 14, []
    while at < len(b):
        size = struct.unpack('>I', b[at + 4:at + 8])[0]; i, end = at + 8, at + 8 + size; at = end; tick, run, ev = 0, 0, []
        def var():
            nonlocal i
            v = 0
            while True:
                c = b[i]; i += 1; v = v << 7 | c & 127
                if c < 128: return v
        while i < end:
            tick += var()
            if b[i] == 0xff:
                kind = b[i + 1]; i += 2; n = var(); ev.append((tick, bytes([0xff, kind]) + b[i:i + n])); i += n
            elif b[i] in (0xf0, 0xf7): i += 1; n = var(); ev.append((tick, b'\xf0' + b[i:i + n])); i += n
            else:
                if b[i] & 128: run = b[i]; i += 1
                n = 1 if run >> 4 in (12, 13) else 2; ev.append((tick, bytes([run]) + b[i:i + n])); i += n
        out.append(ev)
    return ppq, out
