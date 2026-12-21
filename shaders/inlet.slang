// Use the same station sequence as the baker. The ice cave hides
// the inlet, so the two mouths are neighbours in the strip.
float inletStation(uint k) {
    if(k<ice_emerge) return ice_from+k*ice_chunk;
    if(k<ice_burst) return ice_show+(k-ice_emerge)*ice_chunk;
    if(k<ice_cool) return ice_rapid+(k-ice_burst)*ice_spacing;
    return ice_tail+(k-ice_cool)*ice_recovery;
}
float inletFrame(float travel) {
    if(travel<ice_hide) return (travel-ice_from)/ice_chunk;
    if(travel<ice_show) return ice_hidden+(travel-ice_hide)/(ice_show-ice_hide);
    if(travel<ice_rapid) return ice_emerge+(travel-ice_show)/ice_chunk;
    if(travel<ice_tail) return ice_burst+(travel-ice_rapid)/ice_spacing;
    return ice_cool+(travel-ice_tail)/ice_recovery;
}
// The mirror holds reflected rays from below the waterline. Alpha is
// log distance from that virtual eye to the closest hit, sky included.
float2 inletUV(float3 ray) {
    return float2((degrees(atan2(ray.x,-ray.z))-ice_base)/ice_arc,
                  degrees(asin(saturate(ray.y)))/ice_elevation);
}
float4 inletView(uint k,float2 polar) {
    float2 edge=.5/float2(ice_columns,ice_lines);
    float2 uv=clamp(polar,edge,1-edge);
    return albedo.SampleLevel(wrap,float2(uv.x,(k+uv.y)/ice_views),0);
}
float3 inletImage(uint k,float3 pos,float3 ray,float3 sky) {
    float2 polar=inletUV(ray);
    float z=exp2(inletView(k,polar).a*log2(ice_range));
    float3 origin=iceCentre(inletStation(k));
    origin.y=2*ice_water-origin.y-ice_height;
    // Solve for the positive intersection with the stored depth shell.
    // A ray missing that shell retains its original bearing.
    float3 delta=pos-origin;
    float proj=dot(ray,delta);
    float len=sqrt(max(0,z*z-dot(delta,delta)+proj*proj))-proj;
    float3 corrected=unit(ray*max(ice_joint,len)+delta);
    float weight=smoothstep(0,ice_height,len);
    float2 uv=inletUV(unit(lerp(ray,corrected,weight)));
    float3 rgb=inletView(k,uv).rgb;
    float valid=min(min(uv.x,1-uv.x)*ice_arc,(1-uv.y)*ice_elevation);
    return lerp(sky,rgb*rgb*ice_gain,smoothstep(0,degrees(ice_wetSlope),valid));
}

float3 inletHit() {
    return iceCentre(ice_edgeZ)+iceAxis(float3(ice_edgeX,ice_water,0),ice_edgeZ);
}
float3 inlet(float3 pos,float3 v,float travel,float pitch) {
    float t=(travel-ice_enter)*ice_crosswind/ice_speed;
    float2 st=pos.xz;
    float2 wave=nevaChop(st,pitch,t*ice_streak,ice_road,float2(ice_scatter,1));
    wave+=nevaChop(st,pitch,-t*ice_slip,ice_period,float2(1,ice_slip));
    wave+=nevaChop(st,pitch,t,ice_vein,float2(ice_slip,-1))*ice_slip;
    float2 delta=st-inletHit().xz;
    float radius=length(delta);
    float age=travel-ice_impact;
    float reach=length(iceCentre(ice_crest).xz-inletHit().xz);
    float d=radius-reach*age/(ice_crest-ice_impact);
    float life=smoothstep(0,ice_rise,age)*(1-smoothstep(ice_hang,ice_hang+ice_drain,age));
    float wake=life*(1-smoothstep(ice_period,ice_ring,abs(d)));
    float slope=wake*sin(PI*d/ice_period)*ice_scatter;
    wave+=slope*delta/max(ice_joint,radius)/ice_wetSlope;
    float3 n=unit(float3(ice_wetSlope*wave.x,1,ice_wetSlope*wave.y));
    float3 ray=reflect(-v,n);
    ray.y=abs(ray.y);
    float3 sky=iceSky(ray);
    float row=clamp(inletFrame(travel),0,ice_views-1);
    uint k=min(uint(row),ice_views-2);
    float3 light=lerp(inletImage(k,pos,ray,sky),inletImage(k+1,pos,ray,sky),row-k);
    float flecks=veilNoise(st/ice_vein+float2(t,0));
    flecks=lerp(flecks,.5,smoothstep(ice_flake,ice_period,pitch));
    // The sheets contain the falling leaves. The reflected column of
    // spray follows their impact and dies back before the last raft.
    float hit=dot(inletHit().xz-st,ray.xz)/max(ice_joint,dot(ray.xz,ray.xz));
    float3 target=pos+hit*ray;
    float side=length(target.xz-inletHit().xz);
    float height=ice_depth*life*(ice_spray+flecks);
    float plume=saturate(hit)*(1-smoothstep(ice_period,ice_ring,side))*
        (1-smoothstep(height,height+ice_period,target.y-ice_water))*life;
    light=lerp(light,ice_cap,plume);
    float f0=squareOf((waterIndex-1)/(waterIndex+1));
    float f=lerp(f0,1,pow5(1-saturate(dot(n,v))));
    float3 result=lerp(ice_wet,light,lerp(ice_angle,1,f));
    return lerp(result,ice_cap,wake*flecks*ice_bubble);
}

float3 icePlume(float3 p,float3 dye,float3 v,float3 n,float3 direct,float3 diffuse,float pitch) {
    float2 st=p.xy+float2(p.z,-p.z)*ice_slip;
    float grains=veilNoise(st/ice_vein);
    float filterWidth=smoothstep(ice_flake,ice_vein,pitch);
    float clean=lerp(grains,.5,filterWidth);
    float cloud=veilNoise(st/ice_period+clean*ice_slip);
    float3 milky=lerp(dye,ice_cap,ice_bubble*clean);
    float rim=1-abs(dot(n,v));
    return milky*(ice_grain*(clean+cloud*ice_slip)+ice_grain*rim+diffuse*ice_scatter+
        direct*ice_scatter*saturate(dot(n,frame.direction.xyz))/PI);
}

// Fine drifting crystals only beyond the joined hands. The field is
// anchored in world space and advances with the run, including pause.
float3 iceDrift(float3 colour,float3 ray,float travel,float limit,float pixel) {
    float air=(1-caveWeight(travel))*smoothstep(ice_edge,ice_depth,limit);
    if(air<=0) return colour;
    float3 eye=iceCentre(travel)+iceAxis(frame.eyeTime.xyz,travel);
    float dist=ice_depth;
    float time=(travel-ice_enter)/ice_speed;
    float2 st=(eye+ray*dist).xy+float2(-ice_crosswind,ice_updraft)*time;
    float2 q=st/ice_period;
    float wind=veilNoise(q);
    float2 cells=st/ice_flake;
    float2 flow=float2(cells.x,cells.y+wind);
    float grain=veilNoise(flow);
    float resolve=1-smoothstep(0,ice_flake,2*dist*pixel);
    float flurry=ice_streak*resolve*smoothstep(ice_grain,1,grain)*wind;
    return lerp(colour,ice_cap,air*flurry);
}
