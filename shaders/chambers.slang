// The moving front has no far clip. Its signed distance diverges at
// both endpoints, so a distant building never changes on one frame.
float clockNoise(float3 point) {
    float3 t=frac(point*float3(flood_grain,flood_rim,flood_ripple));
    t+=dot(t,t.yzx+flood_reach);
    return frac((t.x+t.y)*t.z);
}
float contactPlane(float3 p, float travel) {
    float t=(travel-flood_enter)/(flood_leave-flood_enter);
    if (t<=0) return -flood_horizon;
    if (t>=1) return flood_horizon;
    float gap=-p.z-travel-flood_reach*(1-2*t)/(2*t*(1-t));
    [branch] if (abs(gap)<flood_blend) {
        // Identical world cells on the two opaque sets. The thin
        // tracer follows the slightly rippled boundary on either bank.
        float3 tile=floor(p/flood_grain);
        float ripple=sin(p.x+cos(p.y))*cos(p.z/flood_blend);
        gap+=flood_ripple*(ripple+clockNoise(tile)-.5);
    }
    return gap;
}

float3 clockIrradiance(float3 p,float3 n) {
    float3 t=(float3(p.xy,-p.z)-flood_start)/flood_steps;
    t=clamp(t,0,float3(flood_nx,flood_ny,flood_nz)-1);
    float stepY=t.y>=flood_ny-1 ? 0 : flood_nx;
    float2 at=float2(t.z,t.x+floor(t.y)*flood_nx);
    float poly[9]={1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,
                   n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    float3 sum=0;
    [unroll] for (uint k=0;k<9;k++) {
        uint tile=k/4;
        uint x=(k<4?flood_first:k<8?flood_second:flood_last) + (k%4)*flood_nz;
        float2 uv=at+float2(float(x)-float(tile)*fieldSide,0);
        float3 a=fieldSample(tile,uv);
        float3 b=fieldSample(tile,uv+float2(0,stepY));
        sum+=poly[k]*(lerp(a,b,frac(t.y))-(k==0?0:flood_bias));
    }
    return max(0,sum)*(flood_dayGain/PI);
}

float3 clockRadiance(float3 r,float rough) {
    float side=float(flood_side-2);
    float2 uv=clamp(envOctahedron(r)*side-.5,0,side-1);
    float level=saturate(rough)*3;
    uint a=min(uint(level),2u);
    uv.x+=float(flood_gloss)-2*fieldSide+float(a)*side;
    return lerp(fieldSample(2,uv),fieldSample(2,uv+float2(side,0)),level-a)*flood_dayGain;
}

float clockGround(float3 p) {
    float z=saturate((-p.z-flood_start.z)/(flood_steps.z*(flood_nz-1)))*3;
    uint channel=min(2u,uint(z));
    float width=flood_nx*flood_ny-(flood_side-2);
    float y=clamp((p.x/field_settsWidth+.5)*width-.5,0,width-1);
    float2 uv=float2(float(flood_gloss)-2*fieldSide+(z-channel)*(flood_nz-1),flood_side-2+y);
    return fieldSample(2,uv)[channel];
}

// Two neighbouring sources repeat at the pilaster spacing. The static
// indirect term above already contains their bounced return.
float3 gaugeLight(float3 p,float3 n) {
    float z=-p.z+flood_lip;
    z-=flood_reach*floor(z/flood_reach+.5);
    float3 sum=0;
    [unroll] for (int i=0;i<2;++i) {
        float3 delta=float3(flood_post*(2*i-1)-p.x,flood_lamp-p.y,z);
        float d2=dot(delta,delta)+squareOf(flood_glass);
        float facing=smoothCosine(dot(n,delta)*rsqrt(d2),flood_glass*rsqrt(d2));
        float area=flood_glass*flood_lampRise;
        float fade=1-smoothstep(flood_blend,.5*flood_reach,abs(z));
        sum+=flood_lampTint*(area*4*facing*fade/(PI*d2));
    }
    return sum*flood_lampGain;
}

float3 clockReflection(Surface s,float3 v) {
    float nv=saturate(dot(s.n,v));
    float3 lookup=fieldIntegral(nv,s.rough);
    float3 f=lerp(.04,s.base.rgb,s.metal);
    return clockRadiance(reflect(-v,s.n),s.rough)*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}
