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
bar = 60 / 128 * 4; T0 = 2.6; at = lambda b: T0 + b * bar
# (start, end, view, headline, line)
SC = []
def scene(b0, b1, view, head, line=''): SC.append((0 if b0 == 0 else at(b0), at(b1), view, head, line))
press(T0, 'PLAY')
scene(0, 5, 'stage', '', '')
scene(5, 9, 'stage', 'Every note hits the planet', 'Accents are big rocks. Higher notes land higher.'); drag(at(5), 420, 160, 660, 110, bar * 1.6); drag(at(7), 660, 110, 470, 140, bar * 1.6)
scene(9, 13, 'stage', 'Two voices, one answer', 'ANSWER: voice B plays where voice A is silent.'); stage(at(9), 0, 400, 515); stage(at(9) + .1, 2, 400, 515); stage(at(11), 0, 400, 515); stage(at(11) + .1, 2, 400, 515)
scene(13, 19, 'stage', 'Ten styles, one tap each', 'Each brings its sounds, its tempo and its groove.')
stage(at(13), 0, 410, 460); stage(at(13) + .1, 2, 410, 460); T1 = at(13); b2 = 60 / 122 * 4; at2 = lambda b: T1 + b * b2
stage(at2(3), 0, 505, 460); stage(at2(3) + .1, 2, 505, 460); T2 = at2(3); b3 = 60 / 127 * 4; at3 = lambda b: T2 + b * b3
SC[-1] = (at(13), at3(3), 'stage', SC[-1][3], SC[-1][4])
def s3(b0, b1, view, head, line=''): SC.append((at3(b0), at3(b1), view, head, line))
s3(3, 9, 'screen', 'The sequencer, no pads needed', 'K6. A picks the step, B its note, DATA pressed switches it.')
press(at3(3) - .02, 'K6'); turn(at3(3) + .4, 4, 4, .12); turn(at3(4) - .2, 5, 5, .12); turn(at3(5), 4, 2, .14); press(at3(5) + .6, 'DATA'); turn(at3(5) + 1, 5, -4, .1); press(at3(6) + .3, 'F1'); turn(at3(7), 3, 2, .3); press(at3(8), 'F2')
s3(9, 13, 'screen', 'Sound under your hands', 'SHIFT + A and B: cutoff and resonance, on every page.')
press(at3(9) - .02, 'K2'); ev.append([at3(9) + .2, 3, F['SHIFT'], 1, 0]); turn(at3(9) + .4, 4, 26, .06); turn(at3(10) + .6, 5, 20, .05); turn(at3(11) + .4, 4, -18, .06); ev.append([at3(12) + .4, 3, F['SHIFT'], 0, 0]); turn(at3(12) + .5, 5, 1)
s3(13, 16, 'screen', 'Hold DUB', 'The voice falls into the echo for as long as you hold.')
press(at3(13) - .02, 'K5'); turn(at3(13) + .1, 5, 0); press(at3(13) + .7, 'F2', .9); press(at3(14) + .9, 'F3', 1.0)
s3(16, 20, 'screen', 'Eight patterns, one song', 'K6 again. DATA picks the pattern, ADD puts it in the row.')
press(at3(16) - .5, 'K6'); press(at3(16) - .3, 'K6')
for i, d in enumerate((0, 2, 0, 1)): t = at3(16) + .3 + i * .8; turn(t, 6, d); press(t + .35, 'F1')
s3(20, 26, 'stage', 'Your track joins in', 'IN 1 ducks both voices or plays through the filter. MIDI, CV and gate go out.')
press(at3(20) - .1, 'RETURN'); stage(at3(20) + .1, 0, 230, 460); stage(at3(20) + .2, 2, 230, 460); drag(at3(21), 440, 180, 620, 90, bar * 2); drag(at3(24), 620, 90, 520, 120, bar)
END = at3(26); SC.append((END, END + 5.5, 'end', '', '')); press(END - .02, 'PLAY'); TOTAL = END + 5.5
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
out = subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'bgr24', '-s', f'{W}x{H}', '-r', '30', '-i', '-', '-f', 'f32le', '-ar', '48000', '-ac', '2', '-i', f'{B}/audio.f32', '-af', f'{norm},afade=t=out:st={TOTAL-1.5}:d=1.5,aresample=48000', '-c:v', 'libx264', '-preset', 'medium', '-crf', '21', '-maxrate', '6M', '-bufsize', '12M', '-pix_fmt', 'yuv420p', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', '-shortest', 'docs/video/DFD-ACID-ENGINE-2-VIBE.mp4'], stdin=subprocess.PIPE)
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
