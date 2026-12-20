// Negative on the Flood Clock, positive on the Salt Road. The same
// continuous wavefront owns both meshes. It enters through the dial.
float sandFront(float3 p,float travel,bool scenery) {
    float t=(travel-erg_enter)/(erg_leave-erg_enter);
    if (t<=0) return -flood_horizon;
    if (t>=1) return flood_horizon;
    // Intersect each sightline with one rounded arcade anchored in
    // world space. Both landscapes and the sky see the same point.
    // The canal can sit below a dune without exposing the underside
    // of the hill. Inside the arcade use true depth on the hands.
    float front=erg_front*(1-2*t)/(2*t*(1-t));
    if (scenery) {
        float3 eye=frame.eyeTime.xyz-float3(0,0,travel);
        float3 ray=p-eye;
        // Release the axis of the hub into the long axis of the
        // colonnade. The initial opening is round in the dial plane.
        float arc=smoothstep(erg_enter,erg_release+erg_front,travel);
        float2 hub=float2(-eye.x,erg_height-eye.y)/(erg_dial-min(travel,erg_release));
        float2 q=ray.xy+ray.z*hub*(1-arc);
        float width=flood_post-sign(q.x)*eye.x*arc;
        float up=lerp(flood_post,q.y<0 ? eye.y : erg_height-eye.y,arc);
        float3 section=float3(q.x/width,q.y/up,ray.z/flood_horizon);
        p=eye+ray*rsqrt(max(dot(section,section),squareOf(flood_joint)));
    }
    float gap=(-p.z-travel)-front;
    if(scenery) gap*=erg_front/max(front,erg_front);
    [branch] if (abs(gap)<flood_blend) {
        float2 q=float2(p.x+p.y*flood_ripple,p.z-p.y);
        float curl=sin(q.x/erg_foam+cos(q.y/erg_foam));
        float loft=veilNoise(q/erg_foam);
        float wave=sin(q.y/flood_ripple+loft*PI);
        float speck=veilNoise(q/flood_grain)-.5;
        float bend=flood_lip*curl+erg_foam*(loft-.5)+flood_ripple*wave+flood_rim*speck;
        gap+=bend*(1-smoothstep(flood_lip,flood_blend,abs(gap)));
    }
    return gap;
}

float3 desertIrradiance(float3 p,float3 n) {
    float3 t=(float3(p.xy,-p.z)-erg_start)/erg_steps;
    t=clamp(t,0,float3(erg_nx,erg_ny,erg_nz)-1);
    float dy=t.y>=erg_ny-1 ? 0 : erg_nx;
    float2 at=float2(t.z,t.x+floor(t.y)*erg_nx);
    float poly[9]={1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,
                   n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    float3 sum=0;
    [unroll] for(uint k=0;k<9;k++){
        float2 uv;
        if(k<6) {
            uint x=k<4 ? erg_first+(k%2)*erg_nz : erg_second;
            uint y=(k==2 || k==3 || k==5) ? erg_nx*erg_ny : 0;
            uv=at+float2(float(x)-2*fieldSide,float(y));
        } else uv=at+float2(erg_left+(k-6)*erg_nz,erg_top);
        uint tile=k<6 ? 2u : 10u;
        float3 a=fieldSample(tile,uv);
        float3 b=fieldSample(tile,uv+float2(0,dy));
        sum+=poly[k]*(lerp(a,b,frac(t.y))-(k==0?0:erg_bias));
    }
    return max(0,sum)/PI;
}

float3 springRadiance(float3 r,float rough) {
    float side=float(flood_side-2);
    float2 uv=clamp(envOctahedron(r)*side-.5,0,side-1);
    float level=saturate(rough)*3;
    uint a=min(uint(level),2u);
    uv+=float2(float(erg_left)+float(a)*side,erg_top+erg_nx*erg_ny);
    return lerp(fieldSample(10,uv),fieldSample(10,uv+float2(side,0)),level-a);
}

float3 springReflection(Surface s,float3 v) {
    float3 lookup=fieldIntegral(saturate(dot(s.n,v)),s.rough);
    float3 f=lerp(.04,s.base.rgb,s.metal);
    return springRadiance(reflect(-v,s.n),s.rough)*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}

// Same broad dome and solar aureole as the native tracer. A luminous
// disc comes away from the suspended dial once the near gear clears.
float3 sunArc(float travel) {
    float3 eye=frame.eyeTime.xyz;
    float3 axis=float3(0,erg_height,min(travel,erg_release)-erg_dial)-eye;
    float phase=smoothstep(erg_enter,erg_leave,travel);
    return unit(lerp(unit(axis),unit(erg_sun),phase));
}

float3 openSky(float3 d,float3 sun,float pixel,float travel) {
    float c=saturate(dot(d,sun));
    float u=1-saturate(d.y);
    float3 dome=lerp(erg_skyTop,erg_skyBase,pow(u,9.))+erg_dust*squareOf(squareOf(squareOf(squareOf(c*c))));
    // A narrow plume stretches over the leeward side of the field.
    float2 ribbon=d.xy*float2(erg_front,erg_front*erg_front);
    float cloud=veilNoise(ribbon+veilNoise(ribbon.yx));
    float wisp=veilNoise(2*ribbon-cloud);
    dome+=erg_grit*smoothstep(.5,1,(cloud+wisp)*.5)*erg_gold;
    float r=lerp(erg_aperture,erg_sunWidth,smoothstep(erg_release,erg_leave,travel));
    float angle=length(d-sun);
    float disc=1-smoothstep(r-pixel,r+pixel,angle);
    float flare=rcp(1+squareOf(angle/(2*r)));
    return dome+erg_star*erg_gold*(disc+flare*flood_ripple);
}

// Integrate a rolling sheet of sand across the finite eye-to-surface
// segment. The two smooth edges meet as the camera runs through it.
// Phase is driven by the rendered course clock, including pause.
float3 gust(float3 lit,float3 p,float3 v,float pixel,float travel,float time,bool sky) {
    float3 eye=frame.eyeTime.xyz-float3(0,0,travel);
    float station=(-eye.z<erg_squalls.x+erg_front ? erg_squalls.x : erg_squalls.y);
    float nearZ=station+eye.z;
    float farZ=sky ? erg_front : -p.z-station;
    float reachZ=erg_squalls.y-erg_squalls.x-erg_front;
    [branch] if (nearZ < -erg_front || nearZ>reachZ || farZ < -erg_front) return lit;
    float fade=1-smoothstep(flood_bank,reachZ,nearZ);
    float3 ray=-v/max(v.z,flood_grain);
    float slice=max(erg_foam,nearZ);
    float3 hit=eye+ray*slice;
    float reach=length(ray)*slice;
    float foot=hit.y-erg_shelf;
    float width=1-smoothstep(erg_front,flood_bank,abs(hit.x));
    [branch] if(width<=0 || foot>erg_front*2) return lit;
    float2 drift=float2(hit.x-erg_wind*time,foot);
    float2 uv=drift/erg_foam;
    float sweep=veilNoise(uv*.5+time*flood_ripple);
    float knot=veilNoise(uv*2+float2(sweep*2,uv.x*flood_ripple));
    float crest=erg_shelf+erg_foam*(sweep+knot);
    float twist=sin(uv.x+uv.y*2+knot*PI);
    float h=foot+erg_shelf*twist;
    float body=1-smoothstep(0,erg_foam,h-crest);
    float skirt=1-smoothstep(0,erg_foam,abs(h));
    float r=erg_foam*(1+skirt);
    float curl=erg_foam*(sweep-knot)+erg_shelf*twist;
    float len=smoothstep(-r,r,nearZ+curl)+smoothstep(-r,r,farZ-curl)-1;
    float2 fd=(drift+erg_shelf*float2(sweep,knot))/flood_rim;
    float details=1-smoothstep(flood_grain,flood_rim,pixel*reach);
    float fine=1-smoothstep(flood_joint,flood_grain,pixel*reach);
    float grain=veilNoise(2*fd+float2(knot,twist))-.5;
    float grit=details*(veilNoise(fd)-.5)+fine*grain;
    float density=saturate(sweep+skirt*erg_shelf+(knot+grit-.5)*erg_shelf);
    float amount=erg_veil*width*body*fade*saturate(len)*density;
    float3 sand=erg_gold*(1+erg_shelf*(knot-skirt)+erg_grit*grit);
    return lerp(lit,sand,amount);
}

// The measured contact strip stays exactly wetDepth wide. These
// bubbles change its normal and shine, never its collision envelope.
float saltRings(float2 p,float pixel,float time,inout float3 normal) {
    float3 d=p.y+erg_bands;
    float z=abs(d.x)<abs(d.y) ? d.x : d.y;
    if(abs(z)>abs(d.z)) z=d.z;
    float cell=floor(p.x/erg_wetDepth);
    float seed=clockNoise(float3(cell,p.y-z,erg_wetDepth));
    float pace=1+erg_shelf*(seed-.5);
    float phase=frac(pace*time*sqrt(flood_gravity/erg_wetDepth)/(2*PI)+seed);
    float2 q=float2(frac(p.x/erg_wetDepth)-.5,z/erg_wetDepth);
    q-=float2(seed-.5,frac(seed*PI)-.5)*flood_ripple;
    q*=1+erg_grit*(veilNoise(p/flood_rim)-.5);
    float r=length(q);
    float spread=erg_wetDepth*(r-phase*flood_clear);
    float width=flood_joint+pixel;
    float amp=flood_joint/width;
    float impulse=squareOf(1-phase)*smoothstep(0,erg_grit,phase);
    float foam=exp(-squareOf(spread/width))*impulse*amp;
    float2 tilt=q*(foam*erg_veil*spread/width/max(r,erg_grit));
    normal=unit(normal+float3(tilt.x,0,tilt.y));
    return foam;
}

float3 mineralSpring(float3 p,float pixel,float time,float3 base,float3 light,float3 direct) {
    // Matching shore coordinates from the spring cuts in dunes.py.
    float4 basin=p.x<0 ? erg_west : erg_east;
    float2 at=float2(abs(p.x),-p.z);
    float wake=sin(at.y/erg_front)+cos(at.x/erg_front+at.y/(2*erg_front))+sin(at.y);
    float distance=length((at-basin.xy)/basin.zw)+wake*erg_kerb;
    float depth=1-smoothstep(.5,1,distance);
    float2 q=at/erg_foam;
    float tide=time*sqrt(flood_gravity/erg_foam);
    float drift=veilNoise(q+float2(0,tide*erg_grit));
    float2 k=q*2*PI+float2(tide*.5,tide)-drift*PI;
    float lacing=sin(k.x+sin(k.y))+cos(k.y+sin(k.x));
    float clarity=1-smoothstep(flood_rim,erg_shelf,pixel);
    float glint=exp(-squareOf(lacing/erg_shelf))*clarity;
    float3 pigment=lerp(erg_shoal,base,depth);
    float3 bent=direct*erg_shallow*(1+glint*erg_shelf);
    float fringe=smoothstep(1-erg_grit,1,distance)*glint;
    return pigment*(light+bent/PI)+erg_grit*fringe;
}
