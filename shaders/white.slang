// Survey coordinates have the same axes as the other six sets. Restore
// heading as well as position before sampling a stationary light field.
float nevaAngle(float m) {
    return radians(wn_bend)*saturate((m-wn_landing)/(wn_straight-wn_landing));
}
float3 nevaAxis(float3 ray,float travel) {
    float a=nevaAngle(travel);
    return float3(cos(a)*ray.x+sin(a)*ray.z,ray.y,-sin(a)*ray.x+cos(a)*ray.z);
}
float3 nevaCentre(float m) {
    float a=nevaAngle(m);
    float radius=(wn_straight-wn_landing)/radians(wn_bend);
    float extra=max(0,m-wn_straight);
    return float3(radius*(cos(a)-1)-extra*sin(a),wn_drop*smoothstep(wn_stairs,wn_landing,m),
                  -min(wn_landing,m)-radius*sin(a)-extra*cos(a));
}
float3 nevaGrid(float3 pos) {
    float bend=radians(wn_bend);
    float radius=(wn_straight-wn_landing)/bend;
    float u=pos.x+radius,v=-pos.z-wn_landing;
    float a=clamp(atan2(v,u),0,bend);
    float m=v<0 ? -pos.z : wn_landing+a*radius+max(0,v*cos(bend)-u*sin(bend));
    float x=v<0 ? pos.x : u*cos(a)+v*sin(a)-radius;
    return float3(x,pos.y-wn_drop*smoothstep(wn_stairs,wn_landing,m),m);
}

// A band of low light moves up the sky and across the road. Its value
// for all distant surfaces on a given ray is identical, including gaps
// between the iron posts. Only the hands use their actual depth.
float nevaFront(float3 pos,float travel,bool scenery) {
    float t=(travel-wn_enter)/(wn_leave-wn_enter);
    if(t<=0) return -wn_reachSet;
    if(t>=1) return wn_reachSet;
    float3 ray=pos-frame.eyeTime.xyz;
    float3 q=scenery ? unit(ray)*wn_edge : ray;
    float limit=wn_edge*(1-2*t)/(2*t*(1-t));
    float2 wave=float2(q.x+q.z*wn_halo,q.y)-t*float2(wn_period,wn_road);
    float a=veilNoise(wave/wn_period);
    float b=veilNoise((wave+wn_globe*a)/wn_globe);
    return -q.x-q.y-limit+(2*a-1)*wn_globe+(2*b-1)*flood_rim;
}

float3 nevaSky(float3 ray,bool eight) {
    float u=.5+atan2(ray.x,-ray.z)/(2*PI);
    float v=clamp(2*asin(saturate(ray.y))/PI,.5*wn_inv,1-.5*wn_inv);
    float3 rgb=normalMap.SampleLevel(wrap,float2(u,(1+v)/(eight?3:2)),0).rgb;
    return lerp(wn_wet,rgb*rgb*wn_balance,smoothstep(-wn_spread,0,ray.y));
}

float3 nevaSH(uint row,float2 zx) {
    uint edge=row/wn_strip;
    float2 uv=zx+float2((row%wn_strip)*wn_nz,wn_rim);
    return fieldSample(8+edge/2,(edge&1)!=0 ? uv.yx : uv);
}
float3 nevaIrradiance(float3 grid,float3 n) {
    float3 t=clamp((grid-wn_start)/wn_steps,0,float3(wn_nx,wn_ny,wn_nz)-1);
    uint low=min(uint(t.y),wn_ny-2);
    float poly[9]={1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    float3 sum=0;
    [unroll] for(uint k=0;k<9;k++) {
        uint row=k*wn_ny+low;
        float3 a=nevaSH(row,t.zx),b=nevaSH(row+1,t.zx);
        sum+=poly[k]*(lerp(a,b,t.y-low)-(k==0 ? 0 : wn_bias));
    }
    return max(0,sum)/PI;
}
float3 nevaRadiance(float3 r,float rough) {
    float level=3*saturate(rough);
    uint k=min(uint(level),2u);
    float2 uv=clamp(envOctahedron(r)*wn_face-.5,0,wn_face-1);
    uv+=float2(wn_gloss-fieldSide,k*wn_face);
    return lerp(fieldSample(1,uv),fieldSample(1,uv+float2(0,wn_face)),level-k);
}
float3 nevaReflection(Surface s,float3 v,float travel) {
    float3 lookup=fieldIntegral(saturate(dot(s.n,v)),s.rough);
    float3 f=lerp(.04,s.base.rgb,s.metal);
    float3 c=nevaRadiance(nevaAxis(reflect(-v,s.n),travel),s.rough);
    return c*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}
float2 nevaAccess(float3 grid,float3 n) {
    float2 uv=float2(.5+grid.x/wn_span,(grid.z-wn_from)*wn_across/(wn_span*wn_along));
    if(any(uv<=0) || any(uv>=1)) return 1;
    float2 edge=.5/float2(wn_across,wn_along);
    float4 c=orm.SampleLevel(wrap,clamp(uv,edge,1-edge),0);
    float h=2*saturate(grid.y/wn_height);
    float access=h<1 ? lerp(c.x,c.z,h) : lerp(c.z,c.w,h-1);
    float ground=(1-smoothstep(wn_joint,wn_globe,abs(grid.y)))*saturate(n.y);
    return lerp(1,float2(access,lerp(wn_reachSky,1,c.y)),float2(1-smoothstep(1,2,h),ground));
}

float3 fallingRock(float travel) {
    float t=(wn_impact-travel)/(wn_impact-wn_streak);
    float sink=smoothstep(wn_impact,wn_impact+wn_sink,travel);
    return wn_impactPoint+float3(0,wn_rock*(1-2*sink),0)+t*wn_drift;
}
float nevaFire(float travel) {
    return smoothstep(wn_streak,wn_streak+wn_heat,travel)*
        (1-smoothstep(wn_impact,wn_impact+wn_sink,travel));
}

// Integrate two neighbours so the warm light on the fingers and hair
// stays continuous as the runner passes below the double row of lamps.
float3 nevaLamps(float3 pos,float3 n,float3 v,float rough,float sheen) {
    if(abs(pos.x)>wn_span || pos.y>wn_lamp+wn_rail) return 0;
    float sum=0;
    [unroll] for(uint side=0;side<2;++side) {
        float origin=side==0 ? wn_first : wn_secondRow;
        float before=origin+floor((-pos.z-origin)/wn_spacing)*wn_spacing;
        [unroll] for(uint j=0;j<2;++j) {
            float m=before+j*wn_spacing;
            bool miss=side==0 ? m>wn_stop : m>wn_gapA && m<wn_gapB;
            if(m>=origin && !miss) {
                float x=side==0 ? wn_lampX : wn_otherX+(m>=wn_stairs ? wn_rail : 0);
                float h=wn_glass+(side==0 ? wn_rail : 0);
                float3 to=float3(x,h,-m)-pos;
                float d2=dot(to,to);
                float3 l=unit(to);
                float nl=saturate(dot(n,l));
                float rim=pow5(1-saturate(dot(n,v)));
                float r=max(wn_threshold,rough);
                float peak=saturate(dot(reflect(-l,n),v));
                float spec=exp2((peak-1)/squareOf(r*r));
                float edge=1-smoothstep(.5*wn_spacing,wn_spacing,sqrt(d2));
                sum+=edge*(nl+wn_halo*rim+sheen*spec/(r*r))/(1+d2);
            }
        }
    }
    return wn_warm*wn_cast*sum;
}
// Stone piers are floodlit from the cap. Interpolate the pools on a
// second grid aligned with the bridge to avoid lighting the deck's back
// like a flat sheet of copper. Tubes and bulbs retain their rated flux.
float3 nevaPool(float3 pos,float3 normal,float3 flux,float3 base) {
    float a=radians(wn_skew);
    float2 offset=pos.xz+float2(wn_bridgeExtent/2,wn_bridge);
    float u=abs(dot(offset,float2(cos(a),-sin(a))));
    float z=dot(offset,float2(sin(a),cos(a)));
    float edge=abs(abs(z)-.5*wn_deckWidth);
    if(all(flux==wn_plinth)) {
        float gap=(wn_bridgeExtent-2*wn_halfSpan)/4;
        float x=min(abs(u-wn_halfSpan-wn_pivot),abs(u-wn_halfSpan-gap));
        float down=max(0,wn_datum-pos.y);
        float width=wn_pivot*.5+wn_undulate*down;
        float k=x/width;
        float beam=exp2(-squareOf(k)-squareOf(down/wn_pivot));
        float facing=saturate(abs(dot(normal.xz,float2(sin(a),cos(a)))));
        return flux*base*(wn_shimmer+wn_cast*beam*(wn_halo+facing));
    }
    if(all(flux==wn_blade) || all(flux==wn_upright) || all(flux==wn_arch)) {
        float strength=exp2(-edge/wn_pivot);
        float height=saturate((pos.y-wn_datum)/wn_halfSpan);
        float3 glaze=lerp(wn_warm,1,strength);
        if(all(flux==wn_blade)) return flux*glaze*base*(wn_shimmer+strength+height*wn_polish);
        return flux*base*(wn_halo+strength);
    }
    if(all(flux==wn_port) || all(flux==wn_rust)) {
        float d=frac((-pos.z-wn_first)/wn_spacing)-.5;
        float band=exp2(-squareOf(d/wn_gilt));
        float high=exp2(-abs(pos.y-wn_spacing)/wn_spacing);
        return flux*base*(wn_glimmer+band*high);
    }
    return flux*base;
}

// Optical scattering at the four fixed supports. Evaluate in the near
// elevation so the lamp cannot wash over a closer head or a passing prop.
float3 nevaCorona(float3 eye,float3 ray,float limit) {
    float a=radians(wn_skew);
    float2 side=float2(sin(a),cos(a));
    float2 delta=eye.xz+float2(wn_bridgeExtent/2,wn_bridge);
    float d=(dot(delta,side)-.5*wn_deckWidth-wn_pivot)/max(wn_ripple,-dot(ray.xz,side));
    if(d<=0 || d>limit+wn_pivot) return 0;
    float x=abs(dot(delta+d*ray.xz,float2(side.y,-side.x)));
    float y=eye.y+d*ray.y-wn_datum;
    float gap=(wn_bridgeExtent-2*wn_halfSpan)/4;
    float support=min(abs(x-wn_halfSpan-wn_pivot),abs(x-wn_halfSpan-gap));
    float crest=length(float2(support,y+wn_brace+wn_rail*.5));
    float lamp=abs(abs(x-wn_halfSpan-gap)-wn_rail);
    float head=length(float2(lamp,y-wn_parapet-wn_rail*.5));
    float halo=exp2(-crest/wn_rail)+exp2(-head/wn_globe);
    return wn_amber*halo*wn_glimmer*(1-smoothstep(limit,limit+wn_pivot,d));
}
