"""Original tiling sand, rock, salt, foliage and cloth for the Salt Road."""
import json
from math import tau
from pathlib import Path
import sys
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.spatial import cKDTree

# Share the PNG writer and transfer conventions with the dial.
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'clock'))
import maps as paint
from maps import mix, rgb, read, png

paint.root = Path('out/stages/sahara')
paint.root.mkdir(exist_ok=True, parents=True)
model = read('sahara')
cfg = model['recipe']


def tile(name, index, spec):
    n, period, deep, base, pale, rough, metal = spec
    deep, base, pale = map(rgb, (deep,base,pale))
    rng = np.random.default_rng(paint.seed+index+len(model['squares']))
    v,u = np.mgrid[:n,:n].astype('f')/n

    def field(x, y=None):
        cols, rows = min(n//2,x), min(n//2,y or x)
        grid = rng.standard_normal((rows,cols), dtype='f')
        return map_coordinates(grid, (v*rows,u*cols), mode='grid-wrap')

    layers = [field(k) for k in cfg['cells']]
    a,b,c,d,e,f,g = layers
    roughen = sum(t*m for t,m in zip(layers,cfg['mix']))
    grain = rng.standard_normal(u.shape,dtype='f')
    micro = (f+g+grain)/len(layers)
    s = cfg['warp']
    relief = cfg['height'][index]
    rgb0 = mix(deep,base,.875+roughen/2)
    r = rough-micro/4

    if name=='Ripple':
        across,along = cfg['ridges']
        x = (u+s*b)*across + (v+s*(2*a+b/2+c/8))*along
        # Wind-stretched ripple with a higher harmonic on the slip face.
        wave = np.sin(tau*x)
        crest = (wave+1)**2/4
        peak = wave/2 + np.sin(tau*(2*x+1/4))/8
        h = (peak+crest/2)*np.clip(.75+a/2,0,1) + d/8 + micro/4
        colour = mix(rgb0,pale,(crest+roughen+micro)/4)
        colour = mix(colour,deep,np.maximum(0,-grain-2)/4)
    elif name=='Scarp':
        pitch,flutes = cfg['strata']
        bend = v+s*(a+b/2+c/8+d/16)
        layers = np.sin(tau*bend*pitch)
        lamina = field(pitch,flutes)
        rain = field(flutes,pitch)
        bed = np.sin(tau*bend*flutes+lamina)
        scar = np.exp(-np.square((a+b/2+c/4)*pitch))
        h = layers/2 + bed/8 + lamina/2 + e/4 + micro - scar/2
        colour = mix(deep,base,.625+(layers+lamina+rain/2+d/2)/4)
        colour = mix(colour,pale,(h+rain/2+micro)/8)
        colour = mix(colour,deep,scar/4)
    elif name=='Pan':
        def cracks(nx,ny):
            ox,oy=np.mgrid[:nx,:ny]
            centres = (np.stack((ox,oy),axis=-1).reshape(-1,2)+rng.random((nx*ny,2)))/(nx,ny)
            tree = cKDTree(centres,boxsize=1.)
            distance,_ = tree.query(np.stack((u+s*c, v+s*d/2),axis=-1),k=2)
            return np.exp(-np.square((distance[...,1]-distance[...,0])*nx/s**.5))
        rim = cracks(*cfg['salt'])
        chips = cracks(*cfg['salt'][::-1])
        h = d/4 + e/4 + micro + rim + chips/4
        colour = mix(rgb0,pale,(h+rim+chips)/2)
        colour = mix(colour,deep,np.power(rim,4)*.75)
    elif name=='Reed':
        thin = cfg['strands']
        veins = np.sin(tau*thin*(u+s*a+s*b/2))
        fibres = field(thin*4,cfg['cells'][0])
        h = fibres/2 + veins/2 + micro
        colour = mix(deep,base,.75+(h+b)/2)
        colour = mix(colour,pale,(h+roughen)/2)
    elif name=='Loom':
        weft,warp = cfg['weave']
        x,y = np.sin(tau*weft*(u+s*a/4)), np.sin(tau*warp*(v+s*b/4))
        h = x*y + micro
        colour = mix(rgb0,pale,(x+y+h+roughen)/4)
    else:
        raise ValueError(name)

    def grad(i):
        return (np.roll(h,-1,i)-np.roll(h,1,i))*relief*n/(2*period)
    normal = np.stack([-grad(1),grad(0),np.ones_like(h)],axis=-1)
    normal /= np.linalg.norm(normal,axis=-1,keepdims=True)
    valley = np.maximum(0, gaussian_filter(h,cfg['cells'][0],mode='wrap')-h)
    ambient = np.exp(-cfg['cavity']*valley)
    image = png(name+'-colour',colour*(1+micro[...,None]/4))
    png(name+'-normal',.5+.5*normal)
    arm = png(name+'-arm',np.stack([ambient,r,np.full_like(h,metal)],axis=-1))
    linear = np.where(image<=.04045,image/12.92,((image+.055)/1.055)**2.4)
    return np.mean(linear*arm[...,0:1]*(1-arm[...,2:]),axis=(0,1)).round(7).tolist()


if __name__=='__main__':
    means = {k:tile(k,i,v) for i,(k,v) in enumerate(model['squares'].items()) if k!='_source'}
    (paint.root/'means.json').write_text(json.dumps(means,indent=2)+'\n')
    print(means)
