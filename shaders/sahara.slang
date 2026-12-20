// Negative on the Flood Clock, positive on the Salt Road. The same
// continuous wavefront owns both meshes. It enters through the dial.
float sandFront(float3 p,float travel) {
    float t=(travel-erg_enter)/(erg_leave-erg_enter);
    if (t<=0) return -flood_horizon;
    if (t>=1) return flood_horizon;
    float reach=erg_front;
    float farSide=max(0,abs(p.x)-flood_bank);
    float advance=(-p.z-travel)/(1+squareOf(farSide/reach))-farSide;
    float gap=advance-reach*(1-2*t)/(2*t*(1-t));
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
    float phase=smoothstep(erg_release,erg_leave,travel);
    return unit(lerp(unit(axis),unit(erg_sun),phase));
}

float3 openSky(float3 d,float3 sun,float pixel,float travel) {
    float c=saturate(dot(d,sun));
    float u=1-saturate(d.y);
    float3 dome=lerp(erg_skyTop,erg_skyBase,u*u*u)+erg_dust*squareOf(squareOf(c*c));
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
