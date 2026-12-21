"""Obstacles run from the bollard shoe to the last brass hinge."""
from concert import *

cord=props['cord']
brass=c('gold')
core=c('brown')
cut=props['sole']
band=traps['bandDepth']


def bitts(q):
    q.box('Enamel',(0,0,.059),(2*u,2*v,.118),.032,c('rail'))
    for x in (-u*.78,u*.78):
        for y in (-v*.68,v*.68):
            q.bar('Metal',(x,y,.105),(x,y,.179),.043,chrome,sides=6)
    for x in (-u*.53,u*.53):
        q.lathe('Enamel',(x,0,0),[(.094,.213),(.186,.206),(.216,.169),(.26,.123),
                (.682,.132),(.749,.156),(.783,.218),(.89,.211),(.929,.16)],sign,n=tube*2)
        q.lathe('Pane',(x,0,0),[(.589,.135),(.657,.136)],c('gold'),n=tube*2)
        q.oval('Lamp',(x,0,.923),(.097,.097,.028),c('gold'))
    # Eye splice worked in a figure of eight.
    for z in (.338,.486):
        q.taper('Oak',[(u*.85*sin(t),v*.62*sin(2*t),z+.047*sin(t),cord*.78)
                for t in samples(0,tau,rim)],c('sand'),n=tube//2,cap=False)
    q.bar('Metal',(-u*.786,0,.722),(u*.786,0,.722),.055,chrome)


def scallop(q,x,y,z,w,t):
    # Two rows of cloth, the lower dipped across each stripe.
    arc=samples(-pi/2,pi/2,tube)
    vertices=[(x+w/2*sin(a),y+.031*cos(a),b) for a in arc for b in (z-.162*cos(a),z+.421)]
    q.poly(vertices,[(i,i+2,i+3,i+1) for i in range(0,tube*2,2)],'Canvas',t)
    q.taper('Gilt',[(*v,j) for v in vertices[::2]],brass,n=5)


def canopy(q):
    h=props['cover']
    count=props['tabs']
    width=2*xpost/count
    poles(q,h)
    for i in range(count):
        x=width*i-xpost
        tint=c('porcelain' if i%2 else 'carmine')
        for k in range(tube):
            # The sloped roof rises from the slide line. Keep the upper
            # surface clear of the standing envelope at the trailing side.
            def point(k,d):
                t=k/tube
                return (x+d,band*2*t,under+.57+(h-under-.57)*t+.219*sin(t*pi))
            q.poly([point(k,0),point(k,width),point(k+1,width),point(k+1,0)],
                   [(0,1,2,3)],'Canvas',tint,True)
        scallop(q,x+width/2,0,under+.175,width,tint)
        q.bar('Metal',(x,0,under+.586),(x,band*2,h),j,chrome,sides=5)
        q.oval('Pearl',(x+width/2,-.021,under+.193),(.026,)*3,c('gold'),n=8)
    for x in (-xpost,xpost):
        q.bar('Metal',(x,0,h),(x,2*band,h),.044,chrome)
        q.bar('Metal',(x,0,under+.562),(x,2*band,h),.044,chrome)
    q.bar('Gilt',(-xpost,0,under+.539),(xpost,0,under+.539),.038,brass)
    q.bar('Metal',(-xpost,2*band,h),(xpost,2*band,h),.046,chrome)


def hawser(q):
    for offset in range(3):
        path=[]
        for x in samples(-xpost,xpost,rim*4):
            a=(x/cord+offset/3)*tau/3
            path.append((x,.056*cos(a),cord*1.67+.056*sin(a)+.092*(x/xpost)**2,.049))
        q.taper('Canvas',path,c(['cream','sand','coral'][offset]),n=tube//2)
    for x in samples(-half,half,tube):
        z=cord*1.67+.092*(x/xpost)**2
        q.bar('Enamel',(x-.046,0,z),(x+.046,0,z),.119,sign)
        q.bar('Pane',(x-.018,0,z),(x+.018,0,z),.121,c('gold'))
    for x in (-xpost,xpost):
        q.lathe('Metal',(x,0,0),[(0,.2),(.11,.18),(.44,.151),(.53,.199)],chrome)
        q.lathe('Enamel',(x,0,0),[(.41,.156),(.51,.205)],sign)


def fenders(q):
    # Three fenders on a loose portable rack, with eye and ferrule.
    q.box('Metal',(0,0,.079),(2*wide,2*foot,.153),.06,chrome)
    for k in range(3):
        x=(k-1)*(wide-.222)
        colour=c('cream' if k==1 else 'coral')
        q.lathe('Enamel',(x,.073,0),[(.12,.114),(.172,.17),(.24,.193),
                (.753,.193),(.811,.169),(.865,.112)],colour,n=tube*2)
        for z in (.262,.69):
            q.lathe('Metal',(x,.073,z),[(0,.197),(.072,.197)],c('navy'))
        q.arch('Metal',(x,.073,.884),.123,.059,.086,0,pi,tube,c('navy'))
    q.spline('Canvas',[(j-wide,.074,.91),(-.3,.15,.784),(.26,-.08,.988),
              (wide-j,.073,.916)],.029,core)
    with q.at((0,-.199,.584),yaw=.128,roll=.262):
        for i in range(8):
            start=i*pi/4
            q.arch('Pane' if i%2 else 'Canvas',(0,0,0),.426,.262,.163,start,start+pi/4,tube,
                   c('cream',.64) if i%2 else sign)
        q.arch('Gilt',(0,0,0),.409,.397,.177,steps=rim,tint=brass)


def hinge(q):
    # This mesh's local origin follows the spindle, which rises with
    # the crest. Separate rotating combs locate the joint on the cassettes.
    q.bar('Metal',(-half,0,0),(half,0,0),.058,coal,sides=tube*2)
    n=pier['panels']
    width=half*2/n
    for i in range(n):
        x=-half+width*(i+.5)
        a=x-width/2+j
        b=x+width/2-j
        q.bar('Gilt',(a,0,0),(b,0,0),.09,brass,sides=tube*2)
        q.bar('Enamel',(x-.048,0,0),(x+.048,0,0),.093,sign,sides=tube*2)
        q.oval('Lamp',(x,-.091,0),(.041,.021,.029),c('gold'))
    for s in (-1,1):
        q.oval('Metal',(s*half,0,0),(.065,.096,.096),chrome)
    for s in (-1,1):
        leaf=Kit()
        for i in range(0 if s<0 else 1,n,2):
            x=-half+width*(i+.5)
            leaf.box('Gilt',(x,band*s/4,0),(width-.068,band/2,.039),j,brass)
            for offset in (-.089,.089):
                leaf.bar('Metal',(x+offset,s*band*.399,0),(x+offset,s*band*.399,.041),
                         .033,chrome,sides=6)
        install(leaf,'Comb-'+str(s),station(props_crest,0,cut),angle)


props_crest=finish['action']['crest']


def build():
    makers={'bitts':bitts,'canopy':canopy,'hawser':hawser,'fenders':fenders,'hinge':hinge}
    for k,(kind,s,x) in enumerate(course):
        if kind not in makers:
            continue
        q=Kit()
        makers[kind](q)
        install(q,'Gate-'+str(k),station(s,x,cut if kind=='hinge' else 0),heading(s))
