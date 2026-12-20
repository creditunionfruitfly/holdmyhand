"""Original stencil lettering and pictograms for the night shop windows."""
import numpy as np
from math import pi
from pathlib import Path
import json

cfg = json.loads(Path("data/tokyo.json").read_text())
ink = {k:np.asarray(v,'f') for k,v in cfg['ink'].items() if k!='_source'}
recipe = cfg['recipe']
# Stroke paths on the art sheet grid. Each pair is one point, in pen order.
letters = {
    "雨":"11B1 2B24A4AB9B 616B 4667 496A 7697 799A",
    "夜":"5162 13B3 4418 364B 7457 7595A68A6B 6779BB",
    "空":"5162 1413B3B4 4326 7386A6 2777A7 676B 1BBB",
    "光":"6166 2335 A385 16B6 4668391B 767AAAB8",
    "音":"5162 2383A3 3345 9385 15B5 363B9B9636 3898",
    "月":"1B3922A2AB8B 3595 3797",
    "電":"2191 1513B3B5 6166 3444 3545 7484 7585 2629999626 2898 666A7BBBA9",
    "駅":"512127575B 2353 2555 4147 181A 3829 4849 6B7871A1A676 8688BB",
    "東":"12B2 2428989424 2696 616B 672B 67AB",
    "京":"5162 13B3 3538989535 686B5B 492B 89AB",
    "星":"3135959131 3393 2618 3787A7 3999 666B 1BBB",
    "ゲ":"312416 3393 6368583A 8192 A1B2",
    "ー":"2696",
    "ム":"522999 7789AB",
    "ネ":"5162 2393462819 566A 7788AB",
    "オ":"14A4 828B6A 744828",
    "ン":"2355 A384695A2B",
    "ソ":"2346 A276594A",
    "ダ":"5126 438557396B 5576 8192 A1B2",
    "カ":"2494897A 6267462A",
    "フ":"23A386684A",
    "ェ":"4585 6669 3999",
    "ミ":"3284 3577 379A",
    "ラ":"3393 25A586694B",
    "イ":"A2764928 666B",
    "ト":"323A 3566A8",
    "ク":"5126 439377584A",
    "リ":"3337 8287584B",
    "ズ":"2383785A2A 6789AB 8192 A1B2",
    "マ":"14946A 467A",
    "チ":"2392 15B5 6268593B"
}


def sheet(size):
    cells,aa = recipe['cells'],recipe['samples']
    side=size*aa//cells
    out=np.empty((cells,cells,side,side,3),'f')
    y,x=np.mgrid[:side,:side].astype('f')
    x=(x+.5)/side*2-1
    y=(y+.5)/side*2-1

    def fill(mask,c):
        image[mask] = ink[c] if isinstance(c,str) else c

    def disc(u,v,r,c):
        fill((x-u)**2+(y-v)**2 < r*r,c)

    def rect(u,v,w,h,c):
        fill((abs(x-u)<w/2)&(abs(y-v)<h/2),c)

    def line(a,b,u,v,r,c):
        sx,sy=u-a,v-b
        t=np.clip(((x-a)*sx+(y-b)*sy)/max(sx*sx+sy*sy,np.finfo('f').eps),0,1)
        fill((x-a-t*sx)**2+(y-b-t*sy)**2<r**2,c)

    def text(word,cy,w,c):
        unit=w/len(word)
        scale=unit/recipe['letters']
        for k,ch in enumerate(word):
            for path in letters[ch].split():
                assert len(path)%2==0
                xy=[(k*unit-w/2+scale*int(a,16),cy-unit/2+scale*int(b,16))
                    for a,b in zip(path[::2],path[1::2])]
                for a,b in zip(xy,xy[1:]):
                    line(*a,*b,scale*.49,c)

    def rings(u,v,r,b,c):
        disc(u,v,r,c)
        disc(u,v,r-b,back)

    designs=[
        ("ゲーム","petal","gold"),("ソーダ","aqua","blue"),("カフェ","gold","ruby"),("ネオン","lilac","aqua"),
        ("東京","melon","petal"),("ミライ","jade","aqua"),("音","blue","petal"),("星空","lilac","blue"),
        ("雨","aqua","petal"),("駅","jade","gold"),("ゲート","melon","gold"),("クイズ","petal","lilac"),
        ("月","gold","petal"),("電光","aqua","blue"),("ミズ","blue","jade"),("マチ","petal","blue")
    ]
    assert len(designs)==cells*cells
    for index,(label,fg,accent) in enumerate(designs):
        image=out[index//cells,index%cells]
        back=ink[accent]/16+ink['night']/2
        image[:]=back
        rim=np.maximum(abs(x),abs(y))
        fill((rim>.84)&(rim<.88),fg)
        if index in (6,8,9,12):
            disc(0,0,.77,fg)
            disc(0,0,.71,back)
            text(label,0,1.18,'white')
            continue
        if index==0:  # arcade joystick
            line(-.15,.03,.18,-.49,.064,'white')
            disc(.19,-.49,.208,fg)
            disc(.24,-.56,.046,'cream')
            rect(0,.1,1,.22,fg)
            rect(.34,-.096,.22,.085,accent)
        elif index==1:
            rings(0,-.22,.49,.065,fg)
            for a,b,r in [(-.27,-.29,.08),(.16,-.26,.15),(-.05,.04,.065),(.52,-.59,.08)]:
                disc(a,b,r,'white')
        elif index==2:
            rings(.38,-.115,.2,.062,fg)
            disc(-.1,-.16,.365,fg)
            rect(-.1,-.405,.76,.39,back)
            for a in (-.27,-.1,.07):
                line(a,-.34,a+.071,-.58,.031,'white')
            rect(-.025,.235,1.05,.055,accent)
        elif index==3:
            for i in range(3):
                a=i*.34-.54
                line(a,.1,a+.29,-.24,.052,fg)
                line(a+.29,-.24,a,-.57,.052,accent)
        elif index==4:
            disc(0,-.23,.49,fg)
            for i in range(5):
                rect(0,-.25+i*.125,1.16,.022+i*.011,back)
            for i,h in enumerate([.17,.29,.18,.48,.24,.31,.19]):
                rect(.16*(i-3),.31-h/2,.125,h,back)
        elif index==5:
            rings(0,-.23,.45,.052,fg)
            line(-.6,.05,.6,-.5,.05,accent)
            disc(.15,-.3,.085,'white')
        elif index==7:
            for i in range(3):
                a=i*.42-.42
                v=abs(a)-.5
                line(a,v-.135,a,v+.135,.055,fg)
                line(a-.135,v,a+.135,v,.045,'cream')
        elif index==10:
            rings(0,-.12,.49,.09,fg)
            rect(0,.201,1.13,.54,back)
            rect(0,.085,1.22,.059,accent)
            line(-.29,-.08,0,-.41,.04,'white')
            line(.29,-.08,0,-.41,.04,'white')
        elif index==11:
            rings(0,-.37,.23,.09,fg)
            rect(-.16,-.25,.27,.21,back)
            line(.18,-.275,0,-.054,.045,fg)
            disc(0,.141,.072,'white')
        elif index==13:
            for i in range(3):
                a=i*.35-.45
                line(a,-.12,a+.21,-.61,.05,fg)
                line(a,-.12,a+.19,-.23,.05,'white')
                line(a+.19,-.23,a+.046,.17,.05,accent)
        else:
            for i in range(3):
                a=i*.23-.49
                fill((abs(y-a-.095*np.sin(x*2*pi))<.056)&(abs(x)<.62),[accent,'white',fg][i])
        text(label,.547,1.35 if len(label)>2 else 1.05,'white')
    big=out.transpose(0,2,1,3,4).reshape(size,aa,size,aa,3)
    return big.mean(axis=(1,3))
