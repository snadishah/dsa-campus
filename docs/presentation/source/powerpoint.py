# python3 powerpoint.py <measure.json> <source dir> <clips dir> <fonts dir> <out.pptx>   builds the PowerPoint file. Needs python-pptx, fonttools, brotli, pillow and ffmpeg.
import io, json, re, struct, subprocess, sys, uuid
from pathlib import Path
from fontTools.ttLib import TTFont
from lxml import etree
from PIL import Image
from pptx import Presentation
from pptx.enum.shapes import MSO_CONNECTOR, MSO_SHAPE
from pptx.opc.constants import RELATIONSHIP_TYPE as RT
from pptx.opc.package import Part
from pptx.opc.packuri import PackURI
from pptx.oxml import parse_xml
from pptx.oxml.ns import nsdecls, qn
from pptx.util import Emu

MEASURE, SRC, MEDIA, FONTS, OUT = (Path(a) for a in sys.argv[1:6])
PX, LINE = 6350, 1.2                       # 1 px of the slide in EMU; height of a line in PowerPoint, in letter sizes (measured: the browser's is 1.3)
NS = nsdecls('a', 'p', 'r')
deck = json.loads(MEASURE.read_text()); notes = json.loads((SRC / 'notes.json').read_text()); meta = json.loads((SRC / 'project/deck.json').read_text())
media = json.loads((SRC / 'media.json').read_text())
CLIP = {v: k[:-4] for k, v in media.items() if k.endswith('.mp4')}               # blob id of a clip -> its name
IMG = {v: k for k, v in media.items() if not k.endswith('.mp4')}                 # blob id of a picture -> its file

# ---------- colours: those of the theme by name, so that the deck can be restyled in one place
THEME = dict(dk1='12233A', lt1='E9EEF3', dk2='0A3D7C', lt2='E8EEF7', accent1='11559F', accent2='FFC93C', accent3='FF9D45', accent4='1D7D4C', accent5='C0392B', accent6='6040A8', hlink='11559F', folHlink='4D5D72')
NAME = {v: {'dk1': 'tx1', 'lt1': 'bg1', 'dk2': 'tx2', 'lt2': 'bg2'}.get(k, k) for k, v in reversed(THEME.items()) if k not in ('hlink', 'folHlink')}
NIGHT, NAVY = '0B1A30', '0A3D7C'
def hexa(c):
    if c.startswith('#'): h = c[1:].upper(); return h if len(h) == 6 else ''.join(x * 2 for x in h)
    return '%02X%02X%02X' % tuple(int(float(v)) for v in re.findall(r'[\d.]+', c)[:3])
def col(c): h = hexa(c); return f'<a:schemeClr val="{NAME[h]}"/>' if h in NAME else f'<a:srgbClr val="{h}"/>'
def fill(c): return f'<a:solidFill>{col(c)}</a:solidFill>' if c else '<a:noFill/>'
def line(c, w): return f'<a:ln w="{round(w * PX)}">{fill(c)}</a:ln>' if c else '<a:ln><a:noFill/></a:ln>'
def E(v): return Emu(round(v * PX))
def esc(s): return s.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;').replace('"', '&quot;')
MONO = 'Atkinson Hyperlegible Mono'

# ---------- text
def body(i, top=0, wrap=None, align=None):
    size, mono = round(i['fs'] * 50), f'<a:latin typeface="{MONO}"/><a:cs typeface="{MONO}"/>' if i['mono'] else ''
    spc = f' spc="{round(i["ls"] * 50)}"' if i['ls'] else ''; algn = align or {'right': 'r', 'center': 'ctr'}.get(i['align'], 'l')
    wrap = wrap if wrap is not None else i['lines'] > sum('br' in r for r in i['runs']) + 1
    rpr = lambda r, t: f'<a:{t} lang="en-GB" sz="{size}" b="{int(r.get("b", 0))}"{spc} dirty="0">{fill(r["c"])}{mono}</a:{t}>'
    runs = ''; last = next(r for r in i['runs'] if 's' in r)
    for r in i['runs']:
        if 'br' in r: runs += f'<a:br>{rpr(last, "rPr")}</a:br>'
        else: runs += f'<a:r>{rpr(r, "rPr")}<a:t>{esc(r["s"])}</a:t></a:r>'; last = r
    pct = round(i['lh'] / (LINE * i['fs']) * 100000)
    return f'<p:txBody {NS}><a:bodyPr wrap="{"square" if wrap else "none"}" lIns="0" tIns="{round(top * PX)}" rIns="0" bIns="0" anchor="t" rtlCol="0"><a:noAutofit/></a:bodyPr><a:lstStyle/><a:p><a:pPr algn="{algn}"><a:lnSpc><a:spcPct val="{pct}"/></a:lnSpc><a:spcBef><a:spcPts val="0"/></a:spcBef></a:pPr>{runs}</a:p></p:txBody>'
def put_text(shape, xml):
    e = shape._element; old = e.find(qn('p:txBody')); new = parse_xml(xml)
    if old is not None: e.replace(old, new)
    else: e.append(new)
def words(i): return ''.join(r.get('s', ' ') for r in i['runs']).strip()
def down(i): return .42 * i['fs'] - .3615 * i['lh']                       # PowerPoint puts the letters a little higher in the line than the browser

def text(to, i):
    x, y, w, h = i['r']; wrap = i['lines'] > sum('br' in r for r in i['runs']) + 1
    if not wrap and i['align'] == 'start': w = min(w, i['ink'] + 8)
    t = to.shapes.add_textbox(E(x), E(y + down(i)), E(w + (6 if wrap else 0)), E(h)); t.name = words(i)[:40]; put_text(t, body(i)); return t

# ---------- shapes
def shape(to, kind, r, f=None, l=None, lw=0, name=None, radius=0):
    x, y, w, h = r
    if l: x, y, w, h = x + lw / 2, y + lw / 2, w - lw, h - lw
    s = to.shapes.add_shape(kind, E(x), E(y), E(w), E(h)); p = s._element.spPr
    if kind == MSO_SHAPE.ROUNDED_RECTANGLE: s.adjustments[0] = min(.5, max(0, radius - (lw / 2 if l else 0)) / min(w, h))
    for old in p.findall(qn('a:solidFill')) + p.findall(qn('a:ln')): p.remove(old)
    for x_ in (fill(f), line(l, lw)): p.append(parse_xml(x_.replace('>', f' {nsdecls("a")}>', 1) if not x_.endswith('/>') or '><' in x_ else x_.replace('/>', f' {nsdecls("a")}/>', 1)))
    st = s._element.find(qn('p:style')); s._element.remove(st) if st is not None else None
    if name: s.name = name
    return s
def box(to, i, name=None):
    a, b = i['radius']
    if a == b: return shape(to, MSO_SHAPE.ROUNDED_RECTANGLE if a else MSO_SHAPE.RECTANGLE, i['r'], i['fill'], i['line'], i['lw'], name, a)
    s = shape(to, MSO_SHAPE.RECTANGLE, i['r'], i['fill'], name=name); w, h, q = round(i['r'][2] * PX), round(i['r'][3] * PX), round(a * PX)   # only the left corners are round
    g = parse_xml(f'<a:custGeom {nsdecls("a")}><a:avLst/><a:gdLst/><a:ahLst/><a:cxnLst/><a:rect l="0" t="0" r="r" b="b"/><a:pathLst><a:path w="{w}" h="{h}"><a:moveTo><a:pt x="{q}" y="0"/></a:moveTo><a:lnTo><a:pt x="{w}" y="0"/></a:lnTo><a:lnTo><a:pt x="{w}" y="{h}"/></a:lnTo><a:lnTo><a:pt x="{q}" y="{h}"/></a:lnTo><a:arcTo wR="{q}" hR="{q}" stAng="5400000" swAng="5400000"/><a:lnTo><a:pt x="0" y="{q}"/></a:lnTo><a:arcTo wR="{q}" hR="{q}" stAng="10800000" swAng="5400000"/><a:close/></a:path></a:pathLst></a:custGeom>')
    old = s._element.spPr.find(qn('a:prstGeom')); s._element.spPr.replace(old, g); return s
def alt(s, t): s._element.xpath('.//p:cNvPr')[0].set('descr', t); return s
def rounded(pic, radius, r):                                             # a picture or a clip with round corners
    g = pic._element.spPr.find(qn('a:prstGeom')); g.set('prst', 'roundRect'); av = g.find(qn('a:avLst'))
    if av is None: av = parse_xml(f'<a:avLst {nsdecls("a")}/>'); g.append(av)
    av.append(parse_xml(f'<a:gd {nsdecls("a")} name="adj" fmla="val {round(radius / min(r[2:]) * 100000)}"/>'))
def stroke(to, r, pts, c, w, name):
    s = shape(to, MSO_SHAPE.RECTANGLE, r, None, None, 0, name); W, H = round(r[2] * PX), round(r[3] * PX); P = [f'<a:pt x="{round(x * W)}" y="{round(y * H)}"/>' for x, y in pts]
    s._element.spPr.replace(s._element.spPr.find(qn('a:prstGeom')), parse_xml(f'<a:custGeom {nsdecls("a")}><a:avLst/><a:gdLst/><a:ahLst/><a:cxnLst/><a:rect l="0" t="0" r="r" b="b"/><a:pathLst><a:path w="{W}" h="{H}" fill="none"><a:moveTo>{P[0]}</a:moveTo>{"".join(f"<a:lnTo>{p}</a:lnTo>" for p in P[1:])}</a:path></a:pathLst></a:custGeom>'))
    s._element.spPr.replace(s._element.spPr.find(qn('a:ln')), parse_xml(f'<a:ln {nsdecls("a")} w="{round(w * PX)}" cap="rnd">{fill(c)}<a:round/></a:ln>')); return s

def svg(to, i):
    x0, y0, W, H = i['r']; parts = i['parts']; n = i['label']; sx, sy = W / i['box'][2], H / i['box'][3]
    if n.startswith('QR'):
        rows = (SRC / 'qr.txt').read_text().split(); im = Image.new('RGB', (len(rows[0]), len(rows)), '#fbfcfd')
        for y, row in enumerate(rows):
            for x, c in enumerate(row): c == '#' and im.putpixel((x, y), (10, 61, 124))
        b = io.BytesIO(); im.resize((im.width * 24, im.height * 24), Image.NEAREST).save(b, 'PNG'); b.seek(0)
        s = to.shapes.add_picture(b, *(E(v) for v in i['r'])); s.name = 'QR code'; return alt(s, n)
    if n.startswith('Arrow'):                                          # the font has no arrow, so it is a shape
        s = shape(to, MSO_SHAPE.RIGHT_ARROW, [x0, y0 + 2 * sy, W, 40 * sy], parts[0]['fill'], name='Arrow'); s.adjustments[0], s.adjustments[1] = .4, .5; return alt(s, n)   # the path M0 14h20V2l20 20-20 20V30H0z
    g = to.shapes.add_group_shape(); g.name = n[:60]; alt(g, n)
    for p in parts:
        v = {k: float(p[k]) for k in ('cx', 'cy', 'r', 'x', 'y', 'width', 'height', 'rx') if k in p}; f = None if p.get('fill', 'none') == 'none' else p['fill']; l, w = p.get('stroke'), float(p.get('stroke-width', 0))
        if p['n'] == 'circle': shape(g, MSO_SHAPE.OVAL, [x0 + (v['cx'] - v['r']) * sx, y0 + (v['cy'] - v['r']) * sy, 2 * v['r'] * sx, 2 * v['r'] * sy], f, l, w, 'Dot')
        elif p['n'] == 'rect': shape(g, MSO_SHAPE.ROUNDED_RECTANGLE, [x0 + v['x'] * sx, y0 + v['y'] * sy, v['width'] * sx, v['height'] * sy], f, l, w, 'Bar', v.get('rx', 0) * sx)
    return g

# ---------- clips: they start by themselves, without sound. The title clip fills the slide behind everything, the others sit in their frame
def movie(slide, i):
    n = CLIP[i['video']]; r = [0, 0, 1920, 1080] if i['bleed'] else i['r']
    m = slide.shapes.add_movie(str(MEDIA / f'{n}.mp4'), *(E(v) for v in r), poster_frame_image=str(MEDIA / f'{n}.jpg'), mime_type='video/mp4'); m.name = f'Clip: {n}'; alt(m, i['alt'])
    for h in m._element.xpath('.//a:hlinkClick'): h.getparent().remove(h)
    if i['bleed']: tree = slide.shapes._spTree; tree.remove(m._element); tree.insert(2, m._element)
    elif i['radius']: rounded(m, i['radius'], r)
    ms = float(subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', str(MEDIA / f'{n}.mp4')], capture_output=True, text=True, check=True).stdout) * 1000
    return m.shape_id, round(ms), i['loop']

# ---------- what happens when
class Timing:
    def __init__(s): s.n = 2; s.auto = []; s.clicks = {}; s.media = ''
    def id(s): s.n += 1; return s.n
    def effect(s, sp, dur, delay, preset, sub, filt, node):
        return f'<p:par><p:cTn id="{s.id()}" presetID="{preset}" presetClass="entr" presetSubtype="{sub}" fill="hold" nodeType="{node}"><p:stCondLst><p:cond delay="{round(delay * 1000)}"/></p:stCondLst><p:childTnLst><p:set><p:cBhvr><p:cTn id="{s.id()}" dur="1" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst></p:cTn><p:tgtEl>{sp}</p:tgtEl><p:attrNameLst><p:attrName>style.visibility</p:attrName></p:attrNameLst></p:cBhvr><p:to><p:strVal val="visible"/></p:to></p:set><p:animEffect transition="in" filter="{filt}"><p:cBhvr><p:cTn id="{s.id()}" dur="{round(dur * 1000)}"/><p:tgtEl>{sp}</p:tgtEl></p:cBhvr></p:animEffect></p:childTnLst></p:cTn></p:par>'
    def fade(s, shape, a):
        sp = f'<p:spTgt spid="{shape.shape_id}"/>'
        if 'click' in a: s.clicks[a['click']] = lambda: s.effect(sp, .5, 0, 10, 0, 'fade', 'clickEffect')
        else: s.auto.append((a['delay'], lambda node: s.effect(sp, a['dur'], a['delay'], 10, 0, 'fade', node)))
    def clip(s, sp, ms, loop):
        s.auto.append((-1, lambda node: f'<p:par><p:cTn id="{s.id()}" presetID="1" presetClass="mediacall" presetSubtype="0" fill="hold" nodeType="{node}"><p:stCondLst><p:cond delay="0"/></p:stCondLst><p:childTnLst><p:cmd type="call" cmd="playFrom(0.0)"><p:cBhvr><p:cTn id="{s.id()}" dur="{ms}" fill="hold"/><p:tgtEl><p:spTgt spid="{sp}"/></p:tgtEl></p:cBhvr></p:cmd></p:childTnLst></p:cTn></p:par>'))
        s.media = lambda: f'<p:video><p:cMediaNode mute="1"><p:cTn id="{s.id()}"{" repeatCount=" + chr(34) + "indefinite" + chr(34) if loop else ""} fill="hold" display="0"><p:stCondLst><p:cond delay="indefinite"/></p:stCondLst></p:cTn><p:tgtEl><p:spTgt spid="{sp}"/></p:tgtEl></p:cMediaNode></p:video>'
    def step(s, inner, auto):
        a, b = s.id(), s.id(); start = '<p:cond delay="indefinite"/>' + ('<p:cond evt="onBegin" delay="0"><p:tn val="2"/></p:cond>' if auto else '')
        return f'<p:par><p:cTn id="{a}" fill="hold"><p:stCondLst>{start}</p:stCondLst><p:childTnLst><p:par><p:cTn id="{b}" fill="hold"><p:stCondLst><p:cond delay="0"/></p:stCondLst><p:childTnLst>{inner()}</p:childTnLst></p:cTn></p:par></p:childTnLst></p:cTn></p:par>'
    def xml(s):
        steps = ''
        if s.auto: steps += s.step(lambda: ''.join(f('afterEffect' if k == 0 else 'withEffect') for k, (_, f) in enumerate(sorted(s.auto, key=lambda v: v[0]))), True)
        for k in sorted(s.clicks): steps += s.step(s.clicks[k], False)
        if not steps: return None
        return f'<p:timing {NS}><p:tnLst><p:par><p:cTn id="1" dur="indefinite" restart="never" nodeType="tmRoot"><p:childTnLst><p:seq concurrent="1" nextAc="seek"><p:cTn id="2" dur="indefinite" nodeType="mainSeq"><p:childTnLst>{steps}</p:childTnLst></p:cTn><p:prevCondLst><p:cond evt="onPrev" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:prevCondLst><p:nextCondLst><p:cond evt="onNext" delay="0"><p:tgtEl><p:sldTgt/></p:tgtEl></p:cond></p:nextCondLst></p:seq>{s.media() if s.media else ""}</p:childTnLst></p:cTn></p:par></p:tnLst></p:timing>'

# ---------- theme, master and the four layouts
prs = Presentation(); prs.slide_width, prs.slide_height = Emu(12192000), Emu(6858000); master = prs.slide_master
for p in master.part.rels.values():
    if p.reltype == RT.THEME:
        x = p.target_part.blob.decode('utf8')
        for k, v in THEME.items(): x = re.sub(rf'<a:{k}>.*?</a:{k}>', f'<a:{k}><a:srgbClr val="{v}"/></a:{k}>', x, flags=re.S)
        x = re.sub(r'(<a:(?:major|minor)Font>\s*)<a:latin[^>]*/>', r'\1<a:latin typeface="Atkinson Hyperlegible Next"/>', x); x = re.sub(r'(<a:theme [^>]*?name=")[^"]*', r'\1DSA Campus', x, count=1); x = re.sub(r'(<a:(?:clr|font)Scheme name=")[^"]*', r'\1DSA Campus', x); p.target_part._blob = x.encode('utf8')
HOLD = '<p:nvGrpSpPr><p:cNvPr id="1" name=""/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr><a:xfrm><a:off x="0" y="0"/><a:ext cx="0" cy="0"/><a:chOff x="0" y="0"/><a:chExt cx="0" cy="0"/></a:xfrm></p:grpSpPr>'
def ph(n, name, kind, r, style='', prompt='Click to write the title', bp=''):
    x, y, w, h = (round(v * PX) for v in r); return f'<p:sp><p:nvSpPr><p:cNvPr id="{n}" name="{name}"/><p:cNvSpPr><a:spLocks noGrp="1"/></p:cNvSpPr><p:nvPr><p:ph type="{kind}"/></p:nvPr></p:nvSpPr><p:spPr><a:xfrm><a:off x="{x}" y="{y}"/><a:ext cx="{w}" cy="{h}"/></a:xfrm></p:spPr><p:txBody><a:bodyPr lIns="0" tIns="0" rIns="0" bIns="0" anchor="t"{bp}><a:normAutofit/></a:bodyPr><a:lstStyle>{style}</a:lstStyle><a:p><a:r><a:rPr lang="en-GB"/><a:t>{prompt}</a:t></a:r></a:p></p:txBody></p:sp>'
def csld(name, bg, shapes): return parse_xml(f'<p:cSld {NS} name="{name}"><p:bg><p:bgPr>{fill(bg)}<a:effectLst/></p:bgPr></p:bg><p:spTree>{HOLD}{shapes}</p:spTree></p:cSld>')
def swap(el, new): el.replace(el.find(qn('p:cSld')), new)
m = csld('', '#E9EEF3', ph(2, 'Title', 'title', [128, 128, 1664, 132]) + ph(3, 'Text', 'body', [128, 300, 1664, 600], prompt='Click to write')); del m.attrib['name']; swap(master._element, m)
hf = master._element.find(qn('p:hf')); master._element.remove(hf) if hf is not None else None
ts = master._element.find(qn('p:txStyles')); t = ts.find(qn('p:titleStyle')); [t.remove(e) for e in list(t)]
t.append(parse_xml(f'<a:lvl1pPr {nsdecls("a")} algn="l" defTabSz="914400" rtl="0" eaLnBrk="1" latinLnBrk="0" hangingPunct="1"><a:lnSpc><a:spcPct val="91700"/></a:lnSpc><a:spcBef><a:spcPct val="0"/></a:spcBef><a:buNone/><a:defRPr sz="3000" b="1" kern="1200" spc="-25"><a:solidFill><a:schemeClr val="tx1"/></a:solidFill><a:latin typeface="+mj-lt"/><a:ea typeface="+mj-ea"/><a:cs typeface="+mj-cs"/></a:defRPr></a:lvl1pPr>'))
for k, e in enumerate(ts.find(qn('p:bodyStyle'))):
    d = e.find(qn('a:defRPr')); d.set('sz', str([2000, 1800, 1600, 1600, 1600, 1600, 1600, 1600, 1600][k])) if d is not None else None
LIGHT = '<a:lvl1pPr><a:defRPr><a:solidFill><a:schemeClr val="bg2"/></a:solidFill></a:defRPr></a:lvl1pPr>'
keep = [prs.slide_layouts[k] for k in (0, 5, 6, 3)]; [prs.slide_layouts.remove(l) for l in list(prs.slide_layouts) if l not in keep]
LAY = dict(cover=('Cover: the title over the clip', '#E9EEF3', [160, 536, 732, 120], '<a:lvl1pPr><a:defRPr sz="2600" spc="0"/></a:lvl1pPr>'), day=('Day: one sentence and one picture', '#E9EEF3', [128, 128, 1664, 132], ''), night=('Night: the question and the answer', '#' + NIGHT, [128, 128, 1664, 132], LIGHT), board=('Navy board: the end', '#' + NAVY, [128, 299, 1040, 126], LIGHT.replace('<a:defRPr>', '<a:defRPr sz="6000">')))
layouts = {}
for l, (k, (name, bg, r, style)) in zip(keep, LAY.items()):
    swap(l._element, csld(name, bg, ph(2, 'Title', 'title', r, style))); l._element.set('type', 'titleOnly'); layouts[k] = l; l._element.set('preserve', '1')

# ---------- the slides
NAMES = {'cover': 'Title card', 'cell': 'Cell', 'frame': 'Frame', 'step': 'Step', 'code': 'Code', 'band': 'Row', 'band-name': 'Structure', 'rail': 'Rail', 'quote': 'Quote', 'box': 'Cell', 'chip': 'Level', 'card': 'Console', 'r-bar': 'Bar', 'edge': 'Frame of the board', 'qr': 'QR card'}
for s in deck:
    kind = 'cover' if s['id'] == 'title' else s['cls'].split()[0]; slide = prs.slides.add_slide(layouts[kind]); title = slide.shapes.title; T = Timing(); groups = {}; items = s['items']; k = 0
    while k < len(items):
        i = items[k]; k += 1; to = slide
        if i['k'] is not None:
            if i['k'] not in groups: groups[i['k']] = slide.shapes.add_group_shape(); T.fade(groups[i['k']], s['anims'][i['k']])
            to = groups[i['k']]
        t, cls = i['t'], i.get('cls', '')
        if t == 'clip': T.clip(*movie(slide, i))
        elif t == 'img':
            p = to.shapes.add_picture(str(MEDIA / IMG[i['src']]), *(E(v) for v in i['r'])); alt(p, i['alt']); p.name = IMG[i['src']].split('.')[0]
            if i['radius']: rounded(p, i['radius'], i['r'])
        elif t == 'svg': svg(to, i)
        elif t == 'check':
            x, y, w, h = i['r']; g = to.shapes.add_group_shape(); g.name = 'Tick'; shape(g, MSO_SHAPE.OVAL, [x + 3, y + 3, w - 6, h - 6], None, i['color'], 4, 'Ring'); stroke(g, [x + 14, y + 16, 16, 12], [(0, .5), (.36, 1), (1, 0)], i['color'], 4, 'Tick')
        elif t == 'oval': shape(to, MSO_SHAPE.OVAL, i['r'], i['fill'], i['line'], i['lw'], 'Stop')
        elif t == 'box' and cls == 'badge':                    # the sign at the bottom right, f(n): two frames and the number
            inner, txt = items[k], items[k + 1]; k += 2; g = slide.shapes.add_group_shape(); g.name = words(txt); box(g, i, 'Sign'); b = box(g, inner, words(txt)); txt['align'] = 'center'; put_text(b, body(txt, txt['r'][1] - inner['r'][1] - inner['lw'] / 2 + down(txt)))
        elif t == 'box' and cls == 'plate': b = box(to, i, 'Plate'); txt = items[k]; k += 1; txt['align'] = 'center'; put_text(b, body(txt, txt['r'][1] - i['r'][1] + down(txt)))
        elif t == 'box' and i['top']: x, y, w, h = i['r']; c = to.shapes.add_connector(MSO_CONNECTOR.STRAIGHT, E(x), E(y + i['lw'] / 2), E(x + w), E(y + i['lw'] / 2)); c.name = 'Line'; st = c._element.find(qn('p:style')); c._element.remove(st); c._element.spPr.append(parse_xml(line(i['top'], i['lw']).replace('<a:ln ', f'<a:ln {nsdecls("a")} ', 1)))
        elif t == 'box': box(to, i, NAMES.get(cls.split()[0], cls.split()[0].capitalize()))
        elif i['tag'] in ('h1', 'h2'):
            tree = slide.shapes._spTree; e = title._element; tree.remove(e); tree.append(e); x, y, w, h = i['r']; title.left, title.top, title.width, title.height = E(x), E(y + down(i)), E(w if s['id'] != 'title' else w + 12), E(h); title.name = 'Title'; put_text(title, body(i, wrap=s['id'] != 'title'))
        else: text(to, i)
    for key, g in groups.items():
        first = next((i for i in items if i['k'] == key and i['t'] in ('text', 'svg')), None)
        g.name = (words(first) if first and first['t'] == 'text' else first['label'] if first else 'Group')[:40]
    el = slide._element; [el.remove(e) for e in el.findall(qn('p:timing'))]; ext = el.find(qn('p:extLst')); add = lambda x: ext.addprevious(x) if ext is not None else el.append(x)
    if s['id'] != 'title': slow = s['id'] in ('story', 'answer'); add(parse_xml(f'<p:transition {NS} spd="{"med" if slow else "fast"}"><p:fade{" thruBlk=" + chr(34) + "1" + chr(34) if slow else ""}/></p:transition>'))
    x = T.xml(); x and add(parse_xml(x)); slide.notes_slide.notes_text_frame.text = notes[s['id']]

# ---------- the four parts of the talk as sections, no play buttons on the clips
ids = {d['id']: e.get('id') for d, e in zip(deck, prs.slides._sldIdLst)}; P14 = 'xmlns:p14="http://schemas.microsoft.com/office/powerpoint/2010/main"'; starts = [(v['start'], v['description'].split(':')[0]) for v in meta['sections'].values()]; secs = ''
for n, (st, part) in enumerate(starts):
    a = meta['order'].index(st); b = meta['order'].index(starts[n + 1][0]) if n + 1 < len(starts) else len(deck)
    secs += f'<p14:section name="{esc(part)}" id="{{{str(uuid.uuid5(uuid.NAMESPACE_URL, "dsa-campus/" + st)).upper()}}}"><p14:sldIdLst>{"".join(f"<p14:sldId id={chr(34)}{ids[x]}{chr(34)}/>" for x in meta["order"][a:b])}</p14:sldIdLst></p14:section>'
pe = prs.part._element; [pe.remove(e) for e in pe.findall(qn('p:extLst'))]
for r in prs.part.rels.values():
    if r.reltype == RT.PRES_PROPS:
        x = etree.fromstring(r.target_part.blob); [x.remove(e) for e in x.findall(qn('p:extLst'))]; x.append(etree.fromstring(f'<p:extLst {NS}><p:ext uri="{{2FDB2607-1784-4EEB-B798-7EB5836EED8A}}"><p14:showMediaCtrls {P14} val="0"/></p:ext></p:extLst>')); r.target_part._blob = etree.tostring(x, xml_declaration=True, encoding='UTF-8', standalone=True)

# ---------- the typefaces travel inside the file
def ttf(path, family, bold):
    f = TTFont(path); f.flavor = None; o, h = f['OS/2'], f['head']; sub = 'Bold' if bold else 'Regular'; f['name'].names = [n for n in f['name'].names if n.nameID in (0, 5, 13, 14)]
    for nid, v in ((1, family), (2, sub), (3, f'{family} {sub} DSA Campus'), (4, f'{family} {sub}' if bold else family), (6, family.replace(' ', '') + '-' + sub)): f['name'].setName(v, nid, 3, 1, 0x409); f['name'].setName(v, nid, 1, 0, 0)
    for t in ('STAT', 'fvar', 'gvar', 'avar', 'HVAR', 'MVAR'):
        if t in f: del f[t]
    o.usWeightClass = 700 if bold else 400; o.fsSelection = (o.fsSelection & ~0b1100001) | (0x20 if bold else 0x40); h.macStyle = 1 if bold else 0; o.usWinAscent, o.usWinDescent = f['hhea'].ascent, -f['hhea'].descent; b = io.BytesIO(); f.save(b); return b.getvalue(), family, sub
def eot(data, family, sub):
    f = TTFont(io.BytesIO(data)); o = f['OS/2']; pan = o.panose; z = lambda t: struct.pack('<H', len(t.encode('utf-16-le'))) + t.encode('utf-16-le'); ver = 'Version 4'
    head = struct.pack('<III', len(data), 0x00020001, 0) + bytes(getattr(pan, a) for a in ('bFamilyType', 'bSerifStyle', 'bWeight', 'bProportion', 'bContrast', 'bStrokeVariation', 'bArmStyle', 'bLetterForm', 'bMidline', 'bXHeight')) + struct.pack('<BBIHH', 1, 0, o.usWeightClass, 0, 0x504C) + struct.pack('<6I', o.ulUnicodeRange1, o.ulUnicodeRange2, o.ulUnicodeRange3, o.ulUnicodeRange4, getattr(o, 'ulCodePageRange1', 1), getattr(o, 'ulCodePageRange2', 0)) + struct.pack('<I', f['head'].checkSumAdjustment) + b'\0' * 16 + b'\0\0' + z(family) + b'\0\0' + z(sub) + b'\0\0' + z(ver) + b'\0\0' + z(f'{family} {sub}') + b'\0\0' + z('')
    return struct.pack('<I', len(head) + 4 + len(data)) + head + data
lst = f'<p:embeddedFontLst {NS}>'; n = 0
for family, d in (('Atkinson Hyperlegible Next', 'atkinson-hyperlegible-next'), (MONO, 'atkinson-hyperlegible-mono')):
    lst += f'<p:embeddedFont><p:font typeface="{family}"/>'
    for tag, weight in (('regular', 400), ('bold', 700)):
        n += 1; part = Part(PackURI(f'/ppt/fonts/font{n}.fntdata'), 'application/x-fontdata', prs.part.package, eot(*ttf(FONTS / d / 'files' / f'{d}-latin-{weight}-normal.woff2', family, tag == 'bold'))); lst += f'<p:{tag} r:id="{prs.part.relate_to(part, "http://schemas.openxmlformats.org/officeDocument/2006/relationships/font")}"/>'
    lst += '</p:embeddedFont>'
pe.find(qn('p:notesSz')).addnext(parse_xml(lst + '</p:embeddedFontLst>')); pe.set('embedTrueTypeFonts', '1'); pe.set('saveSubsetFonts', '1')
pe.append(parse_xml(f'<p:extLst {NS}><p:ext uri="{{521415D9-36F7-43E2-AB2F-B90AF26B5E84}}"><p14:sectionLst {P14}>{secs}</p14:sectionLst></p:ext></p:extLst>'))
who = ', '.join(r['s'] for i in deck[0]['items'] if i['t'] == 'text' and i['cls'] == 'who' for r in i['runs'] if 's' in r)
c = prs.core_properties; c.title = meta['title']; c.author = who; c.subject = 'Data Structures and Algorithms'; c.keywords = ''; c.comments = ''; c.last_modified_by = ''
prs.save(str(OUT)); print(OUT, round(OUT.stat().st_size / 1e6, 1), 'MB,', len(prs.slides), 'slides')
