// Project spray and dust in angle space so the sky, distant rock and
// near gravel exchange at one edge. Real distances preserve the light
// travel from Her shoulder to the grip to the viewer's forearm.
float creekFront(float3 p,float travel,bool scenery) {
    float t=(travel-ember_enter)/(ember_leave-ember_enter);
    if(t<=0) return -ember_horizon;
    if(t>=1) return ember_horizon;
    float3 ray=p-(frame.eyeTime.xyz-float3(0,0,travel));
    float3 q=scenery ? unit(ray)*ember_front : ray;
    float gate=ember_front*(1-2*t)/(2*t*(1-t));
    float2 st=q.yz/ember_rail+float2(-t*ember_span,t);
    float swell=veilNoise(st);
    float streak=veilNoise((q.yz+flood_lip*swell)/flood_ripple);
    return -q.x-gate+q.y*flood_ripple+flood_lip*(2*swell-1)+flood_ripple*(2*streak-1);
}

float3 inlandSky(float3 ray,float travel) {
    float u=.5+(atan2(ray.x,-ray.z)-max(0,travel-ember_enter)*ember_drift)/(2*PI);
    float v=clamp(2*asin(saturate(ray.y))/PI,.5*ember_inv,1-.5*ember_inv);
    float3 c=normalMap.SampleLevel(wrap,float2(u,v),0).rgb;
    return lerp(ember_rim,c*c*ember_gain,smoothstep(-ember_spread,ember_spread,ray.y));
}

float3 creekIrradiance(float3 p,float3 n) {
    float3 t=clamp((float3(p.xy,-p.z)-ember_start)/ember_steps,
                     0,float3(ember_nx,ember_ny,ember_nz)-1);
    // Bilinear XZ within a half-row, then blend heights explicitly.
    // The two halves have a common end texel, including at max Z.
    float join=float(ember_half-1);
    float2 grid=t.z>=join ? float2(t.z-join,t.x+ember_nx) : t.zx;
    uint low=min(uint(t.y),ember_ny-2);
    float3 sum=0;
    float poly[9]={1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,
                   n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    [unroll] for(uint k=0;k<9;k++) {
        float4 col=ember_col[k],row=ember_line[k];
        float3 a=fieldSample(0,grid+float2(col[low],row[low]));
        float3 b=fieldSample(0,grid+float2(col[low+1],row[low+1]));
        sum+=poly[k]*(lerp(a,b,t.y-low)-(k==0 ? 0 : ember_bias));
    }
    return max(0,sum)/PI;
}

float3 creekCapture(float2 uv,uint level) {
    if(level==3) return fieldSample(ember_last,uv+float2(ember_bx,ember_by));
    return fieldSample(ember_first,uv+float2(ember_ax+level*(flood_side-2),ember_ay));
}
float3 creekRadiance(float3 r,float rough) {
    float side=float(flood_side-2);
    float2 uv=clamp(envOctahedron(r)*side-.5,0,side-1);
    float level=saturate(rough)*3;
    uint a=min(uint(level),2u);
    return lerp(creekCapture(uv,a),creekCapture(uv,a+1),level-a);
}
float3 creekReflection(Surface s,float3 v) {
    float3 lookup=fieldIntegral(saturate(dot(s.n,v)),s.rough);
    float3 f=lerp(.04,s.base.rgb,s.metal);
    return creekRadiance(reflect(-v,s.n),s.rough)*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}

// The fire openings occupy the first two capsule transforms. Keep
// their radiance steady as the tongues flex, even when the run mirrors.
float3 emberReturn(float3 local,float3 n) {
    float3 total=0;
    [unroll] for(int i=0;i<2;i++) {
        float3 source=instances[i].world.w.xyz;
        [branch] if(abs(local.z-source.z)<ember_range) {
            float s=sign(source.x);
            float l=source.x*s-ember_span*.5;
            float x=local.x*s;
            float nearSide=clamp(x,l,ember_outer);
            float farSide=clamp(x,-ember_outer,-ember_span);
            float warm=abs(x-nearSide)<abs(x-farSide) ? nearSide : farSide;
            float3 to=float3(warm*s,ember_plume*.5,source.z)-local;
            float range=length(to);
            float facing=saturate(.5+.5*dot(n,to/max(range,ember_grain)));
            total+=ember_flame*(facing*(1-smoothstep(0,ember_range,range)));
        }
    }
    return total;
}
