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
float3 nevaRiver(float3 pos,float3 v,float travel,float pitch) {
    float t=(travel-wn_enter)*wn_crosswind/wn_step;
    float2 st=pos.xz;
    float period=wn_period;
    float2 wave=nevaChop(st,pitch,t*wn_undulate,2*period,float2(wn_halo,1));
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
    float3 sky=nevaSky(ray);
    float view=clamp((travel-wn_from)/wn_chunk,0,wn_views-1);
    uint k=min(uint(view),wn_views-2);
    float3 light=lerp(nevaImage(k,pos,ray,sky),nevaImage(k+1,pos,ray,sky),view-k);
    [branch] if(travel>wn_streak && age<wn_sink) {
        float3 to=fallingRock(travel)-pos;
        float distance=max(wn_rock,length(to));
        float radius=wn_rock/distance;
        float glow=1-smoothstep(radius,2*radius+wn_ripple,length(to/distance-ray));
        light+=glow*nevaFire(travel)*wn_flint*wn_gain;
    }
    float f0=squareOf((waterIndex-1)/(waterIndex+1));
    float f=lerp(f0,1,pow5(1-saturate(dot(n,v))));
    float3 water=wn_wet*wn_submerge+wn_shine*light*lerp(wn_halo,1,f);
    float scatter=veilNoise(st/wn_period+t);
    return lerp(water,wn_fog,runup*scatter*wn_pearl);
}

float3 nevaFoam(float3 pos,float3 colour,float3 v,float3 n,float3 direct,float3 diffuse,float pitch) {
    float facing=abs(dot(n,v));
    float s=veilNoise(float2(pos.x+pos.z,pos.y)/wn_period);
    float detail=lerp(s,.5,smoothstep(wn_globe,wn_period,pitch));
    float rim=pow5(1-facing);
    float3 back=wn_pearl*(wn_fog+wn_ribbon*(rim+detail));
    return colour*(diffuse+direct/PI+back)+wn_pearl*rim;
}
