"""The Long Way Home. Metric wraparound surfaces for the air and the observatory."""
import json
import sys
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"clock"))
import maps as paint
from maps import png,mix,rgb

paint.root=Path("out/stages/flight")
paint.root.mkdir(exist_ok=True,parents=True)
cfg=paint.read("flight")
art=cfg["recipe"]
tau=np.float32(np.pi*2)


def clamp(x):
    return np.clip(x,0,1)


def fraction(x):
    return x-np.floor(x)


def bevel(x):
    x=clamp(x)
    return x*x*(3-2*x)


def surface(key,index,spec):
    n,w,low,middle,high,rough,metal=spec
    dark,body,bright=map(rgb,(low,middle,high))
    rng=np.random.default_rng(paint.seed+index)
    v,u=(np.mgrid[:n,:n].astype("f")+.5)/n
    grid=art["grid"]
    scale=art["fine"]
    pitch=art["broad"]
    wear=art["wear"]
    width=art["gutter"]
    dust=art["grain"]
    creased=art["crease"]
    rim=art["corner"]
    jitter=art["rivet"]

    def field(y,x=None):
        buf=rng.standard_normal((y,x or y),dtype="f")
        return map_coordinates(buf,(v*y,u*(x or y)),mode="grid-wrap")

    def stripe(x,lines,width):
        return bevel(1-abs(fraction(x*lines+.5)-.5)/width)

    def button(x,y,size):
        return bevel(1-np.hypot(fraction(x+.5)-.5,fraction(y+.5)-.5)/size)

    grit=field(scale)+field(n//2)
    wash=field(pitch)+field(grid)/2
    tone=wash*wear+dust*grit
    gloss=rough+dust*tone
    if key in ("Tape","Sail"):
        yarn=art["twill"]
        side=field(grid,scale)
        fibre=np.sin(tau*u*yarn)*np.cos(tau*v*yarn)
        if key=="Tape":
            rib=stripe(v,grid,width*2)
            knot=np.sin(tau*(u+v)*yarn)*np.sin(tau*(u-v)*yarn)
            twill=fibre*creased+knot+side/2
            height=twill-rib
            tone+=dust*(side+twill)+creased*twill-rib*wear
            gloss+=wear*knot
        else:
            grain=stripe(u,scale,width*grid)+stripe(v,scale,width*grid)
            seams=stripe(u,pitch,width)+stripe(v,pitch,width)
            folds=field(grid,pitch)+field(pitch,grid)
            ridge=np.exp(-np.abs(folds)/creased)
            height=folds/2+ridge*creased-seams*creased+grain*dust+grit*jitter
            tone+=height*wear+grain*dust-seams*creased
            gloss+=wear*(ridge+grain/2)
    elif key=="Alloy":
        cut=field(n//2,grid)
        marks=stripe(u,pitch,jitter)
        height=grit*dust+cut-marks
        tone+=cut*wear-marks*creased
        gloss+=cut*dust
    elif key=="Foil":
        x=u+field(grid)*width
        y=v+field(grid)*width
        seams=stripe(u,pitch,width)+stripe(v,pitch,width)
        roll=field(grid,pitch)+field(pitch,grid)+np.sin(tau*x*pitch)*np.cos(tau*y*grid)
        lip=1-np.abs(fraction(roll)-.5)*2
        tooth=field(grid*pitch,grid)
        height=roll*creased+lip*creased+tooth*wear+grit*dust-seams
        tone+=lip*creased+height*wear-seams*creased
        gloss+=dust*tooth
    elif key in ("Amber","Cell"):
        # Truncated solar wafers. A deep rebate at every edge
        # also catches the highlight from the opposite blanket.
        x,y=fraction(u*grid),fraction(v*grid)
        a,b=np.abs(x-.5),np.abs(y-.5)
        well=np.minimum(.5-np.maximum(a,b),1-rim-a-b)
        edge=bevel((width-well)/jitter)
        border=bevel((width*2-well)/jitter)-edge
        via=stripe(u,grid*art["bus"],width)
        trace=stripe(v,grid*art["trace"],width*grid)
        cells=rng.random((grid,grid),dtype="f")[(v*grid).astype(int),(u*grid).astype(int)]
        height=border+via-edge*2+trace*dust+grit*jitter
        tone=tone/2+(cells-.5)+border+via+trace*wear-edge
        gloss+=edge*creased+via*dust
        metal*=1-edge*creased
    elif key in ("Fairing","Shield"):
        # Rebate, paint lip, corner fasteners, oxidation and drainage.
        rows=grid if key=="Shield" else pitch
        y=fraction(v*rows)
        x=fraction(u*rows+np.floor(v*rows)/2)
        dx,dy=np.abs(x-.5),np.abs(y-.5)
        groove=.5-np.maximum(dx,dy)
        recess=bevel((width-groove)/jitter)
        lip=bevel((width*2-groove)/jitter)-recess
        socket=button(dx+rim-.5,dy+rim-.5,width)
        slot=stripe(u,art["vent"]*rows,wear*2)
        vent=bevel((rim-dx)/width)*bevel((rim-dy)/jitter)*slot
        worn=bevel(wash+grit-1)*lip
        height=dust*wash+grit*jitter+lip*wear-recess-socket*creased-vent
        tone+=lip*wear-recess-worn*creased-socket-vent
        gloss+=recess*wear-worn*dust
    else:
        raise ValueError(key)
    height*=art["depth"][index]
    colour=mix(mix(body,dark,-tone),bright,tone)
    def slope(axis):
        return (np.roll(height,-1,axis)-np.roll(height,1,axis))*n/(2*w)
    normal=np.stack([-slope(1),slope(0),np.ones_like(height)],axis=-1)
    normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    png(key+"-normal",normal*.5+.5)
    pocket=gaussian_filter(height,pitch,mode="wrap")-height
    shadow=np.exp(-np.maximum(0,pocket)/cfg["kit"]["joint"])
    orm=png(key+"-arm",np.stack([shadow,np.clip(gloss,wear,1),np.broadcast_to(metal,v.shape)],axis=-1))
    src=png(key+"-colour",colour)
    linear=np.where(src<=.04045,src/12.92,((src+.055)/1.055)**2.4)
    return np.mean(linear*orm[...,0:1]*(1-orm[...,2:]),axis=(0,1)).round(7).tolist()


if __name__=="__main__":
    means={k:surface(k,i,v) for i,(k,v) in enumerate(cfg["squares"].items()) if k!="_source"}
    (paint.root/"means.json").write_text(json.dumps(means,indent=2)+"\n")
    print(means)
