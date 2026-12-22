#include "daybreak.slang"

// All surfaces use the same angular front. The last spray, parachute
// hoop and pressure shield can pass over very distant backgrounds
// without imposing their scale on the actors or the nearer structures.
float arcOpen(float3 ray,float m) {
    if(m>=arc_leave && m<=arc_home) return 1;
    bool home=m>arc_home;
    float t=home ? 1-smoothstep(arc_home,arc_plant,m) : smoothstep(arc_enter,arc_leave,m);
    float2 st=ray.xy*arc_warp+float2(t,t*arc_warp);
    float fold=veilNoise(st)+arc_sideLight*veilNoise(st*arc_detail);
    if(home) fold+=(veilNoise(st*arc_breath)-.5)*arc_gap;
    float threshold=.5+ray.y*arc_rearLight+(fold-.5*(1+arc_sideLight))*arc_gap;
    return t-clamp(threshold,arc_gap,1-arc_gap);
}
float arcStation(float m) {
    return smoothstep(arc_dock,arc_orbit,m)-smoothstep(arc_entry,arc_clouds,m);
}
float arcTemperature(float m) {
    return smoothstep(arc_entry-arc_wake,arc_entry,m)-smoothstep(arc_entry,arc_clouds+arc_wakeEnd,m);
}
float arcPortal(float3 ray,float m) {
    float radius=length(ray.xy);
    float wave=veilNoise(ray.xy*arc_warp+m*arc_velocity);
    float shape=m<arc_orbit ? radius : .5-arc_sideLight*ray.y+(wave-.5)*arc_gap;
    float edge=clamp(shape+arc_ripple*(wave-.5),arc_gap,1-arc_gap);
    return arcStation(m)-edge;
}
// Project neighbouring rays without taking an implicit derivative
// inside a material branch. The differential also widens at the limb.
float2 arcUV(float3 r,float3 right,float3 north,float t) {
    return (t/arc_earthWidth)*float2(dot(r,right),-dot(r,north));
}
float2 arcStep(float3 ray,float3 dr,float3 right,float3 north,float depth,float incidence,float width) {
    float gain=dot(dr,unit(arc_axis))/max(incidence,width);
    return arcUV(dr-ray*gain,right,north,depth);
}
float3 arcTilt(float3 ray,float c,float s) {
    return float3(ray.x,c*ray.y+s*ray.z,c*ray.z-s*ray.y);
}
float2 arcPlane(float3 ray) {
    return ray.xz/max(-ray.y,arc_disc);
}

float3 arcGlow(float3 r,float3 s,float width,float mask) {
    float3 delta=r-unit(s);
    float d=length(delta);
    float core=1-smoothstep(arc_disc-width,arc_disc+width,d);
    float rays=exp2(-abs(delta.y)/arc_streak-d/arc_gap);
    float skirt=arc_disc/(d+arc_disc);
    return arc_edge*mask*(core/arc_streak+arc_gain*skirt+arc_rays*rays);
}

// Use the near intersection, with the planet centred on 'axis'. The
// discriminant gives a stable incidence angle at the horizon too.
float3 arcEarth(float3 ray,float m,float width,float3 dx,float3 dy) {
    float3 axis=unit(arc_axis);
    float distance=arc_radius+arc_altitude;
    float ratio=arc_radius/distance;
    float tangent=sqrt(1-squareOf(ratio));
    float a=dot(ray,axis);
    float edge=a-tangent;
    float incidence=sqrt(max(0,(a+tangent)*edge));
    float t=distance*(a-incidence);
    float3 right=unit(cross(axis,float3(0,0,-1)));
    float3 north=cross(axis,right);
    float2 uv=float2(arc_longitude,arc_latitude)+arcUV(ray,right,north,t);
    uv.y-=arc_drift*(m-arc_dock)/(arc_clouds-arc_dock);
    float4 terrain=albedo.SampleGrad(wrap,uv,arcStep(ray,dx,right,north,t,incidence,width),
                                           arcStep(ray,dy,right,north,t,incidence,width));
    float3 n=unit(t*ray-axis*distance);
    float sunlit=saturate(dot(n,unit(arc_key))+arc_sideLight);
    float3 land=terrain.rgb*terrain.rgb*lerp(arc_deep,arc_beam/PI,sunlit);
    float gloss=saturate(dot(reflect(ray,n),unit(arc_solar)));
    land+=arc_edge*terrain.a*arc_glint*exp2((gloss-1)/arc_streak);
    float depth=exp2(-abs(edge)/arc_arc);
    land=lerp(land,arc_rayleigh,arc_scatter*depth);
    float3 space=arc_night;
    // One sparse star field fixed to the sky. Integrate each glint
    // over the projected pixel instead of turning cells on and off.
    float2 st=arc_stars*ray.xy;
    float2 tile=floor(st);
    float power=clockNoise(float3(tile,1));
    float2 centre=lerp(arc_gap,1-arc_gap,float2(clockNoise(float3(tile,2)),clockNoise(float3(tile,3))));
    float2 delta=frac(st)-centre;
    float blur=squareOf(arc_sharp)+squareOf(width*arc_stars)/12;
    float star=smoothstep(1-arc_density,1,power)*exp2(-dot(delta,delta)/blur);
    space+=arc_spark*star*squareOf(arc_sharp)/blur;
    float disc=smoothstep(-width,width,edge);
    float3 colour=lerp(space,land,disc);
    colour+=lerp(arc_rayleigh,arc_horizon,disc)*exp2(-abs(edge)/arc_bloom);
    colour+=arc_rayleigh*depth*arc_scatter*disc;
    float ember=exp2(-abs(edge)/arc_bloom-length(ray.xz-unit(arc_solar).xz)/arc_gap);
    return colour+arc_edge*ember+arcGlow(ray,arc_solar,width,1-disc);
}

float3 arcLuminance(float4 deck,float back) {
    float3 beam=deck.r*arc_beamColour;
    float3 diffuse=squareOf(deck.g)*arc_skyColour+deck.a*arc_shadowColour;
    // Emphasise the fine, high cumulus fringe at grazing incidence.
    float rim=back*(deck.b+deck.r)*(1-deck.a);
    return arc_gain*(beam+diffuse)+rim*arc_edge;
}
float3 arcDrift(float3 light,float2 plane,float slope,float index,float phase,
                float2 offset,float back,float clear,float2 gx,float2 gy) {
    float distance=(index-phase)*arc_cloudScale+arc_firstDeck;
    float2 shift=offset+frac(index*float2(arc_rearLight,arc_sideLight));
    float2 st=plane*max(0,distance)+shift;
    float2 dx=distance*gx,dy=distance*gy;
    float4 deck=normalMap.SampleGrad(wrap,st,dx,dy);
    // Relief displacement follows the first moment of the scattering
    // integral. Clamp the parallax over a distant band at grazing view.
    float2 top=plane*arc_blend*deck.b*slope;
    deck=normalMap.SampleGrad(wrap,st-top,dx,dy);
    float presence=smoothstep(0,arc_blend,distance)*
        (1-smoothstep(2*arc_cloudScale,3*arc_cloudScale,distance));
    float through=exp2(-arc_haze*distance/max(slope,arc_softness));
    float alpha=presence*clear*smoothstep(0,arc_haze,slope)*through;
    float3 scatter=arcLuminance(deck,back);
    return light*(1-alpha*deck.a)+scatter*alpha;
}

// The aerial district has the same five-arch bridges and river width
// as the street. Carry the halo and the light field across the turn.
struct QuaySample {
    float3 tint,normal;
    float2 uv,footprint;
    float range;
    uint kind,finish;
};

// Analytic area of a repeating slit inside one pixel. Window sashes
// and standing seams converge to their true coverage in the distance.
float arcRow(float x,float cover) {
    return floor(x)*cover+min(frac(x),cover);
}
float arcCoverage(float x,float cover,float extent) {
    float w=max(arc_pitch,extent);
    float start=x+.5*(cover-w-1);
    return saturate((arcRow(start+w,cover)-arcRow(start,cover))/w);
}

float arcScreen(float2 coord,float height,float bias) {
    float stamp=albedo.SampleLevel(wrap,coord,0).r*arc_caster;
    return smoothstep(bias,bias+arc_penumbra,stamp-height);
}
float3 arcSeine(float3 ray,float2 p,float bank,float width,float m) {
    float2 st=float2(p.x*arc_powder,p.y*arc_gain);
    float ripple=veilNoise(st+float2(0,m*arc_velocity));
    float gloss=veilNoise(st*arc_warp-float2(0,m*arc_pursuit));
    // Integrate the short waves as the river recedes.
    gloss=lerp(gloss,.5,saturate(width*arc_warp));
    ripple=lerp(ripple,.5,saturate(width*arc_powder));
    float path=ray.x+ray.z*arc_waterLine;
    path+=(ripple+gloss-1)*arc_gap;
    float mask=exp2(-squareOf(path/arc_sheen));
    float horizon=pow5(1-saturate(-ray.y));
    float3 calm=lerp(arc_riverTint*arc_skyColour,arc_amber,sqrt(horizon));
    float3 light=lerp(calm,arc_amber,mask);
    float shine=exp2(-squareOf(path/arc_breeze))*(ripple+gloss);
    float mirror=1-smoothstep(0,arc_gap,min(bank,1-bank)+arc_breeze*(gloss+ripple-1));
    float3 reflected=lerp(light,arc_verdure*arc_middle,mirror);
    return reflected*(arc_shadowGain+arc_powder*ripple)+arc_edge*shine*arc_scatter*(1-mirror);
}

float3 arcStreet(QuaySample q,float3 p,float3 ray,float c,float s,float width,float m) {
    float3 n=unit(arcTilt(q.normal,c,s));
    if(dot(n,ray)>0) n=-n;
    float2 st=float2(.5,.75)+(p.xz-p.y*arc_sun.xz/arc_sun.y)/arc_relief;
    float bias=arc_penumbra*(1-saturate(dot(n,unit(arc_sun))));
    float2 spread=.5/arc_relief*float2(1,1);
    float shade=.25*(arcScreen(st+spread,p.y,bias)+arcScreen(st-spread,p.y,bias)+
        arcScreen(st+spread*float2(1,-1),p.y,bias)+arcScreen(st+spread*float2(-1,1),p.y,bias));
    float nl=saturate(dot(n,unit(arc_sun)));
    float3 sky=lerp(arc_shadowColour,arc_skyColour,.5+.5*n.y)*arc_rearLight;
    float3 direct=nl*arc_direct/PI;
    float mottle=veilNoise(p.xz+float2(0,p.y));
    float speck=veilNoise(p.zy*arc_detail+p.x);
    float dust=arc_sideLight+arc_powder*(mottle+speck);
    float3 dye=q.tint*dust;
    float glint=0;
    if(q.finish==2) {
        float2 uv=q.uv*float2(1,arc_panes);
        float2 size=q.footprint*float2(1,arc_panes);
        float sash=arcCoverage(uv.x,2*arc_windowCut,size.x)*arcCoverage(uv.y,arc_sideLight,size.y);
        float cornice=arcCoverage(uv.y+.5,arc_sheen,size.y);
        dye*=lerp(1,arc_windowTint,sash)*(1+cornice*arc_scatter);
        glint=sash*arc_roofLight;
    } else if(q.finish==3) {
        float seam=arcCoverage(q.uv.x*arc_detail,arc_sheen,q.footprint.x*arc_detail);
        float stacks=arcCoverage(q.uv.x,arc_windowCut,q.footprint.x);
        float ledge=arcCoverage(q.uv.y,arc_windowCut,q.footprint.y);
        float row=veilNoise(float2(floor(q.uv.x),floor(p.y)));
        dye*=lerp(arc_windowTint,arc_amber,row+arc_gap);
        dye*=1-arc_rearLight*stacks*ledge;
        dye+=arc_amber*arc_roofLight*arcCoverage(q.uv.y,arc_sheen,q.footprint.y);
        dye*=1-arc_powder*seam;
        glint=arc_roofLight+seam*arc_powder;
    } else if(q.finish==4) {
        float crown=veilNoise(p.xz*arc_scatter);
        float bud=veilNoise((p.xy+p.zy)*arc_warp);
        dye*=lerp(arc_sideLight,arc_gain,crown)*lerp(arc_rearLight,1+arc_scatter,bud);
        direct+=arc_amber*arc_scatter;
    } else if(q.finish==5) {
        float glisten=arcScreen(st,p.y,0);
        return (1-arc_shadowGain*max(glisten,shade))*arcSeine(ray,p.xz,q.uv.y,width,m);
    }
    float3 pickup=reflect(ray,n)-unit(arc_east);
    float shine=exp2(-dot(pickup,pickup)/arc_haze);
    float3 sun=dye*direct+arc_amber*glint*shine;
    float eave=albedo.SampleLevel(wrap,float2(.5,.75)+p.xz/arc_relief,0).g*arc_caster;
    float open=1-arc_scatter*saturate((eave-p.y)/arc_caster);
    return arc_riverTint*arc_gain*(dye*sky*open+(1-shade)*sun);
}

float3 arcDive(float3 ray,float m,float width,float3 dx,float3 dy,QuaySample q) {
    bool home=m>arc_orbit;
    float drop=saturate((m-arc_clouds)/(arc_plant-arc_clouds));
    float pitch=radians(lerp(arc_incline,arc_approachTilt,drop));
    float c=cos(pitch),s=sin(pitch);
    float3 d=arcTilt(ray,c,s);
    float east=saturate(dot(d,unit(arc_east)));
    float back=pow5(east);
    float3 blue=lerp(arc_middle,arc_top,sqrt(saturate(d.y)));
    float3 haze=lerp(arc_lower,arc_edge,back);
    float3 light=lerp(blue,haze,exp2(-abs(d.y)/arc_softness));
    float slope=saturate(-d.y);
    float2 floorPlane=arcPlane(d);
    float2 gx=arcPlane(d+arcTilt(dx,c,s))-floorPlane;
    float2 gy=arcPlane(d+arcTilt(dy,c,s))-floorPlane;
    float height=home ? lerp(arc_wide,arc_closeView,drop) : arc_oversea;
    float2 ground=float2(arc_riverX,arc_riverY)+floorPlane*height;
    float beyond=arc_riverY-ground.y;
    float turn=smoothstep(arc_spacing,3*arc_spacing,beyond);
    ground.x+=3*arc_bank*turn;
    float2 uv=arc_oversea*floorPlane+float2(arc_longitude,arc_latitude);
    float4 ocean=albedo.SampleGrad(wrap,uv,gx*height,gy*height);
    float4 city=orm.SampleGrad(wrap,ground,gx*height,gy*height);
    float4 terrain=home ? city : ocean;
    float3 tint=lerp(arc_beamColour,arc_riverTint,drop);
    float3 below=terrain.rgb*terrain.rgb*arc_gain*tint;
    if(home) {
        float trail=terrain.a*(1-smoothstep(0,arc_sideLight,-d.y));
        below=lerp(below,arc_riverTint*arc_skyColour,trail*arc_scatter);
    }
    if(!home) below=lerp(below*arc_middle,arc_deep,arc_shadowGain);
    float specular=exp2((dot(reflect(d,float3(0,1,0)),unit(arc_east))-1)/arc_softness);
    below+=terrain.a*arc_glint*arc_edge*specular;
    float phase=(m-arc_enter)/arc_fall;
    float2 offset=phase*float2(arc_cross,-arc_pursuit);
    float clear=1-smoothstep(arc_home-arc_cloudOut,arc_home+arc_delivery,m);
    float2 shadowUV=offset+floorPlane*height*arc_rearLight;
    float shadow=normalMap.SampleGrad(wrap,shadowUV,gx*height*arc_rearLight,gy*height*arc_rearLight).a;
    below*=1-arc_shadowGain*shadow*clear;
    float dawn=home ? smoothstep(arc_home-arc_cloudOut-arc_fall,arc_home,m) : 0;
    float fog=exp2(-height*lerp(arc_falloff,arc_mist,dawn)/max(slope,arc_softness));
    float veil=smoothstep(0,arc_haze,slope);
    float3 air=lerp(haze,lerp(arc_middle,arc_top,1-drop),arc_shadowGain);
    air=lerp(air,lerp(arc_lower,arc_amber,arc_powder),dawn*arc_sideLight);
    below=lerp(air,below,fog);
    if(home) below+=arc_edge*arc_sheen*turn*terrain.a;
    light=lerp(light,below,veil);
    [branch] if(q.kind!=0) {
        float fade=smoothstep(arc_home-arc_cloudOut,arc_home,m);
        float range=q.range/arc_backdropSize;
        float3 p=(d*range+float3(0,height,0))/arc_pitch;
        float3 architecture;
        if(q.kind==2) {
            float nl=abs(dot(unit(q.normal),unit(arc_sun)));
            architecture=(arc_shadowColour+arc_sunset*nl)*arc_powder;
        } else {
            float off=length(float2((p.x+p.z*arc_sheen)*arc_gain,p.z));
            fade*=1-smoothstep(arc_fadeRadius,arc_blendRadius,off);
            architecture=arcStreet(q,p,d,c,s,width*range/arc_pitch,m);
        }
        float transmission=exp2(-range*arc_mist);
        architecture*=1-arc_shadowGain*shadow*clear;
        light=lerp(light,lerp(air,architecture,transmission),fade);
    }
    // Start one bank outside each end of the active interval. Swaps
    // then always happen at zero contribution, even on fast descent.
    [unroll] for(int k=3;k>=0;--k)
        light=arcDrift(light,floorPlane,slope,floor(phase)+k,phase,offset,back,clear,gx,gy);
    float2 stream=float2(d.x-d.y*arc_east.x,phase*arc_cross);
    float shaft=veilNoise(stream*arc_breath)+veilNoise(stream*arc_fibres)*arc_powder;
    light+=arc_rays*back*shaft*arc_edge*smoothstep(-arc_gap,arc_gap,d.y);
    return light+arcGlow(d,arc_east,width,1);
}

// Pressure waves trail out towards the rim of the transfer window.
// The centre stays clear. Rise and decay follow course time, never
// a frame counter or camera shake.
float3 arcShield(float3 ray,float m) {
    float heat=arcTemperature(m);
    float r=length(ray.xy);
    float side=smoothstep(arc_core,arc_fringe,r);
    float2 radial=ray.xy/max(r,arc_disc);
    float t=(m-arc_entry)*arc_velocity;
    // Use a continuous circular field rather than a longitude seam.
    float2 wind=radial*(arc_fibres/(2*PI)+r*arc_warp-t);
    float curl=veilNoise(ray.xy*arc_warp-t);
    float streak=veilNoise(wind+arc_warp*curl);
    float filament=veilNoise(wind*arc_detail+streak);
    float fold=squareOf(saturate(streak+filament*arc_powder));
    fold*=fold;
    float d=r-arc_fringe+arc_ripple*(curl+streak-1);
    float glow=exp2(-abs(d)/arc_blend);
    float3 corona=arc_flame*side*fold+arc_ember*glow*(arc_powder+filament);
    return heat*corona;
}

float3 arcSky(float3 ray,float m,float3 dx,float3 dy,QuaySample q) {
    float width=max(length(dx),length(dy));
    float3 colour=0;
    [branch] if(m<arc_orbit || m>arc_entry) colour=arcDive(ray,m,width,dx,dy,q);
    [branch] if(m>arc_dock && m<arc_clouds) {
        float3 planet=arcEarth(ray,m,width,dx,dy);
        float wave=arcPortal(ray,m);
        float t=smoothstep(-arc_blend,arc_blend,wave);
        colour=lerp(colour,planet,t);
        colour+=exp2(-abs(wave)/arc_ridge)*lerp(arc_horizon,arc_edge,arcTemperature(m));
    }
    if(m>arc_entry-arc_wake && m<arc_clouds+arc_wakeEnd)
        colour+=arcShield(ray,m);
    return colour;
}

float3 arcAmbient(float3 normal,float station,float heat) {
    float3 daylight=lerp(arc_down,arc_up,.5+.5*normal.y);
    float reflected=saturate(.5+.5*dot(normal,unit(arc_axis)));
    float3 spacecraft=lerp(arc_darkSky,arc_earthshine,reflected);
    return lerp(daylight,spacecraft,station)+heat*arc_ember*(1-abs(normal.z));
}

float3 arcReturn(float3 ray,float rough,float station,float heat) {
    float3 day=lerp(arc_lower,arc_middle,saturate(ray.y));
    float side=dot(ray,unit(arc_axis));
    float horizon=sqrt(1-squareOf(arc_radius/(arc_radius+arc_altitude)));
    float3 planet=lerp(arc_night,arc_horizon,smoothstep(horizon-rough,horizon+rough,side));
    float shutter=saturate(dot(ray,unit(arc_solar)));
    return lerp(day,planet,station)+arc_metal*pow5(shutter)*(1-rough)+arc_flame*(heat*length(ray.xy));
}

float3 arcReflection(Surface s,float3 v,float station,float heat) {
    float3 f=lerp(ice_rime,s.base.rgb,s.metal);
    float3 lookup=fieldIntegral(saturate(dot(s.n,v)),s.rough);
    float3 incoming=arcReturn(reflect(-v,s.n),s.rough,station,heat);
    return incoming*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}

// Thin canopy cloth catches transmitted sunlight. The amber back of an
// array is a separate solid and returns a warmer reflection than its cells.
float3 arcEquipment(float3 lit,Surface s,float3 n,float3 v,float3 l,float open,
                    float access,float range,uint tag,float station,float heat) {
    float3 pick=reflect(-v,n);
    float3 rim=arcReturn(pick,s.rough,station,heat);
    float facing=1-saturate(dot(n,v));
    float edge=squareOf(facing);
    float exposure=lerp(1-arc_blockade,1,open);
    [branch] if(tag==1) {
        float back=saturate(dot(l,-n));
        float3 weave=sqrt(saturate(s.base.rgb));
        lit+=weave*(back*arc_weave+edge*arc_grain)*arc_sunCloth*exposure*frame.radiance.rgb/PI;
    } else if(tag==2) {
        float slit=1-smoothstep(0,arc_coat,abs(dot(pick,unit(arc_axis))-arc_scatter));
        float3 visor=arc_horizon*(slit*arc_edgeFill);
        lit+=exposure*(visor+rim*arc_aerial)*(arc_eyeline+edge);
    } else if(tag>=3) {
        float3 glaze=tag==4 ? arc_earthshine : arc_copper;
        float forward=pow5(saturate(dot(pick,l)));
        float glint=tag==5 ? arc_weave : arc_grain;
        lit+=glint*glaze*exposure*(edge+forward)*lerp(arc_ink,1,access);
        // Sun through the polyimide backing is visible on the cold
        // face even when its reflection faces empty space.
        if(tag==3 || tag==4) {
            float back=abs(dot(n,l));
            float3 sheet=sqrt(saturate(s.base.rgb));
            float glow=tag==3 ? arc_nightRim : arc_eyeline;
            lit+=glaze*sheet*glow*back*lerp(arc_edgeFill,1,open);
        }
    }
    float depth=range/arc_fall;
    float3 veil=lerp(arc_lower,arc_middle,saturate(-v.y));
    return lerp(lit,veil,(1-station)*(1-exp2(-depth*depth*arc_aerial)));
}

float3 arcRim(float3 lit,float3 dye,float3 n,float3 v,float3 l,float ambient,float shadow,
              float air,float station,float heat,bool hair,bool skin) {
    float grazing=1-saturate(dot(n,v));
    float silhouette=squareOf(grazing);
    float scatter=saturate(dot(n,l)+arc_edgeFill);
    float key=lerp(arc_dayRim,arc_nightRim,station);
    float veil=1-shadow*arc_blockade;
    float3 edge=lerp(arc_edge,arc_copper,station)+arc_flame*heat;
    float blue=saturate(dot(n,unit(arc_axis)))*station*arc_grain;
    float strength=hair ? arc_edgeFill+silhouette : skin ? arc_eyeline*silhouette : silhouette;
    float3 tint=hair ? sqrt(saturate(lit+arc_edge*arc_eyeline)) : sqrt(saturate(dye));
    float3 wrap=(edge*key*scatter*veil+arc_earthshine*blue)*tint;
    return lit+wrap*(strength*ambient*air);
}
