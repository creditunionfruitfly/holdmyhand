"""Construct original red kangaroo meshes and assign weights before posing."""
from contextlib import contextmanager
import random
from mathutils import Vector as V
from math import sin, cos, tau, pi
import bpy
import atelier as a
from bound import hop,point,sides,tail,P,N,H,rigging,clip,j

ink=a.read('australia')['ink']
black=V(ink['diesel'])*.5
mink=V(ink['umber'])
white=V(ink['paper'])
down=V((0,0,-1))


def materials():
    for name,rough in hop['finish']:
        mat=bpy.data.materials.new('Mob '+name)
        mat.use_nodes=True
        mat.use_backface_culling=False
        tree=mat.node_tree
        p=tree.nodes.get('Principled BSDF')
        p.inputs['Roughness'].default_value=rough
        p.inputs['Base Color'].default_value=(1,1,1,1)
        a.materials[name]=mat
        a.palette[name]=['']


def interp(key,other,w):
    if w<=0:
        return {key:1}
    if w>=1:
        return {other:1}
    return {key:1-w,other:w}


def rgb(col):
    return tuple(clip(q) for q in col)


def upward(p):
    # Lay towards the rump on the back and downwards on the limbs.
    if p.z>1.31:
        return V((0,-1,-.42))
    return V((0,-.39 if p.z>P.z else -.17,-1))


class Pelt(a.Form):
    def __init__(self,actor):
        super().__init__()
        self.actor=actor
        self.n=hop['detail'][int(actor.k!=0)]
        self.dark,self.gold,self.light=map(V,hop['coats'][actor.colour])
        self.weights=[]
        self.uv={}
        self.rng=random.Random(a.seed+actor.k)
        self.binding=None

    @contextmanager
    def bind(self,key):
        saved=self.binding
        self.binding=key
        try:
            yield
        finally:
            self.binding=saved

    def poly(self,verts,faces,mat,tint=1,smooth=False):
        start=len(self.verts)
        super().poly(verts,faces,mat,tint,smooth)
        for i,p in enumerate(self.verts[start:]):
            w=self.binding(i) if callable(self.binding) else self.binding
            self.weights.append({w:1} if isinstance(w,str) else w)

    def skin(self,sections,weight,col,mat='Fur'):
        # Use shared rings for all moving folds. Separate colour per corner
        # only where a true material change crosses the profile.
        n=len(sections[0])
        rows=len(sections)
        verts=[p for ring in sections for p in ring]
        faces=[(a+i,a+(i+1)%n,a+n+(i+1)%n,a+n+i)
               for a in range(0,len(verts)-n,n) for i in range(n)]
        for k in (0,rows-1):
            start=len(verts)
            v=sum(sections[k],V())/n
            verts.append(v)
            for i in range(n):
                t=(k*n+i,k*n+(i+1)%n,start)
                faces.append(t if k else t[::-1])
        def u(i):
            if i>=n*rows:
                return 0 if i==n*rows else rows-1
            return i//n
        start=len(self.verts)
        with self.bind(lambda i:weight(u(i))):
            self.poly(verts,faces,mat,lambda i:rgb(col(u(i),i%n,verts[i])),True)
        # Brush the nap along the limbs. One turn of the swatch around
        # each ring with a split at its first vertex.
        distance=0
        for row in range(rows):
            if row:
                distance+=sum((x-y).length for x,y in zip(sections[row],sections[row-1]))/n
            for k in range(n):
                self.uv[start+row*n+k]=(2*distance/a.finish['squares']['Tuft'][1],k/n)
        self.guard(verts,faces[:-2*n],n,col,weight)

    def guard(self,points,faces,n,col,weight):
        # Sparse, tapered guard hairs stand above the close nap. Sample
        # at a joint radius on the leading animal. Thin the outlying coats.
        rng=self.rng
        for i,b,c,d in faces:
            p=points[i]
            across=points[b]-p
            axis=points[d]-p
            normal=across.cross(axis)
            density=normal.length/(j*j*(2 if self.actor.k==0 else 14))
            normal.normalize()
            while density>rng.random():
                density-=1
                s,t=rng.random(),rng.random()
                u=p.lerp(points[b],s).lerp(points[d].lerp(points[c],s),t)
                # Most hairs lie flat. The tilted tip catches a fine rim.
                direction=upward(u)
                v=normal.cross(direction).normalized()*j*rng.uniform(.043,.135)
                nap=(direction-normal*normal.dot(direction)).normalized()
                h=j*rng.uniform(.48,1.63)
                if (u.z>H.z-j*6 or u.z<j*12):
                    h*=.52
                    v*=.63
                # Carry the weights of both rings so the root stays in
                # the skin through the most tightly folded flight pose.
                w={}
                for bone,amount in [(weight(i//n),1-t),(weight(d//n),t)]:
                    for key,share in ({bone:1} if isinstance(bone,str) else bone).items():
                        w[key]=w.get(key,0)+amount*share
                shade=V(col(i//n,i%n,u))*rng.uniform(.73,1.18)
                tip=u+(nap+normal*.32)*h
                root=u-normal*(j*.12)
                with self.bind(w):
                    self.poly([root-v,root+v,tip],[(0,1,2)],'Fur',rgb(shade))

    def curve(self,path,tone,n=None):
        n=n or self.n
        rings=[]
        for k,(p,w,h,_) in enumerate(path):
            t=(path[min(k+1,len(path)-1)][0]-path[max(k-1,0)][0]).normalized()
            x=V((1,0,0))
            x=(x-t*x.dot(t)).normalized()
            y=t.cross(x)
            assert y.length>1-j
            rings.append([p+x*(cos(i*tau/n)*w)+y*(sin(i*tau/n)*h) for i in range(n)])
        self.skin(rings,lambda i:path[i][3],lambda i,k,p:tone(i,k/n,p))

    def upload(self,rig):
        name=self.make(self.actor.name)
        mesh=a.meshes[name]
        layer=mesh.uv_layers.active
        for poly in mesh.polygons:
            ids=[mesh.loops[k].vertex_index for k in poly.loop_indices]
            if all(i in self.uv for i in ids):
                values=[self.uv[i] for i in ids]
                high=max(x[1] for x in values)
                for k,(u,v) in zip(poly.loop_indices,values):
                    layer.data[k].uv=u,v+(high-v>.5)
        mesh.transform(self.actor.anchor)
        obj=a.place(name,name)
        obj.parent=rig
        obj.modifiers.new('Bound','ARMATURE').object=rig
        groups={key:obj.vertex_groups.new(name=name+'.'+key) for key in self.actor.bones}
        assert len(self.weights)==len(mesh.vertices)
        for k,weights in enumerate(self.weights):
            assert abs(sum(weights.values())-1)<j/100 and len(weights)<=4
            for bone,value in weights.items():
                groups[bone].add([k],value,'REPLACE')
        return obj


def torso(f):
    # Cross sections from the base of the rump to the throat. Back and
    # belly move together around the hips but spread across the shoulder.
    shape=[(.51,-.041,.062,.083),(.535,-.048,.105,.139),(.581,-.053,.137,.188),
           (.64,-.044,.193,.224),(.716,-.028,.21,.244),(.798,.005,.187,.227),
           (.872,.054,.169,.193),(.953,.115,.152,.175),(1.042,.184,.159,.148),
           (1.104,.236,.148,.129),(1.15,.258,.12,.104),(1.191,.271,.088,.091),
           (1.259,.298,.072,.078),(1.31,.326,.075,.081),(1.359,.351,.067,.072),
           (1.381,.354,.051,.055)]
    def weight(i):
        z=shape[i][0]
        if z<.95:
            return interp('Pelvis','Back',(z-.68)/.27)
        if z<1.24:
            return interp('Back','Neck',(z-1.055)/.185)
        return interp('Neck','Head',(z-1.27)/.12)
    def dye(i,k,p):
        w=sin(k*tau/f.n)
        back=f.dark.lerp(f.gold,clip(.68+w*.59+.08*cos(k*11+i)))
        cream=clip((w-.32)*1.65+.11*cos(i*1.54+k))
        return back.lerp(f.light,cream)*(.93+.105*cos(i*3+k*7))
    rings=[[V((w*cos(i*tau/f.n),y+d*sin(i*tau/f.n),z)) for i in range(f.n)]
           for z,y,w,d in shape]
    f.skin(rings,weight,dye)
    caudal=[]
    widths=(.137,.093,.064,.045,.026)
    for i,(x,y) in enumerate(zip(tail,tail[1:])):
        r=widths[i]
        key='Tail'+str(i)
        parent='Pelvis' if not i else 'Tail'+str(i-1)
        for t in (0,.24,.6,.81):
            w=r+(widths[i+1]-r)*t
            caudal.append((x.lerp(y,t),w,w*(.83 if i else .91),
                           interp(parent,key,.54+t*2) if t<.6 else
                           interp(key,'Tail'+str(i+1),max(0,(t-.59)*.9)) if i<len(tail)-2 else key))
    caudal.extend([(tail[-1],j*1.3,j*1.2,'Tail3'),
                   (tail[-1]+V((0,-j*2,0)),j*.55,j*.59,'Tail3')])
    f.curve(caudal,lambda i,t,p:f.dark.lerp(f.light,clip((.045-p.z+caudal[i][0].z)*6)))


def limbs(f):
    for hand,s in sides:
        thigh,crus,foot='Thigh'+s,'Crus'+s,'Foot'+s
        arm,wrist,paw='Arm'+s,'Wrist'+s,'Paw'+s
        hip,knee,_=f.actor.bones[thigh]
        hock=point('hock',hand)
        toe=point('toe',hand)
        out=V((hand,0,0))
        back=V((0,-1,0))
        # Broad rounded rump, teardrop quadriceps and a much narrower
        # shank. A second sheet over the patella hides the tight flexion.
        top=hip+V((0,-.112,.056))
        path=[(top-out*.067,.051,.039,'Pelvis'),
              (hip+V((0,-.081,.043))-out*.029,.099,.094,interp('Pelvis',thigh,.26)),
              (hip+V((0,-.043,.008)),.126,.155,interp('Pelvis',thigh,.61)),
              (hip.lerp(knee,.23),.136,.174,interp('Pelvis',thigh,.84)),
              (hip.lerp(knee,.48),.127,.17,thigh),
              (hip.lerp(knee,.71),.098,.134,thigh),
              (hip.lerp(knee,.93),.074,.098,interp(thigh,crus,.14)),
              (knee+(knee-hip)*.094,.052,.067,interp(thigh,crus,.31)),
              (knee+(knee-hip)*.13,.029,.044,interp(thigh,crus,.42))]
        def colour(i,t,p):
            cream=clip((.61-p.z)*3.7+(.14-abs(p.x))*1.25)
            return f.dark.lerp(f.gold,clip(.33+(p.y+p.z-.65)*.89+.10*sin(i*13+t*25))).lerp(f.light,cream)
        f.curve(path,colour)
        f.curve([(knee-out*.01,.065,.068,interp(thigh,crus,.57)),
                 (knee.lerp(hock,.2),.068,.08,crus),(knee.lerp(hock,.42),.055,.066,crus),
                 (knee.lerp(hock,.75),.031,.036,crus),(hock,.032,.048,interp(crus,foot,.45)),
                 (hock+back*j*2,.022,.026,interp(crus,foot,.75))],
                lambda i,t,p:f.gold.lerp(f.light,.58+cos(t*tau)*.19))
        ball=toe+back*.069
        # The central toe bears the weight. Two shorter toes and dark
        # claws follow its arc. Set the lowest pads on the floor.
        f.curve([(hock+back*.025,.023,.027,interp(crus,foot,.74)),
                 (hock,.032,.039,interp(crus,foot,.8)),
                 (hock.lerp(ball,.26),.03,.042,foot),(hock.lerp(ball,.63),.028,.038,foot),
                 (ball,.043,.03,foot),(toe,.024,.023,foot)],
                lambda i,t,p:f.light.lerp(black,clip((i-2)/3)))
        with f.bind(foot):
            for k in (-1,0,1):
                p=toe+out*(k*.028)+back*abs(k)*.029
                f.oval('Snout',p,(.019,.043,.03),black,n=8,m=6)
                f.bar('Snout',p,p+V((0,.061,-j*1.66)),j*.95,mink,j*.21,6)
        # Short flexed forelimbs held in front of the sternum.
        shoulder,elbow,heel,tip=[point(k,hand) for k in ('shoulder','elbow','wrist','paw')]
        path=[(shoulder-down*.063-out*.056,.026,.032,interp('Back',arm,.25)),
              (shoulder-down*.024-out*.018,.056,.064,interp('Back',arm,.52)),
              (shoulder+down*.039,.057,.065,arm),(shoulder.lerp(elbow,.69),.042,.058,arm),
              (elbow,.031,.043,interp(arm,wrist,.51)),(elbow.lerp(heel,.23),.036,.043,wrist),
              (elbow.lerp(heel,.62),.031,.032,wrist),(heel,.023,.022,interp(wrist,paw,.55)),
              (heel.lerp(tip,.4),.03,.025,paw),(tip,.022,.017,paw)]
        f.curve(path,lambda i,t,p:f.gold.lerp(f.light,.22+.067*i-.64*out.dot(p)).lerp(black,clip((i-6)/2)))
        with f.bind(paw):
            for i in range(5):
                a=tip+out*(i-2)*j
                b=a+V((0,-.012,-.039+.009*abs(i-2)))
                f.bar('Snout',a-down*j,b,j*.63,black,end=j*.42,sides=6)
                f.bar('Snout',b,b+back*j*.85,j*.44,mink,end=j*.1,sides=5)
