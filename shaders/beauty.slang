// Perspective, reversed-depth photometric review. The pipeline owns both
// attachments, history and exposure. Use the engine's differential vertex ABI.
#define TRANSPORT 1
#include "engine/device/shaders/mesh.slang"
#include "engine/device/shaders/bounce.slang"
#include "portrait.slang"

float squareOf(float x) { return x*x; }
float cone(float width,float3 centre) {
    return width * rsqrt(width*width + 4*dot(centre,centre));
}
float smoothCosine(float x,float r) {
    // Integral over a uniform segment of slopes. Continuous at the terminator.
    float v = clamp(x+r,0,2*r);
    return v*v/(4*r) + max(0,x-r);
}
#include "flood.slang"
#include "erg.slang"
#include "neon.slang"
#include "tide.slang"
#include "ember.slang"
#include "night.slang"
#include "frost.slang"
#include "daylight.slang"
#include "chambers.slang"
#include "sahara.slang"
#include "tokyo.slang"

float filteredSun(float3 p, float3 n) {
    float4 f = frame.filterData;
    float4 clip = frame.sun.apply(float4(p+n*f.z,1));
    float2 xy = projectUV(clip)*f.x - .5;
    float edge = max(abs(clip.x),max(abs(clip.y),abs(clip.z*2-1)));
    if (edge>=1 || f.w<0) return 1;
    float texel = 2*f.y/f.x;
    float bias = max(f.z,texel);
    float width = bias*(2-saturate(dot(n,frame.direction.xyz)));
    // Receiver plane in light texels. Without this correction the floor
    // turns into parallel bands at low sun angles, especially in the grip view.
    float2 gradient = float2(dot(n,frame.inverseSun.x.xyz),-dot(n,frame.inverseSun.y.xyz))/f.y;
    gradient /= max(dot(frame.direction.xyz,n),1/f.x);
    gradient *= min(1, 4/max(length(gradient),1e-6));
    float sum = 0, weight = 0;
    float2 origin = floor(xy);
    [unroll] for (int y=-1;y<=2;++y) {
        [unroll] for (int x=-1;x<=2;++x) {
            float2 sampleXY = origin + float2(x,y);
            float2 delta = sampleXY - xy;
            float w = squareOf(max(0,1-dot(delta,delta)/4));
            int2 pos = int2(clamp(sampleXY,0,f.x-1));
            float4 tap = normalDepth.Load(int3(pos,0));
            float separation = (clip.z - casterDepth(tap))*2*f.y + dot(gradient,delta)*texel;
            sum += w*(tap.w==0 ? 1 : 1-smoothstep(bias,bias+width,separation));
            weight += w;
        }
    }
    return lerp(sum/weight,1,smoothstep(1-4*f.w/f.x,1,edge));
}
float specular(float3 n,float3 v,float3 l,float rough,float ior) {
    float3 h = unit(l+v);
    float nl = saturate(dot(n,l)), nv = saturate(dot(n,v));
    float a2 = squareOf(squareOf(rough));
    float d = a2/(PI*squareOf(1+(a2-1)*squareOf(saturate(dot(n,h)))));
    float lambda = nl*sqrt(nv*nv*(1-a2)+a2) + nv*sqrt(nl*nl*(1-a2)+a2);
    float f0 = squareOf((ior-1)/(ior+1));
    float f = lerp(f0,1,pow5(1-saturate(dot(l,h))));
    return d*f*nl/max(2*lambda,1e-6);
}
// Convolve the reflection with the angular extent of a studio source.
// In half-vector space the apparent radius is half the light's angle.
float broaden(float rough,float aperture) {
    float radius2 = .5*(1-sqrt(saturate(1-aperture*aperture)));
    return sqrt(sqrt(lerp(squareOf(squareOf(rough)),1,radius2)));
}
// First-order ray footprint at the iris. In a tangent section,
// Snell's law turns a change in normal into a change in ray angle.
// Propagate through the thickness of the cap in both principal sections.
float lensGain(float cosine,float k) {
    float eta = 1/eyeIOR;
    float a = saturate(cosine);
    float b = sqrt(1-eta*eta*(1-a*a));
    float slope = 1-eta*a/b;
    float sagittal = 1-k*slope;
    float meridional = 1-k*slope/(b*b);
    return rcp(sagittal*meridional);
}

float3 panelGloss(float3 n,float3 v,float3 pos,float size,float width,float3 incident) {
    return incident*specular(n,v,unit(pos),broaden(width,cone(size,pos)),skinIOR);
}
// The same small camera source reflects in wet surfaces. Preserve
// its integrated power when the footprint widens in a moving shot.
float cameraHighlight(float3 v,float3 r,float normalFootprint) {
    float3 right = unit(cross(float3(0,1,0),v));
    float3 axis = unit(eyeVector.z*v + eyeVector.x*right + eyeVector.y*cross(v,right));
    float size = cone(eyeDiameter,eyeVector);
    float blur = sqrt(squareOf(filmRoughness)+squareOf(normalFootprint));
    float coneSize = sqrt(size*size+blur*blur);
    return eyeWatts*squareOf(size/coneSize)*exp(-squareOf(length(r-axis)/coneSize));
}
float3 skinLight(float3 n,float3 v,float width,bool outside) {
    if (outside) {
        float3 low = panelTint*panelPower/(dot(panel,panel)+squareOf(panelWidth*.5));
        float3 high = silkTint*silkPower/(dot(silk,silk)+squareOf(topDiameter*.5));
        return (panelGloss(n,v,panel,panelWidth,width,low) +
                panelGloss(n,v,silk,topDiameter,width,high))*panelScale/PI;
    }
    return panelGloss(n,v,fillVector,fillDiameter,width,fillTint*fillWatts/keyWatts)
         + panelGloss(n,v,topVector,topDiameter,width,topTint*topWatts*dot(keyVector,keyVector)/
                     (keyWatts*dot(topVector,topVector)));
}
// Far-field cylindrical fibre approximation. Normalized longitudinal
// Gaussians and azimuthal lobes share one measured pigment distribution.
// R reflects at the cuticle, TT crosses the fibre, TRT reflects once inside.
float longitudinalPeak(float delta,float width) {
    return exp(-.5*squareOf(delta/width))/(sqrt(2*PI)*width);
}

float3 fibrePanel(float3 t, float3 v, float3 vector, float diameter,
                   float width, float tilt, float f0, float3 energy) {
    float3 axis = unit(vector);
    float aperture = cone(diameter,vector);
    float3 h = unit(axis+v);
    float incidence = saturate(dot(h,v));
    float fresnel = lerp(f0,1,pow5(1-incidence));
    float deviation = dot(h,t)*2+2*tilt;
    float sigma = sqrt(width*width+aperture*aperture);
    return energy * fresnel * longitudinalPeak(deviation,sigma) * .25;
}

float3 locks(Surface s, float3 t, float3 v, float3 l, float3 diffuse,
             float shadow, float escape, float sunDepth, float dye, bool outside) {
    float tv = dot(t,v), tl = dot(t,l);
    float cv = sqrt(saturate(1-tv*tv)), cl = sqrt(saturate(1-tl*tl));
    float phi = clamp((dot(v,l)-tv*tl)/max(cv*cl,1e-6),-1,1);
    float cosHalf = sqrt(.5*(1+phi));
    float cd = sqrt(max(.5*(1+cv*cl+tv*tl),1e-6));
    float halfTilt = (tv+tl)/cd;
    float tilt = cuticleDegrees*PI/180;
    float beta = fibreBase*lerp(1-strandSpread,1+strandSpread,dye);
    float width = dot(longitudinal,float3(beta,beta*beta,pow(beta,longPower)));
    float f0 = squareOf((hairIOR-1)/(hairIOR+1));
    float f = lerp(f0,1,pow5(1-cd*cosHalf));
    float g = lerp(f0,1,pow5(1-cd));
    float3 sigma = melaninAmount*lerp(eumelanin,pheomelanin,redFraction);
    float3 trans = exp(-2*sigma*rsqrt(1-(1-cd*cd)/(hairIOR*hairIOR)));
    float primary = longitudinalPeak(halfTilt+2*tilt,width) * cosHalf*.25;
    float forward = longitudinalPeak(halfTilt-tilt,width*.5) * longitudinalPeak(2*cosHalf,beta);
    float internal = longitudinalPeak(halfTilt-4*tilt,width*2) * (1+phi*phi)/(3*PI);
    float3 returnLight = f*primary + squareOf(1-g)*trans*(forward+g*trans*internal);
    // Direct transmission through neighbouring strands, plus wide-angle
    // return on the way out of the volume. Bound by the intercepted energy.
    float column = max(0,1/max(sunDepth,1./255)-1);
    float3 through = exp(-(1-trans)*column);
    float3 fibre = s.base.rgb;
    float3 sheen = 0;
    if (outside) {
        float3 fill = panelTint*panelPower/(dot(panel,panel)+squareOf(panelWidth*.5));
        float3 top = silkTint*silkPower/(dot(silk,silk)+squareOf(topDiameter*.5));
        sheen = (fibrePanel(t,v,panel,panelWidth,width,tilt,f0,fill)
               + fibrePanel(t,v,silk,topDiameter,width,tilt,f0,top))*panelScale/PI;
    } else {
        sheen = fibrePanel(t,v,fillVector,fillDiameter,width,tilt,f0,fillTint*fillWatts/keyWatts)
              + fibrePanel(t,v,topVector,topDiameter,width,tilt,f0,topTint*topWatts/keyWatts);
    }
    float3 indirect = diffuse * fibre * (escape + (1-escape)*trans*trans)
                    + sheen * sqrt(escape);
    float3 multiple = fibre * trans * sqrt(escape) * (1-through);
    float3 single = through*(fibre + returnLight*PI);
    return indirect + (multiple+single)*frame.radiance.rgb*(cl*shadow/PI);
}

// Preserve projected fibre and leaf area with a four-sample mask. A
// half-pixel footprint at each rotated-grid location captures the fine
// structure even when the pixel centre lies in a gap between filaments.
uint areaMask(float2 uv, float2 dx, float2 dy, uint roll, float density) {
    float4 opacity, score;
    [ForceUnroll] for (uint j=0;j<4;++j) {
        float2 delta = sampleUnit*float2(sampleX[j],sampleY[j]);
        float2 tap = uv+delta.x*dx+delta.y*dy;
        float a = albedo.SampleGrad(wrap,tap,.5*dx,.5*dy).a;
        opacity[j] = saturate(a)*density;
        // Rank the four positions by opacity, breaking up correlations
        // between adjacent locks. A constant field keeps the original
        // ring order of 0, 3, 2, 1 rotated by the lock's phase.
        uint rank = (4u+roll-j)&3u;
        score[j] = opacity[j]+(.5-(2*rank+1)*sampleUnit);
    }
    uint count = uint(round(dot(opacity,float4(1))));
    uint mask = 0;
    [ForceUnroll] for (uint k=0;k<4;++k) {
        uint ahead = 0;
        [ForceUnroll] for (uint i=0;i<4;++i)
            ahead += uint(score[i]>score[k] || (score[i]==score[k] && i<k));
        if (ahead<count) mask |= 1u<<k;
    }
    return mask;
}

#include "miami.slang"
#include "creek.slang"
#include "white.slang"
#include "channel.slang"
#include "shelf.slang"
#include "inlet.slang"
#include "descent.slang"

struct Sample {
    float4 hdr : SV_Target0;
    float4 motion : SV_Target1;
    uint coverage : SV_Coverage;
};
float4 sceneMotion(float2 pixel,float4 delta,float depth) {
    // Differential motion stores delta clip XYW and previous depth. Both
    // endpoints must refer to the same material point on a moving surface.
    float2 q = pixel*frame.screen.zw*float2(2,-2) + float2(-1,1);
    float2 motion = (delta.xy-q*delta.z)*float2(.5,-.5)/max(delta.w,1e-6);
    return  delta.w>0 ? float4(motion+frame.jitter.zw,delta.w,depth)
                              : float4(0,0,0,depth);
}

Sample psScene(Varying i,bool front:SV_IsFrontFace) {
    Instance a = instances[i.id];
    uint code=uint(a.detail.x);
    bool single = (code&1u)!=0u;
    uint zone=code>>1;
    bool airborne=zone>=512;
    if(airborne) zone-=512;
    uint layer=zone>=256 ? zone-255 : 0;
    if(layer!=0) zone=255;
    bool eight=zone>=128;
    if(eight) zone-=128;
    bool shelf=eight && zone==0;
    bool seven=zone>=64;
    if(seven) zone-=64;
    bool pier=seven && zone==0;
    seven=seven || eight;
    bool six=zone>=32;
    if(six) zone-=32;
    bool inland=six && zone==0;
    six=six || seven;
    bool five=zone>=16;
    if(five) zone-=16;
    bool shoreline=five && zone==0;
    five=five || six;
    bool four=zone>=8;
    if(four) zone-=8;
    four=four || five;
    bool three=zone>=4 || four;
    if(zone>4) zone-=4;
    else if(four && zone==0) zone=shelf ? 9 : pier ? 8 : inland ? 7 : shoreline ? 6 : 5;
    uint kind = uint(frac(a.detail.x)*256);
    const bool outside = frame.reserved[0].w>0;
    float flown=a.detail.y;
    float travel=flown;
    bool vault=kind==SURFACE_sky || layer==1;
    float air=0,station=0,heat=0,arcEdge=0;
    bool home=airborne && travel>=arc_home;
    [branch] if(airborne) {
        float3 ray=unit(i.position-frame.eyeTime.xyz);
        station=arcStation(travel);
        heat=arcTemperature(travel);
        air=zone==3 && !vault ? smoothstep(arc_enter,arc_leave,travel)-smoothstep(arc_home,arc_plant,travel) : 0;
        [branch] if(layer!=0 || vault || zone!=3) {
            float wave=arcOpen(ray,travel);
            if((layer!=0)!=(wave>=0)) discard;
            arcEdge=home ? 1-smoothstep(0,arc_gap,abs(wave)) : exp2(-abs(wave)/arc_ridge);
        }
        [branch] if(layer>=2) {
            air=1;
            float collar=arcPortal(ray,travel);
            if((layer==3)!=(collar>=0)) discard;
            arcEdge=max(arcEdge,exp2(-abs(collar)/arc_ridge));
        }
        if(home) travel=0;
    }
    float3 p=i.position-float3(0,0,travel);
    if(home && zone==1) p.yz+=float2(arc_landing,arc_runIn)*squareOf((arc_plant-a.detail.y)/(arc_plant-arc_home));
    bool second=three && travel>=erg_enter;
    bool third=four && travel>=city_enter;
    bool fourth=five && travel>=tide_enter;
    bool fifth=six && travel>=ember_enter;
    bool sixth=seven && travel>=wn_enter;
    bool seventh=eight && travel>=ice_enter;
    float gap=seventh ? iceFront(i.position,travel,zone!=3 || vault) :
              sixth ? nevaFront(i.position,travel,zone!=3 || vault) :
              fifth ? creekFront(p,travel,zone!=3 || vault) :
              fourth ? beachFront(p,travel,zone!=3 || vault) :
              third ? rainFront(p,travel,zone!=3 || vault) :
              second ? sandFront(p,travel,zone!=3 || vault) : zone>0 ? contactPlane(p,travel) : -flood_horizon;
    float footprint=fwidth(gap);
    float edge=0;
    float mixFront=smoothstep(-flood_blend,flood_blend,gap);
    if (vault)
        mixFront=second ? smoothstep(-flood_rim,flood_rim,gap) :
                          smoothstep(flood_enter,flood_leave,travel);
    float chamber=zone==2 ? 1 : zone==3 && !third ? (second ? 1-mixFront : mixFront) : 0;
    float desert=zone==4 ? 1 : zone==3 && second && !fourth ? (third ? 1-mixFront : mixFront) : 0;
    float city=zone==5 ? 1 : zone==3 && third && !fifth ? (fourth ? 1-mixFront : mixFront) : 0;
    float beach=zone==6 ? 1 : zone==3 && fourth && !sixth ? (fifth ? 1-mixFront : mixFront) : 0;
    float bush=zone==7 ? 1 : zone==3 && fifth && !seventh ? (sixth ? 1-mixFront : mixFront) : 0;
    float night=zone==8 ? 1 : zone==3 && sixth ? (seventh ? 1-mixFront : mixFront) : 0;
    float frost=zone==9 ? 1 : zone==3 && seventh ? mixFront*(1-air) : 0;
    [branch] if (zone!=0 && zone!=3) {
        if ((seventh ? zone==9 : sixth ? zone==8 : fifth ? zone==7 : fourth ? zone==6 : third ? zone==5 : second ? zone==4 : zone==2)!=(gap>=0)) discard;
        [branch] if (abs(gap)<flood_blend) {
            float radius=abs(gap);
            float band=clockCrest(gap,footprint);
            float halo=1-smoothstep(0,flood_lip,radius);
            edge=band+halo*halo*flood_ripple;
        }
    }
    a.detail.xy = 0;
    float shade=0;
    uint equipment=0;
    if(layer>=2) {
        equipment=uint(a.detail.z);
        a.detail.z=0;
    }
    if(fourth && zone==3 && layer==0) {
        uint codeword=uint(a.detail.z);
        float3 blocked=float3(codeword&255u,(codeword>>8)&255u,codeword>>16)/255;
        float y=(station>0 ? saturate((p.y-arc_bandLo)/(arc_bandHi-arc_bandLo)) :
                 saturate(p.y/tide_capture.y))*2;
        shade=y<1 ? lerp(blocked.x,blocked.y,y) : lerp(blocked.y,blocked.z,y-1);
        a.detail.z=0;
    }
    bool fibre = kind==SURFACE_groom;
    bool canopy = kind==SURFACE_canopy;
    if (fibre || canopy) a.surface.w = 0;
    float4 tint = i.coveredTint;
    bool frozen=zone==9 && kind!=SURFACE_fjord;
    bool baked=frozen && tint.a<1-.5/255;
    float iceSun=saturate(tint.a*(255./254));
    float iceLight=max(0,abs(i.tangent.w)-1);
    float discLight=tint.a;
    if(baked || layer>=2) tint.a=1;
    // Static shop meshes carry the hue of their own light and its
    // strength. Restore opaque alpha before any coverage calculation.
    bool windowLight=zone==5 && !motionPacked(i.id) && tint.a<1-.5/255;
    float counterLight=tint.a*city_windowRange;
    if(windowLight) tint.a=1;
    // G packs a constant phase and strip type over a five-bit escape
    // fraction. B stores the reciprocal depth of the sunward column.
    uint flags = uint(round(tint.g*255));
    float escape = float(flags & 31u)/31;
    float sunDepth = tint.b;
    float dye = tint.r;
    if (fibre) tint.rgb = tint.rrr;
    if (kind==SURFACE_iris) tint.rgb = 1; // Original corner colours are integrated in the iris map.
    bool hand = kind==SURFACE_hand || kind==SURFACE_forearm;
    // Keep fractional area for subpixel plates. The extra contrast and
    // shadow in the fold only resolve as the fingertip fills the frame.
    float plate = saturate(tint.g*2-1);
    float nailBlur = saturate(fwidth(plate));
    float nail = hand ? lerp(smoothstep(0,1,plate),plate,nailBlur) : 0;
    float foldAmount = hand ? saturate((127-255*tint.g)/127) : 0;
    float along = (abs(i.tangent.w)-1.5)*(4*creaseRange);
    float2 slope = float2(ddx(along),ddy(along));
    float volar = hand ? saturate(tint.b) : 0;
    bool underHair = kind==SURFACE_face || kind==SURFACE_poplin;
    float returnLight = underHair ? saturate(tint.g) : 1;
    float beam = underHair ? saturate(tint.b) : 1;
    bool woven = kind==SURFACE_poplin || kind==SURFACE_chambray || kind==SURFACE_indigo;
    float fold = woven ? saturate(tint.r) : 1;
    float visibility = 1;
    if (motionPacked(i.id) && zone!=5 && zone!=7 && !fibre && kind!=SURFACE_eye && kind!=SURFACE_iris) {
        // The inside normal of a folded cuff can be fully occluded by its
        // outer shell. Treat both sides as cloth in open air there.
        if (kind==SURFACE_face || hand || kind==SURFACE_enamel || kind==SURFACE_mouth ||
            kind==SURFACE_tongue || kind==SURFACE_tear)
            visibility = saturate(tint.r);
        tint.rgb = 1;
    }
    float3 yarnColour = a.base.rgb;
    if (woven) a.base.rgb = 1;
    float4 tangent = i.tangent;
    if(baked || layer>=2) tangent.w=sign(tangent.w);
    if (hand) tangent.w = sign(tangent.w);
    if (kind==SURFACE_face || kind==SURFACE_eye || kind==SURFACE_iris) tangent.w = 1;
    if (kind==SURFACE_iris) tangent.xyz = cross(float3(0,1,0),i.tangent.xyz);
    // Keep dry sand's broad faces distinct from the worn, rutted
    // centre. Roll off the repeating relief on the distant slopes.
    if (kind==SURFACE_sand || (zone==4 && kind==SURFACE_paving)) {
        float d=length(frame.eyeTime.xyz-i.position);
        float ridge=kind==SURFACE_sand ? erg_shelf : erg_veil;
        a.surface.z*=lerp(ridge,erg_grit,smoothstep(erg_front,flood_bank,d));
    }
    bool ocean=kind==SURFACE_ocean;
    uint mirrorSlot=ocean ? uint(a.detail.z) : 0u;
    if(ocean) a.detail.z=0;
    Surface s = readSurface(i.uv,tint,i.normal,tangent,front,a);
    bool coast=kind==SURFACE_seafront;
    bool dry=kind==SURFACE_inland;
    bool fjord=kind==SURFACE_fjord;
    bool spindrift=kind==SURFACE_spume || kind==SURFACE_plume;
    bool channel=kind==SURFACE_channel;
    bool landing=kind==SURFACE_quay;
    bool masonry=landing || kind==SURFACE_bank;
    float3 fixedPos=0,grid=0;
    [branch] if(night>0 && !vault) {
        fixedPos=nevaCentre(travel)+nevaAxis(i.position,travel);
        grid=nevaGrid(fixedPos);
    }
    float3 icePos=0,iceAt=0;
    float cover=0;
    [branch] if(frost>0 && !vault) {
        icePos=iceCentre(travel)+iceAxis(i.position,travel);
        iceAt=iceGrid(icePos);
        cover=caveWeight(iceAt.z);
    }
    if(fjord) {
        s.base=float4(ice_wet,1);
        s.n=float3(0,1,0);
        s.rough=ice_angle;
        s.metal=0;
        s.ao=1;
    }
    if(channel) {
        s.base=float4(wn_wet,1);
        s.n=float3(0,1,0);
        s.rough=wn_threshold;
        s.metal=0;
        s.ao=1;
    }
    if(ocean) {
        s.base=float4(tide_sea,1);
        s.ao=1;
        s.metal=0;
        s.rough=tide_waterRough;
    }
    if(coast || dry || masonry || frozen) {
        s.rough=a.surface.x;
        s.metal=a.surface.y;
        s.ao=1;
    }
    float3 dx=ddx(p),dy=ddy(p);
    float pitch=max(length(dx),length(dy));
    float polish=-1;
    [branch] if(frozen && !baked && (kind==SURFACE_firn || kind==SURFACE_glaze) &&
                abs(iceAt.y)<ice_vein && abs(iceAt.x)<ice_edge) {
        polish=polarSurface(s,iceAt,unit(i.normal)*(front?1:-1),pitch);
    }
    if(landing) s.rough=lerp(s.rough,wn_threshold,wn_submerge);
    bool stripe=kind==SURFACE_stripe;
    bool wet=kind==SURFACE_wet || stripe;
    if(wet) {
        s.rough=city_rough;
        s.ao=1;
        s.metal=0;
        if(stripe) s.base.rgb=city_stripe;
    }
    Sample o;
    o.coverage = 0xffffffffu;
    float2 stx=ddx(i.uv),sty=ddy(i.uv);
    if (fibre || canopy) {
        float density = fibre && (flags & 32u)!=0u ? fibreBase : 1;
        [branch] if (single) {
            // Only one depth sample. Rank overlapping locks by their fixed
            // phase to avoid a screen-space dither that crawls over the part.
            // The locked camera integrates a full Halton period.
            uint phase = fibre ? flags>>6 : 0u;
            float rank = fibre ? (phase*2+1)*sampleUnit : .5;
            if (frame.finishBloom.w>0)
                rank = frac(rank+frame.jitter.x*frame.screen.x);
            if (s.base.a*density<=rank) discard;
        } else o.coverage = areaMask(i.uv,stx,sty,fibre ? flags>>6 : 0u,density*tint.a*a.base.a);
        if (o.coverage==0u) discard;
    }
    if(spindrift && !single) {
        float coverArea=kind==SURFACE_spume ? ice_spray : ice_bead;
        // Fractional edges on four-sample views, fixed in the primitive.
        o.coverage=coverArea>ice_grain ? 13u : 9u;
    }
    float3 v = unit(frame.eyeTime.xyz-i.position);
    float3 rayDx=-ddx(v),rayDy=-ddy(v);
    float3 l = frame.direction.xyz;
    float3 n = s.n;
    float3 colour = s.base.rgb;
    float2 dpdx=ddx(p.xz), dpdy=ddy(p.xz);
    [branch] if (foldAmount > 1./255) {
        // Convolve the measured dorsal grooves with a pixel box of
        // equal variance. Its physical footprint expands on a bend.
        float4 width2 = creaseWidth*creaseWidth/(8*log(2.));
        float4 inv = rcp(width2+dot(slope,slope)/12);
        float4 offset = along-creaseCentre;
        float4 grooves = exp(-.5*offset*offset*inv)*sqrt(width2*inv);
        float4 depth = creaseSlope*sqrt(exp(1.)*width2);
        float gradient = dot(depth*grooves,offset*inv);
        float3 u = cross(dy,n), w = cross(n,dx);
        float det = dot(dx,u);
        float3 axis = (slope.x*u+slope.y*w)*sign(det);
        float scale = max(length(axis),abs(det));
        float3 surface = scale > 0 ? axis/scale : float3(0);
        n = unit(n-foldAmount*gradient*surface);
        colour *= 1-foldAmount*dot(creaseTint,grooves);
    }
    if (woven) {
        // R is a dye deviation, GB carry the filtered weave slopes.
        // Construct the local frame from the rest-space UV gradient.
        float3 tile = colour*2-1;
        float freq = kind==SURFACE_chambray ? cuffCount : cottonCount;
        float3 x = cross(dy,n), y = cross(n,dx);
        float3 t = x*stx.x+y*sty.x;
        float3 b = x*stx.y+y*sty.y;
        float scale = max(dot(t,t),dot(b,b));
        float3 gradient = sign(dot(dx,x))*(t*tile.y+b*tile.z)*rsqrt(max(scale,1e-30));
        s.n = n = unit(n-gradient*(yarnHeight*yarnBump*freq*textureSteps));
        colour = yarnColour*(1+tile.x*yarnBump);
    }
    bool canal = kind==SURFACE_canal;
    bool spring = kind==SURFACE_spring;
    bool river = kind==SURFACE_river || canal || spring;
    float sink=0;
    float pitchXZ=max(length(dpdx),length(dpdy));
    if (kind==SURFACE_mud) {
        sink=saltRings(p.xz,pitchXZ,frame.eyeTime.w,n);
        s.n=n;
        s.rough=erg_mud;
    }
    float viewPixel=length(fwidth(v));
    if (river || ocean) {
        s.n = n = waves(p.xz,frame.eyeTime.w,dpdx,dpdy,s.rough);
        s.metal = 0;
        if (!canal && !spring && !ocean) colour *= waterTint;
    }
    float3 geometric = unit(i.normal)*(front?1:-1);
    float normalFootprint = max(length(ddx(geometric)),length(ddy(geometric)));
    // The opaque BRDF and the weave both multiply by max(0,N.L).
    // Scattering skin, transmitted light and hair must keep their shadows
    // even when the shading normal points away from the sun.
    bool opaque = kind==SURFACE_ordinary || kind==SURFACE_glazing ||
                  kind==SURFACE_fabric || kind==SURFACE_paving || woven;
    bool sunlit = !vault && (!opaque || dot(n,l)>0);
    float shadow = sunlit ? filteredSun(i.position,geometric) : 0;
    float through=shadow*flood_sunLeak;
    [branch] if (outside && sunlit && !river && chamber<1 && !second && air==0) {
        bool road = kind==SURFACE_paving && geometric.y>0 && abs(p.x)<=.5*field_settsWidth &&
                    abs(p.y)<field_start.y && -p.z>=field_start.z &&
                    -p.z<=field_start.z+field_stepMetres*(field_nz-1);
        [branch] if (road) shadow *= settsSun(p,dpdx,dpdy);
        else shadow *= mapSun(p,geometric,l,zone!=0,three,six,seven);
    }
    [branch] if (sunlit && desert>0 && shadow>0) shadow*=lerp(1,solarAccess(p,geometric),third ? desert : 1);
    [branch] if(coast || dry) {
        float2 access=openAccess(p,geometric,dpdx,dpdy,dry);
        shadow*=access.r;
        s.ao*=access.g;
    }
    [branch] if(masonry) {
        float2 access=nevaAccess(grid,geometric);
        shadow*=access.r;
        s.ao*=access.g;
    }
    [branch] if(frozen) {
        if(baked) shadow*=iceSun;
        else {
            float2 access=iceAccess(iceAt,geometric);
            shadow*=access.r;
            s.ao*=access.g;
        }
    }
    if(layer>=2) {
        shadow*=lerp(1-arc_blockade,1,discLight);
        s.rough=broaden(max(arc_coat,s.rough),saturate(normalFootprint)*arc_grain);
    }
    shadow*=1-(beach+bush+night+frost+air*station)*shade;
    shadow=lerp(shadow,through,chamber);
    float3 direct = shadow*frame.radiance.rgb*beam*lerp(1,flood_shaft,chamber);
    float cavity = sqrt(visibility);
    if (hand || kind==SURFACE_face)
        cavity = lerp(cavity,1,skinReturn);
    s.ao *= cavity;
    direct *= sqrt(cavity);
    float3 fill = unit(fillVector);
    float spread = cone(fillDiameter,fillVector);
    float keySpread = cone(keyDiameter,keyVector);
    // The iris is concave beneath the convex cornea. Swing only its
    // broad lighting normal about the gaze axis. The highlights and all
    // exterior shadows still belong to the outer shell.
    float3 tissue = n;
    if (kind==SURFACE_iris) tissue = reflect(-n,unit(i.tangent.xyz));
    float side = smoothCosine(dot(tissue,fill),spread);
    float3 sky = skyColour*skyIntensity;
    float3 ambient = lerp(floorColour*skyIntensity,sky,n.y*.5+.5) + floorColour*sky;
    float upper = smoothCosine(dot(tissue,unit(topVector)),cone(topDiameter,topVector));
    float3 diffuse = ambient + (side*fillTint*fillWatts + upper*topTint*topWatts*
                                 dot(keyVector,keyVector)/dot(topVector,topVector))/(PI*keyWatts);
    [branch] if (outside && !vault) {
        [branch] if(air==1) diffuse=arcAmbient(n,station,heat);
        else if (desert>0) diffuse=desertIrradiance(p,n);
        else if (city==0 && beach==0 && bush==0 && night==0 && frost==0 && chamber<1) diffuse=irradiance(p,n);
        [branch] if(city>0) {
            float3 street=cityIrradiance(p,n);
            diffuse=fourth ? street : lerp(diffuse,street,city);
        }
        [branch] if(beach>0) {
            float3 surf=beachIrradiance(p,n);
            diffuse=fifth ? surf : lerp(diffuse,surf,beach);
        }
        [branch] if(bush>0) diffuse=lerp(diffuse,creekIrradiance(p,n)+emberReturn(i.position,n),sixth ? 1 : bush);
        [branch] if(night>0 && !channel) {
            float3 fixedN=nevaAxis(n,travel);
            float3 light=nevaIrradiance(grid,fixedN);
            diffuse=lerp(diffuse,light,seventh ? 1 : night);
        }
        [branch] if(frost>0 && !fjord) {
            if(baked) diffuse=iceLight.xxx;
            else {
                float open;
                float3 light=iceIrradiance(iceAt,iceAxis(n,travel),open);
                cover*=1-smoothstep(0,ice_clarity,open);
                diffuse=lerp(diffuse,light,frost);
            }
        }
        [branch] if(air>0 && air<1) diffuse=lerp(diffuse,arcAmbient(n,station,heat),air);
        [branch] if(layer>=2) {
            diffuse*=lerp(1-arc_blockade,1,iceLight);
            s.ao*=lerp(arc_ink,1,saturate(iceLight));
        } else if(air>0) {
            diffuse*=1-station*air*(arc_grain+shade*arc_edgeFill);
        }
        [branch] if (chamber>0) diffuse=lerp(diffuse,clockIrradiance(p,n)+gaugeLight(p,n),chamber);
        [branch] if (air==0 && desert==0 && city==0 && beach==0 && bush==0 && night==0 && frost==0 && !motionPacked(i.id) && abs(p.y)<field_start.y && geometric.y>0)
            s.ao *= lerp(1,zone==2 ? clockGround(p) : groundAccess(p),saturate(geometric.y));
        [branch] if (a.detail.w<0) s.ao *= movingAccess(i.position,uint(-a.detail.w));
        [branch] if (motionPacked(i.id) && zone!=7) {
            diffuse += bounceLight(tissue,panel,panelWidth,panelPower,panelTint)
                     + bounceLight(tissue,silk,topDiameter,silkPower,silkTint);
            if (kind==SURFACE_face || kind==SURFACE_eye || kind==SURFACE_iris || kind==SURFACE_tear) {
                // A low reflector opposite the key, as deep as the overhead silk.
                // Match the peak return of the warm panel. Only the diffuse lobe
                // sees this soft light, through the convex surface of the eye.
                float3 card = float3(-panel.xy,silk.z);
                float radius2 = squareOf(panelWidth*.5);
                float gain = (dot(card,card)+radius2)/(dot(panel,panel)+radius2);
                diffuse += bounceLight(n,card,panelWidth,panelPower*gain,panelTint);
            }
        }
    }
    [branch] if(city>0 && !vault) {
        // The studio cards stay above black. Feed the two coloured sills
        // into the diffuse lobe only, preserving pores and nail roughness.
        bool actor=zone==3 || (zone==5 && motionPacked(i.id));
        bool flesh=hand || kind==SURFACE_face;
        float level=flesh ? city_skinFill : actor ? city_fillLevel : city_stoneLevel;
        float3 card=shopCard(p,n);
        float3 spill=card*((flesh || fibre) ? city_fillLevel : actor ? 1 : city_windowGain);
        diffuse=lerp(diffuse,diffuse*level+spill,city);
        direct*=lerp(1,level,city);
        if(windowLight) {
            float measured=city_shopFloor+city_shopExposure*counterLight;
            diffuse=lerp(measured.xxx,diffuse,city_shopPrior);
            direct*=city_shopPrior;
        }
    }
    [branch] if(beach+bush+night+frost>0 && zone==3 && !vault) {
        float fill=1+beach*(tide_fill-1)+bush*(ember_fill-1)+night*(wn_fill-1)+frost*(ice_fill-1);
        direct*=fill;
        diffuse*=fill;
    }
    [branch] if(frozen && !spindrift) {
        // Keep detail in high-albedo neve. In the blue chamber, return
        // scattered light to both faces of the cloth and thin ice blades.
        float shelter=caveWeight(iceAt.z);
        float gain=lerp(ice_grain,1,shelter);
        diffuse*=gain;
        direct*=gain;
        if(!baked && kind==SURFACE_firn) {
            float bank=smoothstep(ice_road*.5-ice_vein,ice_edge,abs(iceAt.x));
            diffuse+=bank*shelter*ice_streak*ice_ribbon;
        }
        if(!baked && (kind==SURFACE_polar || kind==SURFACE_blue || kind==SURFACE_rime))
            diffuse+=shelter*lerp(ice_ribbon,ice_snow,ice_slip)*ice_scatter;
    }
    // Open solid angle on both sides of a lock. The secondary return
    // passes through the fibres twice and preferentially loses blue.
    float3 throughHair = exp(-2*melaninAmount*lerp(eumelanin,pheomelanin,redFraction));
    float escapeCone = sqrt(returnLight);
    if (underHair) diffuse *= lerp(throughHair*throughHair*skinReturn,1,escapeCone);
    float3 result;
    [branch] if(layer==1) {
        QuaySample q;
        q.kind=uint(a.detail.z);
        q.finish=uint(abs(i.tangent.w)+.5);
        q.normal=i.normal;
        q.tint=i.coveredTint.rgb;
        q.range=length(i.position-frame.eyeTime.xyz);
        q.uv=i.uv;
        q.footprint=abs(stx)+abs(sty);
        result=arcSky(-v,flown,rayDx,rayDy,q);
    } else if (vault) {
        result = daylightSky(-v)*lerp(1,flood_shaft,chamber);
        [branch] if(third) {
            result=citySky(-v);
            [branch] if(seventh)
                result=lerp(nevaSky(nevaAxis(-v,travel),eight),iceSky(iceAxis(-v,travel)),frost);
            else if(sixth) result=lerp(inlandSky(-v,travel,seven,eight),nevaSky(nevaAxis(-v,travel),eight),night);
            else if(fifth) result=lerp(atlantic(-v,travel),inlandSky(-v,travel,seven,eight),bush);
            else if(beach>0) result=lerp(result,atlantic(-v,travel),beach);
            [branch] if(desert>0) result=lerp(result,openSky(-v,sunArc(travel),viewPixel,travel),desert);
        } else if (desert>0) result=lerp(result,openSky(-v,sunArc(travel),viewPixel,travel),desert);
        if (second && abs(gap)<flood_lip)
            result+=clockCrest(gap,footprint)*flood_edgePower*(seventh ? ice_ribbon : sixth ? wn_ribbon : fifth ? ember_edge : fourth ? tide_edge : third ? city_edge : erg_gold);
    } else if(fjord) {
        result=inlet(icePos,iceAxis(v,travel),travel,pitchXZ);
    } else if(spindrift) {
        result=icePlume(icePos,colour,v,n,direct,diffuse,max(length(dx),length(dy)));
    } else if(channel) {
        result=nevaRiver(fixedPos,nevaAxis(v,travel),travel,pitchXZ,eight);
    } else if(kind==SURFACE_froth) {
        result=nevaFoam(fixedPos,colour,v,n,direct,diffuse,max(length(dx),length(dy)));
    } else if(ocean) {
        result=beachWater(p,v,n,l,direct,frame.eyeTime.w,pitchXZ,s.rough,travel,mirrorSlot);
    } else if (kind==SURFACE_spindrift) {
        result=whitecaps(p,n,l,colour,diffuse,direct,frame.eyeTime.w,max(length(dx),length(dy)));
    } else if (kind==SURFACE_spill) {
        result=clockFall(p,dx,dy,diffuse,colour,frame.eyeTime.w);
    } else if (river) {
        float3 reflection = spring ? springRadiance(reflect(-v,n),s.rough) :
            canal ? clockRadiance(reflect(-v,n),s.rough) : riverRadiance(p,reflect(-v,n),s.rough);
        float f0 = squareOf((waterIndex-1)/(waterIndex+1));
        float3 lookup = fieldIntegral(saturate(dot(v,n)),s.rough);
        float f = f0*(lookup.x-lookup.y)+lookup.y;
        float3 bed=colour*diffuse;
        if (spring) bed=mineralSpring(p,pitchXZ,frame.eyeTime.w,colour,diffuse,direct);
        result = lerp(bed,reflection,f) +
                 ((canal || spring) ? 1 : riverSun(p,four))*direct*specular(n,v,l,s.rough,waterIndex);
        [branch] if (canal && p.y>field_waterY)
            result=clockPool(p,dx,dy,result,diffuse,frame.eyeTime.w);
    } else if (kind==SURFACE_sail) {
        // The unlit side picks up the transmitted, warm key.
        float veil=abs(dot(n,l));
        result=colour*(diffuse+direct*veil*erg_veil/PI);
    } else if (canopy || kind==SURFACE_reed) {
        float transmission = lerp(saturate(dot(n,l)),abs(dot(n,l)),leafTransmit);
        result = colour*(diffuse + transmission*direct/PI);
    } else if (kind==SURFACE_face || hand) {
        // Preserve warm diffuse return at grazing angles without a white rim.
        float nl = dot(n,l);
        float3 scatter = float3(smoothCosine(nl,keySpread),smoothCosine(nl,keySpread*skinRadius.y),
                                smoothCosine(nl,keySpread*skinRadius.z));
        if (kind==SURFACE_forearm) {
            // At the edge of the flattened hand atlas, the pale side of a nail
            // can bleed onto the knuckle. Preserve the local red and detail.
            float fraction = (1-nail)*(1-volar)*smoothstep(dorsalLimit,cuticleLimit,colour.b/max(colour.r,1e-6));
            colour = lerp(colour,runnerDermis*(colour.r/runnerDermis.r),fraction);
        }
        float plateDetail = 1;
        if (hand) {
            float thickness = kind==SURFACE_hand ? plateWidth.x : plateWidth.y;
            float area = length(cross(dx,dy));
            // When the free edge is narrower than a pixel, filter it
            // back into the original painted atlas.
            plateDetail = thickness*rsqrt(max(area,thickness*thickness));
            float tip = plateDetail*(1-smoothstep(0,1,abs(i.tangent.w)-1));
            float3 keratin = lerp(plateRose,plateTip,tip);
            float foldShade = 1-plateCoat*(1-tip)*(1-nailBlur)*4*nail*(1-nail);
            colour = foldShade*lerp(colour,keratin,nail*lerp(plateCoat,1,plateDetail));
        }
        float width = hand ? lerp(dorsalRoughness,palmRoughness,volar) : s.rough;
        width = lerp(width,plateRoughness,nail);
        float level = lerp(2*skinGloss,2*skinGloss+(1-2*skinGloss)*plateCoat,nail);
        float3 glossNormal = unit(lerp(n,geometric,nail));
        float rough = broaden(width,keySpread);
        float3 spec = direct*specular(glossNormal,v,l,rough,lerp(skinIOR,plateIOR,nail))
                    + skinLight(glossNormal,v,width,outside)*visibility;
        // Reflected light under another finger travels farther through skin.
        // Retain a warm return there without bringing back the white lobe.
        float3 lift = lerp(kind==SURFACE_face ? sqrt(visibility) : visibility,1,skinReturn*skinRadius);
        result = colour*(diffuse*lift+direct*scatter/PI) + level*spec*returnLight;
        [branch] if (nail > 0) {
            float3 r = reflect(-v,glossNormal);
            float filtered = broaden(plateRoughness,saturate(normalFootprint));
            float3 incoming = outside ? localRadiance(r,filtered,false) : ambient;
            [branch] if (chamber>0) incoming=lerp(incoming,clockRadiance(r,filtered),chamber);
            [branch] if(city>0) incoming=lerp(incoming,cityRadiance(r,filtered),city);
            [branch] if(beach>0) incoming=lerp(incoming,beachRadiance(r,filtered),fifth ? 1 : beach);
            [branch] if(bush>0) incoming=lerp(incoming,creekRadiance(r,filtered),sixth ? 1 : bush);
            [branch] if(night>0) incoming=lerp(incoming,nevaRadiance(nevaAxis(r,travel),filtered),seventh ? 1 : night);
            [branch] if(air>0) incoming=lerp(incoming,arcReturn(r,filtered,station,heat),air);
            [branch] if(frost>0) incoming=lerp(incoming,iceRadiance(iceAxis(r,travel),filtered,cover),frost);
            float nv = saturate(dot(v,glossNormal));
            float f0 = squareOf((plateIOR-1)/(plateIOR+1));
            float f = lerp(f0,1,pow5(1-nv));
            float glint = cameraHighlight(v,r,normalFootprint);
            result = lerp(result,incoming,nail*cavity*f*plateDetail);
            result += nail*cavity*glint*nv*nv*plateCoat;
        }
        if (kind==SURFACE_face) {
            // Past the lip line the incoming light is limited by the mouth opening.
            float dyeAtLid = saturate(-i.tangent.w);
            result *= lerp(1,linerDye,squareOf(dyeAtLid));
            float depth = max(i.tangent.w,0.);
            float arch = saturate(1-depth/(lipCut-oralDepth.x));
            float3 cheek = liningTint*skyIntensity*cavity*(arch*arch+skyIntensity*visibility);
            result = lerp(result,cheek,smoothstep(0,lipCut-oralDepth.y,depth));
        }
    } else if (kind==SURFACE_eye || kind==SURFACE_iris) {
        // An offset catchlight travels with the camera. Reflect both the
        // narrow source and the broad sky, using the cap normal above the iris.
        float3 r = reflect(-v,n);
        float nv = saturate(dot(n,v));
        float catchlight = cameraHighlight(v,r,normalFootprint);
        float3 radiance = outside ? localRadiance(r,filmRoughness,false) : ambient;
        [branch] if (chamber>0) radiance=lerp(radiance,clockRadiance(r,filmRoughness),chamber);
        [branch] if(city>0) radiance=lerp(radiance,cityRadiance(r,filmRoughness),city);
        [branch] if(beach>0) radiance=lerp(radiance,beachRadiance(r,filmRoughness),fifth ? 1 : beach);
        [branch] if(bush>0) radiance=lerp(radiance,creekRadiance(r,filmRoughness),sixth ? 1 : bush);
        [branch] if(night>0) radiance=lerp(radiance,nevaRadiance(nevaAxis(r,travel),filmRoughness),seventh ? 1 : night);
        [branch] if(air>0) radiance=lerp(radiance,arcReturn(r,filmRoughness,station,heat),air);
        [branch] if(frost>0) radiance=lerp(radiance,iceRadiance(iceAxis(r,travel),filmRoughness,cover),frost);
        float f0 = squareOf((eyeIOR-1)/(eyeIOR+1));
        float3 clear = catchlight + radiance*lerp(f0,1,pow5(1-nv));
        // A finite fill panel supplies a broader secondary reflection.
        float3 panelDir = outside ? unit(panel) : fill;
        float disk = outside ? cone(panelWidth,panel) : spread;
        float window = 1-smoothstep(0,disk,length(r-panelDir));
        clear += f0*window*(outside ? panelTint*panelPower*panelScale/(PI*dot(panel,panel))
                                   : fillTint*fillWatts/keyWatts);
        float3 sunGlint = direct*specular(n,v,l,broaden(s.rough,saturate(normalFootprint)),eyeIOR);
        float3 base = colour*(diffuse + direct*saturate(dot(n,l))/PI);
        if (kind==SURFACE_iris) {
            float2 xy = frac(i.uv*float2(2,1))*2-1;
            float k = cornealPower*saturate(1-dot(xy,xy));
            float3 forward = unit(i.tangent.xyz);
            float gain = lensGain(dot(n,l),k);
            float3 c = direct*saturate(dot(n,l))*gain/PI;
            float3 area = diffuse*lensGain(dot(n,forward),k);
            // Desaturate the pigment at constant luminance before applying
            // the low-light gain. Leave the clear coat and glints intact.
            float neutral = dot(colour,irisLuma);
            base = lerp(colour,neutral,irisNeutral)*(area+c)*irisGain;
        }
        float film = kind==SURFACE_iris ? 1 : globeCoat;
        float aperture = saturate(i.tangent.w);
        result = (base*sqrt(nv) + (clear+sunGlint)*nv*nv*film)*aperture;
    } else if (woven) {
        // A cuff is a doubled layer. Average the traced face with the
        // open side so that a turned-in normal cannot blacken a sleeve.
        float nl = saturate(dot(n,l));
        float grazing = pow5(1-saturate(dot(n,v)));
        float3 fluff = sqrt(colour)*(grazing*yarnBump);
        float crease = sqrt((1+fold)*.5);
        result = (colour+fluff)*(diffuse*crease + direct*nl/PI);
    } else if (kind==SURFACE_tear) {
        result = colour*cavity*(diffuse+direct*saturate(dot(n,l))/PI) +
                 globeCoat*skinLight(n,v,s.rough,outside)*cavity;
    } else if (fibre) {
        result = locks(s,unit(cross(i.normal,i.tangent.xyz)),v,l,diffuse,shadow,escape,sunDepth,dye,outside);
    } else {
        // The water film reflects the street capture. A second tight
        // sun lobe would project the last desert disc down the wet road.
        float3 response=wet ? colour*city_waterKey*saturate(dot(n,l))/PI : litSurface(s,a,v,l);
        result = colour*diffuse*s.ao*(1-s.metal) + direct*response;
        [branch] if (outside && chamber<1 && !second) result+=(1-chamber)*(1-air)*streetReflection(s,v,river);
        [branch] if (desert>0) result+=desert*springReflection(s,v);
        [branch] if (chamber>0) result+=chamber*clockReflection(s,v);
        [branch] if(city>0) {
            if(wet) result=wetStreet(s,p,v,geometric,travel,stripe,uint(a.detail.z),result);
            else result+=city*cityReflection(s,v);
        }
        [branch] if(beach>0) result+=beach*beachReflection(s,v);
        [branch] if(bush>0) result+=bush*creekReflection(s,v);
        [branch] if(night>0) result+=night*nevaReflection(s,v,travel);
        [branch] if(air>0) result+=air*arcReflection(s,v,station,heat);
        [branch] if(frost>0) result+=frost*iceReflection(s,v,travel,cover);
        [branch] if(frozen) result=iceReturn(result,colour,n,v,l,diffuse,kind,iceAt,shadow,pitch);
        [branch] if(polish>=0) result+=roofBounce(iceAt,v,n,pitch,polish)*s.ao;
        if (kind==SURFACE_mud) result+=sink*erg_gold*erg_shelf;
        // Soft return from the open lip line. The arch occludes the tongue.
        float facing = saturate(dot(n,v));
        if (kind==SURFACE_mouth) result = colour*cavity*(skyIntensity*pow5(facing)+skyIntensity*skyIntensity);
        if (kind==SURFACE_enamel || kind==SURFACE_tongue) {
            bool tooth = kind==SURFACE_enamel;
            float wet = tooth ? enamelCoat : tongueCoat;
            float sss = tooth ? enamelScatter : tongueScatter;
            float3 open = skyIntensity*(1+facing*facing)+diffuse*skinGloss;
            float3 lamp = skinLight(n,v,s.rough,outside) + cameraHighlight(v,reflect(-v,n),normalFootprint);
            float3 bounced = lerp(float3(cavity),1,sss*skinRadius);
            float arch = saturate((i.uv.x-oralDepth.x)/(oralDepth.z-oralDepth.x));
            float tip = saturate((i.uv.x-oralDepth.x)/(oralDepth.y-oralDepth.x));
            float lip = arch*tip*tip*tip;
            if (tooth) {
                // Interpolate the measured thirds from centre to centre.
                // Widen the transition by the projected crown footprint.
                float h = saturate(i.uv.y);
                float pad = .5*length(float2(stx.y,sty.y));
                bool central = i.tangent.w > 0;
                float3 edge = central ? centralEdge : lateralEdge;
                float3 body = central ? centralBody : lateralBody;
                float3 neck = central ? centralNeck : lateralNeck;
                float mid = smoothstep(1./6-pad,.5+pad,h);
                float base = smoothstep(.5-pad,5./6+pad,h);
                colour = lerp(lerp(edge,body,mid),neck,base);
                colour = lerp(colour,skyColour,sss*(1-mid));
                lip = lerp(sqrt(arch),1,sss)*(1-wet*h);
            }
            result = (colour*open*bounced + lamp*(wet*cavity))*lip;
        }
        if (kind==SURFACE_lash) result = colour*(1+side);
    }
    if (a.detail.w>0) result = colour;
    if(kind==SURFACE_neon) {
        float3 phosphor=colour*lerp(1,colour,city_lampHalo);
        result=result*city_lampHalo+a.emissive.rgb*phosphor*city_backlight;
    } else if(kind==SURFACE_magma || kind==SURFACE_comet) {
        // Keep the unlit rock in the gaps between the hot seams.
        float3 heat=kind==SURFACE_magma ? tint.rgb*tint.rgb : tint.rgb;
        result+=a.emissive.rgb*heat*nevaFire(travel);
    } else if(night>0 && zone==8) {
        float3 tintLit=kind==SURFACE_lamp ? sqrt(max(0,colour)) : colour;
        if(any(a.emissive.rgb>0)) result+=nevaPool(fixedPos,nevaAxis(geometric,travel),a.emissive.rgb,tintLit);
    } else result+=a.emissive.rgb;
    [branch] if(layer>=2)
        result=arcEquipment(result,s,n,v,l,discLight,saturate(iceLight),
                            length(frame.eyeTime.xyz-i.position),equipment,station,heat);
    else if(air>0 && (fibre || hand || woven || kind==SURFACE_face || kind==SURFACE_fabric))
        result=arcRim(result,colour,n,v,l,cavity,shade,air,station,heat,fibre,hand || kind==SURFACE_face);
    [branch] if(night>0 && !vault && !channel) {
        float3 fixedN=nevaAxis(n,travel),fixedV=nevaAxis(v,travel);
        float gloss=landing ? 1 : masonry ? wn_gleam : 0;
        float3 warm=nevaLamps(fixedPos,fixedN,fixedV,s.rough,gloss);
        float rim=squareOf(1-saturate(dot(v,geometric)));
        float3 pickup=lerp(colour,sqrt(max(0,colour)),rim);
        if(fibre) pickup+=rim*wn_gleam;
        if(zone==3) {
            float rimLight=saturate(dot(fixedN,unit(float3(-1,wn_undulate,-1))));
            warm+=wn_warm*wn_gilt*rimLight*(wn_glimmer+rim);
        }
        float3 fire=wn_flint*(wn_smoulder*nevaFire(travel)*(rim+saturate(dot(fixedN,unit(wn_drift)))));
        result+=night*pickup*cavity*(warm+fire)*s.ao;
    }
    [branch] if (bush>0 && zone==3 && !vault) {
        // Keep the flicker off the skin. Wrap the two orange rims around
        // the sleeve, hair and fingers using only distance and facing.
        float rim=squareOf(1-saturate(dot(v,geometric)));
        float tint=fibre ? 1 : woven ? ember_fill : ember_veil;
        result+=bush*emberReturn(i.position,geometric)*rim*cavity*tint;
    }
    [branch] if (kind==SURFACE_fur) {
        // Pale guard hairs pick up the side light across the jaw and ears.
        float rim=squareOf(1-saturate(dot(geometric,v)));
        result+=ember_nap*(rim*ember_dust+sqrt(max(0,colour))*diffuse);
    }
    [branch] if(city>0 && !vault) {
        if((zone==3 && (fibre || hand || woven || kind==SURFACE_face)) || (zone==5 && motionPacked(i.id)))
            result+=city*shopEdge(p,geometric,v,colour,fibre)*cavity*
                    (woven ? 1 : fibre ? city_skinFill : city_fillLevel);
        if(kind==SURFACE_fluke) result+=opal(p,n,v,colour);
    }
    float transmittance = exp(-frame.fog.w*length(frame.eyeTime.xyz-i.position));
    if (!vault) {
        result=lerp(frame.fog.rgb,result,lerp(transmittance,1,city+beach+bush+night+frost+air));
        [branch] if(frost>0) {
            float d=length(frame.eyeTime.xyz-i.position);
            float depth=d/ice_horizon;
            float3 veil=lerp(ice_fog,ice_crystal,caveWeight(travel));
            float optical=lerp(depth,d*ice_veil/ice_depth,caveWeight(travel));
            result=lerp(result,veil,frost*(1-exp2(-optical)));
            if(frozen) result+=iceShafts(icePos,v,d,travel);
        }
        [branch] if(night>0) {
            float range=length(frame.eyeTime.xyz-i.position);
            float opacity=1-exp2(-range/wn_mist);
            float3 veil=lerp(wn_royal,wn_fog,wn_veil);
            result=lerp(result,veil,night*opacity*wn_broken);
        }
        [branch] if(bush>0) {
            float depth=length(frame.eyeTime.xyz-i.position)/ember_horizon;
            float3 haze=lerp(ember_rim,ember_clear,saturate(-v.y));
            result=lerp(result,haze,bush*(1-exp2(-depth*depth*ember_mist)));
        }
        [branch] if(beach>0) {
            float range=length(frame.eyeTime.xyz-i.position)/tide_horizon;
            float mist=1-exp2(-range*saturate(range)*tide_veil);
            result=lerp(result,beachSky(-v),beach*mist);
        }
        [branch] if(city>0) {
            float range=length(frame.eyeTime.xyz-i.position)/city_horizon;
            float mist=1-exp2(-range*saturate(range));
            result=lerp(result,citySky(-v),city*mist);
        }
        [branch] if (chamber>0) {
            float mist=1-exp2(-length(frame.eyeTime.xyz-i.position)/flood_horizon);
            result=lerp(result,flood_veil,chamber*mist);
        }
        [branch] if (desert>0) {
            float dist=length(frame.eyeTime.xyz-i.position);
            float skyward=lerp(1,erg_skyDistance,saturate(-v.y));
            float depth=dist/(erg_horizon*skyward);
            float dust=1-exp2(-depth*saturate(depth));
            float haze=saturate(dot(-v,unit(erg_sun)));
            float3 air=lerp(erg_skyTop,erg_skyBase,squareOf(haze));
            result=lerp(result,air,desert*dust);
        }
        [branch] if (edge>0) {
            float glow=1-smoothstep(flood_rim,flood_lip,abs(gap));
            result+=edge*flood_edgePower*(seventh ? lerp(ice_ribbon,ice_cap,glow) :
                sixth ? lerp(wn_ribbon,wn_warm,glow) :
                fifth ? lerp(ember_edge,tide_foam,glow) :
                fourth ? lerp(tide_edge,tide_foam,glow) :
                third ? lerp(city_edge,erg_gold,glow) :
                lerp(second ? erg_gold : flood_shaft,flood_edgeLight,glow));
        }
    }
    [branch] if (desert>0)
        result=lerp(result,gust(result,p,v,viewPixel,travel,frame.eyeTime.w,vault),desert);
    [branch] if(night>0 && !channel) {
        float3 eye=nevaCentre(travel)+nevaAxis(frame.eyeTime.xyz,travel);
        float limit=length(frame.eyeTime.xyz-i.position);
        float3 ray=nevaAxis(-v,travel);
        if(limit>wn_edge) {
            result+=night*nevaCorona(eye,ray,limit);
            result=nevaDrift(result,eye,ray,limit,travel);
        }
    }
    [branch] if(frost>0 && zone!=3 && !fjord) {
        float d=length(frame.eyeTime.xyz-i.position);
        result=lerp(result,iceDrift(result,iceAxis(-v,travel),travel,d,viewPixel),frost);
    }
    [branch] if(bush>0) result=lerp(result,crossFires(result,i.position,-v,viewPixel,travel),bush);
    // The last bank is luminous on both faces. Match its incident
    // light at the cut plane so even a clear horizon dissolves softly.
    if(home && arcEdge>0) {
        float sunward=pow5(saturate(dot(-v,unit(arc_east))));
        result=lerp(result,arc_lower+arc_amber*(arc_powder+sunward),arcEdge);
    } else if(airborne) result+=arcEdge*arc_lower;
    // The moving review owns scene alpha. Reserve the midpoint between
    // clear and opaque as a material tag. MSAA still controls visibility.
    bool filtered = (fibre || canopy) && frame.temporal.z>=0 && frame.finishBloom.w<=0;
    o.hdr = float4(min(result*frame.reserved[1].x*frame.reserved[1].w,exposedLimit),filtered?.5:1);

    o.motion=sceneMotion(i.clip.xy,i.previous,i.viewDepth);
    return o;
}
