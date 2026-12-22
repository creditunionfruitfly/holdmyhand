"""Tileable Admiralty materials. Run outside Blender with NumPy and SciPy."""
from pathlib import Path
import json
import sys

import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'clock'))
import maps as paint
from maps import png, mix, rgb

paint.root=Path('out/stages/neva')
paint.root.mkdir(exist_ok=True,parents=True)
cfg=paint.read('neva')
r=cfg['recipe']
joint=cfg['kit']['joint']


def clamp(z):
    return np.clip(z,0,1)


def rim(z):
    return np.exp(-z*z)


def dist(z):
    return np.abs((z+.5)%1-.5)


def surface(key,index,spec):
    n,w,*colours,rough,metal=spec
    black,base,white=map(rgb,colours)
    rng=np.random.default_rng(paint.seed+index)
    v,u=np.mgrid[:n,:n].astype('f')/n

    def field(y,x=None):
        x=x or y
        grid=rng.standard_normal((y,x),dtype='f')
        return map_coordinates(grid,(v*y,u*x),mode='grid-wrap')

    fields=[field(f) for f in r['layers']]
    a,b,c,d,e,f,g=fields
    noise=sum(x*y for x,y in zip(fields,r['weights'],strict=True))
    speck=rng.standard_normal(u.shape,dtype='f')
    dust=(speck+g)/2
    grain=r['thread']
    rain=field(r['layers'][0],r['metal'])
    glint=0
    if key in ('Flags','Rose'):
        # Feldspar, black mica and quartz have different crystal sizes.
        # The weathered arris is one continuous relief across each mortar joint.
        mica=clamp((g+speck/2+e/4-1)*2)
        quartz=clamp((-f-speck/2-d/3-1)*2)
        flesh=clamp((e+f/3+c/5+.3)*.6)
        offset=0
        seam=0
        if key=='Flags':
            x,y=r['slabs']
            warp=g*joint/(w*8)
            row=np.floor(v*y+warp*y)
            vertical=u+row/(2*x)+warp
            offset=rng.uniform(-.085,.085,(y,x))[row.astype(int)%y,np.floor(vertical*x).astype(int)%x]
            dx=dist(vertical*x)*w/x
            dy=dist((v+warp)*y)*w/y
            edge=np.minimum(dx,dy)/joint
            seam=rim(edge*1.7)
            glint=.13*rim((edge-1)*2)
        colour=mix(base,black,.023+mica*.67+dust*.12-flesh*.08-noise*.14)
        colour=mix(colour,white,quartz*.53+flesh*.09+noise*.06)
        colour*=1+(offset-seam*.66+glint+noise/13)[...,None]
        height=noise/8+.037*(dust+quartz-mica)-seam
        gloss=rough+.11*(quartz-mica+dust/2)+seam*.33+noise/10
        if key=='Flags':
            gloss-=.15*clamp(1-2*(noise+c/4))
    elif key in ('Copper','Enamel','Gilt'):
        # Warm metal peeks out through the cool patina. Pick out the worn lips.
        wash=a/3+b/6+noise+rain/4
        islands=clamp((wash+.27)*2)
        rimlight=rim(9*(wash+.19))
        beaten=field(grain)
        colour=mix(black,base,.52+.55*islands+noise/4+dust/8)
        wear=clamp((wash-.55)*2+dust/7)
        colour=mix(colour,white,wear+rimlight/4)
        if key=='Gilt':
            metal=metal*(1-clamp(-noise-.64))
        elif key=='Copper':
            # Most of the casting has gone green. Pick up only the
            # highest scratches of burnished copper on its ridges.
            oxide=mix(black,base,.85+wash/6+dust/8)
            colour=mix(oxide,white,clamp((e+g/3+wash-2.06)*.22))
            metal=clamp(metal+rimlight/7-(1-islands)*.17)
            wear*=.28
        gloss=rough+noise/15-wear/5-rimlight/10+dust/20
        height=beaten/7+noise/3-rimlight*.19+islands/2
    elif key=='Oak':
        # End checks, two rows of fasteners, raised grain and seams.
        boards=r['boards']
        row=np.floor(v*boards)
        phase=dist(v*boards)/boards*w
        split=rim(phase*2/joint)
        grainline=field(grain,r['layers'][0])
        shake=field(grain*2,r['layers'][1])
        scar=clamp(shake+grainline/3-1.4)
        arc=rim((c+.1)*2)*rim(3*b)
        wave=np.sin(np.pi*(grain*v+noise+grainline/4+arc*2))
        board=rng.uniform(-.15,.15,boards)[row.astype(int)%boards]
        peg=dist(2*u+.5)*w/2
        dr=np.hypot(peg,phase-joint*3)
        mark=rim(dr/joint)
        cap=rim(dr*2/joint)
        colour=mix(mix(base,white,.17+board+wave/16+grainline/7+noise/3),black,
                   .09+split*.81+scar/2+arc/4-dust/14+mark)
        colour=mix(colour,white,cap*.7)
        height=wave/17+grainline/11+noise/6+board-split-scar/2-mark/2
        gloss=rough+split/3+scar/7-cap/4+grainline/18+noise/5
    elif key=='Canvas':
        warp=np.sin(np.pi*grain*u)
        woof=np.sin(np.pi*grain*v)
        cross=(1+warp)*(1-woof)
        weave=clamp(cross/2)
        colour=mix(mix(black,base,.81+dust/6+noise/9),white,.6*weave)
        height=weave+noise/5
        gloss=rough+cross/28
    elif key=='Stucco':
        grime=clamp(a*.2+rain*.28-.21)
        chip=clamp(f*.3+e*.16+dust/7-.4)
        colour=mix(mix(base,white,.54+noise/4+dust/7),black,grime+chip*.6)
        height=noise/4+e/12+dust/16-chip
        gloss=rough+grime/10+chip/10
    elif key=='Lime':
        leaf=np.cos(np.pi*(u*r['metal']+v*r['layers'][1]+noise*.42))
        colour=mix(mix(black,base,.55+e/4+noise*.5),white,.23+noise*.45+leaf/9)
        height=leaf/10+noise/2+e/14
        gloss=rough+e/15
    elif key=='Foam':
        # The red and green channels separate spray from froth.
        crest=clamp(.47+noise/2+dust/7)
        colour=mix(mix(black,base,2*crest),white,crest*2-1)
        height=noise+g/15
        gloss=rough+e/5
    else:
        raise ValueError(key)
    height*=r['depth'][index]
    def slope(axis):
        return (np.roll(height,-1,axis)-np.roll(height,1,axis))*n/(2*w)
    normal=np.stack([-slope(1),slope(0),np.ones_like(height)],axis=-1)
    normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    png(key+'-normal',normal*.5+.5)
    pocket=gaussian_filter(height,r['layers'][0],mode='wrap')-height
    shadow=np.exp(-np.maximum(0,pocket)/joint)
    orm=png(key+'-arm',np.stack([shadow,gloss,np.broadcast_to(metal,v.shape)],axis=-1))
    src=png(key+'-colour',colour)
    linear=np.where(src<=.04045,src/12.92,((src+.055)/1.055)**2.4)
    return np.mean(linear*orm[...,0:1]*(1-orm[...,2:]),axis=(0,1)).round(7).tolist()


if __name__=='__main__':
    means={k:surface(k,i,v) for i,(k,v) in enumerate(cfg['squares'].items()) if k!='_source'}
    (paint.root/'means.json').write_text(json.dumps(means,indent=2)+'\n')
    print(means)
