"""Seamless colour, tangent normals and ARM for the original Ember Creek kit."""
from pathlib import Path
import json
import sys

import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.spatial import cKDTree

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'clock'))
import maps as paint
from maps import png, mix, rgb

paint.root=Path('out/stages/australia')
paint.root.mkdir(exist_ok=True,parents=True)
cfg=paint.read('australia')
recipe=cfg['recipe']
j=cfg['kit']['joint']


def clamp(x):
    return np.clip(x,0,1)


def bump(x):
    return np.exp(-x*x)


def dist(x):
    return np.abs((x+.5)%1-.5)


def tile(key,index,spec):
    n,period,*pigments,rough,metal=spec
    dark,base,light=map(rgb,pigments)
    rng=np.random.default_rng(paint.seed+index)
    v,u=np.mgrid[:n,:n].astype('f')/n

    def field(rows,cols=None):
        cols=cols or rows
        source=rng.standard_normal((rows,cols),dtype='f')
        return map_coordinates(source,(v*rows,u*cols),mode='grid-wrap')

    fields=[field(k) for k in recipe['layers']]
    a,b,c,d,e,f,g=fields
    noise=sum(x*y for x,y in zip(fields,recipe['weights'],strict=True))
    speck=rng.standard_normal(v.shape,dtype='f')
    grit=(g+speck)/2
    grains=recipe['grain']

    def fractures(count,warp):
        # Work on a torus. The difference in distances to the nearest
        # pair of cells thins to zero at a boundary and wraps in both axes.
        tree=cKDTree(rng.random((count*count,2)),boxsize=1)
        q=np.stack([u+warp*(a+d/3),v+warp*(b+e/3)],-1)%1
        (lo,hi)=np.moveaxis(tree.query(q,k=2)[0],-1,0)
        return (hi-lo)*period/j

    if key=='Clay':
        gap=fractures(recipe['fissures'],j/period)
        dirt=clamp((a+b)*.6+.4)
        crack=bump(gap*1.5)*dirt
        crust=bump(gap/2)*dirt
        # Two bleached wheel marks recede down the road. The tyre shoulders
        # kick darker gravel to either side. No second sheet over the road.
        r=recipe['ruts']/2
        track=(dist(u)*period+noise*j*2-r)/(r/4)
        wheel=bump(track*.75)*clamp(.8+noise/2)
        shoulder=bump(np.abs(track)-1.5)
        chips=np.zeros_like(v)
        tones=np.zeros_like(v)
        for _ in range(recipe['grains']):
            i,k=rng.integers(n,size=2)
            r0=j*rng.uniform(.4,2.5)*n/period
            m=int(np.ceil(r0*2))
            p,q=np.mgrid[-m:m+1,-m:m+1]
            t=rng.uniform(0,2*np.pi)
            h=p*np.cos(t)+q*np.sin(t)
            w=p*np.sin(t)-q*np.cos(t)
            stone=clamp(r0-np.maximum(np.abs(h)+np.abs(w)*.6,
                                      np.abs(w*1.35-h*.24))+.5)
            at=(p+i)%n,(q+k)%n
            chips[at]=np.maximum(chips[at],stone)
            tones[at]+=stone*rng.uniform(-1,1)
        fleck=grit+tones
        colour=mix(base,light,.22+noise*.4+wheel*.31+fleck*.14)
        colour=mix(colour,dark,.09+crack*.62+crust*.14+shoulder*.15-fleck*.31)
        height=noise-crack*.7-crust*.3+chips*.65+grit/8-wheel+shoulder/4
        gloss=rough+crack/8-wheel/8-fleck/10
    elif key=='Gibber':
        # Sheets of ironstone broken along a few larger joints.
        joint=bump(fractures(recipe['fissures']//2,j/period)*.6)
        bed=np.sin(np.pi*((v*recipe['fissures'])+noise+d/10))
        cap=clamp(.5+bed*1.75+noise)
        colour=mix(dark,base,.54+noise*.55+cap*.3)
        colour=mix(colour,light,.12+cap*.1+grit*.18-joint)
        colour*=1+(grit/10-joint/3)[...,None]
        height=noise+cap*.28+grit/18-joint*.75
        gloss=rough+(grit+joint)/10-cap/9
    elif key=='Bone':
        # Flaking patches wrap the twisted stems. Delicate dark edges
        # turn up at the pale layer wherever the gum bark has shed.
        sweep=field(recipe['layers'][0],recipe['layers'][2])
        grain=field(recipe['layers'][1],grains)
        t=sweep/2+noise+grain/7
        shed=clamp(t*6+2)
        edge=bump(10*(t+.25))
        colour=mix(mix(dark,base,.51+noise/2),light,shed*(.8+noise/3))
        colour*=1+(grain/15+grit/21-edge/5)[...,None]
        height=sweep/4+grain/5+noise/6-shed+edge*.66+grit/14
        gloss=rough+(edge+grain)/12-shed/10
    elif key=='Rail':
        # Knots, splintered ends and open wood grain along X.
        knots=bump(c*1.5)*bump(b*2)
        fibres=field(grains,recipe['layers'][1])
        vein=np.sin(np.pi*(grains*v+noise+knots*2))
        split=clamp(fibres-d/4-1.1)
        colour=mix(mix(dark,base,.57+noise/3),light,.22+vein/10+fibres/6)
        colour*=1+(grit/11-knots/5-split/2)[...,None]
        height=vein*.14+fibres/6+noise/3+grit/16-split*.65
        gloss=rough+split/6+fibres/18
    elif key=='Zinc':
        # Long runs of old galvanised sheet. Metallic return drops out
        # of the red patches of rust at the bottom of each flute.
        flute=np.cos(np.pi*2*recipe['ridges']*u)
        runoff=field(recipe['layers'][0],recipe['layers'][3])
        wear=clamp(noise*1.2-flute*.18+runoff*.32-.28)
        colour=mix(mix(base,light,.34+noise/3+grit/9),dark,wear)
        height=flute+noise/7+grit/44-wear/8
        gloss=rough+grit/14+wear*.42
        metal=metal*(1-wear)
    elif key=='Blade':
        vein=np.sin(2*np.pi*(u*recipe['ridges']-v*recipe['layers'][1]+noise/5))
        colour=mix(mix(base,dark,.1-noise/2),light,.22+noise*.63+vein/9)
        height=noise/2+vein/11+e/9
        gloss=rough+e/18
    elif key=='Tuft':
        nap=field(grains,recipe['layers'][2])
        guard=field(grains*2,recipe['layers'][3])
        strand=nap*.55+guard*.31+speck*.14
        colour=mix(mix(base,light,.65+strand*.29),dark,.08+noise/7-strand/10)
        height=strand+noise/3
        gloss=rough-strand/10
    else:
        raise ValueError(key)
    height*=recipe['depth'][index]
    def diff(axis):
        return (np.roll(height,-1,axis)-np.roll(height,1,axis))*n/(2*period)
    normal=np.stack([-diff(1),diff(0),np.ones_like(height)],axis=-1)
    normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    png(key+'-normal',normal*.5+.5)
    pocket=gaussian_filter(height,recipe['layers'][0],mode='wrap')-height
    shadow=np.exp(-np.maximum(0,pocket)/j)
    orm=png(key+'-arm',np.stack([shadow,gloss,np.broadcast_to(metal,v.shape)],axis=-1))
    src=png(key+'-colour',colour)
    linear=np.where(src<=.04045,src/12.92,((src+.055)/1.055)**2.4)
    return np.mean(linear*orm[...,0:1]*(1-orm[...,2:]),axis=(0,1)).round(7).tolist()


if __name__=='__main__':
    means={k:tile(k,i,v) for i,(k,v) in enumerate(cfg['squares'].items()) if k!='_source'}
    (paint.root/'means.json').write_text(json.dumps(means,indent=2)+'\n')
    print(means)
