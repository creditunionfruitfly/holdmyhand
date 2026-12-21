"""Resolve the same three physical depth intervals as shaders/creek.slang.

Only used for the path-traced study. Bake a single phase on a metre grid so
secondary rays see the same curls and transmittance as the camera.
"""
import numpy as np
import bpy


def frac(v):
    return v-np.floor(v)


def unit(v):
    return np.clip(v,0,1)


def blend(a,b,t):
    return a+(b-a)*t


def smooth(x):
    f=unit(x)
    return f*f*(3-2*f)


def ramp(a,b,t):
    return smooth((t-a)/(b-a))


def field(cfg,hazards,course,clock,sign,station,ident,layer):
    def noise(a,b,c=0):
        x=frac(a*clock['grain'])
        y=frac(b*clock['rim'])
        z=frac(c*clock['ripple'])
        r=clock['reach']
        t=x*(y+r)+y*(z+r)+z*(x+r)
        return frac(((x+t)+(y+t))*(z+t))

    def veil(x,y):
        u,v=smooth(frac(x)),smooth(frac(y))
        a,b=np.floor(x),np.floor(y)
        return blend(blend(noise(a,b),noise(a+1,b),u),
                     blend(noise(a,b+1),noise(a+1,b+1),u),v)

    wind=cfg['motion']
    air=cfg['look']
    kit=cfg['kit']
    gas=cfg['combustion']
    fade=gas['escape']
    curl=gas['curl']
    radius=wind['fireline']
    height=wind['flameHeight']
    band=hazards['bandDepth']
    span=hazards['flameSpan']
    cell=span/wind['plumes']
    rail=kit['rail']
    pitch=kit['joint']
    drift=air['crosswind']*wind['breathe']/course['cadence']
    period=wind['breathe']*course['takeSpeed']/course['cadence']
    phase=(station-cfg['join'][0])/period
    key=ident+layer*rail
    limit=radius+rail
    x=np.arange(-limit+pitch/2,limit,pitch,dtype='f')[None,:]
    z=np.arange(pitch/2,2*height,pitch,dtype='f')[:,None]
    h=z/height
    a=x-h*h*drift*curl
    b=(z-phase*gas['rise'])/2
    column=veil(a/band,ident)
    bundle=veil(a/cell,key)
    eddy=veil((a+key)/band,(b-key)/band)-.5
    plume=veil((a+eddy*band+key)/cell,(b-eddy*band+key)/cell)
    fold=plume-.5+eddy
    warp=curl*band*fold
    along=(x+warp*unit(h)+pitch*(2*column-1))*sign
    edge=np.minimum(radius-abs(along),np.maximum(along,-along-span))
    w=cell+pitch
    warmth=ramp(-band-w,w,edge)
    u=a+warp
    v=b+eddy*cell
    thread=veil((u-key)*2/cell,(v-key)*2/cell)-.5
    silk=veil((u+thread*cell/2+key)*4/cell,(v+plume*cell/2+key)*4/cell)-.5
    wisp=veil((u+silk*cell/4)*8/cell,(v+thread*cell/4)*8/cell)-.5
    detail=thread+(silk+wisp)/2
    root=ramp(-w,w,edge+cell*(bundle-.5))
    coals=unit((column+bundle)/2+fold*curl)
    ash=(1-ramp(.5,2,h))*smooth(h/curl)*warmth
    smoke=ash*unit(.5+fold+detail/2)*np.sqrt(gas['veil'])
    jet=coals-.5+plume+eddy/2+detail*air['fill']
    temperature=jet*root-h
    soft=2*pitch/cell
    heat=ramp(-soft,soft,temperature)*root
    core=unit(temperature+curl*unit(1-h)/2)

    # Follow a curling cinder in each cell from ignition to the top.
    step=2*radius/wind['sparkCount']
    t=unit(h/(1+fade))
    coord=(x-t*t*drift)/step
    cell_id=np.floor(coord)
    launch=noise(cell_id,key,1)
    size=noise(key,1,cell_id)
    age=frac(phase*gas['rise']/(height*(1+fade))*(1+launch)+size)
    dx=(frac(coord)-.5+(launch-.5)/2)*step
    dz=(t-age)*height*(1+fade)*fade
    r=pitch*(.5+size)
    spark=(1-smooth(np.hypot(dx,dz)/np.maximum(pitch,r)))
    spark*=warmth*smooth(age/fade)*(1-age)*unit(r/pitch)**2
    halo=warmth*unit(1-h)**2*fade

    # Keep radiance and opacity separate. In the graph the emission
    # adds to a transparent closure with the remaining transmittance.
    energy=cfg['palette']['Wick'][2]
    colours=cfg['ink']
    image=np.empty((*heat.shape,4),'f')
    for k in range(3):
        tint=gas['vermilion'][k]
        heart=colours['heart'][k]
        soot=blend(colours['char'][k],air['smoke'][k],unit(.5+eddy+detail))
        coal=blend(tint,air['flame'][k],core**2)
        hot=blend(coal,heart,core**5)*energy*(fade+core)
        image[:,:,k]=blend(soot*smoke,hot,heat)+tint*halo+heart*energy*cfg['cloud']['gain']*spark
    image[:,:,3]=(1-smoke)*(1-heat)
    assert np.isfinite(image).all()
    return image,limit,height*2


def draw(cfg,read):
    hazards=read('hazards')['australia']
    clock=read('temple')['look']
    course=read('performance')['course']
    # Keep the charcoal knots and the deflected stems in the pack.
    # Fold the export guides away under the gas, as the player does.
    wick=bpy.data.materials['Ember Wick'].node_tree
    wick.links.new(wick.nodes.new('ShaderNodeBsdfTransparent').outputs[0],
                   wick.nodes.get('Material Output').inputs[0])
    layers=cfg['combustion']['layers']
    for gate,(sign,y) in enumerate(cfg['motion']['fronts']):
        ident=cfg['motion']['fireline'] if gate else hazards['flameSpan']
        for layer in range(layers):
            name=f'Plume-{gate}-{layer}'
            rgba,x,z=field(cfg,hazards,course,clock,sign,y,ident,layer)
            h,w,_=rgba.shape
            pic=bpy.data.images.new(name,w,h,alpha=True,float_buffer=True)
            pic.colorspace_settings.name='Non-Color'
            pic.alpha_mode='CHANNEL_PACKED'
            pic.pixels.foreach_set(rgba.ravel())
            pic.update()
            mat=bpy.data.materials.new(name)
            mat.use_nodes=True
            tree=mat.node_tree
            new=tree.nodes.new
            link=tree.links.new
            sampler=new('ShaderNodeTexImage')
            sampler.image=pic
            sampler.extension='EXTEND'
            transmit=new('ShaderNodeBsdfTransparent')
            emit=new('ShaderNodeEmission')
            add=new('ShaderNodeAddShader')
            link(sampler.outputs[1],transmit.inputs[0])
            link(sampler.outputs[0],emit.inputs[0])
            link(transmit.outputs[0],add.inputs[0])
            link(emit.outputs[0],add.inputs[1])
            link(add.outputs[0],tree.nodes.get('Material Output').inputs[0])
            mesh=bpy.data.meshes.new(name)
            mesh.from_pydata([(-x,0,0),(x,0,0),(x,0,z),(-x,0,z)],[],[(0,1,2,3)])
            uv=mesh.uv_layers.new()
            for j,pair in enumerate([(0,0),(1,0),(1,1),(0,1)]):
                uv.data[j].uv=pair
            mesh.materials.append(mat)
            sprite=bpy.data.objects.new(name,mesh)
            bpy.context.scene.collection.objects.link(sprite)
            sprite.location.y=y+hazards['bandDepth']*(.5-(layer+.5)/layers)
