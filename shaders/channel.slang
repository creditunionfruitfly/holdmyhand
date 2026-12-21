// The mirror holds reflected rays from below the waterline. Alpha is
// log distance from that virtual eye to the closest hit, sky included.
float2 nevaUV(float3 ray) {
    return float2((degrees(atan2(ray.x,-ray.z))-wn_base)/wn_arc,
                  degrees(asin(saturate(ray.y)))/wn_elevation);
}
float4 nevaView(uint k,float2 polar) {
    float2 edge=.5/float2(wn_columns,wn_lines);
    float2 uv=clamp(polar,edge,1-edge);
    return albedo.SampleLevel(wrap,float2(uv.x,(k+uv.y)/wn_views),0);
}
float3 nevaImage(uint k,float3 pos,float3 ray,float3 sky) {
    float2 polar=nevaUV(ray);
    float z=exp2(nevaView(k,polar).a*log2(wn_range));
    float3 origin=nevaCentre(wn_from+k*wn_chunk);
    origin.y=2*wn_water-origin.y-wn_height;
    // Solve for the positive intersection with the stored depth shell.
    // A ray missing that shell retains its original bearing.
    float3 delta=pos-origin;
    float proj=dot(ray,delta);
    float len=sqrt(max(0,z*z-dot(delta,delta)+proj*proj))-proj;
    float3 corrected=unit(ray*max(wn_joint,len)+delta);
    float weight=smoothstep(0,wn_height,len);
    float2 uv=nevaUV(unit(lerp(ray,corrected,weight)));
    float3 rgb=nevaView(k,uv).rgb;
    float valid=min(min(uv.x,1-uv.x)*wn_arc,(1-uv.y)*wn_elevation);
    return lerp(sky,rgb*rgb*wn_gain,smoothstep(0,degrees(wn_ripple),valid));
}

// Evaluate the footprint of a second, moving light in ray space. The
// solid body occludes most of its own glow. A narrow taper catches the
// broken highlights farther up the trail. Neither uses a screen decal.
float3 nevaTrack(float3 pos,float3 ray,float travel,float grain) {
    float3 rock=fallingRock(travel)-pos;
    float3 axis=unit(wn_drift);
    float c=dot(axis,ray);
    float s=clamp((c*dot(rock,ray)-dot(rock,axis))/max(wn_joint,1-c*c),0,wn_tail);
    float3 p=rock+s*axis;
    float3 miss=ray*dot(ray,p)-p;
    float r=wn_rock*(1-s/wn_tail);
    float d=length(miss)/max(wn_joint,r);
    float shine=(1-smoothstep(wn_halo,1+wn_halo,d))*saturate(2*r/wn_rock);
    float seam=veilNoise(miss.xy/wn_period);
    float bloom=exp2(-d)*wn_polish;
    return wn_flint*wn_gain*(bloom+shine*(grain+seam))*nevaFire(travel);
}
float3 nevaSplash(float3 light,float3 pos,float3 ray,float age,float grain) {
    float3 origin=wn_impactPoint-pos;
    float advance=dot(origin.xz,ray.xz)/max(wn_joint,dot(ray.xz,ray.xz));
    if(advance<=0) return light;
    float3 offset=ray*advance-origin;
    float h=age<wn_rise ? 1-squareOf(1-age/wn_rise) :
                          1-squareOf((age-wn_rise)/(wn_hang-wn_rise));
    float height=offset.y/max(wn_joint,h*wn_jet);
    float width=wn_collar*(1+age/wn_hang)*(1+grain);
    float profile=length(offset.xz)/width;
    float plume=1-smoothstep(wn_undulate,1+wn_halo,length(float2(profile,height)));
    float opacity=smoothstep(0,wn_heat,age)*(1-smoothstep(wn_hang-wn_heat,wn_hang,age));
    return lerp(light,wn_spray*(grain+wn_submerge),plume*opacity);
}

// Elongate caisson and bridge lamps across the small unresolved
// wavelets. Work in metres on the bridge's near face. At grazing angles
// the light column broadens with distance, preserving the dark troughs.
float3 nevaGleam(float3 pos,float3 ray,float grain) {
    float a=radians(wn_skew);
    float2 nearSide=float2(sin(a),cos(a));
    float2 tangent=float2(nearSide.y,-nearSide.x);
    float2 delta=pos.xz+float2(wn_bridgeExtent/2,wn_bridge);
    float d=(dot(delta,nearSide)-wn_deckWidth/2)/max(wn_ripple,-dot(ray.xz,nearSide));
    float x=abs(dot(delta+d*ray.xz,tangent));
    if(d<0 || x>wn_bridgeExtent/2) return 0;
    float gap=(wn_bridgeExtent-2*wn_halfSpan)/4;
    float pier=min(abs(x-wn_halfSpan-wn_pivot),abs(x-wn_halfSpan-gap));
    float h=pos.y+d*ray.y-wn_datum;
    float blur=wn_brace+wn_ripple*d;
    float caisson=(1-smoothstep(0,wn_pivot+blur,pier))*exp2(-abs(h)/(wn_pivot+blur));
    float foot=(1-smoothstep(0,wn_pivot+blur,abs(h)))*step(wn_halfSpan,x);
    float3 field=wn_honey*caisson+wn_truss*wn_shimmer*foot;
    return field*wn_glimmer*saturate((grain-wn_polish)/wn_broken);
}

// Thin long crests with secondary capillary waves running against them.
// Filter their slopes before projection so a narrowing glint cannot
// alias back into a band of alternating bright and dark frames.
float2 nevaChop(float2 st,float pitch,float t,float period,float2 dir) {
    float2 axis=normalize(dir);
    float2 side=float2(-axis.y,axis.x);
    float along=dot(st,axis)/period;
    float across=dot(st,side)*wn_halo/period;
    float warp=veilNoise(float2(along-t,across));
    float wave=sin(2*PI*(along-t+warp))*lerp(wn_undulate,1,warp);
    return axis*wave*(1-smoothstep(0,period,2*pitch));
}
float3 nevaRiver(float3 pos,float3 v,float travel,float pitch,bool eight) {
    float t=(travel-wn_enter)*wn_crosswind/wn_step;
    float2 st=pos.xz;
    float period=wn_period;
    float2 wave=nevaChop(st,pitch,t*wn_halo,wn_collar,float2(-wn_glimmer,1))*wn_undulate;
    wave+=nevaChop(st,pitch,-t*wn_shimmer,wn_swell,float2(wn_broken,1))*wn_broken;
    wave+=nevaChop(st,pitch,t*wn_undulate,2*period,float2(wn_halo,1));
    wave+=nevaChop(st,pitch,-t,period,float2(wn_undulate,-1));
    wave+=nevaChop(st,pitch,t/wn_undulate,period*wn_undulate,float2(1,-wn_undulate));
    float2 radius=st-wn_impactPoint.xz;
    float age=travel-wn_impact;
    float crest=length(nevaCentre(wn_crest).xz-wn_impactPoint.xz)*age/(wn_crest-wn_impact);
    float r=length(radius)-crest;
    float runup=(1-smoothstep(wn_swell,wn_collar,abs(r)))*
                 smoothstep(0,wn_heat,age)*(1-smoothstep(wn_hang,wn_travel,age));
    wave+=runup*wn_swell*sin(r*PI/wn_swell)*radius/max(wn_joint,length(radius));
    float3 n=unit(float3(wn_ripple*wave.x,1,wn_ripple*wave.y));
    float3 ray=reflect(-v,n);
    ray.y=abs(ray.y);
    float3 sky=nevaSky(ray,eight);
    float view=clamp((travel-wn_from)/wn_chunk,0,wn_views-1);
    uint k=min(uint(view),wn_views-2);
    float3 light=lerp(nevaImage(k,pos,ray,sky),nevaImage(k+1,pos,ray,sky),view-k);
    float grain=veilNoise(st*float2(wn_undulate,1)/period+float2(0,t));
    float breaking=lerp(grain,.5,smoothstep(wn_globe,wn_period,pitch));
    light+=nevaGleam(pos,ray,breaking);
    [branch] if(travel>wn_streak && age<wn_sink) light+=nevaTrack(pos,ray,travel,breaking);
    [branch] if(age>0 && age<wn_hang) light=nevaSplash(light,pos,ray,age,breaking);
    float f0=squareOf((waterIndex-1)/(waterIndex+1));
    float f=lerp(f0,1,pow5(1-saturate(dot(n,v))));
    float3 water=wn_wet*wn_submerge+wn_shine*light*lerp(wn_halo,1,f);
    return lerp(water,wn_fog,runup*breaking*wn_pearl);
}

float3 nevaFoam(float3 pos,float3 colour,float3 v,float3 n,float3 direct,float3 diffuse,float pitch) {
    float facing=abs(dot(n,v));
    float s=veilNoise(float2(pos.x+pos.z,pos.y)/wn_period);
    float detail=lerp(s,.5,smoothstep(wn_globe,wn_period,pitch));
    float rim=pow5(1-facing);
    float3 back=wn_pearl*(wn_fog+wn_ribbon*(rim+detail));
    return colour*(diffuse+direct/PI+back)+wn_pearl*rim;
}
// Look through fine, lit matter in the free space between the sheets.
// A finite interval ending at the first hit keeps wet haze behind the
// clasp and damps the passing core without any full-frame exposure cue.
float3 nevaDrift(float3 lit,float3 eye,float3 ray,float limit,float travel) {
    if(travel<=wn_streak || travel>=wn_impact+wn_hang) return lit;
    float age=travel-wn_impact;
    float3 result=lit;
    if(age<wn_sink) {
        float3 rock=fallingRock(travel)-eye;
        float3 axis=unit(wn_drift);
        float c=dot(ray,axis);
        float s=clamp((c*dot(rock,ray)-dot(rock,axis))/max(wn_joint,1-c*c),0,wn_tail);
        float3 p=rock+s*axis;
        float d=dot(ray,p);
        float width=wn_rock*(1-s/wn_tail);
        float3 delta=ray*d-p;
        float radial=length(delta);
        [branch] if(d>0 && radial<wn_collar && d<limit+wn_rock) {
            float lateral=dot(delta,unit(cross(axis,rock)));
            float2 st=float2(lateral,s-age*wn_swell);
            float fold=veilNoise(st/wn_swell);
            float fine=veilNoise((st+fold)/wn_period);
            float turbulence=fold*wn_broken+fine*wn_undulate;
            float halo=exp2(-2*radial/max(wn_globe,width))*(1-smoothstep(wn_rock,wn_collar,radial));
            float front=smoothstep(-wn_rock,wn_globe,limit-d);
            float tail=lerp(wn_halo,1,smoothstep(0,wn_rock,s));
            float warmth=tail*halo*nevaFire(travel)*front*(1-smoothstep(wn_tail*.5,wn_tail,s));
            float thread=smoothstep(0,wn_undulate,turbulence-wn_undulate);
            result+=wn_flint*warmth*(wn_gilt+thread*wn_cast)*turbulence;
        }
    }
    if(age<=0) return result;
    float3 to=wn_impactPoint-eye;
    float d=dot(to.xz,ray.xz)/max(wn_joint,dot(ray.xz,ray.xz));
    if(d<=0 || d>limit+2*wn_collar) return result;
    float3 centre=d*ray-to;
    if(length(centre.xz)>2*wn_collar || centre.y<0 || centre.y>wn_jet+wn_collar) return result;
    float h=age<wn_rise ? 1-squareOf(1-age/wn_rise) :
                          1-squareOf((age-wn_rise)/(wn_hang-wn_rise));
    float end=min(d+wn_collar,limit);
    float lengthIn=max(0,end-max(0,d-2*wn_collar));
    float stepSize=lengthIn/wn_sub*.5;
    float mass=0;
    [loop] for(uint j=0;j<2*wn_sub;++j) {
        float3 at=ray*(end-(j+.5)*stepSize)-to;
        float fall=at.y/max(wn_joint,h*wn_jet);
        float2 st=float2(at.x-at.z,at.y-h*wn_jet+age);
        float f=veilNoise(st/wn_swell);
        float feather=veilNoise((st+f)/wn_period);
        float width=wn_collar*(1+wn_undulate*f+smoothstep(0,wn_hang,age));
        float radius=length(at.xz)/width;
        float density=1-smoothstep(wn_polish,1,length(float2(radius,fall*wn_broken)));
        mass+=density*(f+feather)*stepSize;
    }
    float fade=smoothstep(0,wn_heat,age)*(1-smoothstep(wn_hang-wn_heat,wn_hang,age));
    float mist=(1-exp2(-mass/wn_collar))*wn_pearl*fade;
    return lerp(result,wn_spray+wn_fog,mist);
}
