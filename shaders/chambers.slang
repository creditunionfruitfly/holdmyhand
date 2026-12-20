// The moving front has no far clip. Its signed distance diverges at
// both endpoints, so a distant building never changes on one frame.
float clockNoise(float3 point) {
    float3 t=frac(point*float3(flood_grain,flood_rim,flood_ripple));
    t+=dot(t,t.yzx+flood_reach);
    return frac((t.x+t.y)*t.z);
}
// Value noise across the sheet and in the time of release from the sill.
float veilNoise(float2 st) {
    float2 f=frac(st);
    f=f*f*(3-2*f);
    float3 q=float3(floor(st),0);
    float lower=lerp(clockNoise(q),clockNoise(q+float3(1,0,0)),f.x);
    float upper=lerp(clockNoise(q+float3(0,1,0)),clockNoise(q+float3(1,1,0)),f.x);
    return lerp(lower,upper,f.y);
}

// Integral of 1 - smoothstep(0,1,abs(x)). The signed primitive
// saturates at half the energy on each side of the wave.
float crestIntegral(float x) {
    float u=clamp(x,-1,1);
    return u*(1-u*u*(1-.5*abs(u)));
}

// Filter the line energy under the footprint of a fragment. The
// ownership test above it still uses the exact same gap for both sets.
float clockCrest(float gap,float footprint) {
    float width=footprint/flood_rim;
    float u=gap/flood_rim;
    // Below half a joint the curvature bound gives less than one
    // display step of error. Avoid subtracting nearly equal values.
    if (footprint < flood_joint*.5) return 1-smoothstep(0,1,abs(u));
    return (crestIntegral(u+.5*width)-crestIntegral(u-.5*width))/width;
}

// The reveal starts in the centre of the view and wraps around the
// lock. Hang onto the distant river and far bank until the nearer wall
// can replace them. One signed field for floors, water and verticals.
float contactPlane(float3 p, float travel) {
    float t=(travel-flood_enter)/(flood_leave-flood_enter);
    if (t<=0) return -flood_horizon;
    if (t>=1) return flood_horizon;
    float behind=max(abs(p.x)-flood_bank,0);
    float advance=(-p.z-travel)/(1+squareOf(behind/flood_reach))-behind;
    float gap=advance-flood_reach*(1-2*t)/(2*t*(1-t));
    [branch] if (abs(gap)<flood_blend) {
        // Break up a flat wipe into a pair of smooth river currents.
        // Fine erosion is locked to world space at the very edge.
        float2 a=p.xy/flood_blend;
        float b=p.z/flood_blend;
        float curl=sin(2*a.x+cos(2*a.y+b))+cos(2*a.y+sin(a.x-b));
        float ripple=sin(p.x/flood_ripple+cos(a.y-b))*cos(p.y/flood_ripple);
        // An oblique projection crosses both walls and paving. Keep the
        // fine displacement inside half a joint on either side of a cell.
        float2 uv=float2(p.x+p.y,p.z-p.y);
        float grit=veilNoise(uv/flood_grain)-.5;
        float offset=flood_lip*curl+flood_ripple*ripple+flood_joint*grit;
        gap+=offset*(1-smoothstep(flood_lip,flood_blend,abs(gap)));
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

float3 clockFall(float3 p,float3 dx,float3 dy,float3 diffuse,float3 colour,float seconds) {
    float3 pixel=abs(dx)+abs(dy);
    float head=max(0,flood_fallHeight-p.y);
    float fall=sqrt(2*head/flood_gravity);
    float dt=sqrt(fall*fall+2*pixel.y/flood_gravity)-fall;
    // Stretch the pattern toward the bottom of the wall as it accelerates.
    float q=(abs(p.x)+p.z)/flood_ripple;
    float scale=sqrt(flood_gravity/flood_ripple);
    float2 flow=float2(q,(fall-seconds)*scale);
    float pixelWidth=max((pixel.x+pixel.z)/flood_ripple,dt*scale);
    float billow=veilNoise(flow);
    float curl=veilNoise(flow.yx*2+billow);
    flow.x+=curl+billow;
    // Fade the fine component toward its mean before the foam aliases.
    float lace=veilNoise(flow*float2(4,2));
    lace=lerp(lace,.5,smoothstep(.5,1,pixelWidth*4));
    float fleck=veilNoise(flow*float2(8,4)+lace);
    fleck=lerp(fleck,.5,smoothstep(.5,1,pixelWidth*8));
    float white=(billow+curl+lace+fleck)*.25;
    float foam=smoothstep(flood_clear,flood_air,white);
    float aeration=smoothstep(0,flood_blend,head);
    float3 light=diffuse+flood_veil;
    float3 deep=colour*light*white;
    float3 spray=flood_shaft*(light*white+flood_shelf);
    return lerp(deep,spray,foam*aeration);
}

// The upper races cross the curtains before the lower pool. The impact
// line is a periodic row of weirs, staggered one bay on the right wall.
float3 clockPool(float3 p,float3 dx,float3 dy,float3 original,float3 light,float seconds) {
    float z=-p.z-flood_firstWeir+(p.x>0 ? flood_bay : 0);
    z-=flood_repeatWeir*floor(z/flood_repeatWeir+.5);
    float2 offset=float2(abs(p.x)-flood_splashAt,max(0,abs(z)-flood_spout));
    float r=length(offset);
    [branch] if (r>flood_spout*2) return original;
    float scale=sqrt(flood_gravity/flood_ripple);
    float phase=seconds*scale;
    float2 at=p.xz/flood_ripple;
    float drift=veilNoise(at+float2(phase,-phase)*.5);
    float mist=veilNoise(at*2+float2(phase,drift));
    float footprint=length(abs(dx.xz)+abs(dy.xz))/flood_ripple;
    float lost=smoothstep(.5,1,2*footprint);
    float foam=lerp(mist,.5,lost);
    float front=r/flood_ripple+drift;
    float rings=.5+.5*cos(front*PI-phase);
    float waterline=1-smoothstep(flood_ripple,flood_spout*2,r);
    float fringe=saturate((foam+drift+rings*(1-lost))*.5);
    return lerp(original,(light+flood_veil)*flood_shaft,waterline*fringe);
}
