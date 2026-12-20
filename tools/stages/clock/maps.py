"""Paint the five original wraparound surface sets. Run outside Blender."""
import binascii
import json
import struct
import zlib
from pathlib import Path

import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates

root = Path('out/stages/clock')
root.mkdir(parents=True, exist_ok=True)
read = lambda key: json.loads(Path('data', key + '.json').read_text())
model = read('temple')
cfg = model['recipe']
seed = read('run')['seed']


def png(name, pixels):
    array = (np.clip(pixels, 0, 1) * 255).round().astype('u1')
    h, w, channels = array.shape
    assert channels == 3
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', binascii.crc32(tag + data))
    raw = b''.join(b'\0' + row.tobytes() for row in array)
    payload = (chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
               chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
    (root / (name + '.png')).write_bytes(b'\x89PNG\r\n\x1a\n' + payload)
    return array / 255


def mix(a, b, weight):
    return a + (b - a) * np.clip(weight, 0, 1)[..., None]


def rgb(value):
    return np.frombuffer(bytes.fromhex(value), dtype='u1') / 255


def tile(key, index, spec):
    side, repeat, low, middle, high, rough, metal = spec
    dark, body, light = map(rgb, (low, middle, high))
    rng = np.random.default_rng(seed + index)
    v, u = np.mgrid[:side, :side].astype('f') / side

    def field(h, w=None):
        w = w or h
        h, w = min(h, side//2), min(w, side//2)
        src = rng.standard_normal((h, w), dtype='f')
        return map_coordinates(src, (v*h, u*w), mode='grid-wrap')

    drift = field(*cfg['drift'])
    coarse = cfg['cells'][0]
    u += field(coarse) / cfg['cells'][3]
    v += field(coarse) / cfg['cells'][3]
    layers = [field(n) for n in cfg['cells']]
    a,b,c,d,e,f,g = layers
    strata = sum(w*m for w,m in zip(cfg['body'],layers))
    grain = rng.standard_normal(u.shape, dtype='f')
    micro = (f + g + grain) / len(cfg['cells'])
    hairline = np.exp(-np.square((strata+b/2) * cfg['cells'][2]))
    ridge = np.abs(c + d/2 + e/4)
    hole = np.clip(ridge + f/2 - 2, 0, 1)
    k = cfg['striation']
    shading = strata + k*drift
    pigment = mix(dark, body, .75 + shading/2)
    pigment = mix(pigment, light, shading*k + micro*k)
    h = c/2 + d/4 + e/4 + micro - hole
    m = np.zeros_like(u) + metal
    r = rough - k*micro + k*e/4
    if key == 'Tufa':
        h += np.abs(b) - 2*hole
        pigment = mix(pigment, dark, hole + np.abs(drift)*k*micro)
        pigment = mix(pigment, light, hairline*k)
    elif key == 'Basalt':
        # Faint pale veins in the dark, wet strata. Keep them in the
        # colour channel so their relief vanishes in distant mip levels.
        pigment = mix(pigment, light, hairline*k + hole*k)
        h += hairline*k
        r -= k*np.clip(b,0,1)
    elif key == 'Oxide':
        bloom = np.clip((shading + micro - (cfg['veil']-.5))*4+.5,0,1)
        pigment = mix(dark, body, .5 + d/4 + micro)
        pigment = mix(pigment, light, bloom*(.75 + k*c + k*micro))
        h += bloom
        m *= 1-bloom
        r += bloom*k
    elif key == 'Alloy':
        scratch = field(cfg['cells'][-1],coarse)
        h = e/2 + micro + scratch
        pigment = mix(pigment, light, scratch*k)
        r += k*(scratch+g)/4
    elif key == 'Lichen':
        h += ridge
        pigment = mix(pigment, light, ridge*k)
    else:
        raise ValueError(key)
    # Height is in metres. The green tangent points toward decreasing
    # image rows. Normals and cavity are linear, albedo is sRGB.
    h *= cfg['bump'] * cfg['relief'][index]
    grad = lambda axis: (np.roll(h, -1, axis) - np.roll(h, 1, axis)) * side / (2*repeat)
    n = np.stack([-grad(1),grad(0),np.ones_like(h)],axis=-1)
    n /= np.linalg.norm(n,axis=-1,keepdims=True)
    concavity = np.maximum(0,gaussian_filter(h,coarse,mode='wrap') - h) / cfg['bump']
    occ = np.exp(-cfg['cavity'] * concavity)
    paint = png(key+'-colour', pigment * (1+micro[...,None]*k))
    png(key+'-normal', .5+.5*n)
    surface = png(key+'-arm', np.stack([occ,r,m],axis=-1))
    linear = np.where(paint<=.04045,paint/12.92,((paint+.055)/1.055)**2.4)
    diffuse = linear * (1 - surface[...,2:3]) * surface[...,0:1]
    return np.mean(diffuse,axis=(0,1)).round(7).tolist()


if __name__ == "__main__":
    means = {k:tile(k,i,v) for i,(k,v) in enumerate(model['squares'].items()) if k!='_source'}
    (root/'means.json').write_text(json.dumps(means, indent=2)+'\n')
    print(means)
