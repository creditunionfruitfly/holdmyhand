"""Original seamless pigments, relief and roughness for the five-stage build."""
from pathlib import Path
import json
import sys

import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'clock'))
import maps as paint
from maps import png, mix, rgb

paint.root=Path('out/stages/miami')
paint.root.mkdir(exist_ok=True,parents=True)
cfg=paint.read('miami')
recipe=cfg['recipe']
joint=cfg['kit']['joint']


def material(key,index,spec):
    n,period,*pigments,rough,metal=spec
    low,middle,high=map(rgb,pigments)
    rng=np.random.default_rng(paint.seed+index)
    v,u=np.mgrid[:n,:n].astype('f')/n
    def field(m):
        grid=rng.standard_normal((m,m),dtype='f')
        return map_coordinates(grid,(v*m,u*m),mode='grid-wrap')
    layers=[field(f) for f in recipe['layers']]
    noise=sum(w*a for a,w in zip(layers,recipe['weights'],strict=True))
    a,b,c,d,e,f,g=layers
    sand=rng.standard_normal(u.shape,dtype='f')
    dust=(f+g+sand)/3
    norm=lambda x:np.clip(x,0,1)
    def distance(x):
        return np.abs((x+.5)%1-.5)
    def ridge(q):
        return np.exp(-q*q)
    # Broken white and oyster-coloured chips. Use wraparound stamps so a
    # single shell at the tile border has the same silhouette on both sides.
    def chips():
        shape=np.zeros_like(v)
        chip=np.zeros_like(v)
        for i in range(recipe['pebbles']):
            x,y=rng.integers(n,size=2)
            s=rng.uniform(joint/4,joint*2)*n/period
            w=int(np.ceil(2*s))
            p,q=np.mgrid[-w:w+1,-w:w+1]
            t=rng.uniform(0,np.pi*2)
            du,dv=p*np.cos(t)+q*np.sin(t),q*np.cos(t)-p*np.sin(t)
            shell=norm((s-np.sqrt(du*du+dv*dv*4))+.5)
            shell*=norm(du/2+s*.4)
            sl=(p+y)%n,(q+x)%n
            shape[sl]=np.maximum(shape[sl],shell)
            chip[sl]+=shell*rng.uniform(-1,1)
        return shape,chip
    if key=='Pavers':
        rows,cols=recipe['pavers']
        y=(v+.5/rows)*rows
        x=u*cols+.5*(y.astype(int)%2)
        gap=np.minimum(distance(x)/cols,distance(y)/rows)*period/joint
        edge=ridge(gap*1.75)
        bevel=ridge(gap*.66)
        change=rng.uniform(-1,1,size=(rows,cols))[y.astype(int)%rows,x.astype(int)%cols]
        shell,tint=chips()
        pit=norm(-g-1.5)
        body=mix(middle,high,.35+change*.25+noise*.3)
        colour=mix(body,low,edge*.78+bevel*.12+pit*.4+norm(-noise)*.1)
        colour*=1+(dust/12+tint/3)[...,None]
        h=change/6+noise/5-bevel*.7-edge/2+dust/8+shell/5-pit*.4
        gloss=rough+dust/14+edge/4+change/14-shell/6
    elif key=='Lime':
        # Wiped plaster with a few salt blisters and shallow pinholes.
        salt=norm((e+f+g)*.5-1.1)
        mark=norm(.5+noise/2)
        colour=mix(mix(middle,high,mark),low,salt/2+norm(-noise)/6)
        pits=norm(-sand-2)
        colour*=1+(dust/16-pits/6)[...,None]
        h=noise+dust/2+salt-pits*1.5
        gloss=rough+f/16+salt/5
    elif key=='Sand':
        phase=np.pi*2*(recipe['boards']*u+recipe['layers'][0]*v+.2*a+.07*b+.04*c)
        ripple=np.power(np.sin(phase)*.5+.5,2)
        shell,tint=chips()
        colour=mix(mix(middle,low,norm(-noise/2)),high,.12+ripple*.25+shell/2)
        colour*=1+(dust*.18+tint*.32)[...,None]
        h=noise+ripple*.33+shell*.33+dust/10
        gloss=rough+dust/12-tint*.15
    elif key=='Timber':
        # Alternating paint wears off the high grain on the horizontal slats.
        count=recipe['boards']
        y=(v+.5/count)*count
        gap=distance(y)*period/(count*joint)
        plank=rng.uniform(-1,1,count)[y.astype(int)%count]
        grain=map_coordinates(f,(np.mod(v+.003*a,1)*n*2,u*n/8),mode='grid-wrap')
        grain*=np.sin(np.pi*u)**2
        ring=np.sin(np.pi*(y*8+grain+noise))**2
        wear=norm(ring*.5+noise+grain*.2-.4)
        colour=mix(high,middle,.3+plank/5+grain/6+dust/10)
        colour=mix(colour,low,ridge(gap*2)+wear*.48)
        h=plank/4-ridge(gap)-ridge(gap/2)*.65+grain/8+ring/14+dust/10
        gloss=rough+wear/4+grain/16
    elif key=='Ripples':
        x,y=recipe['wind']
        # The large ridges run across the wind. Fold a second band through
        # them at a different angle. The sea program scrolls both scales.
        long=np.sin(2*np.pi*(x*u+y*v)*8+b*.8+a)
        short=np.sin(2*np.pi*(x*u-y*v)*20+c)
        h=(long+.42*short+.6*noise+.13*d+.065*e+.02*f)
        colour=mix(mix(middle,low,.4+noise*.45),high,norm(h-1)*.35)
        gloss=rough+f*.025
    elif key=='Leaf':
        veins=np.sin((v-u+noise/12)*np.pi*recipe['warp'])
        colour=mix(mix(middle,high,noise+.22+veins/10),low,.18+norm(-noise)/2)
        h=noise/2+veins/20+e/10
        gloss=rough+veins/10+noise/6
    elif key=='Weave':
        weft,warp=np.cos(np.pi*recipe['warp']*v),np.sin(np.pi*recipe['warp']*u)
        h=np.maximum(weft,warp)+noise/4+dust/10
        colour=mix(mix(middle,high,h*.65),low,-h)
        gloss=rough-h/10+dust/16
    else:
        raise ValueError(key)
    h*=recipe['depth'][index]
    def diff(axis):
        return (np.roll(h,-1,axis)-np.roll(h,1,axis))*n/(2*period)
    normal=np.stack([-diff(1),diff(0),np.ones_like(h)],axis=-1)
    normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    png(key+'-normal',normal*.5+.5)
    shadow=np.maximum(0,gaussian_filter(h,recipe['layers'][0],mode='wrap')-h)
    ao=np.exp(-shadow/joint)
    orm=png(key+'-arm',np.stack([ao,gloss,np.full_like(h,metal)],axis=-1))
    src=png(key+'-colour',colour)
    linear=np.where(src<=.04045,src/12.92,((src+.055)/1.055)**2.4)
    return np.mean(linear*orm[...,0:1]*(1-orm[...,2:]),axis=(0,1)).round(7).tolist()


if __name__=='__main__':
    means={k:material(k,i,v) for i,(k,v) in enumerate(cfg['squares'].items()) if k!='_source'}
    (paint.root/'means.json').write_text(json.dumps(means,indent=2)+'\n')
    print(means)
