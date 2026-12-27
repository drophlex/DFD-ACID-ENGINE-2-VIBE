#!/usr/bin/env python3
"""film.py – the 70-second walkthrough. Writes the presses (film.json), lets film.mjs play them into the Vibe, and lays the
stage and the display out with captions. Everything on screen and every sound comes from the .wasm itself.
   python3 tools/film.py            (needs ffmpeg, node, opencv, cairocffi; fonts: Archivo)"""
import json, subprocess, sys, cv2, numpy as np, cairocffi as cairo
B = 'build/v'; WASM = 'build/dfd-acid-engine-2.wasm'
F = dict(F1=0, F2=1, F3=2, F4=3, F5=4, F6=5, SHIFT=6, K1=10, K2=11, K3=12, K4=13, K5=14, K6=15, RETURN=16, PLAY=23, DATA=24); ev = []
def press(t, k, hold=.06): ev.extend([[t, 3, F[k], 1, 0], [t + hold, 3, F[k], 0, 0]])
def turn(t, enc, n, gap=.07):
    for i in range(abs(n)): ev.append([t + i * gap, 4, enc, 0, 1 if n > 0 else -1])
def stage(t, i, x, y): ev.append([t, 19, i, 1 if i < 2 else 0, y * 4096 + x])
def drag(t, x0, y0, x1, y1, d):
    stage(t, 0, x0, y0); n = int(d * 30)
    for i in range(1, n + 1): u = i / n; u = u * u * (3 - 2 * u); stage(t + i / 30, 1, int(x0 + (x1 - x0) * u), int(y0 + (y1 - y0) * u))
    stage(t + d + .05, 2, x1, y1)
sys.path.insert(0, 'tools'); import lines, os, struct
SEED = 957; os.makedirs(f'{B}/start', exist_ok=True)
lines.write(f'{B}/start', open('tools/params.bin', 'rb').read(), SEED, (3, 12), {17 + 11: .16})   # eight hand-written patterns to start from; a touch of echo on A
SNDS = [3, 12]
def sound(t, a=None, b=None):   # A picks the voice, B its sound (PLAY page)
    for v, n in ((1, b), (0, a)):
        if n is not None: ev.append([t, 4, 4, 0, 1 if v else -1]); ev.append([t + .004, 4, 5, 0, n - SNDS[v]]); SNDS[v] = n; t += .01
def level(t, a, b): ev.extend([[t, 10, 31, 0, a], [t, 10, 33 + 31, 0, b]])
def pattern(t, i): stage(t, 0, 760 + i * 25, 512); stage(t + .08, 2, 760 + i * 25, 512)   # the eight letters under the planet
T0 = 2.6; SC = []; T = [T0, 128, 0]   # the clock: where the count starts, the tempo, the bar there
def at(b): return T[0] + (b - T[2]) * 240 / T[1]
def tempo(b, bpm): t = at(b); T[:] = [t, bpm, b]
def scene(b0, b1, view, head, line=''): SC.append((0 if b0 == 0 else at(b0), at(b1), view, head, line))
press(T0, 'PLAY')
scene(0, 4, 'stage', ''); scene(4, 8, 'stage', 'Every note hits the planet', 'Accents are big rocks. Higher notes land higher.')
drag(at(3), 420, 160, 560, 120, 240 / 128); drag(at(4) + .1, 560, 120, 640, 70, 240 / 128 * 2.5); drag(at(7), 640, 70, 470, 150, 240 / 128 * .9)
pattern(at(3) + .3, 1); sound(at(4) - .03, 0, 17); pattern(at(7) + .3, 6)                                                      # G: A asks, B replies
scene(8, 12, 'stage', 'Two voices, one conversation', 'Voice B plays where voice A is silent. ANSWER writes it for you.'); sound(at(8) - .03, 0, 13); pattern(at(11) + .3, 2)
scene(12, 16, 'stage', 'Eight patterns, one song', 'Up to four bars each, two lines, any length. Chain them.'); sound(at(12) - .03, 6, 13); level(at(12) - .01, .42, .45); drag(at(13), 400, 150, 500, 130, 240 / 128 * 2.6)
scene(16, 22, 'stage', 'Ten styles, one tap each', 'Each brings its sounds, its tempo and its groove.')
pattern(at(16) - 2, 7); stage(at(16) - .012, 0, 410, 460); stage(at(16) + .1, 2, 410, 460); tempo(16, 122); stage(at(19) - .012, 0, 505, 460); stage(at(19) + .1, 2, 505, 460); tempo(19, 127)
SNDS[:] = [7, 11]; pattern(at(21) + .1, 3); sound(at(22) - .03, 1, 12)
scene(22, 30, 'screen', 'The sequencer, no pads needed', 'K6. A picks the step, B its note, DATA pressed switches it.')
press(at(22) + .1, 'K6'); turn(at(23) + .3, 4, 4, .12); turn(at(24), 5, 4, .12); turn(at(25), 4, 2, .14); press(at(25) + .7, 'DATA'); turn(at(26), 5, -5, .1); press(at(27), 'F1'); turn(at(28), 3, 1, .3); press(at(29), 'F2')
pattern(at(29) + .4, 5)
scene(30, 38, 'screen', 'Sound under your hands', 'SHIFT + A and B: cutoff and resonance, on every page.')
press(at(30) - .25, 'K2'); ev.append([at(30) - .05, 4, 4, 0, 0]); sound2 = [at(30) - .02, 4, 5, 0, 4 - 1]; ev.append(sound2); SNDS[0] = 4
ev.append([at(30) + .3, 3, F['SHIFT'], 1, 0]); turn(at(31), 4, 24, .16); turn(at(32), 5, 14, .1); turn(at(34), 4, -20, .09); turn(at(35) + .3, 4, 30, .1); turn(at(37), 5, -12, .06); ev.append([at(37) + 1.2, 3, F['SHIFT'], 0, 0])
pattern(at(37) + .3, 4)
scene(38, 42, 'screen', 'Hold DUB', 'The voice falls into the echo for as long as you hold.')
press(at(38) - .1, 'RETURN'); sound(at(38) - .03, 9, 16); press(at(38) + .05, 'K5'); press(at(39), 'F3', 1.0); press(at(40) + .2, 'F2', .8); press(at(41), 'F3', 1.6)
pattern(at(41) + .8, 2)
scene(42, 50, 'stage', 'Your track joins in', 'IN 1 ducks both voices or plays through the filter. MIDI, CV and gate go out.')
press(at(42) - .12, 'RETURN'); sound(at(42) - .05, 6, 13); level(at(42) - .03, .42, .45); drag(at(44), 380, 180, 560, 90, 240 / 127 * 3)
pattern(at(45) + .4, 0); sound(at(46) - .03, 3, 12); drag(at(46) + .2, 480, 170, 640, 60, 240 / 127 * 3)
END = at(50); SC.append((END, END + 5, 'end', '', '')); press(END - .02, 'PLAY'); TOTAL = END + 5
json.dump(dict(seconds=TOTAL, events=ev), open(f'{B}/film.json', 'w'))
subprocess.run(['node', 'tools/film.mjs', WASM, f'{B}/film.json', B], check=True)
W, H = 1920, 1080; ORA, INK, PAP, NIG, DIM = (1, .239, 0), (.078, .082, .086), (.933,) * 3, (.043, .047, .051), (.36, .385, .405)
def face(c, n, s, col): c.select_font_face(n); c.set_font_size(s); c.set_source_rgb(*col)
def surf(paint):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H); c = cairo.Context(s); paint(c); s.flush(); return np.frombuffer(s.get_data(), np.uint8).reshape(H, W, 4)[:, :, :3].copy()
def hazard(c, x, y, w, h, a, b, off=0):
    c.save(); c.rectangle(x, y, w, h); c.clip(); c.set_source_rgb(*b); c.paint(); c.set_source_rgb(*a); q = min(h, 30); k = -2 * h
    while k < w + h: c.move_to(x + k, y + h); c.line_to(x + k + h, y); c.line_to(x + k + h + q, y); c.line_to(x + k + q, y + h); c.fill(); k += 2 * q
    c.restore()
def cut(c, x, y, w, h, q, col): c.set_source_rgb(*col); c.move_to(x, y); c.line_to(x + w, y); c.line_to(x + w, y + h - q); c.line_to(x + w - q, y + h); c.line_to(x, y + h); c.close_path(); c.fill()
def p_stage(head, line):   # the caption bar covers the stage's own button strip (y 972..1080)
    def f(c):
        c.set_source_rgb(*NIG); c.rectangle(0, 972, W, 108); c.fill(); hazard(c, 0, 972, 96, 108, ORA, NIG); face(c, 'ArchBlack', 62, (1, 1, 1)); c.move_to(128, 1048); c.show_text(head); x = 128 + c.text_extents(head)[4]; face(c, 'ArchText', 30, (.75, .77, .78)); c.move_to(x + 36, 1046); c.show_text(line)
    return surf(f)
def p_screen(head, line):
    def f(c):
        c.set_source_rgb(*PAP); c.paint(); c.set_source_rgb(*NIG); c.rectangle(0, 0, W, 20); c.fill(); hazard(c, 0, 0, W, 20, ORA, NIG)
        face(c, 'ArchBlack', 92, INK); y = 250; words, row = head.split(), ''
        rows = []
        for w in words:
            if c.text_extents(row + ' ' + w)[4] > 440: rows.append(row); row = w
            else: row = (row + ' ' + w).strip()
        rows.append(row)
        for r in rows: c.move_to(64, y); c.show_text(r); y += 88
        y += 6; face(c, 'ArchText', 31, DIM); row = ''
        for w in line.split() + ['\0']:
            if w == '\0' or c.text_extents(row + ' ' + w)[4] > 420: c.move_to(64, y); c.show_text(row); y += 43; row = w
            else: row = (row + ' ' + w).strip()
        cut(c, 520, 96, 1344, 912, 44, NIG)
        face(c, 'ArchBlack', 30, INK); c.move_to(64, 1010); c.show_text('DFD ACID ENGINE 2')
    return surf(f)
def p_end(c):
    c.set_source_rgb(*NIG); c.paint(); hazard(c, 0, 0, W, 54, ORA, NIG); hazard(c, 0, H - 54, W, 54, ORA, NIG)
    face(c, 'ArchBlack', 210, (1, 1, 1)); c.move_to(140, 420); c.show_text('ACID ENGINE'); x = 140 + c.text_extents('ACID ENGINE ')[4]; c.set_source_rgb(*ORA); c.move_to(x, 420); c.show_text('2')
    for i, l in enumerate('DFD'): cut(c, 146 + i * 96, 130, 88, 96, 26 if i == 2 else 0, ORA); face(c, 'ArchBlack', 70, (1, 1, 1)); e = c.text_extents(l); c.move_to(146 + i * 96 + 44 - e[4] / 2, 203); c.show_text(l)
    face(c, 'ArchBold', 46, (1, 1, 1)); c.move_to(146, 540); c.show_text('A native Vibe for VIBE FM. Free and open source.')
    face(c, 'ArchText', 38, (.75, .77, .78))
    for i, l in enumerate(('github.com/drophlex/DFD-ACID-ENGINE-2-VIBE', 'Dark Funk Durcal design. Built at Polaris Sound Lab, Mérida, Yucatán, México.', 'Instagram @polaris.sound.lab   YouTube PolarisSoundLab')): c.move_to(146, 650 + i * 62); c.show_text(l)
P = [None if s[2] == 'stage' and not s[3] else p_stage(s[3], s[4]) if s[2] == 'stage' else surf(p_end) if s[2] == 'end' else p_screen(s[3], s[4]) for s in SC]
a, b = cv2.VideoCapture(f'{B}/screen.mkv'), cv2.VideoCapture(f'{B}/stage.mkv')
norm = 'loudnorm=I=-14:TP=-1:LRA=11'
out = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'bgr24', '-s', f'{W}x{H}', '-r', '30', '-i', '-', '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', f'{B}/audio.f32', '-af', f'{norm},afade=t=out:st={TOTAL-1.5}:d=1.5,aresample=48000', '-c:v', 'libx264', '-preset', 'medium', '-crf', '20', '-maxrate', '6M', '-bufsize', '12M', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', '-shortest', 'docs/video/DFD-ACID-ENGINE-2-VIBE.mp4'], stdin=subprocess.PIPE)
k = 0
for f in range(int(TOTAL * 30)):
    t = f / 30; oa, fa = a.read(); ob, fb = b.read()
    if not oa or not ob: break
    while k + 1 < len(SC) and t >= SC[k + 1][0]: k += 1
    s = SC[k]; q = t - s[0]
    if s[2] == 'stage':
        im = cv2.resize(fb[:, :, :3], (W, H), interpolation=cv2.INTER_CUBIC)
        if P[k] is not None: u = min(1, q / .35); u = 1 - (1 - u) ** 3; n = int(108 * u); im[H - n:H] = P[k][972:972 + n] if n else im[H:H]
    elif s[2] == 'screen': im = P[k].copy(); im[112:112 + 880, 532:532 + 1320] = cv2.resize(fa[:, :, :3], (1320, 880), interpolation=cv2.INTER_CUBIC)
    else: im = P[k]
    out.stdin.write(im.tobytes())
out.stdin.close(); out.wait(); print('film', round(TOTAL, 1), 's')
