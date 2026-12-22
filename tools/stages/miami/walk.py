"""The navigable strip, water plane and view beyond the last landing."""
from deco import *


def courseway():
    ground=Deco()
    curb=solid['reef']
    flagstone=solid['promenade']
    ground.box('Pavers',(0,0,-lip),(flagstone,chunk,lip*2))
    for hand in (-1,1):
        # Rose and turquoise inlaid coping on the two edges.
        w=curb-half
        ground.box('Lime',(hand*(curb+half)/2,0,-lip),(w,chunk,lip*2),tint=c('shell'))
        for layer,colour in enumerate(('lagoon','coral')):
            ground.box('Inlay',(hand*(half+w*(layer+1)/3),0,j/2),(w/8,chunk,j),tint=c(colour))
        for y in line(-bay,bay,8)[:-1]:
            ground.box('Metal',(hand*(curb-j*3),y+bay/8,j/2),(j*5,j*4,j),tint=c('rust'))
    edge=ground.make('Lane')
    length=solid['deep']
    side=Deco()
    west=solid['front']+chunk
    # Extrude only the exposed profile. The paving ends at the back
    # of the stone, leaving a single riser facing the running lane.
    seam=curb+2*lip
    crown=lip+lip/2
    def strip(section,material,colour):
        points=[(-x,y,z) for x,z in section for y in (-bay,bay)]
        faces=[(i,i+2,i+3,i+1) for i in range(0,len(points)-2,2)]
        side.poly(points,faces,material,c(colour))
    strip([(west,lip),(seam,lip)],'Pavers','sunset')
    strip([(seam,lip),(seam,crown),(curb,crown),(curb,0)],'Lime','snow')
    walkway=side.make('WestWalk')
    sand=Deco()
    sand.box('Sand',((curb+solid['ocean'])/2,0,-lip*2),
             (solid['ocean']-curb,chunk,lip*4))
    beach=sand.make('Sandbank')
    water=Deco()
    water.poly([(x,y,-lip*1.5) for x,y in
                ((0,-bay),(length,-bay),(length,bay),(0,bay))],[(0,1,2,3)],'Sea')
    sea=water.make('Sea')
    for i,y in enumerate(range(floor,solid['reach'],chunk)):
        place(edge,'Beachwalk-'+str(i),(0,y+bay,0))
        place(walkway,'West-'+str(i),(0,y+bay,0))
        if y<solid['channel']:
            place(beach,'Sand-'+str(i),(0,y+bay,0))
        place(sea,'East-'+str(i),(0,y+bay,0))
