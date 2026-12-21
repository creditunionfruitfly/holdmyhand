#include "squall.slang"

// The hemisphere is shared between the dome and the water. A ray
// falls below the marine horizon wherever the near plane runs out.
float3 atlantic(float3 ray,float travel) {
    float drift=max(0,travel-tide_enter)*squall_drift;
    float u=.5+(atan2(ray.x,-ray.z)+drift)/(2*PI);
    float v=2*asin(saturate(ray.y))/PI;
    float2 uv=float2(u,clamp(v,.5*squall_inv,1-.5*squall_inv));
    float3 sky=orm.SampleLevel(wrap,uv,0).rgb*squall_gain;
    float line=smoothstep(-squall_inv,squall_inv,ray.y);
    return lerp(tide_skyline,sky,line);
}

// One ocean front for near walls, the distant skyline and the sky.
// A single direction maps to the same point at every scene depth.
// Keep the actors in metres so the light passes smoothly over the grip.
float beachFront(float3 p,float travel,bool scenery) {
    float t=(travel-tide_enter)/(tide_leave-tide_enter);
    if(t<=0) return -tide_horizon;
    if(t>=1) return tide_horizon;
    float3 ray=p-(frame.eyeTime.xyz-float3(0,0,travel));
    float3 q=scenery ? unit(ray)*tide_front : ray;
    float gate=tide_front*(1-2*t)/(2*t*(1-t));
    float swell=sin(q.y/flood_lip);
    float detail=sin(q.y/flood_ripple+swell);
    float foam=veilNoise(q.yz/flood_ripple);
    return q.x-gate+flood_lip*swell+flood_ripple*detail+flood_rim*(foam-.5);
}

float3 beachSky(float3 d) {
    float edge=1-saturate(d.y);
    return lerp(tide_skyTop,tide_skyline,edge*edge*edge);
}

float3 beachIrradiance(float3 p,float3 n) {
    float3 t=(float3(p.xy,-p.z)-tide_start)/tide_steps;
    t=clamp(t,0,float3(tide_nx,tide_ny,tide_nz)-1);
    float dy=t.y>=tide_ny-1 ? 0 : tide_nx;
    float2 grid=float2(t.z,t.x+floor(t.y)*tide_nx);
    float poly[9]={1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,
                   n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    float3 sum=0;
    [unroll] for(uint k=0;k<9;k++) {
        // The ninth coefficient is transposed. Interpolate height
        // explicitly so one row cannot bleed into its neighbour.
        float2 origin=k<4 ? float2(tide_Ax,tide_Ay) : k<6 ? float2(tide_Bx,tide_By) :
                      k<8 ? float2(tide_Cx,tide_Cy) : float2(tide_Dx,tide_Dy);
        float2 uv=grid+float2(0,tide_nx*tide_ny*(k<4?k:k%2));
        float3 a=fieldSample(9,origin+(k==8 ? uv.yx : uv));
        uv.y+=dy;
        float3 b=fieldSample(9,origin+(k==8 ? uv.yx : uv));
        sum+=poly[k]*(lerp(a,b,frac(t.y))-(k==0 ? 0 : tide_bias));
    }
    return max(0,sum)/PI;
}

float3 beachCapture(float2 uv,uint level) {
    return fieldSample(9,uv+float2(level%2,level/2)*float(flood_side-2));
}

float3 beachRadiance(float3 r,float rough) {
    float side=float(flood_side-2);
    float2 uv=float2(tide_glossx,tide_glossy)+clamp(envOctahedron(r)*side-.5,0,side-1);
    float level=saturate(rough)*3;
    uint a=min(uint(level),2u);
    return lerp(beachCapture(uv,a),beachCapture(uv,a+1),level-a);
}

float3 beachReflection(Surface s,float3 v) {
    float3 lookup=fieldIntegral(saturate(dot(s.n,v)),s.rough);
    float3 f=lerp(.04,s.base.rgb,s.metal);
    return beachRadiance(reflect(-v,s.n),s.rough)*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}

// RG integrates the solar disc and cosine-weighted local access for
// each footprint. BA stores the first intersection seen from the sun.
// Resolve visibility *before* interpolation on discontinuous receivers.
float2 beachAccess(float3 p,float3 n,float2 dx,float2 dy) {
    float rise=p.x<-tide_bank ? tide_kerb : 0;
    bool ground=abs(p.y-rise)<tide_grain && n.y>0;
    float3 axis=tide_sun/tide_sun.y;
    float3 foot=ground ? p : p-p.y*axis;
    float2 extent=float2(tide_sx,tide_sz);
    float2 at=float2(foot.x,-foot.z)-float2(tide_left,tide_back);
    float2 pad=min(at,extent-at);
    float cell=tide_sx/tide_across;
    [branch] if(min(pad.x,pad.y)<cell) return 1;
    [branch] if(ground) {
        float2 uv=at/extent;
        float2 a=clamp(dx,-tide_reach,tide_reach)/extent*float2(1,-1)/4;
        float2 b=clamp(dy,-tide_reach,tide_reach)/extent*float2(1,-1)/4;
        float2 access=orm.SampleLevel(wrap,uv+a+b,0).rg+orm.SampleLevel(wrap,uv+a-b,0).rg+
                      orm.SampleLevel(wrap,uv-a+b,0).rg+orm.SampleLevel(wrap,uv-a-b,0).rg;
        return lerp(1,access/4,saturate(min(pad.x,pad.y)/tide_reach));
    }
    float2 pix=at/cell-.5;
    float2 origin=floor(pix);
    float2 f=pix-origin;
    float nl=dot(n,axis);
    float2 gradient=float2(-n.x,n.z)*cell*sign(nl)/max(abs(nl),tide_spread);
    gradient=clamp(gradient,-cell*2,cell*2);
    float blocked=0;
    [unroll] for(int i=0;i<4;i++) {
        float2 corner=float2(i%2,i/2);
        float2 ba=orm.Load(int3(int2(origin+corner),0)).ba;
        float top=(ba.x*256+ba.y)*(tide_height/257);
        float h=p.y+dot(corner-f,gradient);
        float2 w=1-abs(corner-f);
        blocked+=w.x*w.y*smoothstep(tide_grain,cell,top-h);
    }
    return float2(1-blocked*saturate(min(pad.x,pad.y)/tide_reach),1);
}

float3 beachWater(float3 p,float3 v,float3 n,float3 l,float3 c,float3 light,float time,float width,float rough,float travel) {
    float2 uv=float2(p.x,p.z)/tide_swell;
    float frequency=sqrt(gravity*2*PI/tide_swell);
    float wave=veilNoise(uv+time*frequency/(2*PI));
    float shore=p.x-tide_reef;
    float runup=wave*tide_reach+tide_reach*sin(2*PI*uv.y+frequency*time);
    float line=shore-runup;
    float lace=veilNoise(uv*tide_disc+wave);
    float crest=1-smoothstep(0,tide_reach+width,abs(line));
    float foam=crest*smoothstep(wave,1+width,lace+crest);
    float3 under=lerp(c,tide_sea,exp2(-abs(shore)/tide_front));
    float3 r=reflect(-v,n);
    float f0=squareOf((waterIndex-1)/(waterIndex+1));
    float f=f0+(1-f0)*pow5(1-saturate(dot(n,v)));
    float3 incoming=atlantic(r,travel);
    float3 body=lerp(under,lerp(tide_sea,incoming,tide_storm),f)+light*specular(n,v,l,max(tide_waterRough,rough),waterIndex);
    return lerp(body,tide_foam,foam);
}
