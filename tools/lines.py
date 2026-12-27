#!/usr/bin/env python3
"""lines.py – the eight patterns of the film, written by hand for the Vibe's two voices, as its own saved state (state.bin and
params.bin). Any of them can be keyed in on the SEQ page: 16 steps a bar, notes, accents, slides, holds, repeats.
   note  = E2, '.' silence, '-' hold, '*' accent, '~' slide into it, '^2' repeats, '%60' chance"""
import re, struct, sys
N = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
def steps(txt, gate, vel):
    out = []
    for i, t in enumerate(txt.replace('|', ' ').split()):
        if t == '.': out.append((48, 0, gate, 100, 1, 100, 0, 0)); continue
        if t == '-': out.append((48, 8, gate, 100, 1, 100, 0, 0)); continue
        m = re.match(r'([A-G])(#?)(\d)(\*?)(~?)(?:\^(\d))?(?:%(\d+))?$', t); assert m, t
        n = N[m[1]] + (1 if m[2] else 0) + 12 * (int(m[3]) + 1); fl = 1 | (2 if m[4] else 0) | (4 if m[5] else 0)
        out.append((n, fl, gate, vel + (6 if i % 4 == 0 else 0), int(m[6] or 1), int(m[7] or 100), 0, 0))
    return out
def line(bars, gate=58, vel=100):
    s = [x for b in bars for x in steps(b, gate, vel)]; assert len(s) in (16, 32, 48, 64) and all(len(steps(b, gate, vel)) == 16 for b in bars), [len(steps(b, gate, vel)) for b in bars]
    return bytes([len(s), 1]) + bytes(6) + b''.join(bytes(x) for x in s) + bytes([48, 0, 60, 100, 1, 100, 0, 0]) * (64 - len(s))
def cells(root, up, pat):   # a bar from a cell, the chord's root and its octave, fifth, ...
    return ' '.join(p if p in '.-' else {'r': root, 'R': up[0], '5': up[1], '7': up[2]}[p[0]] + p[1:] for p in pat.split())
SONG = []
# A  acid: one phrase, an answer, the phrase, and a run back up. Slides across the octave carry it.
a1 = 'A1* . A1 A2~ . A1 C2 . | A1* . G1 A1~ . E2* D2~ C2'
SONG.append((line([a1, 'A1* . A1 A2~ . A1 C2 . | D2* - C2~ A1 . G1 A1* .', a1, 'A1* A2~ . A1 E2* . D2~ C2 | . A1* G1~ . A1 C2* D2~ E2'], 54),
             line(['. . . . . . . . | . . . . . . . .', '. . . . E4* . . D4 | . . C4 . . E4 . .', '. . . . . . . . | . . . . . . A3 C4', '. . . E4 . . G4* . | . E4 . D4 - C4~ . A3'], 60)))
# B  a strutting riff: on the one, a push before the next beat, and a turn that climbs; stabs between
b1 = 'A1* - . A1 . . G1 A1 | C2* - . A1 . D2~ - C2'; s1 = '. . E4 . . E4 . . | . . E4 . . . D4 .'
SONG.append((line([b1, 'A1* - . A1 . . G1 A1 | E2* - D2~ . C2 . G1 .', b1, 'F1* - . F1 . . F1 G1 | G1* - . G1 . B1 D2~ -'], 66),
             line([s1, '. . E4 . . E4 . . | G4* - . E4 . D4 . .', s1, '. . C4 . . C4 . . | . . D4 . D4 . E4* .'], 52)))
# C  sixteenths that never stop over four chords, and a long tune on top
c = ['r* r R r | 5 r R* r | r r R 5 | R* r 5 R~', 'r* r R r | 5 r R* r | r R r 5 | R* 5 r R~']
c = [x.replace('|', ' ') for x in c]
SONG.append((line([cells('A1', ('A2', 'E2', 'G2'), c[0]), cells('F1', ('F2', 'C2', 'E2'), c[1]), cells('C2', ('C3', 'G2', 'B2'), c[0]), cells('G1', ('G2', 'D2', 'F2'), c[1])], 46),
             line(['A4* - - - G4~ - E4 - | - - - - C4 - D4 -', 'E4* - - - - - F4~ - | E4 - - - C4 - A3 -', 'G4* - - - - - E4 - | D4~ - C4 - - - D4 -', 'B3* - - - D4~ - - - | G4* - - - F4~ - D4 -'], 92, 96)))
# D  a gallop: long-short-short, up the scale a bar at a time; bells in threes against it
g = 'r* . r r R . r r r* . r R~ . R r r'
def bells(a, b, d, e): return f'{a}* . . {b} . . {a} . | . {d} . . {e} . {a} .'
SONG.append((line([cells('F1', ('F2', 'C2', 'E2'), g), cells('G1', ('G2', 'D2', 'F2'), g), cells('A1', ('A2', 'E2', 'G2'), g), 'A1* . A1 A1 A2 . G2~ E2 | C2* . C2 D2~ . E2 G1 G1^2'], 50),
             line([bells('C4', 'A3', 'F4', 'E4'), bells('D4', 'B3', 'G4', 'F4'), bells('E4', 'C4', 'A4', 'G4'), 'E4* . . G4 . . E4 . | . D4 . . B3 . D4 .'], 48)))
# E  half as many notes, for the echo
SONG.append((line(['A1* - . . . . A1 . | . . G1 . A1 . . .', 'A1* - . . . . C2 . | . . D2~ - C2 . G1 .', 'F1* - . . . . F1 . | . . E1 . F1 . . .', 'G1* - . . . . G1 . | . . B1~ - D2 . E2~ .'], 70),
             line(['. . . E4* . . C4 . | . . E4 . . . . .', '. . . G4* . . E4 . | . D4 . . C4 . . .', '. . . A4* . . E4 . | . . C4 . . . . .', '. . . G4* . . D4 . | . B3 . . D4 . . .'], 40)))
# F  the acid again, faster on its feet, for the filter
f1 = 'A1* A1 . A2~ A1 . C2* A1 | . A1 D2~ . D#2* E2~ . G1'
SONG.append((line([f1, 'A1* A1 . A2~ A1 . C2* A1 | . E2 G2~ - E2* D2~ C2 G1', f1, 'A1* A1 . A2~ G2* . E2~ D2 | C2* . A1 G1~ . A1^2 A2* A1'], 50),
             line(['. . . . . . . . | . . . . . . . .'] * 4)))
# G  the riff of B, in answer form: A asks for a bar, B replies in the next
SONG.append((line([b1, 'A1* . . . . . . . | . . . . . . G1 A1', 'F1* - . F1 . . G1 F1 | A1* - . G1 . F1~ - E1', 'E1* . . . . . . . | . . E1 . G1 . G#1 .'], 62),
             line(['. . . . . . . . | . . . . . . . .', '. . C4 D4 E4* . G4~ E4 | . D4 . C4 D4* - . .', '. . . . . . . . | . . . . . . . .', '. . B3 D4 E4* . G#4~ - | E4 . D4 . B3* - . .'], 62)))
SONG.append(SONG[0])
def write(folder, params, seed, snd, over):
    st = struct.pack('<I10h', 0xDFD20001, 0, 0, 0, seed, snd[0], snd[1], 0, 0, 0, 0) + bytes(64) + b''.join(a + b for a, b in SONG); assert len(st) == 8408, len(st)
    open(folder + '/state.bin', 'wb').write(st); p = list(struct.unpack('<%df' % (len(params) // 4), params))
    for i, v in over.items(): p[i] = v
    open(folder + '/params.bin', 'wb').write(struct.pack('<%df' % len(p), *p))
