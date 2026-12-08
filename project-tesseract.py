# SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
"""Project a regular 4D tesseract through nested 3D cubes into the SVG logo."""
import argparse
from fractions import Fraction
import html
import itertools
import json
import math
from pathlib import Path
import re


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def unit(a):
    return tuple(x/math.sqrt(dot(a, a)) for x in a)


FACES = [
    ('outer-top-left', '#6ac9b5', ['p001','p101','g101','g001']),
    ('outer-top-right', '#55bba7', ['g011','p011','p001','g001']),
    ('outer-left', '#43a28f', ['p101','p100','g100','g101']),
    ('outer-right', '#287a6c', ['g011','g010','p010','p011']),
    ('outer-bottom-left', '#369584', ['p100','p110','g110','g100']),
    ('outer-bottom-right', '#1f675a', ['p010','g010','g110','p110']),
    ('inner-top', '#9676d8', ['p011','p111','p101','p001']),
    ('inner-left', '#6f50b8', ['p111','p110','p100','p101']),
    ('inner-right', '#4f378c', ['p011','p010','p110','p111']),
]


def make_scene(ratio, distance, azimuth, elevation):
    assert 0 < ratio < 1 and distance > 2 and 0 < azimuth < 90 and 0 < elevation < 90
    # All sixteen original vertices belong to the regular tesseract {-1,+1}^4.
    bits = list(itertools.product((0,1), repeat=4))
    name = lambda v: ('g' if v[3] else 'p')+''.join(map(str,v[:3]))
    vertices4 = {name(v):tuple(2*x-1 for x in v) for v in bits}
    edges = [(name(a),name(b)) for a in bits for b in bits if a < b
             and sum(x != y for x,y in zip(a,b)) == 1]
    assert len(vertices4) == 16 and len(edges) == 32
    assert all(sum((x-y)**2 for x,y in zip(vertices4[a],vertices4[b])) == 4 for a,b in edges)

    # Central 4D -> 3D projection, followed by a uniform normalization. W=+1
    # gives the outer cube [0,1]^3. W=-1 gives a concentric cube of side ratio.
    distance4 = (1+ratio)/(1-ratio)
    half_outer = distance4/(distance4-1)
    exact3 = {}
    for key,point in vertices4.items():
        factor = distance4/(distance4-point[3])
        exact3[key] = tuple(Fraction(1,2)+factor*x/(2*half_outer) for x in point[:3])
    vertices3 = {key:tuple(map(float,point)) for key,point in exact3.items()}
    lengths = {'g':set(), 'p':set()}
    for a,b in edges:
        if a[0] == b[0]:
            squared = sum((x-y)**2 for x,y in zip(exact3[a],exact3[b]))
            lengths[a[0]].add(squared)
    assert lengths == {'g':{Fraction(1)}, 'p':{ratio*ratio}}
    for prefix in ('g','p'):
        center = tuple(sum(point[i] for key,point in exact3.items() if key[0] == prefix)/8 for i in range(3))
        assert center == (Fraction(1,2),)*3
    for _,_,ids in FACES:
        for i in range(4):
            assert sum(x != y for x,y in zip(vertices4[ids[i]],vertices4[ids[(i+1)%4]])) == 1
        for axis in range(4):
            assert len({vertices4[key][axis] for key in ids}) in (1,2)
        assert sum(len({vertices4[key][axis] for key in ids}) == 2 for axis in range(4)) == 2
        p=[vertices3[key] for key in ids]
        normal=cross(sub(p[1],p[0]),sub(p[2],p[0]))
        assert dot(normal,normal)>0 and abs(dot(normal,sub(p[3],p[0])))<1e-12

    az,el=map(math.radians,(azimuth,elevation))
    target=(0.5,0.5,0.5)
    outward=(math.cos(el)*math.cos(az),math.cos(el)*math.sin(az),math.sin(el))
    eye=tuple(target[i]+distance*outward[i] for i in range(3))
    forward=unit(sub(target,eye))
    right=unit(cross(forward,(0,0,1)))
    up=unit(cross(right,forward))

    def project(point):
        relative=sub(point,eye)
        depth=dot(relative,forward)
        assert depth>0
        return (distance*dot(relative,right)/depth,-distance*dot(relative,up)/depth)

    raw={key:project(point) for key,point in vertices3.items()}
    boundary=[raw['g'+key] for key in ('001','101','100','110','010','011')]
    low=tuple(min(p[i] for p in boundary) for i in (0,1))
    high=tuple(max(p[i] for p in boundary) for i in (0,1))
    scale=min(112.59269408/(high[0]-low[0]),118.64406534/(high[1]-low[1]))
    offset=(106-scale*(low[0]+high[0])/2,130.50404399-scale*(low[1]+high[1])/2)
    projected={key:tuple(point[i]*scale+offset[i] for i in (0,1)) for key,point in raw.items()}
    return {'model':'regular tesseract, colored cutaway projection',
            'vertices_4d':vertices4,'edges_4d':edges,
            'projection_4d':{'distance_exact':str(distance4),'formula':'(x,y,z) * D4 / (D4-w), then uniform normalization'},
            'outer_edge_3d_exact':'1','purple_edge_3d_exact':str(ratio),
            'center_3d_exact':['1/2','1/2','1/2'],
            'vertices_3d_exact':{key:[str(v) for v in p] for key,p in exact3.items()},
            'vertices_3d':vertices3,'vertices_2d':projected,
            'camera_3d':{'distance':distance,'azimuth_degrees':azimuth,'elevation_degrees':elevation,
                         'position':eye,'target':target,'forward':forward,'right':right,'up':up,
                         'uniform_scale':scale,'translation':offset},
            'restored_visible_links':[['g101','p101'],['g011','p011'],['g110','p110']],
            'faces':[{'id':i,'color':c,'vertices':v} for i,c,v in FACES],
            'validation':'PASS: 16 regular 4D vertices, 32 equal 4D edges, exact requested 3D cube ratio, 9 genuine square-face projections'}


def write_outputs(scene, source, directory, suffix):
    faces=[]
    for face in scene['faces']:
        points=' '.join(f'{scene["vertices_2d"][key][0]:.12f},{scene["vertices_2d"][key][1]:.12f}' for key in face['vertices'])
        faces.append(f'<polygon id="{face["id"]}" fill="{face["color"]}" data-vertices="{" ".join(face["vertices"])}" points="{points}" />')
    group='<g id="logo-tesseract-projected">\n'+'\n'.join(faces)+'\n</g>'
    metadata='<metadata id="tesseract-scene">'+html.escape(json.dumps(scene))+'</metadata>\n'
    text=source.read_text(encoding='utf-8')
    icon,count=re.subn(r'<g\s+id="logo-colored-13points".*?</g>',lambda match:metadata+group,text,flags=re.S)
    assert count==1
    (directory/f'FileSpacer-tesseract-{suffix}.svg').write_text(icon,encoding='utf-8')
    header=('<?xml version="1.0" encoding="UTF-8"?>\n'
            '<!-- SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco -->\n'
            '<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="40 64.50404399 132 132">\n')
    (directory/f'logo-tesseract-{suffix}.svg').write_text(header+metadata+group+'\n</svg>\n',encoding='utf-8')
    (directory/f'tesseract-scene-{suffix}.json').write_text(json.dumps(scene,indent=2),encoding='utf-8')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ratios',nargs='+',default=['1/2'])
    parser.add_argument('--distance',type=float,default=6.0)
    parser.add_argument('--azimuth',type=float,default=45)
    parser.add_argument('--elevation',type=float,default=30)
    args=parser.parse_args()
    directory=Path(__file__).resolve().parent
    source=directory.parents[1]/'src/res/FileSpacer.svg'
    before=source.read_bytes()
    for value in args.ratios:
        ratio=Fraction(value)
        scene=make_scene(ratio,args.distance,args.azimuth,args.elevation)
        suffix=f'{ratio.numerator}-{ratio.denominator}'
        write_outputs(scene,source,directory,suffix)
        print(f'{ratio}: '+scene['validation'])
    assert source.read_bytes()==before
