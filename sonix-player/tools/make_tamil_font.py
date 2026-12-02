import sys
from fontTools.ttLib import TTFont
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.recordingPen import DecomposingRecordingPen
import uharfbuzz as hb

SRC, DST = sys.argv[1], sys.argv[2]
BASE = 0xE000
CONS = [0x0B95,0x0B99,0x0B9A,0x0B9C,0x0B9E,0x0B9F,0x0BA3,0x0BA4,0x0BA8,0x0BA9,
        0x0BAA,0x0BAE,0x0BAF,0x0BB0,0x0BB1,0x0BB2,0x0BB3,0x0BB4,0x0BB5,0x0BB7,
        0x0BB8,0x0BB9]
SIGNS = {1:0x0BBE,2:0x0BBF,3:0x0BC0,4:0x0BC1,5:0x0BC2,6:0x0BC6,
         7:0x0BC7,8:0x0BC8,9:0x0BCA,10:0x0BCB,11:0x0BCC,12:0x0BCD}

bases = [(c - 0x0B95, chr(c)) for c in CONS]
bases.append((37, "\u0B95\u0BCD\u0BB7"))
items = []
for idx, txt in bases:
    for s, sc in SIGNS.items():
        items.append((idx, s, txt + chr(sc)))
items.append((37, 0, "\u0B95\u0BCD\u0BB7"))
items.append((38, 0, "\u0BB8\u0BCD\u0BB0\u0BC0"))

font = TTFont(SRC)
order = font.getGlyphOrder()
cmap = font.getBestCmap()
glyf = font['glyf']
hmtx = font['hmtx']
gs = font.getGlyphSet()
hbfont = hb.Font(hb.Face(hb.Blob.from_file_path(SRC)))
made = 0
for idx, s, text in items:
    if any(ord(ch) not in cmap for ch in text):
        continue
    buf = hb.Buffer()
    buf.add_str(text)
    buf.guess_segment_properties()
    hb.shape(hbfont, buf, {})
    pen = TTGlyphPen(gs)
    x = 0
    for info, p in zip(buf.glyph_infos, buf.glyph_positions):
        rec = DecomposingRecordingPen(gs)
        gs[order[info.codepoint]].draw(rec)
        rec.replay(TransformPen(pen, (1, 0, 0, 1, x + p.x_offset, p.y_offset)))
        x += p.x_advance
    g = pen.glyph()
    name = "tml_%d_%d" % (idx, s)
    if name not in order:
        order.append(name)
    glyf[name] = g
    g.recalcBounds(glyf)
    hmtx[name] = (x, getattr(g, "xMin", 0))
    code = BASE + idx * 16 + s
    for t in font['cmap'].tables:
        if t.isUnicode():
            t.cmap[code] = name
    made += 1
font.save(DST)
print("made", made, "syllable glyphs ->", DST)
