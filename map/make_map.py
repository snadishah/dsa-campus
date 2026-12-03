"""Turns OpenStreetMap data of the NUST H-12 campus into map/campus.txt, the file the C++ engine reads.

    python3 map/make_map.py osm.json

osm.json is the answer of the Overpass API for the box 33.6335,72.9770,33.6505,73.0045.
Map data (c) OpenStreetMap contributors, ODbL. Place names also checked with orientation.nust.edu.pk/map.
Units are metres. x points east and z points south; (0, 0) is the middle of the campus.
"""
import json, math, sys
from pathlib import Path

LAT, LON = 33.6425, 72.9905
KX, KZ = 111320 * math.cos(math.radians(LAT)), 110900
def xz(lat, lon): return (round((lon - LON) * KX, 1), round((LAT - lat) * KZ, 1))

data = json.load(open(sys.argv[1]))['elements']
BOUNDARY = 407719491
edge = next(e for e in data if e['id'] == BOUNDARY)
border = [xz(p['lat'], p['lon']) for p in edge['geometry']]

def inside(p, poly=border):
    x, z = p; hit = False
    for i in range(len(poly)):
        (x1, z1), (x2, z2) = poly[i], poly[i - 1]
        if (z1 > z) != (z2 > z) and x < (x2 - x1) * (z - z1) / (z2 - z1) + x1: hit = not hit
    return hit
def area(p): return abs(sum(p[i - 1][0] * p[i][1] - p[i][0] * p[i - 1][1] for i in range(len(p)))) / 2
def middle(p): return (sum(a for a, _ in p) / len(p), sum(b for _, b in p) / len(p))
def thin(p, d):                                     # drop points that hardly change the line (Douglas-Peucker)
    if len(p) < 3: return p
    (x1, z1), (x2, z2) = p[0], p[-1]; L = math.hypot(x2 - x1, z2 - z1)
    best, at = 0, 0
    for i in range(1, len(p) - 1):
        x, z = p[i]
        far = abs((x2 - x1) * (z1 - z) - (x1 - x) * (z2 - z1)) / L if L else math.hypot(x - x1, z - z1)
        if far > best: best, at = far, i
    return [p[0], p[-1]] if best <= d else thin(p[:at + 1], d)[:-1] + thin(p[at:], d)
def text(p): return ' '.join(f'{x:g},{z:g}' for x, z in p)
def rings(e):
    if e['type'] == 'way': return [[xz(p['lat'], p['lon']) for p in e['geometry']]]
    return [[xz(p['lat'], p['lon']) for p in m['geometry']] for m in e['members'] if m.get('role') == 'outer' and m.get('geometry')]

ROADS = {'secondary': 9, 'tertiary': 9, 'unclassified': 8, 'residential': 7, 'living_street': 6, 'service': 5, 'footway': 2, 'path': 2, 'steps': 2, 'track': 3}
AREAS = {'park': 'lawn', 'grass': 'lawn', 'grassland': 'lawn', 'meadow': 'lawn', 'pitch': 'pitch', 'playground': 'pitch', 'water': 'water', 'wetland': 'water', 'wood': 'trees', 'forest': 'trees', 'orchard': 'trees', 'scrub': 'trees'}
out, count = [], {}
def add(kind, line): out.append(kind + '|' + line); count[kind] = count.get(kind, 0) + 1

add('border', text(thin(border[:-1], 4)))
for e in data:
    t = e.get('tags', {})
    if e['id'] == BOUNDARY or ('geometry' not in e and 'members' not in e): continue
    if 'highway' in t:
        if t['highway'] not in ROADS: continue
        p = rings(e)[0]
        run = []
        for q in p + [None]:                         # keep the part inside the campus
            if q and inside(q): run.append(q)
            else:
                if len(run) > 1: add('road', f"{ROADS[t['highway']]}|{t.get('name:en') or t.get('name', '')}|{text(run)}")
                run = []
        continue
    if t.get('building') and t['building'] != 'no':
        for r in rings(e):
            if len(r) < 4 or not inside(middle(r)) or area(r) < 40: continue
            name = t.get('name:en') or t.get('name') or ''
            if t.get('operator') == 'HBL' or 'ایچ' in name: name = 'HBL Bank'
            add('building', f"{name}|{t.get('building:levels', '')}|{text(thin(r, 0.8)[:-1])}")
        continue
    kind = AREAS.get(t.get('leisure') or t.get('natural') or t.get('landuse') or '')
    if t.get('amenity') == 'parking': kind = 'parking'
    if kind:
        for r in rings(e):
            if len(r) >= 4 and inside(middle(r)) and area(r) > 60: add('area', f"{kind}|{t.get('name:en') or t.get('name') or ''}|{text(thin(r, 1)[:-1])}")
Path(__file__).with_name('campus.txt').write_text('\n'.join(out) + '\n', encoding='utf-8')
print(count, Path(__file__).with_name('campus.txt').stat().st_size, 'bytes')
