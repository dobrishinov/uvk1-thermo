"""Annotated screen pictures: the radio's screen in the middle, labels left and right with lines to
the place they explain.  annotate(lcd, notes, out, title) - notes: (x, y, text, side) in LCD pixels."""
import textwrap
from PIL import Image, ImageDraw, ImageFont

FG = (42, 33, 63); BG = (229, 224, 236); BEZ = (28, 31, 34)
INK = (30, 30, 30); LINE = (200, 60, 40); BOX = (255, 248, 240); BOXEDGE = (200, 60, 40)
S = 5; PAD = 10; FRAME = 14
F = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 17)
FB = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 21)


def screen(lcd):
    W = 128 * S + 2 * PAD; H = 64 * S + 2 * PAD
    im = Image.new('RGB', (W + 2 * FRAME, H + 2 * FRAME), BEZ)
    glass = Image.new('RGB', (W, H), BG); px = glass.load()
    for p in range(8):
        for x in range(128):
            b = lcd[p * 128 + x]
            for bit in range(8):
                if b >> bit & 1:
                    for yy in range(S):
                        for xx in range(S):
                            px[PAD + x * S + xx, PAD + (p * 8 + bit) * S + yy] = FG
    m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, W - 1, H - 1), radius=8, fill=255)
    im.paste(glass, (FRAME, FRAME), m)
    return im


def annotate(lcd, notes, out, title=''):
    scr = screen(lcd); sw, sh = scr.size
    side_w = 380; top = 60 if title else 20
    left = [n for n in notes if n[3] == 'L']; right = [n for n in notes if n[3] == 'R']
    def boxes(ns):
        bs = []
        for x, y, t, _ in ns:
            lines = []
            for para in t.split('\n'):
                lines += textwrap.wrap(para, 36) or ['']
            h = 10 + 22 * len(lines)
            bs.append((x, y, lines, h))
        return bs
    lb, rb = boxes(left), boxes(right)
    need = max(sum(b[3] + 12 for b in lb), sum(b[3] + 12 for b in rb), sh)
    W = side_w * 2 + sw + 130; H = top + need + 30
    im = Image.new('RGB', (W, H), 'white'); d = ImageDraw.Draw(im)
    if title: d.text((20, 16), title, fill=INK, font=FB)
    sx = side_w + 40; sy = top + (need - sh) // 2
    im.paste(scr, (sx, sy))
    def place(bs, x0, anchor_right):
        # stack the boxes in the order of their targets' y, near their targets
        order = sorted(range(len(bs)), key=lambda i: bs[i][1])
        total = sum(bs[i][3] + 12 for i in order)
        y = max(top, sy + (sh - total) // 2)
        for i in order:
            px_, py_, lines, h = bs[i]
            bx0, by0, bx1, by1 = x0, y, x0 + side_w - 20, y + h
            d.rounded_rectangle((bx0, by0, bx1, by1), radius=6, fill=BOX, outline=BOXEDGE, width=2)
            for k, ln in enumerate(lines):
                d.text((bx0 + 10, by0 + 6 + 22 * k), ln, fill=INK, font=F)
            tx = sx + FRAME + PAD + px_ * S + S // 2; ty = sy + FRAME + PAD + py_ * S + S // 2
            ax = bx1 if anchor_right else bx0; ay = (by0 + by1) // 2
            d.line((ax, ay, tx, ty), fill=LINE, width=2)
            d.ellipse((tx - 5, ty - 5, tx + 5, ty + 5), outline=LINE, width=3)
            y = by1 + 12
    place(lb, 20, True)
    place(rb, sx + sw + 40, False)
    im.save(out)
