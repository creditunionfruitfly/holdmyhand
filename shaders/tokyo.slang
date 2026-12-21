// Stretch the last disc in the canyon into a column of wet neon.
// Project all scenery and the sky onto a common rounded tunnel, so
// a point on the near shop and one on the far cliff agree on the wipe.
float rainFront(float3 p,float travel,bool scenery) {
    float t=(travel-city_enter)/(city_leave-city_enter);
    if(t<=0) return -city_horizon;
    if(t>=1) return city_horizon;
    float gate=city_front*(1-2*t)/(2*t*(1-t));
    if(scenery) {
        float3 eye=frame.eyeTime.xyz-float3(0,0,travel);
        float3 ray=p-eye;
        float2 axis=erg_sun.xy/(-erg_sun.z);
        float open=smoothstep(0,.5,t);
        float2 q=ray.xy+ray.z*axis*(1-open);
        float2 scale=float2(flood_post,lerp(flood_post,flood_bank,open));
        float3 test=float3(q/scale,ray.z/city_horizon);
        p=eye+ray*rsqrt(max(dot(test,test),squareOf(flood_joint)));
    }
    float gap=(-p.z-travel)-gate;
    if(scenery) gap*=city_front/max(gate,city_front);
    [branch] if(abs(gap)<flood_blend) {
        float ribbon=p.x+flood_grain*p.y;
        float thin=sin(ribbon/flood_rim);
        float body=sin(ribbon/flood_ripple+cos(p.z/city_front));
        float ripple=veilNoise(float2(ribbon/flood_ripple,p.y/city_front));
        float bend=flood_lip*body+flood_ripple*thin+city_front*city_pool*(ripple-.5);
        gap+=bend*(1-smoothstep(flood_lip,flood_blend,abs(gap)));
    }
    return gap;
}

float3 citySky(float3 d) {
    float edge=1-saturate(d.y);
    return lerp(city_skyTop,city_skyBase,squareOf(edge*edge));
}

float3 cityIrradiance(float3 p,float3 n) {
    float3 t=(float3(p.xy,-p.z)-city_start)/city_steps;
    t=clamp(t,0,float3(city_nx,city_ny,city_nz)-1);
    float dy=t.y>=city_ny-1 ? 0 : city_nx;
    float2 at=float2(t.z,t.x+floor(t.y)*city_nx)+float2(city_left,city_top);
    float poly[9]={1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,
                   n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    float3 sum=0;
    [unroll] for(uint k=0;k<9;k++) {
        float2 uv=at+float2(k%3*city_nz,k/3*city_nx*city_ny);
        float3 a=fieldSample(9,uv);
        float3 b=fieldSample(9,uv+float2(0,dy));
        sum+=poly[k]*(lerp(a,b,frac(t.y))-(k==0 ? 0 : city_bias));
    }
    return max(0,sum)/PI;
}

float3 cityRadiance(float3 r,float rough) {
    float side=float(flood_side-2);
    float2 uv=clamp(envOctahedron(r)*side-.5,0,side-1);
    float level=saturate(rough)*3;
    uint a=min(uint(level),2u);
    uv+=float2(float(city_left)+float(a)*side,city_top+3*city_nx*city_ny);
    return lerp(fieldSample(9,uv),fieldSample(9,uv+float2(side,0)),level-a);
}

float3 cityReflection(Surface s,float3 v) {
    float3 lookup=fieldIntegral(saturate(dot(s.n,v)),s.rough);
    float3 f=lerp(.04,s.base.rgb,s.metal);
    return cityRadiance(reflect(-v,s.n),s.rough)*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}

// The street and paint keep their colour and normal. Their packed
// linear slot is a sheet of 64 reflected views, radiance + axial range.
float4 reflectedSample(uint id,float2 slope) {
    float2 uv=float2(.5*(1+slope.x/city_slope),slope.y/city_slope);
    float2 guard=.5/float2(city_cols,city_rows);
    float2 cell=float2(id%city_columns,id/city_columns);
    float2 pos=(cell+clamp(uv,guard,1-guard))/float2(city_columns,city_tiles/city_columns);
    return orm.SampleLevel(wrap,float2(pos.x,pos.y*.5),0);
}

float3 reflectedEye(uint id,float3 p,float2 slope) {
    float z=city_zero+city_stride*id;
    float depth=max(reflectedSample(id,slope).a,city_start.y);
    // Shift by the actual impact point, preserving the projected
    // direction for distant sky even during jumps and side steps.
    float2 offset=p.xy+float2(0,city_capture.y)+slope*(p.z+z);
    return reflectedSample(id,slope+offset/depth).rgb;
}

// Intersect a reflected ray with a vertical light sheet. Widen each
// footprint by the wet film cone and preserve the projected area as a
// source recedes. A line only loses contrast along its narrow axis.
float wetLamp(float3 delta,float2 slope,float radius,float span) {
    float distance=-delta.z;
    float2 miss=abs(slope*distance-delta.xy);
    miss.x=max(0,miss.x-span);
    float2 width=radius+max(distance,0)*city_blur*float2(city_pool,1);
    float2 axis=miss/width;
    float weight=radius/width.y;
    if(span==0) weight*=radius/width.x;
    float range=saturate(distance/radius)*(1-smoothstep(0,city_horizon,distance));
    return weight*range/squareOf(1+dot(axis,axis));
}

float3 lampFilm(float3 origin,float2 slope,uint id) {
    float3 nose=instances[id].world.w.xyz-origin;
    Transform head=instances[id+1].world;
    float3 line=instances[id+2].world.w.xyz-origin;
    float3 wave=instances[id+3].world.w.xyz-origin;
    float3 lamp=0;
    [branch] if(abs(nose.z)<city_horizon) {
        float3 beam=nose+city_beam;
        float3 other=nose+city_beam*float3(-1,1,1);
        lamp+=city_lamp*(wetLamp(beam,slope,city_wheel,0)+wetLamp(other,slope,city_wheel,0));
    }
    [branch] if(abs(head.w.z-origin.z)<city_horizon) {
        float3 pupil=head.apply(float4(city_pupil,1)).xyz-origin;
        float3 other=pupil-2*city_pupil.x*head.x.xyz;
        lamp+=city_amber*(wetLamp(pupil,slope,city_orbit,0)+wetLamp(other,slope,city_orbit,0));
        line.y+=city_band;
        lamp+=city_amber*wetLamp(line,slope,city_band,city_street/2);
    }
    wave.y+=city_bead;
    lamp+=city_foam*wetLamp(wave,slope,city_bead,city_street/2)*saturate(wave.y/city_bead);
    return city_tube*lamp;
}


// The lower half of the street sheet holds the two walking lines.
// Reproject the floor ray to the crossing, in the moving frame of the
// first hip. Never interpolate an ambient shadow into the canopy image.
float4 castTile(uint id,float2 uv,bool foot) {
    const float height=float(city_rows/city_streams);
    const float contact=float(city_contactRows);
    float2 span=float2(city_cols,foot ? contact : height-contact);
    float2 at=clamp(uv*span,.5,span-.5);
    at+=float2(id%city_columns,id/city_columns)*float2(city_cols,height);
    if(foot) at.y+=height-contact;
    float2 sheet=float2(city_cols*city_columns,city_rows*(city_tiles/city_columns));
    float2 coord=at/sheet;
    return orm.SampleLevel(wrap,float2(coord.x,(1+coord.y)*.5),0);
}

void castFilm(float3 p,float2 slope,float3 marker,uint stream,inout float3 glow,inout float access) {
    float distance=p.z-marker.z;
    [branch] if(marker.y>=0 && distance>=-city_spacing && distance<city_horizon) {
        float poseIndex=marker.y*float(city_walkFrames-1);
        uint a=min(uint(poseIndex),city_walkFrames-2);
        float w=poseIndex-float(a);
        uint tile=stream*city_walkFrames+a;
        float side=sign(marker.x);
        float start=(side*(p.x-marker.x)+1.5*city_spacing)/city_spread;
        float2 impact=float2(start,distance/city_spacing+.5);
        [branch] if(all(impact>0) && all(impact<1)) {
            float shadow=lerp(castTile(tile,impact,true).a,castTile(tile+1,impact,true).a,w);
            access*=1-saturate(shadow);
        }
        float2 hit=float2(start+side*distance*slope.x/city_spread,
                          (p.y+distance*slope.y)/(2*city_spacing));
        [branch] if(distance>0 && all(hit>0) && all(hit<1)) {
            float4 shape=lerp(castTile(tile,hit,false),castTile(tile+1,hit,false),w);
            float fade=1-smoothstep(city_front,city_horizon,distance);
            glow=glow*(1-fade*shape.a)+fade*shape.rgb;
        }
    }
}

float3 wetStreet(Surface s,float3 p,float3 v,float3 geometric,float travel,bool stripe,uint lamps,float3 base) {
    float3 n=unit(lerp(geometric,s.n,city_pool));
    float3 ray=reflect(-v,n);
    float2 slope=ray.xy/max(-ray.z,city_blur);
    float station=clamp((travel-frame.eyeTime.z-city_zero)/city_stride,0,city_tiles-1);
    uint a=min(uint(station),city_tiles-2);
    float3 glow=lerp(reflectedEye(a,p,slope),reflectedEye(a+1,p,slope),station-a);
    float3 local=p+float3(0,0,travel);
    glow+=lampFilm(local,slope,lamps);
    float access=1;
    // Back to front. The near party can mask the more distant one.
    castFilm(local,slope,instances[lamps+5].world.w.xyz,1,glow,access);
    castFilm(local,slope,instances[lamps+4].world.w.xyz,0,glow,access);
    float3 lookup=fieldIntegral(saturate(dot(v,n)),s.rough);
    float f0=squareOf((waterIndex-1)/(waterIndex+1));
    float gloss=f0*(lookup.x-lookup.y)+lookup.y;
    float gain=stripe ? city_pool : 1;
    // A second, rougher lobe follows the mineral colour under the film.
    float wet=1-smoothstep(city_blur,city_pool,s.base.b);
    float strength=lerp(gloss,city_shine,wet*city_shine);
    return (base+glow*(strength*gain*s.ao*saturate(geometric.y)))*access;
}

// Colour from the two banks of shop windows. The lamps are fixed to
// the street. Moving the camera alone cannot move their pools of light.
float2 shopSpill(float3 p) {
    float t=-PI*p.z/city_bay;
    float2 pools=float2(sin(t),cos(t));
    float height=(p.y-city_shopHeight)/city_bay;
    float2 lateral=float2(p.x,-p.x)/city_bay+1;
    float2 reach=rcp(1+lateral*lateral+height*height);
    return reach*(1+city_windowGain*pools);
}

float3 shopCard(float3 p,float3 n) {
    float2 offset=shopSpill(p);
    float grad=(city_shopHeight-p.y)/city_bay;
    float2 facing=saturate(float2(-n.x,n.x)+n.y*grad);
    float2 light=offset*facing*city_windowGain;
    return light.x*city_warm+light.y*city_cool;
}

// Broad coloured filament response, independent of the high frequency
// normal maps. Hair cards turn into the lens, so let their cutout edges
// catch the near sill even when the ribbon normal is facing the camera.
float3 shopEdge(float3 p,float3 n,float3 v,float3 pigment,bool hair) {
    float2 pools=shopSpill(p);
    float edge=1-saturate(dot(n,v));
    float2 side=float2(-n.x,n.x);
    if(hair) {
        side=lerp(side,float2(-p.x,p.x),city_pool);
        edge=lerp(edge,1,city_pool);
    }
    float2 weight=pools*saturate(side+city_pool)*edge;
    float3 trim=weight.x*city_warm+weight.y*city_cool;
    float3 sheen=lerp(sqrt(saturate(pigment)),float3(1),edge);
    return city_rimGain*trim*sheen;
}

float3 opal(float3 p,float3 n,float3 v,float3 pigment) {
    // The two sides of the ruff turn from teal to amethyst as it banks.
    // Reflect the neutral underside lettering back up into the scale coat.
    float facing=saturate(dot(v,n));
    float3 iridescent=lerp(city_warm,city_edge,saturate(n.x+facing));
    float fresnel=squareOf(1-facing);
    float3 scutes=sqrt(saturate(pigment));
    float3 rim=iridescent*(fresnel+city_pearl)*lerp(scutes,1,fresnel);
    float3 belly=scutes*city_direct.bgr*saturate(-n.y);
    return city_pearl*(rim+belly);
}
