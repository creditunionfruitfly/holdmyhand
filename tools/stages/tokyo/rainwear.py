"""Twelve original costumes. Assign weights as we construct each panel."""
from contextlib import contextmanager
from pedals import *
import atelier as a

cuff,mid,rib,hem=spec['coat']
J=joint
S=city['kit']['shaftSides']
step=city['kit']['curb']


def shade(colour,value=1):
    rgb=city['ink'][colour] if isinstance(colour,str) else colour
    return tuple(min(1,v*value) for v in rgb)


def blend(one,two,t):
    w=ease(t)
    return {one:1-w,two:w}


def fabrics():
    for name,rough,metal in spec['materials']:
        mat=a.bpy.data.materials.new('Cross '+name)
        mat.use_nodes=True
        mat.use_backface_culling=False
        bs=mat.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value=(1,1,1,1)
        bs.inputs['Roughness'].default_value=rough
        bs.inputs['Metallic'].default_value=metal
        a.materials[name]=mat
        a.palette[name]=['']


class Costume(a.Form):
    def __init__(self,actor):
        super().__init__()
        self.actor=actor
        self.seam=None
        self.bands={}
        self.weights=[]
        self.near=actor.k<city['motion']['walkers']/2
        self.n=S if self.near else spec['ribs']
        self.coat=shade(actor.tint)
        self.trim=shade(actor.trim)
        self.dark=shade('steel',.42 if actor.k%2==0 else .18)
        self.skin=spec['skin'][actor.skin]
        self.hair=spec['hair'][actor.hair]

    @contextmanager
    def bind(self,joint):
        previous=self.seam
        self.seam=joint
        yield
        self.seam=previous

    def poly(self,verts,faces,material,tint=1,smooth=False):
        start=len(self.verts)
        super().poly(verts,faces,material,tint,smooth)
        for p in self.verts[start:]:
            if callable(self.seam):
                weights=self.seam(p)
            else:
                weights={self.seam:1.}
            assert abs(sum(weights.values())-1)<J/100
            self.weights.append(weights)

    def finish(self,rig):
        key=self.make(self.actor.name)
        mesh=a.meshes[key]
        pigments=mesh.color_attributes['Patina']
        for i,rgb in self.bands.items():
            for j in mesh.polygons[i].loop_indices:
                pigments.data[j].color=(*rgb,1)
        # The rainwear is dyed with corner colours. Leave texcoord seams
        # out of the deforming stream and share the smooth vertices.
        mesh.uv_layers.remove(mesh.uv_layers.active)
        mesh.transform(self.actor.anchor)
        obj=a.place(key,key)
        obj.parent=rig
        obj.modifiers.new('Crossing','ARMATURE').object=rig
        groups={k:obj.vertex_groups.new(name=self.actor.name+'.'+k) for k in self.actor.bones}
        assert len(self.weights)==len(mesh.vertices)
        for i,weights in enumerate(self.weights):
            for k,w in weights.items():
                if w: groups[k].add([i],w,'REPLACE')
        # Verify shared bends on both sides before the glTF exporter
        # duplicates any corners. The visual layer never drives contact.
        touched=set()
        for links in self.weights:
            assert all(0<=v<=1 for v in links.values())
            if sum(v>0 for v in links.values())>1:
                touched.update(k for k,w in links.items() if w)
        for _,tag in sides:
            assert all(k+tag in touched for k in ('Thigh','Shin','Foot','Toe','Arm','Sleeve'))
        return obj

    def ribbon(self,path,r,colour,mat='Weave'):
        loops=[]
        side=V((1,0,0))
        for i,p in enumerate(path):
            tangent=V(path[min(i+1,len(path)-1)])-V(path[max(i-1,0)])
            width=(side-side.project(tangent)).normalized()
            depth=width.cross(tangent).normalized()*J/3
            loops.append([V(p)+width*(a*r)+depth*b for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]])
            side=width
        self.loft(loops,mat,colour,smooth=True)

    def thread(self,path,r,colour,mat='Weave',n=6):
        loops=[]
        side=V((1,0,0))
        for i,p in enumerate(path):
            f=V(path[min(i+1,len(path)-1)])-V(path[max(i-1,0)])
            x=(side-side.project(f)).normalized()
            y=f.cross(x).normalized()
            loops.append([V(p)+r*(cos(a*tau/n)*x+sin(a*tau/n)*y) for a in range(n)])
            side=x
        self.loft(loops,mat,colour,smooth=True)

    def cloth(self,rows,colour,crumple,mat='Weave',n=None,cap=True,pattern=None):
        n=n or self.n
        rings=[]
        for i,(x,y,z,w,d) in enumerate(rows):
            row=[]
            for j in range(n):
                angle=tau*j/n
                u=crumple*J*(cos(5*angle+i*pi/3)+sin(3*angle-i*pi/4))/2
                row.append((x+(w+u)*cos(angle),y+(d+u)*sin(angle),
                            z+crumple*J/3*cos(angle*2+i)))
            rings.append(row)
        # Interior folds under seams are darker even against a neon sign.
        def colour_at(j):
            return shade(colour,.86+.09*sin(j%n*tau/n*3)+.05*cos(j//n*pi/2))
        start=len(self.sides)
        self.loft(rings,mat,colour_at,smooth=True,cap=cap)
        if pattern:
            for k in range(len(rings)-1):
                for i in range(n):
                    band=pattern(k,i)
                    if band:
                        name,rgb=band
                        face=start+k*n+i
                        self.labels[face]=(name,rgb,True)
                        self.bands[face]=rgb
        return rings


def trainers(m,sign,tag):
    foot='Foot'+tag
    toe='Toe'+tag
    x=sign*waist
    dark=m.dark
    accent=m.trim
    fabric=shade('white',.62) if (m.actor.k+m.actor.line)%2 else dark
    with m.bind(lambda p:blend(foot,toe,(-p.y-heel/4)*6/heel)), m.at((x,0,restFloor)):
        # The last curves under the heel and swells at the big toe.
        body=[]
        for u,w,h in [(-2,.34,.51),(-1.8,.47,.66),(-1,.5,.92),
                      (-.5,.47,1.3),(0,.44,1.65),(.78,.43,1.34),(1,.34,1.1)]:
            y=u*heel/3
            c=sign*width*min(u,0)/16
            body.append([(c+w*width*p,y,sole+ankle*h*v) for p,v in
                         [(1,0),(1,.42),(.62,.87),(0,1),(-.62,.87),(-1,.42),(-1,0)]])
        m.loft(body,'Wet',fabric,smooth=True)
        track=[(j,y) for j,y in [(0,-2),(.84,-1.89),(1,-1.4),(.92,0),(.8,.87),
               (0,1),(-.8,.87),(-.92,0),(-1,-1.4),(-.84,-1.89)]]
        def rim(z,s):
            return [(j*width*s/2+sign*width*min(u,0)/16,u*heel/3,z) for j,u in track]
        m.loft([rim(0,1),rim(sole,1),rim(sole+J/3,.94)],'Weave',shade('white',.85))
        m.loft([rim(sole/3,1.01),rim(sole/2,1.01)],'Wet',accent,cap=False)
        for side in (-1,1):
            m.pipe('Tape',[(side*width*.48,-heel/3,ankle*.57),(side*width*.47,0,ankle),
                   (side*width*.4,heel/5,ankle*.8)],J/2,accent,n=5)
        if m.near:
            for j in range(4):
                y=-heel*(1.04-j*.185)/3
                z=sole+ankle*(.91+j*.14)
                m.bar('Weave',(-width*.28,y,z-J),(width*.28,y,z+J/3),J/4,shade('white'),sides=4)
            m.box('Wet',(0,heel/4,ankle*1.46),(J*2,J,ankle*.8),J/4,accent)


def jeans(m,sign,tag):
    x=sign*waist
    knee=hip-reach
    with m.bind(lambda p:blend('Shin'+tag,'Thigh'+tag,(p.z-knee)/palm+.5)):
        rows=[]
        for z,w,d in [(restFloor+ankle+palm,.54,.62),(.151,.61,.67),
                      (.22,.62,.74),(.33,.69,.76),(.368,.58,.6),
                      (.397,.72,.83),(.43,.69,.72),(.56,.85,.94),
                      (.68,.95,1.11),(hip,1,1.18),(hip+palm,.8,.9)]:
            rows.append((x,0,z,palm*w,palm*d))
        m.cloth(rows,m.dark,.52)
    with m.bind('Shin'+tag):
        z=restFloor+ankle+palm
        m.bar('Weave',(x,0,z-J*3),(x,0,z+J),palm*.645,shade(m.dark,1.6),sides=m.n)
        m.bar('Weave',(x,0,z-palm),(x,0,z),palm*.49,m.trim,sides=m.n)
    trainers(m,sign,tag)


def coat(m):
    long=m.actor.cut in ('bob','tail','cap')
    shell='Wet' if long else 'Weave'
    length=(2.05 if long else 1)*palm
    def fall(p):
        if p.z>top:
            return blend('Chest','Collar',(p.z-top)/(neck-top))
        if p.z<hip:
            # The two skirt panels follow their own thigh. Blend them
            # across the centre placket while the tail catches the wind.
            w=ease((hip-p.z)/palm)
            q=ease(.5+.5*p.x/waist)*w
            return {'ThighL':q*.88,'ThighR':(w-q)*.88,'Hem':w*.12,'Hip':1-w}
        if p.z<hip+palm*2:
            return blend('Hip','Spine',(p.z-hip)/(palm*2))
        return blend('Spine','Chest',(p.z-hip-palm*2)/(top-arm-hip))
    with m.bind(fall):
        # A flared skirt, shaped waist, shoulder yoke and wind flap.
        def band(k,i):
            if k==0: return 'Tape',m.trim
            if k>=9: return 'Weave',shade(m.trim,.74 if k in (9,15) else 1)
        rings=m.cloth([(0,0,hip-length,hem,.19),(0,0,hip-length+J*2,hem,.184),
                 (0,0,hip-palm*.7,hem,.168),
                 (0,0,hip,.196,.144),(0,0,hip+palm,.176,.137),
                 (0,0,hip+1.52*palm,mid,.125),(0,0,hip+1.85*palm,mid+.016,.14),
                 (0,0,top-arm,.185,.141),(0,0,top-palm,.201,.147),
                 (0,0,top-J,rib,.125),(0,0,top,.151,.14),
                 (0,0,top+J,.117,.135),(0,0,neck+J,.112,.124),
                 (0,0,neck+J*1.5,.102,.112),(0,0,neck+J,.092,.092),(0,0,neck-J,.089,.084),
                 (0,0,neck-J*2,palm*.8,.08)],m.coat,.7,shell,m.n*2,pattern=band)
        # Sample the front arc of the actual garment. Match the wind
        # flap, zipper and pocket openings through hinge and skirt motion.
        centre=len(rings[0])*3//4
        def seam(offset=0):
            return [V(row[(centre+offset)%len(row)]) for row in rings]
        tape=seam()[:12]
        def bias(k,i):
            a,b=tape[k],tape[k+1]
            return a.lerp(b,i)
        m.ribbon(tape[:-1],J,shade(m.coat,.6))
        m.thread([pt-V((0,J/3,0)) for pt in tape[1:-1]],J/4,shade(m.trim,.52),'Nickel')
        if m.near:
            for pt in tape[2:-2]:
                m.oval('Nickel',pt-V((J/2,J*.61,0)),(J/2,J*.4,J/2),m.trim,6,4)
            pull=bias(len(tape)-4,.75)
            m.bar('Nickel',pull-V((0,J*.51,0)),pull-V((0,J*1.33,J*2)),J*.4,m.trim,sides=6)
        for sign,tag in sides:
            inside,outside=seam(2*sign),seam(3*sign)
            pocket=[inside[2].lerp(inside[3],.5),inside[3].lerp(outside[3],.5),outside[4]]
            m.ribbon(pocket,J*.86,shade(m.coat,.43))
            if m.near:
                m.thread([pt-V((0,J/2,0)) for pt in pocket],J/4,m.trim,'Tape')
    with m.bind('Collar'):
        m.thread([(0,-.112,neck+J),(0,-.132,neck-J),
                  (0,-.141,top),(0,-.138,top-J*2)],J/3,shade(m.coat,.45))
        if m.actor.roof!='hood':
            m.oval('Wet',(0,palm,top-J),(.172,.091,.107),shade(m.coat,.58),m.n,6)
        if m.near:
            for sign,tag in sides:
                end=(sign*palm,-.162,top-palm*1.5)
                m.thread([(sign*.069,-.092,neck+J),(sign*.074,-.138,top-J),end],
                         J/4,shade('white'))
                m.bar('Nickel',end,V(end)-V((0,0,J*2)),J/2,m.trim,sides=5)


def sleeve(m,sign,tag):
    x=sign*arm
    elbow=top-upper
    wrist=elbow-lower
    # The reflective cuff and bicep tape share the actual sleeve loops.
    # In particular they can't disappear into the cloth at full elbow bend.
    rows=[(wrist-J,cuff/(2*palm),cuff/(2*palm)),(wrist+J,.61,.63),
          (wrist+J*2,.65,.67),(wrist+J*3,.68,.83),
          (wrist+J*4,.64,.71),(elbow-palm*1.31,.73,.79),
          (elbow-palm,.72,.82),(elbow-J*3,.76,.81),
          (elbow-J,.71,.73),(elbow+J,.79,.82),(elbow+J*3,.72,.8),
          (top-palm*1.7,.86,.88),(top-palm*1.42,.84,.95),
          (top-palm*1.14,.84,.95),(top-palm,.84,.97),
          (top-palm*.81,.87,.95),(top-palm*.61,.875,.95),
          (top-palm*.53,.88,.94),(top-palm*.32,.87,.93),
          (top-J,.85,.91),(top+J,.68,.74),(top+J*2,.42,.47),
          (top+J*2.5,.16,.17)]
    yoke=top-palm
    def weights(p):
        if p.z>yoke:
            # Seam the inner half of each sleeve into the shoulder yoke.
            return blend('Arm'+tag,'Chest',ease((p.z-yoke)/palm)*ease(.5-sign*(p.x-x)/palm))
        return blend('Sleeve'+tag,'Arm'+tag,(p.z-elbow)/palm+.5)
    with m.bind(weights):
        n=m.n*2 if m.near else m.n
        def design(k,i):
            if k<2: return 'Weave',shade(m.trim,.74 if k==0 else 1)
            if k==12: return 'Tape',m.trim
            # Woven shoulder patches follow the curved cap on both sides.
            if m.near and 15<=k<18:
                middle=n//2 if sign<0 else 0
                distance=abs((i-middle+n//2)%n-n//2+.5)
                if distance<n/8:
                    return ('Tape',m.trim) if k==16 and distance<n/12 else ('Weave',m.dark)
        m.cloth([(x-sign*J*ease((z-yoke)/palm),0,z,w*palm,d*palm) for z,w,d in rows],
                m.coat,.53,'Wet',n,pattern=design)
    with m.bind('Sleeve'+tag):
        if m.near:
            m.box('Wet',(x+sign*cuff/2,0,wrist+J/2),(J,J*6,J*2),J/2,m.coat)
            m.oval('Nickel',(x+sign*(cuff+J)/2,-J,wrist+J/2),(J/2,J,J),m.trim,6,4)


def tailoring(m):
    coat(m)
    for sign,tag in sides:
        jeans(m,sign,tag)
        sleeve(m,sign,tag)
