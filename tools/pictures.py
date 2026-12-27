#!/usr/bin/env python3
"""pictures.py – icon.png, the hub's card and the README's pictures, all from what the Vibe draws (tools/still.mjs, wasmtest)."""
import subprocess, os, glob, cairocffi as cairo, numpy as np
from PIL import Image
os.makedirs('build/st', exist_ok=True); W = 'build/dfd-acid-engine-2.wasm'
subprocess.run(['node', 'tools/still.mjs', W, 'build/st', '2.1', '4.02'], check=True)
g = lambda f, w, h: Image.frombytes('RGB', (w, h), open(f, 'rb').read())
st = g('build/st/s_4.02.rgb', 960, 540); st.save('docs/images/stage.png'); g('build/st/d_4.02.rgb', 480, 320).save('docs/images/screen.png')
for f in glob.glob('build/run/*.png'): Image.open(f).save('docs/images/screen-' + os.path.basename(f))
def paint(w, h, f):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h); c = cairo.Context(s); f(c); s.flush(); a = np.frombuffer(s.get_data(), np.uint8).reshape(h, w, 4); return Image.fromarray(a[:, :, 2::-1].copy())
def img(c, im, x, y, w, h):
    im = im.resize((w, h), Image.LANCZOS).convert('RGBA'); a = bytearray(np.array(im)[:, :, [2, 1, 0, 3]].tobytes()); s = cairo.ImageSurface.create_for_data(a, cairo.FORMAT_ARGB32, w, h); c.set_source_surface(s, x, y); c.paint()
def hz(c, x, y, w, h, q):
    c.save(); c.rectangle(x, y, w, h); c.clip(); c.set_source_rgb(1, .239, 0); k = -2 * h
    while k < w + h: c.move_to(x + k, y + h); c.line_to(x + k + h, y); c.line_to(x + k + h + q, y); c.line_to(x + k + q, y + h); c.fill(); k += 2 * q
    c.restore()
def logo(c, x, y, u):
    for i, l in enumerate('DFD'):
        q = .28 * u if i == 2 else 0; X = x + i * u * 1.08; c.set_source_rgb(1, .239, 0); c.move_to(X, y); c.line_to(X + u, y); c.line_to(X + u, y + u * 1.05 - q); c.line_to(X + u - q, y + u * 1.05); c.line_to(X, y + u * 1.05); c.fill(); c.select_font_face('ArchBlack'); c.set_font_size(u * .8); c.set_source_rgb(1, 1, 1); c.move_to(X + u / 2 - c.text_extents(l)[4] / 2, y + u * .80); c.show_text(l)
    c.set_font_size(u * 2); c.set_source_rgb(1, 1, 1); c.move_to(x - u * .06, y + u * 2.75); c.show_text('Acid'); c.move_to(x - u * .06, y + u * 4.4); c.show_text('Engine'); n = c.text_extents('Engine ')[4]; c.set_font_size(u * 3.9); c.set_source_rgb(1, .239, 0); c.move_to(x + n * .97, y + u * 4.4); c.show_text('2')
planet = st.crop((444, 0, 844, 236))
def icon(c): c.set_source_rgb(.027, .031, .035); c.paint(); img(c, planet, 230, 0, 916, 540); g_ = cairo.LinearGradient(228, 0, 400, 0); g_.add_color_stop_rgba(0, .027, .031, .035, 1); g_.add_color_stop_rgba(1, .027, .031, .035, 0); c.set_source(g_); c.rectangle(0, 0, 402, 540); c.fill(); logo(c, 48, 60, 74); hz(c, 0, 508, 960, 32, 22)
paint(960, 540, icon).save('dfd-acid-engine-2/icon.png')
def card(c): c.set_source_rgb(.027, .031, .035); c.paint(); img(c, st.crop((452, 0, 828, 236)), 0, 0, 1024, 643); g_ = cairo.LinearGradient(0, 470, 0, 645); g_.add_color_stop_rgba(0, .027, .031, .035, 0); g_.add_color_stop_rgba(1, .027, .031, .035, 1); c.set_source(g_); c.rectangle(0, 470, 1024, 200); c.fill(); logo(c, 60, 500, 96); hz(c, 0, 976, 1024, 48, 32)
paint(1024, 1024, card).convert('RGB').quantize(200).save('docs/images/fmhub-card.png')
print(os.path.getsize('docs/images/fmhub-card.png') // 1024, 'KB card')
