// The moving front has no far clip. Its signed distance diverges at
// both endpoints, so a distant building never changes on one frame.
float clockNoise(float3 point) {
    float3 t=frac(point*float3(flood_grain,flood_rim,flood_ripple));
    t+=dot(t,t.yzx+flood_reach);
    return frac((t.x+t.y)*t.z);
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
        float grit=clockNoise(floor(p/flood_grain))-.5;
        float offset=flood_lip*curl+flood_ripple*(ripple+grit);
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
// A curtain splits into rivulets. Travel down the wall in free-fall
// time, widening each streak as its speed increases. At a distance,
// integrate the fast strands into the slower sheet.
float3 clockFall(float3 p,float3 dx,float3 dy,float3 diffuse,float3 colour,float seconds) {
    float3 footprint=abs(dx)+abs(dy);
    float fall=sqrt(2*max(0,flood_fallHeight-p.y)/flood_gravity);
    float duration=sqrt(fall*fall+2*footprint.y/flood_gravity)-fall;
    float scale=sqrt(flood_gravity/flood_ripple);
    float across=(abs(p.x)+p.z)/flood_rim;
    float speed=(fall-seconds)*scale;
    float span=max(duration*scale,(footprint.x+footprint.z)/flood_rim);
    float contrast=1-smoothstep(0,PI,span);
    float swell=sin(speed+sin(across*flood_grain)+p.x);
    float broad=cos(across*flood_ripple+swell+sin(speed*flood_ripple));
    float fine=sin(across+2*broad)*cos(speed+2*broad);
    float lace=sin(across*PI+2*swell+fine)*cos(speed*PI+broad);
    float current=broad+contrast*(fine+contrast*lace);
    float white=saturate(.5+current*.5);
    float spray=smoothstep(0,flood_blend,fall*scale);
    float3 foam=lerp(colour,flood_shaft,white*spray);
    float3 back=diffuse+flood_veil*flood_dayGain;
    return foam*back*(.5+white*white*flood_dayGain)+flood_shelf*white;
}
