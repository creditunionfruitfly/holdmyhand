"""Seamless material triples and the hand-lettered Electric Rain atlas."""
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
        elif key=="Cedar":
            # Periodic longitudinal grain bending around knots, and
            # staggered planks with darker joints at the end of each run.
            boards,rings,_,_=recipe['stripes']
            x=u*boards
            y=v+(x.astype(int)%2)/2
            px,py=x%1-.5,y%1-.5
            knot=np.exp(-((px*4)**2+(py*9)**2))
            line=u*rings+3*a+b+e/8+knot*2
            fibre=np.sin(2*np.pi*line)*.5+.5
            stain=rng.uniform(size=boards)[x.astype(int)]
            distance=np.minimum((.5-abs(px))/boards,.5-abs(py))*period
            seam=np.exp(-(distance*2/cfg['kit']['joint'])**2)
            colour=mix(mix(tint,pale,stain/2+fibre/3+f/16),dark,seam+knot/2+noise/6)
            h=fibre/4+grain/12+stain/4-seam
            gloss=rough+noise/12+fibre/20+seam/3
        elif key=="Twill":
            nthreads=recipe['stripes'][2]
            x,y=u*nthreads,v*nthreads
            warp,weft=np.cos(x*np.pi*2),np.cos(y*np.pi*2)
            # Two over, two under. Cosine weights keep the change
            # of direction continuous through the normal-map seam.
            cross=np.cos((x+y)*np.pi/2)
            h=(warp+weft+cross*(warp-weft))/4+grain/16+noise/3
            colour=mix(mix(tint,pale,h/2),dark,noise/10-h/8+grain/16)
            gloss=rough+h/8+noise/12
        elif key=="Lacquer":
            chip=np.maximum(0,g+grain-2)
            enamel=np.clip(.6+noise/2-f/8,0,1)
            h=(f+g+grain)/3-chip
            colour=mix(mix(tint,pale,enamel/2),dark,chip/4+noise/10)
            gloss=rough+noise/9+chip/7+e/24
        elif key=="Walk":
            rows,cols=recipe['pavers']
            y=v*rows
            x=u*cols+(y.astype(int)%2)*.5
            ax,ay=x%1-.5,y%1-.5
            sx=(.5-abs(ax))/cols
            sy=(.5-abs(ay))/rows
            dist=np.minimum(sx,sy)*period
            mortar=np.exp(-(dist/cfg['kit']['joint'])**2)
            edge=np.exp(-(dist*2/cfg['kit']['joint'])**2)
            stone=rng.uniform(size=(rows,cols))[y.astype(int),x.astype(int)%cols]
            wet=np.clip(.5+noise/2+stone/2,0,1)
            colour=mix(mix(tint,pale,stone*.52+g/12+grain/12),dark,
                       edge+wet/5+noise/6)
            h=stone/4-mortar+(e+g+grain)/24
            gloss=rough+edge/3+g/24-wet/7
        elif key=="Steel":
            marks=recipe['stripes'][3]
            brush=rng.standard_normal((marks,recipe['layers'][0]),dtype='f')
            tool=map_coordinates(brush,(v*marks,u*brush.shape[1]),mode='grid-wrap')
            water=np.clip(noise*.5,0,1)
            h=tool/3+grain/12
            colour=mix(mix(tint,pale,.41+h/6),dark,noise/7+grain/28)
            gloss=rough+h/8+grain/24-water/6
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
    keys=[k for k in cfg['squares'] if k!='_source']
    assert len(keys)==len(recipe['depth'])
    means={k:material(k,i,cfg['squares'][k]) for i,k in enumerate(keys)}
    (paint.root/'means.json').write_text(json.dumps(means,indent=2)+'\n')
    print(means)
