// Project the frost front onto a common sphere for the two distant
// scenes. At arm's length the light crosses the actual grip in metres.
float iceFront(float3 pos,float travel,bool scenery) {
    float t=(travel-ice_enter)/(ice_leave-ice_enter);
    if(t<=0) return -ice_horizon;
    if(t>=1) return ice_horizon;
    float3 ray=pos-frame.eyeTime.xyz;
    float3 p=scenery ? unit(ray)*ice_edge : ray;
    float threshold=ice_edge*(1-2*t)/(2*t*(1-t));
    float2 st=p.xy/ice_vein+float2(0,t*ice_edge);
    float vein=veilNoise(st/ice_edge);
    float2 axis=float2(.5,sqrt(.75));
    float3 tri=abs(frac(float3(st.x,dot(st,axis),dot(st,axis*float2(-1,1)))+vein)-.5);
    float branches=min(tri.x,min(tri.y,tri.z));
    float needle=veilNoise(st*ice_edge);
    return -p.y+p.x*ice_scatter-threshold+ice_period*(vein-.5)+
        ice_vein*(2*branches+needle-1);
}

float iceAngle(float s) {
    return radians(ice_bend)*saturate((s-ice_curve)/(ice_tangent-ice_curve));
}
float3 iceAxis(float3 ray,float s) {
    float a=iceAngle(s);
    return float3(cos(a)*ray.x+sin(a)*ray.z,ray.y,-sin(a)*ray.x+cos(a)*ray.z);
}
float iceGrade(float s) {
    return ice_drop*(smoothstep(ice_entry,ice_deep,s)-smoothstep(ice_climb,ice_mouth,s));
}
float3 iceCentre(float s) {
    float a=iceAngle(s);
    float r=(ice_tangent-ice_curve)/radians(ice_bend);
    float extra=max(0,s-ice_tangent);
    return float3(r*(cos(a)-1)-extra*sin(a),iceGrade(s),
        -min(ice_curve,s)-r*sin(a)-extra*cos(a));
}
float3 iceGrid(float3 p) {
    float bend=radians(ice_bend);
    float r=(ice_tangent-ice_curve)/bend;
    float u=p.x+r,v=-p.z-ice_curve;
    float a=clamp(atan2(v,u),0,bend);
    float s=v<0 ? -p.z : ice_curve+a*r+max(0,v*cos(a)-u*sin(a));
    float x=v<0 ? p.x : u*cos(a)+v*sin(a)-r;
    return float3(x,p.y-iceGrade(s),s);
}
float caveWeight(float s) {
    return smoothstep(ice_begin,ice_begin+ice_depth,s)*
        (1-smoothstep(ice_end-ice_depth,ice_end,s));
}

float3 iceSky(float3 ray) {
    float u=.5+atan2(ray.x,-ray.z)/(2*PI);
    float v=clamp(2*asin(saturate(ray.y))/PI,.5*ice_inv,1-.5*ice_inv);
    float3 rgb=normalMap.SampleLevel(wrap,float2(u,(2+v)/3),0).rgb;
    return lerp(ice_wet,rgb*rgb*ice_balance,smoothstep(-ice_spread,0,ray.y));
}

// See gi/frost.hpp. The bridge retains R. One pair of RGB
// coefficients occupies three GB strips. Bilinear filtering follows
// the run and traverses the strip, then we interpolate in height.
static const uint ice_stride=ice_nx*ice_ny;
float2 iceGB(float2 uv,uint k) {
    return fieldSample(8,uv+float2(2*ice_nz+k*ice_stride,3*ice_nz)).gb;
}
float2 iceTap(float2 uv,uint k,float f) {
    return lerp(iceGB(uv,k),iceGB(uv+float2(ice_nx,0),k),f);
}
float3 iceIrradiance(float3 grid,float3 n,out float open) {
    float3 c=clamp((grid-ice_start)/ice_steps,0,float3(ice_nx,ice_ny,ice_nz)-1);
    float lo=min(floor(c.y),ice_ny-2);
    float2 uv=float2(c.x+lo*ice_nx,c.z);
    float f=c.y-lo;
    float poly[9]={1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,
                   n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    float3 sum=0;
    [unroll] for(uint j=0;j<4;j++) {
        float2 a=iceTap(uv,3*j,f),b=iceTap(uv,3*j+1,f),d=iceTap(uv,3*j+2,f);
        sum+=poly[2*j]*(float3(a,b.x)-(j>0 ? ice_bias : 0));
        sum+=poly[2*j+1]*(float3(b.y,d)-ice_bias);
    }
    float2 left=iceTap(uv,12,f),right=iceTap(uv,13,f);
    open=right.y;
    return max(0,sum+poly[8]*(float3(left,right.x)-ice_bias))/PI;
}

float2 iceGloss(float2 uv,uint k) {
    float2 tile=float2(k%2,k/2)*ice_face;
    return fieldSample(8,uv+tile+float2(2*ice_nz+14*ice_stride,3*ice_nz)).gb;
}
float3 iceRoom(float2 uv,uint k,float cover) {
    float2 a=iceGloss(uv,3*k),b=iceGloss(uv,3*k+1),c=iceGloss(uv,3*k+2);
    return lerp(float3(a,b.x),float3(b.y,c),cover);
}
float3 iceRadiance(float3 ray,float rough,float cover) {
    float level=3*saturate(rough);
    uint k=min(uint(level),2u);
    float2 uv=clamp(envOctahedron(ray)*ice_face-.5,0,ice_face-1);
    return lerp(iceRoom(uv,k,cover),iceRoom(uv,k+1,cover),level-k);
}
float3 iceReflection(Surface s,float3 v,float travel,float cover) {
    float3 lookup=fieldIntegral(saturate(dot(s.n,v)),s.rough);
    float3 f=lerp(ice_rime,s.base.rgb,s.metal);
    float3 c=iceRadiance(iceAxis(reflect(-v,s.n),travel),s.rough,cover);
    return c*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}

float2 iceUV(float x,float s) {
    return float2(.5+x/ice_span,(s-ice_from)*ice_across/(ice_span*ice_along));
}
float4 iceContact(float2 uv) {
    float2 edge=.5/float2(ice_across,ice_along);
    uv=clamp(uv,edge,1-edge);
    uv.y*=float(ice_along)/(ice_along+ice_lining);
    return orm.SampleLevel(wrap,uv,0);
}
float2 iceAccess(float3 grid,float3 n) {
    float2 uv=iceUV(grid.x,grid.z);
    if(any(uv<=0) || any(uv>=1)) return 1;
    float4 c=iceContact(uv);
    float h=2*saturate(grid.y/ice_height);
    float access=h<1 ? lerp(c.x,c.z,h) : lerp(c.z,c.w,h-1);
    float ground=(1-smoothstep(ice_joint,ice_vein,abs(grid.y)))*saturate(n.y);
    return float2(lerp(access,1,smoothstep(ice_height,ice_depth,grid.y)),
        lerp(1,lerp(ice_cutoff,1,c.y),ground));
}

// Project the receiver back to the illuminated floor. Reproject once
// through the slope so the shafts line up with the six actual openings.
float3 iceShafts(float3 p,float3 v,float limit,float travel) {
    float cave=caveWeight(travel);
    if(cave<=0) return 0;
    float extent=min(ice_road*2,limit);
    float3 sun=ice_sun/ice_sun.y;
    float beam=0;
    [unroll] for(int j=0;j<6;j++) {
        float f=(j+.5)/6;
        float3 q=frame.eyeTime.xyz-f*extent*v;
        float s=travel-q.z;
        float h=iceGrade(travel)+q.y-iceGrade(s);
        h=iceGrade(travel)+q.y-iceGrade(s+sun.z*h);
        float2 uv=iceUV(q.x-h*sun.x,s+h*sun.z);
        float lit=iceContact(uv).r;
        beam+=lit*saturate(1-abs(q.x)/ice_edge)*(1-smoothstep(ice_depth,ice_road*2,h));
    }
    return ice_cap*(beam/6)*cave*ice_veil*extent/ice_period;
}

// A shallow film follows the low reach. Accumulated rime covers both
// sides of the material join in the same survey coordinates. Fade the
// print of the substrate to zero right over the join, normals included.
float polarSurface(inout Surface s,float3 p,float3 axis,float pitch) {
    float2 u=p.xz;
    float loose=veilNoise(u/ice_period);
    float2 gust=float2(u.x-ice_slip*u.y,u.y+ice_slip*u.x);
    float streak=veilNoise(gust/float2(ice_period,ice_vein)+loose);
    float thread=veilNoise(gust/float2(ice_vein,ice_flake)+streak);
    float d=min(u.y-ice_deep,ice_climb-u.y);
    float side=ice_road*.5-abs(u.x);
    float resolve=1-smoothstep(0,ice_flake,2*pitch);
    float scour=streak+ice_scatter*(thread-.5)*resolve;
    float fall=2*loose+scour-1;
    float margin=min(d/ice_edge,side/ice_period);
    float glass=smoothstep(-ice_rime,1,margin+ice_slip*fall);
    float seam=smoothstep(0,ice_period,abs(d))*smoothstep(0,ice_vein,abs(side));
    float3 packed=lerp(ice_snow,ice_cap,1-loose)*(1-ice_scatter*scour);
    float3 clear=ice_mint*(ice_scatter+ice_slip*loose);
    float3 mixColour=lerp(packed,clear,glass);
    float snow=smoothstep(0,ice_edge-ice_road*.5,-side);
    float bank=max(snow,smoothstep(ice_joint,ice_vein,abs(p.y)));
    float keep=lerp(seam*(1-ice_scatter*glass),1,bank);
    s.base.rgb=lerp(mixColour,s.base.rgb,keep);
    s.base.rgb*=1-squareOf(scour)*ice_scatter*(1-bank);
    s.rough=lerp(lerp(ice_dry,ice_slick,glass),s.rough,keep);
    s.n=unit(lerp(axis,s.n,keep));
    return glass*(1-bank);
}

// The lower strip is an unwrapped half cylinder in local metres. Sample
// the first intersection, then correct for the depth of that patch of ice.
// Clamp to texel centres so the ceiling cannot bleed into the contact test.
float2 roofUV(float3 hit) {
    float arc=.5+atan2(hit.x,max(ice_joint,hit.y))/PI;
    float station=(hit.z-ice_ceilingStart)/(ice_ceilingEnd-ice_ceilingStart);
    float2 edge=.5/float2(ice_across,ice_lining);
    float2 uv=clamp(float2(arc,station),edge,1-edge);
    return float2(uv.x,(ice_along+uv.y*ice_lining)/(ice_along+ice_lining));
}
float4 roofImage(float3 hit) {
    return orm.SampleLevel(wrap,roofUV(hit),0);
}
float3 roofBounce(float3 grid,float3 v,float3 n,float pitch,float polish) {
    float cover=caveWeight(grid.z);
    if(cover<=0) return 0;
    float2 q=grid.xz;
    float2 flow=float2(q.x+ice_slip*q.y,q.y-ice_slip*q.x);
    float curl=veilNoise(flow/ice_period);
    float grain=veilNoise((q+curl*ice_period)/ice_vein);
    // Trace in the tangent frame of the grade. The cave ends before
    // the start of the bend. Distance along the route increases into -Z.
    float3 ray=reflect(-v,n);
    ray.z=-ray.z;
    ray.y=max(ice_rime,ray.y);
    float2 c=grid.xy/float2(ice_barrel,ice_loft);
    float2 d=ray.xy/float2(ice_barrel,ice_loft);
    float proj=dot(c,d);
    float t=(sqrt(max(0,proj*proj+(1-dot(c,c))*dot(d,d)))-proj)/dot(d,d);
    float3 hit=grid+ray*t;
    float radius=roofImage(hit).a*2*ice_loft;
    float a=dot(ray.xy,ray.xy);
    float b=dot(ray.xy,grid.xy);
    float span=radius*radius-dot(grid.xy,grid.xy);
    float reach=(sqrt(max(0,b*b+a*span))-b)/a;
    // Do not drag a skylight down the floor when depth is absent.
    float weight=(1-smoothstep(ice_loft,2*ice_loft,radius))*smoothstep(0,ice_loft*ice_loft,span);
    hit=grid+ray*lerp(t,max(0,reach),weight);
    float3 off=float3(ice_vein,0,ice_period)*(ice_scatter+grain);
    float3 center=roofImage(hit).rgb;
    float3 colour=(2*center+roofImage(hit+off).rgb+roofImage(hit-off).rgb)/4;
    // Wind ripples form long cloudy shelves, with a finer blue fissure
    // pattern below the glass. Neither texture advances while paused.
    float broad=veilNoise(q/ice_period+grain*ice_streak);
    float thread=veilNoise(flow/float2(ice_period,ice_flake)+grain);
    float vein=veilNoise(flow/float2(ice_period,ice_vein)+ice_slip*float2(grain,thread));
    float thin=1-smoothstep(0,ice_rime+pitch,abs(vein-broad));
    float edge=thin*curl*(1-smoothstep(ice_joint,ice_vein,pitch));
    float ice=lerp(grain,thread,1-smoothstep(0,ice_flake,2*pitch));
    float3 frost=lerp(ice_crystal,ice_cap,broad*ice+edge*ice_scatter);
    float visible=caveWeight(hit.z)*(1-smoothstep(ice_vein,ice_period,pitch));
    float fresnel=lerp(ice_rime,1,pow5(1-saturate(dot(n,v))));
    float rim=max(abs(grid.x)-ice_road*.5,abs(grid.y));
    float fade=1-smoothstep(ice_joint,ice_vein,rim);
    return cover*fade*(ice_rime*frost+polish*(frost*ice_streak+
        colour*colour*ice_gain*visible*(ice_streak+fresnel)));
}


// Air bubbles lift thin edges towards white. Deep fractures keep the
// attenuated red channel and a cool forward-scattering lobe.
float3 iceReturn(float3 lit,float3 dye,float3 n,float3 v,float3 l,float3 diffuse,uint kind,
                 float3 grid,float shadow,float pitch) {
    bool deep=kind==SURFACE_blue || kind==SURFACE_needle;
    bool stone=deep || kind==SURFACE_rime;
    float rim=squareOf(1-saturate(dot(n,v)));
    float clear=1-caveWeight(grid.z);
    if(stone) {
        float through=saturate(dot(-v,l));
        float3 pass=lerp(ice_crystal,ice_ribbon,saturate(dye.g+rim));
        float3 under=(deep ? ice_self : ice_rime)*pass;
        lit+=under*(sqrt(max(0,dye))+rim+clear*pow5(through));
        lit+=ice_scatter*dye*diffuse*(rim+smoothCosine(-dot(n,l),ice_scatter));
    }
    if(kind==SURFACE_glaze || kind==SURFACE_firn) {
        // Stable world-space sparkle. Fade the unresolved facets before
        // they fall below the Nyquist limit of the projected surface.
        float scale=ice_flake;
        float resolved=1-smoothstep(0,scale,2*pitch);
        float crystal=veilNoise(grid.xz/scale);
        lit+=ice_ribbon*resolved*ice_scatter*pow5(crystal)*(rim+ice_rime)*shadow;
    }
    return lit;
}
