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

float3 inlandSky(float3 ray,float travel,bool seven,bool eight) {
    float u=.5+(atan2(ray.x,-ray.z)-max(0,travel-ember_enter)*ember_drift)/(2*PI);
    float v=clamp(2*asin(saturate(ray.y))/PI,.5*ember_inv,1-.5*ember_inv);
    float3 c=normalMap.SampleLevel(wrap,float2(u,eight ? v/3 : seven ? .5*v : v),0).rgb;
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
            total+=ember_flame*ember_returnGain*(facing*(1-smoothstep(0,ember_range,range)));
        }
    }
    return total;
}

// A signed distance in the mirrored gate's own coordinates. The two
// flanks stay planted when a missed centre gate gives way.
float fuelEdge(float x,float3 source) {
    float a=x*sign(source.x);
    float rear=abs(source.x)-ember_span*.5;
    return min(ember_outer-abs(a),max(a-min(rear,ember_span),-a-ember_span));
}

// One updraught per horizontal cell. The ash cools before it wraps
// around the column. Advect the coordinate along a curved trajectory so
// a spark can travel past its cell without popping across a seam.
float cinders(float2 q,float phase,float id,float pixel,float heat) {
    float height=ember_plume*(1+ember_escape);
    float h=saturate(q.y/height);
    float x=(q.x-squareOf(h)*ember_wind)/ember_sparkStep;
    float a=clockNoise(float3(floor(x),id,1));
    float b=clockNoise(float3(id,1,floor(x)));
    float age=frac(phase*ember_rise/height*(1+a)+b);
    float2 delta=float2((frac(x)-.5+(a-.5)*.5)*ember_sparkStep,(h-age)*height);
    delta.y*=ember_escape;
    float r=ember_grain*(.5+b);
    float radius=max(r,pixel);
    return (1-smoothstep(0,radius,length(delta)))*squareOf(r/radius)*
           saturate(heat)*smoothstep(0,ember_escape,age)*(1-age);
}

// Resolve each depth interval only up to the first opaque hit. Rear to
// front emission and transmittance also work over the sky and through
// the individual gaps in the foliage and Her hair.
float3 brushBed(float3 behind,float3 eye,float3 ray,float limit,float pitch,
                float3 source,float phase,float id) {
    float along=max(ember_grain,-ray.z);
    float dz=eye.z-source.z;
    float halfWidth=ember_band*.5;
    if(dz<=-halfWidth || dz>limit*along+halfWidth || ray.z>=0) return behind;
    float2 mid=eye.xy+ray.xy*(dz/along);
    float top=2*ember_plume;
    float pad=halfWidth/along;
    if(abs(mid.x)>ember_outer+ember_rail+pad || mid.y< -pad || mid.y>top+pad) return behind;
    float3 colour=behind;
    [loop] for(uint j=0;j<ember_layers;j++) {
        float offset=(j+.5)*ember_layerDepth-halfWidth;
        float nearZ=max(0,dz-offset-.5*ember_layerDepth);
        float farZ=min(limit*along,dz-offset+.5*ember_layerDepth);
        if(nearZ>=farZ) continue;
        float d=(nearZ+farZ)*.5/along;
        float2 q=eye.xy+ray.xy*d;
        if(q.y<0 || q.y>top || abs(q.x)>ember_outer+ember_rail) continue;
        float coverage=(farZ-nearZ)/ember_layerDepth;
        float pixel=max(ember_grain*.5,pitch*d);
        float h=q.y/ember_plume;
        float y=q.y-phase*ember_rise;
        float seed=id+float(j)*ember_rail;
        float2 st=float2(q.x-squareOf(h)*ember_wind*ember_curl,y*.5);
        float column=veilNoise(float2(st.x/ember_band,id));
        float bundle=veilNoise(float2(st.x/ember_spacing,seed));
        float eddy=veilNoise((st+float2(seed,-seed))/ember_band)-.5;
        float plume=veilNoise((st+float2(eddy,-eddy)*ember_band+seed)/ember_spacing);
        float fold=plume-.5+eddy;
        float warp=ember_curl*ember_band*fold;
        float edge=fuelEdge(q.x+warp*saturate(h)+ember_grain*(2*column-1),source);
        float w=ember_spacing+pixel;
        float warmth=smoothstep(-ember_band-w,w,edge);
        if(warmth<=0) continue;
        float2 uv=float2(st.x+warp,st.y+eddy*ember_spacing);
        float thread=veilNoise((uv-seed)/(.5*ember_spacing))-.5;
        float silk=veilNoise((uv+float2(thread,plume)*ember_spacing*.5+seed)/(.25*ember_spacing))-.5;
        float2 uvFine=uv+float2(silk,thread)*ember_spacing*.25;
        float fine=thread+.5*silk;
        [branch] if(pixel<.25*ember_spacing) {
            float wisp=veilNoise(uvFine/(.125*ember_spacing))-.5;
            fine+=.5*wisp*(1-smoothstep(ember_grain,.25*ember_spacing,pixel));
        }
        fine*=1-smoothstep(ember_grain,ember_spacing,pixel);
        // Each cluster has a persistent fuel load, modulated by curls
        // that move up from its base. Only the thin bright core is opaque.
        float root=smoothstep(-w,w,edge+ember_spacing*(bundle-.5));
        float coals=saturate((column+bundle)*.5+fold*ember_curl);
        float ash=(1-smoothstep(.5,2,h))*smoothstep(0,ember_curl,h)*warmth;
        float billow=ash*saturate(.5+fold+fine*.5)*sqrt(ember_veil);
        float3 soot=lerp(ember_coal,ember_smoke,saturate(.5+eddy+fine));
        colour=lerp(colour,soot,billow*coverage);

        float jet=coals-.5+plume+eddy*.5+fine*ember_fill;
        float t=jet*root-h;
        float softness=ember_grain/ember_spacing+pixel/ember_spacing;
        float burning=smoothstep(-softness,softness,t)*root;
        float core=saturate(t+ember_curl*saturate(1-h)*.5);
        float3 light=lerp(ember_vermilion,ember_flame,squareOf(core));
        light=lerp(light,ember_heart,pow5(core));
        float halo=warmth*squareOf(saturate(1-h))*ember_escape;
        float sparks=cinders(q,phase,seed,pixel,warmth);
        float3 hot=light*ember_hearth*(ember_escape+core);
        colour=lerp(colour,hot,burning*coverage);
        colour+=coverage*(ember_vermilion*halo+ember_heart*ember_hearth*ember_gain*sparks);
    }
    return colour;
}

float3 crossFires(float3 lit,float3 pos,float3 ray,float pixel,float travel) {
    float3 eye=frame.eyeTime.xyz;
    float limit=length(pos-eye);
    float phase=(travel-ember_enter)/ember_period;
    float3 c=brushBed(lit,eye,ray,limit,pixel,instances[1].world.w.xyz,phase,ember_outer);
    return brushBed(c,eye,ray,limit,pixel,instances[0].world.w.xyz,phase,ember_span);
}
