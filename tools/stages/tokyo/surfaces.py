"""Sheet, wet asphalt, glazed cladding and overlapping enamel scales."""
from pathlib import Path
import json
import sys
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from posters import cfg, recipe, sheet

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'clock'))
import maps as paint
from maps import mix, png, rgb

paint.root=Path('out/stages/tokyo')
paint.root.mkdir(exist_ok=True,parents=True)


def material(key,index,spec):
    n,period,dark,tint,pale,rough,metal=spec
    dark,tint,pale=map(rgb,(dark,tint,pale))
    v,u=np.mgrid[:n,:n].astype('f')/n
    rng=np.random.default_rng(paint.seed+index)
    if key=="Panel":
        image=sheet(n)
        colour=np.where(image<=.0031308,12.92*image,1.055*image**(1/2.4)-.055)
        h=np.zeros_like(u)
        gloss=h+rough
    else:
        def field(m):
            grid=rng.standard_normal((m,m),dtype='f')
            return map_coordinates(grid,(v*m,u*m),mode='grid-wrap')
        layers=[field(f) for f in recipe['layers']]
        noise=sum(w*a for a,w in zip(layers,recipe['weights'],strict=True))
        a,b,c,d,e,f,g=layers
        grain=rng.standard_normal(u.shape,dtype='f')
        if key=="Rain":
            # Micro-pits and grit rise through standing water.
            water=np.clip(.5-a-b/2-c/4-d/8,0,1)
            chip=np.maximum(0,g+grain-2)
            base=mix(tint,pale,chip/4)
            colour=mix(base,dark,water/2+noise/3)*(1+grain[...,None]/8)
            h=((d+e+f+g+grain)/4+chip/4)*(1-water)+noise/2
            gloss=rough+(1-water)*(1+e/4+f/4)/3-water/8
        elif key=="Tile":
            rows,cols=recipe['tiles']
            x,y=u*cols,v*rows
            grout=np.minimum(abs((x+.5)%1-.5),2*abs((y+.5)%1-.5))
            seam=np.exp(-np.square(grout*period/(cols*cfg['kit']['joint'])))
            ceramic=rng.uniform(size=(rows,cols))[(y.astype(int),x.astype(int))]
            h=ceramic/4-seam+e/16+grain/32
            colour=mix(mix(tint,pale,ceramic/2+noise/4),dark,seam)
            gloss=rough+f/16+seam/4
        elif key=="Fin":
            rows,cols=recipe['scales']
            # Offset every other row. Each scallop catches a thin rim.
            x,y=u*cols,v*rows
            ring=np.zeros_like(x)
            h=np.zeros_like(x)
            for phase in (0,1):
                y0=(y+phase)%2-1
                x0=(x+phase*.5)%1-.5
                shell=y0-.5+2*x0*x0
                ring=np.maximum(ring,np.exp(-np.square(shell*cols)))
                h+=np.clip(-shell*rows,0,1)*np.clip(1+shell,0,1)
            colour=mix(mix(dark,tint,h+noise/2),pale,ring/2+e/8)
            gloss=rough-ring/8+f/16
        else:
            raise ValueError(key)
        h*=recipe['depth'][index]
    def slope(axis):
        return (np.roll(h,-1,axis)-np.roll(h,1,axis))*n/(2*period)
    normal=np.stack([-slope(1),slope(0),np.ones_like(h)],axis=-1)
    normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    png(key+'-normal',normal*.5+.5)
    shadow=np.maximum(0,gaussian_filter(h,recipe['layers'][0],mode='wrap')-h)
    ao=np.exp(-shadow/cfg['kit']['joint'])
    orm=png(key+'-arm',np.stack([ao,gloss,np.full_like(h,metal)],axis=-1))
    src=png(key+'-colour',colour)
    linear=np.where(src<=.04045,src/12.92,((src+.055)/1.055)**2.4)
    return np.mean(linear*orm[...,0:1]*(1-orm[...,2:]),axis=(0,1)).round(7).tolist()


if __name__=='__main__':
    means={k:material(k,i,v) for i,(k,v) in enumerate(cfg['squares'].items()) if k!='_source'}
    (paint.root/'means.json').write_text(json.dumps(means,indent=2)+'\n')
    print(means)
