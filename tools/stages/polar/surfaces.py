"""Blue Passage. Paint the wraparound tiles and measure their diffuse returns."""
from pathlib import Path
import json
import sys
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.spatial import cKDTree

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'clock'))
import maps as paint
from maps import png,mix,rgb

paint.root=Path('out/stages/polar')
paint.root.mkdir(exist_ok=True,parents=True)
cfg=paint.read('polar')
r=cfg['recipe']
joint=cfg['kit']['joint']


def clamp(x):
    return np.clip(x,0,1)


def rim(x):
    return np.exp(-x*x)


def dist(x):
    return np.abs(x-np.floor(x+.5))


def surface(key,index,spec):
    n,w,*colours,rough,metal=spec
    black,base,white=map(rgb,colours)
    rng=np.random.default_rng(paint.seed+index)
    v,u=np.mgrid[:n,:n].astype('f')/n

    def field(y,x=None):
        y,x=min(y,n//2),min(x or y,n//2)
        grid=rng.standard_normal((y,x),dtype='f')
        return map_coordinates(grid,(v*y,u*x),mode='grid-wrap')

    def fracture(scale,x,y):
        # On the torus two nearest nuclei define a branching crack.
        # Continuous low-frequency offsets bend the fracture planes.
        centres=rng.random((scale**2,2))
        lattice=cKDTree(centres,boxsize=1)
        delta,idx=lattice.query(np.stack([x,y],axis=-1),k=2)
        return (delta[...,1]-delta[...,0])*scale,centres[idx[...,0],1]

    layers=[field(num) for num in r['layers']]
    a,b,c,d,e,f,g=layers
    noise=sum(x*y for x,y in zip(layers,r['weights'],strict=True))
    speck=rng.standard_normal(u.shape,dtype='f')
    dust=(speck+g)/2
    fine=(e+2*f+g)/4
    glint=clamp(dust+fine-1)
    p=r['cleavage']
    if key=='Firn':
        # Raised windward lips with a crumbly shadow just downwind.
        wave=r['flutes']*v+2*u+.23*a+.11*b+.064*c+.017*d
        cut=rim(dist(wave)*11)
        curl=rim(dist(wave+.12)*9)
        s=field(2*p,r['layers'][0])
        land=clamp(.54+b*.15+.12*a-.15*s)
        shadow=(.24*cut-.31*curl)*land
        body=.73+noise*.31+fine*.08+glint*.5-shadow
        colour=mix(mix(black,base,body),white,.22+noise*.27+fine*.05+glint*.4)
        height=.4*noise+.17*s-shadow+.035*dust+.056*fine
        gloss=rough+clamp(noise+.62)*.11-.23*glint-.12*cut
    elif key in ('Blue','Rime','Glaze'):
        # Sediment lines and bands of trapped air curve through the ice.
        # Most fracture branches are worn away on the flat running strip.
        strain=key=='Rime'
        floor=key=='Glaze'
        y=v+(.02 if strain else .06)*a+.011*b+.0012*d
        x=u+.017*b+.013*a+.002*c
        q,tone=fracture(p if strain else p//2,x,y) # warped continuous field
        # Wear through the connected network. Keep narrow, interrupted
        # branches at the edge of the deposits, never a tiled honeycomb.
        wear=clamp(.41+field(5)*.37+c*.14+d*.09)
        weight=(.68 if strain else .41)*wear
        facet=clamp(noise+.55+weight*tone/3)
        large=rim(q*(24 if strain else 31))*weight
        cell=rim(q*7)*weight
        ripple=y*p+2*x+.031*c
        seam=rim(dist(ripple)*14)
        # The oblique lines meet their own ends on the opposite edge.
        if p%3:
            raise ValueError('The band needs whole repeats')
        band=rim(dist(y*(p//3)+x+.013*c+.19)*6)
        bubbles=clamp(dust+e*.33+band-1.7)
        crystal=clamp(.13+field(p,3*p)*.12+f*.066)
        weather=clamp(.22+a/4+b/6+c/9)
        whitecut=clamp(large-cell*.15)
        if floor:
            skates=rim(dist(3*u-v+a*.083+noise*.046)*70)*weather
            damp=clamp(.51+b*.3+c*.08)
            colour=mix(black,base,.62+facet*.41-cell*.38)
            colour=mix(colour,white,clamp(.13+noise*.23+skates+large*.49+seam*.11+bubbles*.67))
            height=crystal/2+noise/5+fine/38+cell/6-whitecut*.48-skates*.62
            gloss=rough+.23*damp+.17*large+.19*bubbles+.044*dust
        else:
            flakes=clamp((noise+.22*fine+.1*dust-.025)*1.12)
            colour=mix(black,base,.51+facet*.46+noise*.16-.36*cell+.18*crystal)
            colour=mix(colour,white,whitecut*.9+bubbles*.7+weather*(seam*.5+band*.36)
                       +(.57 if strain else .2)*flakes+.09*fine)
            shift=field(p,3*p)
            if strain:
                # Stretch the outer skin down the broken cliff.
                flow=field(3,4*p)
                colour=mix(colour,white,clamp(.1+shift*.13+flow*.12+.09*a))
            else:
                # Fine rising lines of clouded air inside clear ice.
                rings=rim(dist(y*(p//3)+x+.013*c+.12)*14)
                colour=mix(colour,base,.3)
                colour=mix(colour,white,(.28*rings+.035*shift)*weather)
            height=noise/3+shift*.11+fine/21+whitecut*.23-cell*.4+weather*band*.14
            gloss=rough+flakes*.31+large*.19+glint*.31+noise*.08
    elif key=='Andesite':
        q,tone=fracture(p,u+.019*a+.004*c,v+.013*b+.005*c)
        stripe=rim(dist(v*p-4*u+noise*.35)*7)
        fissure=rim(q*14)*clamp(.31+a*.53+c*.22)
        sulphur=clamp((-noise+fine*.31+g/9-.4)*2)
        mineral=clamp(noise+d/4+fine*.36+dust*.14+stripe*.21-.51)
        colour=mix(black,base,.61+noise*.51+tone*.36-fissure*.61)
        colour=mix(colour,white,mineral*.65+stripe*.2+.12*sulphur+.3*glint)
        colour[...,1]+=sulphur*.027
        height=noise+tone*.17+mineral/4-fissure/3+fine*.13
        gloss=rough+noise*.15+fine/6+fissure*.23
    elif key=='Plumage':
        quill=r['barbs']
        strand=quill*(v*.5+.009*b+.003*d)+2*u
        row=np.floor(strand)
        z=dist((u+.007*b)*quill+row/2)
        vane=rim(dist(strand+z*z)*6)
        pith=rim(19*z)
        tip=np.cos(2*np.pi*(v*r['thread']-2*z+noise*.53))
        value=.75+.19*noise-.08*vane+.04*pith+.056*tip
        colour=mix(mix(black,base,value),white,.46+value/4)
        height=value-.13*vane+.073*tip
        gloss=rough+vane*.091-tip*.033+noise*.076
    elif key=='Duck':
        x,y=np.cos(2*np.pi*r['thread']*u),np.cos(2*np.pi*r['thread']*v)
        yarn=(x+y+x*y)/3
        colour=mix(mix(black,base,.73+yarn*.16+noise*.14),white,.48+noise*.19)
        height=yarn+noise*.4
        gloss=rough+noise*.076-yarn/13
    elif key=='Spume':
        spray=clamp(.48+noise*.52+fine*.19+dust*.07)
        colour=mix(mix(black,base,spray*2),white,spray*2-1)
        height=noise+fine*.17
        gloss=rough+fine*.07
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
