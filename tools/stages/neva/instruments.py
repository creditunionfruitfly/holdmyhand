"""Original finder art, shutter, lenses and the orchestra's departure labels."""
from workshop import *

info=finish['details']
tip=info['pip']
coal=c('black')
rimlight=c('steel')
ivory=c('cream')
inkblue=c('window')


def finder(q):
    x,y,z,w,h=info['display']
    with q.at((x,y,z)):
        q.box('Metal',(0,2*tip,0),(w+4*tip,6*tip,h+4*tip),tip,coal)
        # Ground glass behind a tiny diagram of the subject. Everything on
        # the LCD is part of the instrument mesh, including the reflection.
        def tile(a,b,width,height,rgb,layer=1):
            q.quad('Pane',(a*w,-tip*(2+layer),h*b),width*w,height*h,rgb)
        tile(0,.16,1,.68,(.016,.13,.68),0)
        tile(0,-.34,1,.32,(.008,.035,.18),0)
        tile(0,-.13,1,.09,(.43,.34,.28))
        tile(0,-.11,1,.021,inkblue,2)
        for sign in (-1,1):
            a=.219*sign
            tile(.372*sign,-.091,.248,.048,coal,2)
            tile(a,-.125,.061,.104,ivory,2)
            # The angle of the leaf follows the real wing at the start.
            angle=radians(bridge['openingAngle'])
            d=.329*h
            v=d*cos(angle)*-sign
            p=d*sin(angle)
            for i,shade in enumerate([inkblue,c('sky')]):
                dx=w*.034
                q.poly([(a*w+(i-1)*dx+b+v*t,-4*tip,-.084*h+p*t)
                        for b,t in [(0,0),(dx,0),(dx,1),(0,1)]],[(0,1,2,3)],'Pane',shade)
            for k in range(4):
                tile(a+sign*(-.019+.015*sin(k*4)),.066*k-.442,.06-.008*k,.03,c('gold',1-k/4))
            for s in (-1,1):
                tile(.424*sign,.375*s,.015,.092,ivory,2)
                tile(.393*sign,.404*s,.071,.021,ivory,2)
        # Focus brackets, recording light and battery.
        for sign in (-1,1):
            tile(.049*sign,0,.011,.104,c('mint'),2)
        q.bar('Pane',(-.34*w,-3*tip,.334*h),(-.34*w,-5*tip,.334*h),tip*1.56,c('scarlet'),sides=tube)
        for i in range(3):
            tile(.281+.028*i,.341,.019,.054,c('white'),2)


def camera(q):
    finder(q)
    # Rubber eyecup, two nested rings, engraved wheel and shutter release.
    y=-.082
    q.box('Metal',(0,y,.096),(.097,.041,.063),tip*2,c('wire'))
    q.bar('Metal',(0,y,.096),(0,y-9*tip,.096),.032,coal)
    q.bar('Glass',(0,y-9*tip,.096),(0,y-10*tip,.096),.021,c('sky'))
    for x in (-.12,.116):
        q.bar('Metal',(x,0,.116),(x,0,.145),.026,rimlight)
        for k in range(tube):
            angle=tau*k/tube
            q.box('Metal',(x+.026*cos(angle),.026*sin(angle),.131),(tip*2,tip*2,.021),0,coal,angle)
        q.bar('Metal',(x,0,.145),(x,0,.149),.019,coal)
    q.bar('Pane',(.116,0,.149),(.116,0,.151),.011,c('scarlet'))
    for k in range(3):
        z=(1-k)*.037
        q.bar('Metal',(.066,-.061,z),(.066,-.074,z),.014,rimlight)
        q.bar('Metal',(.066,-.074,z),(.066,-.076,z),.01,coal)
        q.quad('Pane',(.066,-.077,z),.008,tip,ivory)
    q.arch('Metal',(.119,-.101,.012),.028,.016,.012,steps=tube*2,tint=rimlight)
    q.bar('Metal',(.119,-.093,.012),(.119,-.106,.012),.012,coal)
    q.quad('Pane',(.118,-.1,-.055),.022,.007,c('mint'))
    for k in range(tube):
        angle=tau*k/tube
        q.bar('Metal',(.11*cos(angle),.18,.11*sin(angle)),
              (.11*cos(angle),.23,.11*sin(angle)),tip*2,rimlight,sides=4)
    q.arch('Metal',(0,.268,0),.109,.084,.023,steps=tube*2,tint=coal)
    q.bar('Glass',(0,.278,0),(0,.281,0),.062,c('window'))
    q.bar('Glass',(0,.281,0),(0,.284,0),.031,coal)
    q.oval('Glass',(-.029,.285,.032),(.012,tip,.009),ivory,n=8)


def ticket(q):
    x,y,z,w,h=info['label']
    with q.at((x,y,z)):
        q.box('Metal',(0,0,0),(w+2*tip,tip*4,h+2*tip),tip,rimlight)
        q.quad('Pane',(0,-3*tip,0),w,h,c('cream',.74))
        q.quad('Metal',(0,-4*tip,.336*h),w*.94,h*.134,c('navy'))
        for i,char in enumerate(info['stencil']):
            u=(i-2)*.177*w
            if char==':':
                for sign in (-1,1):
                    q.quad('Metal',(u,-4*tip,(-.067+.099*sign)*h),2*tip,2*tip,coal)
            elif char=='1':
                q.quad('Metal',(u,-4*tip,-.067*h),2*tip,.414*h,coal)
                q.quad('Metal',(u-2*tip,-4*tip,.112*h),2*tip,.052*h,coal)
            else:
                assert char=='0'
                for sign in (-1,1):
                    q.quad('Metal',(u+sign*.047*w,-4*tip,-.067*h),2*tip,.312*h,coal)
                    q.quad('Metal',(u,-4*tip,h*(-.067+.184*sign)),.103*w,2*tip,coal)
        for k in range(4):
            q.quad('Metal',((k-1.5)*.212*w,-4*tip,-.384*h),.17*w,tip,coal)
    # Inlaid double quaver on a brass lozenge.
    with q.at((-x,y,z),roll=-pi/16):
        q.arch('Gilt',(0,-tip,0),h*.64,h*.59,tip*4,steps=tube*2)
        for sign in (-1,1):
            dx=sign*h*.18
            dz=sign*tip*2
            q.oval('Gilt',(dx-tip,-tip,dz-.23*h),(tip*4,tip*2,tip*3),ivory,n=8)
            q.bar('Gilt',(dx+2*tip,-tip,dz-.22*h),(dx+2*tip,-tip,dz+h*.28),tip,ivory,sides=5)
        q.beam('Gilt',(-.18*h+2*tip,-tip,.28*h-2*tip),(.18*h+2*tip,-tip,.28*h+2*tip),
               tip*3,tip*5,ivory)
