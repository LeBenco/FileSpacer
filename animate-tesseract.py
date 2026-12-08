# SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
"""Animate the projected tesseract spinning about its vertical axis.

Geometry, camera distance and azimuth come from project-tesseract.py (11/20
ratio, distance 6). The camera is raised from the logo's 30 degrees onto the
cube's body diagonal, so at the rest pose the junction faces meeting at the
front corner are seen exactly edge-on and vanish. The scene keeps the inner
cube and the twelve junction faces; the outer cube has no faces. A white sun
and a tinted ambient light shade one cube albedo and one junction albedo, with
exact polygon shadows. Frames are ordered with a BSP tree.

--table writes the frame table that the application draws (see write_table);
otherwise the frames are drawn on a supersampled grid, averaged with a box
filter and saved as WebP, APNG and GIF previews.
"""
import argparse
import importlib.util
import math
import os
import struct
import sys
from fractions import Fraction
from pathlib import Path

from PIL import Image, ImageDraw
from PIL.PngImagePlugin import Blend, Disposal

HERE = Path(__file__).resolve().parent
# The build runs this script from the source tree: leave no __pycache__ there.
sys.dont_write_bytecode = True
_spec =importlib.util.spec_from_file_location('project_tesseract', HERE / 'project-tesseract.py')
tesseract = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(tesseract)
dot, sub, cross, unit = tesseract.dot, tesseract.sub, tesseract.cross, tesseract.unit

# Elevation atan(1/sqrt 2): the eye lies in the planes x = y, x = z and y = z.
CAMERA_ELEVATION = math.degrees(math.atan(1 / math.sqrt(2)))
SCENE = tesseract.make_scene(Fraction(11, 20), 6.0, 45, CAMERA_ELEVATION)
V3 = SCENE['vertices_3d']
CAMERA = SCENE['camera_3d']
EYE, FORWARD = CAMERA['position'], CAMERA['forward']
RIGHT, UP = CAMERA['right'], CAMERA['up']
CENTRE = (0.5, 0.5, 0.5)
VIEWBOX = (40.0, 64.50404399, 132.0)  # framing of the standalone logo SVG
LOGO_FACES = {frozenset(f['vertices']): (f['id'], f['color']) for f in SCENE['faces']}
# Sun direction (azimuth, elevation in degrees, world axes) found by --fit-light.
DEFAULT_LIGHT = (0.0, 61.5)
TABLE_MAGIC = b'FSTF'
TABLE_VERSION = 1
EPS = 1e-9
TINY = 1e-12


def neg(v):
    return tuple(-x for x in v)


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def mul(v, k):
    return tuple(x * k for x in v)


def mean(points):
    return tuple(sum(p[i] for p in points) / len(points) for i in range(3))


def srgb_to_linear(value):
    value /= 255
    return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4


def linear_to_srgb(value):
    value = min(max(value, 0.0), 1.0)
    return 255 * (12.92 * value if value <= 0.0031308 else 1.055 * value ** (1 / 2.4) - 0.055)


def hex_rgb(text):
    return [int(text[i:i + 2], 16) for i in (1, 3, 5)]


def as_hex(linear):
    return '#%02x%02x%02x' % tuple(round(linear_to_srgb(v)) for v in linear)


def light_vector(azimuth, elevation):
    az, el = math.radians(azimuth), math.radians(elevation)
    return (math.cos(el) * math.cos(az), math.cos(el) * math.sin(az), math.sin(el))


def build_faces():
    """The six inner-cube faces and the twelve junction faces, as vertex keys."""
    faces = []
    for axis in range(3):
        j, k = [a for a in range(3) if a != axis]
        for bit in '01':
            keys = []
            for bj, bk in ('00', '01', '11', '10'):
                bits = ['', '', '']
                bits[axis], bits[j], bits[k] = bit, bj, bk
                keys.append('p' + ''.join(bits))
            faces.append({'keys': keys, 'cube': True})
    inner = sorted(key for key in V3 if key[0] == 'p')
    for a in inner:
        for b in inner:
            if a < b and sum(x != y for x, y in zip(a[1:], b[1:])) == 1:
                faces.append({'keys': [a, b, 'g' + b[1:], 'g' + a[1:]], 'cube': False})
    assert len(faces) == 18
    return faces


FACES = build_faces()


def rotate(point, angle):
    """Turn a point about the vertical axis through the centre (counter-clockwise from above)."""
    c, s = math.cos(angle), math.sin(angle)
    x, y = point[0] - 0.5, point[1] - 0.5
    return (0.5 + c * x - s * y, 0.5 + s * x + c * y, point[2])


def project(point):
    """Same perspective and normalization as make_scene."""
    rel = sub(point, EYE)
    depth = dot(rel, FORWARD)
    assert depth > 0
    raw = (CAMERA['distance'] * dot(rel, RIGHT) / depth, -CAMERA['distance'] * dot(rel, UP) / depth)
    return tuple(raw[i] * CAMERA['uniform_scale'] + CAMERA['translation'][i] for i in (0, 1))


def plane(points):
    """Newell normal and offset of a planar polygon."""
    n = [0.0, 0.0, 0.0]
    for p, q in zip(points, points[1:] + points[:1]):
        n[0] += (p[1] - q[1]) * (p[2] + q[2])
        n[1] += (p[2] - q[2]) * (p[0] + q[0])
        n[2] += (p[0] - q[0]) * (p[1] + q[1])
    n = unit(n)
    return n, dot(n, mean(points))


def clip(poly, values):
    """Keep the part of a convex polygon (2D or 3D) where the vertex values are >= 0."""
    out = []
    count = len(poly)
    for i in range(count):
        p, q, fp, fq = poly[i], poly[(i + 1) % count], values[i], values[(i + 1) % count]
        if fp >= 0:
            out.append(p)
        if fp > 0 > fq or fp < 0 < fq:
            t = fp / (fp - fq)
            out.append(tuple(a + t * (b - a) for a, b in zip(p, q)))
    return out


def area2(poly):
    return sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(poly, poly[1:] + poly[:1]))


def significant(poly):
    return len(poly) >= 3 and abs(area2(poly)) > TINY


def ccw(poly):
    return poly if area2(poly) >= 0 else poly[::-1]


def halfplanes(poly):
    """Edges of a counter-clockwise convex polygon as (a, b, c), inside where ax+by+c >= 0."""
    result = []
    for p, q in zip(poly, poly[1:] + poly[:1]):
        dx, dy = q[0] - p[0], q[1] - p[1]
        length = math.hypot(dx, dy)
        if length > TINY:
            a, b = -dy / length, dx / length
            result.append((a, b, -(a * p[0] + b * p[1])))
    return result


def keep_side(poly, h, sign=1):
    a, b, c = h
    return clip(poly, [sign * (a * x + b * y + c) for x, y in poly])


def intersect(poly, convex):
    for h in halfplanes(convex):
        poly = keep_side(poly, h)
        if not significant(poly):
            return []
    return poly


def difference(pieces, hole):
    """Convex pieces minus one convex hole, as convex pieces."""
    out = []
    for piece in pieces:
        rest = piece
        for h in halfplanes(hole):
            outside = keep_side(rest, h, -1)
            if significant(outside):
                out.append(outside)
            rest = keep_side(rest, h)
            if not significant(rest):
                break
    return out


def face_frame(points, n):
    e1 = unit(sub(points[1], points[0]))
    return points[0], e1, cross(n, e1)


def to_2d(frame, point):
    rel = sub(point, frame[0])
    return dot(rel, frame[1]), dot(rel, frame[2])


def to_3d(frame, uv):
    return add(frame[0], add(mul(frame[1], uv[0]), mul(frame[2], uv[1])))


def lit_parts(points, n, occluders, light):
    """Sunlit parts of a face whose shaded side faces the sun, in the face's 2D frame."""
    frame = face_frame(points, n)
    pieces = [ccw([to_2d(frame, p) for p in points])]
    offset, facing = dot(n, points[0]), dot(n, light)
    for occluder in occluders:
        values = [dot(n, q) - offset for q in occluder]
        values = [0.0 if abs(v) < EPS else v for v in values]
        if max(values) <= 0:
            continue
        # Only what lies between the face's plane and the sun casts a shadow on it.
        part = clip(occluder, values)
        shadow = ccw([to_2d(frame, sub(q, mul(light, (dot(n, q) - offset) / facing))) for q in part])
        if significant(shadow):
            pieces = difference(pieces, shadow)
            if not pieces:
                break
    return frame, pieces


def shade(angle, light):
    """Visible faces at one rotation angle, with their sun exposure and lit parts."""
    points = [[rotate(V3[key], angle) for key in face['keys']] for face in FACES]
    visible = []
    for i, face in enumerate(FACES):
        pts = points[i]
        n, d = plane(pts)
        centre = mean(pts)
        if face['cube']:
            if dot(n, sub(centre, CENTRE)) < 0:
                n, d = neg(n), -d
            if dot(n, sub(EYE, centre)) <= 0:
                continue  # back faces still cast shadows below
        elif dot(n, sub(EYE, centre)) < 0:
            n, d = neg(n), -d  # junction faces are two-sided: shade the side seen
        exposure = dot(n, light)
        frame, lit = face_frame(pts, n), []
        if exposure > 0:
            frame, lit = lit_parts(pts, n, points[:i] + points[i + 1:], light)
        visible.append({'keys': face['keys'], 'cube': face['cube'], 'points': pts, 'plane': (n, d),
                        'frame': frame, 'lit': lit, 'exposure': max(exposure, 0.0)})
    return visible


def build_bsp(fragments, planes):
    if not fragments:
        return None
    first = fragments[0]
    n, d = planes[first[1]]
    node = {'plane': (n, d), 'here': [first], 'front': [], 'back': []}
    for pts, owner in fragments[1:]:
        values = [dot(n, p) - d for p in pts]
        values = [0.0 if abs(v) < EPS else v for v in values]
        if all(v == 0 for v in values):
            node['here'].append((pts, owner))
        elif all(v >= 0 for v in values):
            node['front'].append((pts, owner))
        elif all(v <= 0 for v in values):
            node['back'].append((pts, owner))
        else:
            front, back = clip(pts, values), clip(pts, [-v for v in values])
            if len(front) >= 3:
                node['front'].append((front, owner))
            if len(back) >= 3:
                node['back'].append((back, owner))
    node['front'] = build_bsp(node['front'], planes)
    node['back'] = build_bsp(node['back'], planes)
    return node


def back_to_front(node, out):
    if node is not None:
        n, d = node['plane']
        near, far = ('front', 'back') if dot(n, EYE) - d >= 0 else ('back', 'front')
        back_to_front(node[far], out)
        out.extend(node['here'])
        back_to_front(node[near], out)
    return out


def colour(albedo, ambient, exposure):
    return tuple(round(linear_to_srgb(a * (b + exposure))) for a, b in zip(albedo, ambient)) + (255,)


def thickness(points):
    """Mean projected width of a face, in viewBox units."""
    pts = [project(p) for p in points]
    perimeter = sum(math.dist(p, q) for p, q in zip(pts, pts[1:] + pts[:1]))
    return abs(area2(pts)) / perimeter


def frame_polygons(angle, light, materials, min_width):
    """Filled polygons of one frame in viewBox units, back to front, with their colour.

    A face seen (almost) edge-on, thinner than min_width, is left out: it
    covers next to nothing. It still casts its shadow, computed in shade()
    from every face.
    """
    visible = [face for face in shade(angle, light) if thickness(face['points']) >= min_width]
    tree = build_bsp([(f['points'], i) for i, f in enumerate(visible)], [f['plane'] for f in visible])
    polygons = []
    for pts, owner in back_to_front(tree, []):
        face = visible[owner]
        albedo = materials['cube' if face['cube'] else 'junction']
        polygons.append((colour(albedo, materials['ambient'], 0.0), [project(p) for p in pts]))
        if face['lit']:
            fragment = ccw([to_2d(face['frame'], p) for p in pts])
            bright = colour(albedo, materials['ambient'], face['exposure'])
            for piece in face['lit']:
                part = intersect(piece, fragment)
                if part:
                    polygons.append((bright, [project(to_3d(face['frame'], uv)) for uv in part]))
    return polygons


def render(angle, light, materials, size, factor):
    k = size * factor / VIEWBOX[2]
    canvas = Image.new('RGBA', (size * factor, size * factor))
    draw = ImageDraw.Draw(canvas)
    # Pillow draws a degenerate polygon as a line: faces thinner than half a
    # subpixel are left out.
    for fill, pts in frame_polygons(angle, light, materials, 0.5 / k):
        poly = [((x - VIEWBOX[0]) * k, (y - VIEWBOX[1]) * k) for x, y in pts]
        draw.polygon(poly, fill=fill, outline=fill)
    return canvas.resize((size, size), Image.Resampling.BOX)


def silhouette(angle):
    """Convex hull of the outer cube's projected corners, counter-clockwise on screen.

    Every line of sight through it meets a face: each cell between the two
    cubes is closed by an inner face and four junction faces, and only its
    outer face is missing.
    """
    points = sorted({project(rotate(V3[key], angle)) for key in V3 if key[0] == 'g'})

    def turn(o, a, b):
        return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])

    lower, upper = [], []
    for p in points:
        while len(lower) >= 2 and turn(lower[-2], lower[-1], p) <= 0:
            lower.pop()
        lower.append(p)
    for p in reversed(points):
        while len(upper) >= 2 and turn(upper[-2], upper[-1], p) <= 0:
            upper.pop()
        upper.append(p)
    return lower[:-1] + upper[:-1]


def write_table(path, frames, light, materials):
    """Frame table of a quarter turn, as RCDATA for the application.

    Little-endian. Header: magic 'FSTF', uint16 version, uint16 frame count,
    then one uint32 file offset per frame. Frame i shows the rotation
    90 * i / count degrees. A frame is the silhouette (uint8 vertex count,
    points), then a uint16 polygon count and, back to front, per polygon:
    uint8 vertex count, uint8 red, green, blue (sRGB), points. A point is two
    uint16, x and y as fractions of the square logo viewBox times 65535.
    """
    def encode(pts):
        data = bytearray()
        for x, y in pts:
            for value, origin in ((x, VIEWBOX[0]), (y, VIEWBOX[1])):
                fraction = (value - origin) / VIEWBOX[2]
                assert 0 <= fraction <= 1
                data += struct.pack('<H', round(fraction * 65535))
        return data

    records = []
    for i in range(frames):
        angle = math.pi / 2 * i / frames
        hull = silhouette(angle)
        # Only faces seen exactly edge-on are left out; the application's
        # supersampled rasterization covers thin faces in proportion.
        polygons = frame_polygons(angle, light, materials, 1e-6)
        record = bytearray(struct.pack('<B', len(hull))) + encode(hull)
        record += struct.pack('<H', len(polygons))
        for fill, pts in polygons:
            assert 3 <= len(pts) <= 255
            record += struct.pack('<4B', len(pts), *fill[:3]) + encode(pts)
        records.append(bytes(record))
    header = TABLE_MAGIC + struct.pack('<HH', TABLE_VERSION, frames)
    offset = len(header) + 4 * frames
    offsets = bytearray()
    for record in records:
        offsets += struct.pack('<I', offset)
        offset += len(record)
    data = header + bytes(offsets) + b''.join(records)
    # Replace the checked-in table only once it is complete.
    temporary = path.with_name(path.name + '.tmp')
    temporary.write_bytes(data)
    os.replace(temporary, path)
    return len(data)


def rest_exposure(light):
    """Mean sun exposure of the nine logo faces at the rest pose (n.l times lit area share)."""
    exposure = {}
    for face in shade(0.0, light):
        key = frozenset(face['keys'])
        if key in LOGO_FACES:
            whole = abs(area2([to_2d(face['frame'], p) for p in face['points']]))
            exposure[key] = face['exposure'] * sum(abs(area2(p)) for p in face['lit']) / whole
    assert len(exposure) == 9
    return exposure


def fit_materials(light):
    """Per channel: colour = albedo * (ambient + exposure), sun normalized to 1, in linear RGB."""
    rows = [(key, 'cube' if all(k[0] == 'p' for k in key) else 'junction', s)
            for key, s in rest_exposure(light).items()]
    target = {key: [srgb_to_linear(v) for v in hex_rgb(LOGO_FACES[key][1])] for key, _, _ in rows}
    ambient, albedo = [], {'cube': [], 'junction': []}

    def solve(channel, amb):
        rho, error = {}, 0.0
        for material in albedo:
            pairs = [(target[key][channel], amb + s) for key, m, s in rows if m == material]
            norm = sum(x * x for _, x in pairs)
            if norm <= TINY:
                return math.inf, None  # every face of this material unlit, no ambient
            rho[material] = sum(y * x for y, x in pairs) / norm
            error += sum((y - rho[material] * x) ** 2 for y, x in pairs)
        return error, rho

    for channel in range(3):
        best = min((solve(channel, step / 100)[0], step / 100) for step in range(0, 301))
        lo = max(best[1] - 0.01, 0.0)
        best = min((solve(channel, lo + step / 10000)[0], lo + step / 10000) for step in range(0, 201))
        ambient.append(best[1])
        for material, value in solve(channel, best[1])[1].items():
            albedo[material].append(value)
    materials = {'ambient': tuple(ambient), 'cube': tuple(albedo['cube']), 'junction': tuple(albedo['junction'])}
    report, error = [], 0.0
    for key, material, s in rows:
        model = [a * (b + s) for a, b in zip(materials[material], ambient)]
        got = [linear_to_srgb(v) for v in model]
        error += sum((g - t) ** 2 for g, t in zip(got, hex_rgb(LOGO_FACES[key][1])))
        report.append((LOGO_FACES[key][0], LOGO_FACES[key][1], as_hex(model)))
    return materials, math.sqrt(error / 27), sorted(report)


def keeps_cube_order(report):
    """The logo's inner cube is brightest on top and darkest on its right face."""
    brightness = {name: sum(hex_rgb(model)) for name, _, model in report}
    return brightness['inner-top'] > brightness['inner-left'] > brightness['inner-right']


def search_light():
    """Sun direction whose shaded rest pose best matches the logo colours.

    The unconstrained optimum is an almost overhead sun that leaves both cube
    sides in shade and barely changes while spinning, so the search keeps the
    cube's top > left > right order of the logo.
    """
    def score(az, el):
        _, rms, report = fit_materials(light_vector(az, el))
        return rms if keeps_cube_order(report) else math.inf
    best = min((score(az, el), az, el) for az in range(0, 360, 4) for el in range(4, 88, 4))
    for step in (1, 0.25):
        _, az0, el0 = best
        best = min((score(az0 + i * step, el0 + j * step), az0 + i * step, el0 + j * step)
                   for i in range(-4, 5) for j in range(-4, 5) if 0 < el0 + j * step < 90)
    return best[1] % 360, best[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--fit-light', action='store_true', help='search the sun direction instead of DEFAULT_LIGHT')
    parser.add_argument('--light', nargs=2, type=float, metavar=('AZIMUTH', 'ELEVATION'))
    parser.add_argument('--table', type=Path, help='write the application frame table instead of previews')
    parser.add_argument('--frames', type=int,
                        help='frames per quarter turn, which loops (default 900 with --table, else 60)')
    parser.add_argument('--size', type=int, default=512)
    parser.add_argument('--factor', type=int, default=8, help='supersampling per axis')
    parser.add_argument('--delay', type=int, default=40, help='milliseconds per frame')
    parser.add_argument('--out', type=Path, default=HERE / 'build' / 'tesseract-animation')
    args = parser.parse_args()
    frames = args.frames or (900 if args.table else 60)

    for key, xy in SCENE['vertices_2d'].items():
        assert all(abs(a - b) < 1e-9 for a, b in zip(project(rotate(V3[key], 0.0)), xy)), key
    angles = [math.pi / 2 * i / frames for i in range(frames)]
    for angle in angles:
        for point in V3.values():
            x, y = project(rotate(point, angle))
            assert VIEWBOX[0] < x < VIEWBOX[0] + VIEWBOX[2] and VIEWBOX[1] < y < VIEWBOX[1] + VIEWBOX[2]

    if args.fit_light:
        az, el = search_light()
    elif args.light:
        az, el = args.light
    else:
        az, el = DEFAULT_LIGHT
    light = light_vector(az, el)
    materials, rms, report = fit_materials(light)
    print(f'sun: azimuth {az:g}, elevation {el:g} degrees')
    print('ambient (linear, sun = 1): ' + ', '.join(f'{v:.4f}' for v in materials['ambient']))
    print(f"albedo: cube {as_hex(materials['cube'])}, junction {as_hex(materials['junction'])}")
    print(f'rest pose vs logo, RMS per channel: {rms:.1f} / 255')
    for name, logo, model in report:
        print(f'   {name:20} logo {logo}  model mean {model}')

    if args.table:
        size = write_table(args.table, frames, light, materials)
        print(f'{frames} frames, {size} bytes written to {args.table}')
        return

    images = [render(angle, light, materials, args.size, args.factor) for angle in angles]
    args.out.mkdir(parents=True, exist_ok=True)
    images[0].save(args.out / 'tesseract-rest.png')
    common = {'save_all': True, 'append_images': images[1:], 'duration': args.delay, 'loop': 0}
    images[0].save(args.out / 'tesseract-rotation.webp', lossless=True, **common)
    images[0].save(args.out / 'tesseract-rotation.png', disposal=Disposal.OP_NONE, blend=Blend.OP_SOURCE, **common)
    white = [Image.alpha_composite(Image.new('RGBA', f.size, 'white'), f).convert('RGB') for f in images]
    half = args.size // 2
    mosaic = Image.new('RGB', (half, half * len(white)))
    for i, frame in enumerate(white):
        mosaic.paste(frame.resize((half, half), Image.Resampling.BOX), (0, i * half))
    palette = mosaic.quantize(256)
    gif = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in white]
    gif[0].save(args.out / 'tesseract-rotation.gif', save_all=True, append_images=gif[1:],
                duration=args.delay, loop=0, optimize=False)
    print(f'{len(images)} frames written to {args.out}')


if __name__ == '__main__':
    main()
