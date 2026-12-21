#include "squall.slang"

// The hemisphere is shared between the dome and the water. A ray
// falls below the marine horizon wherever the near plane runs out.
float3 atlantic(float3 ray,float travel) {
    float drift=max(0,travel-tide_enter)*squall_drift;
    float u=.5+(atan2(ray.x,-ray.z)+drift)/(2*PI);
    float v=2*asin(saturate(ray.y))/PI;
    float2 uv=float2(u,clamp(v,.5*squall_inv,1-.5*squall_inv));
    float3 sky=orm.SampleLevel(wrap,uv,0).rgb*squall_gain;
    float line=smoothstep(-tide_spread,tide_spread,ray.y);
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
float2 openAccess(float3 p,float3 n,float2 dx,float2 dy,bool dry) {
    float rise=dry ? -clamp((abs(p.x)+ember_start.x)/4,0,ember_rail/8) : (p.x<-tide_bank ? tide_kerb : 0);
    bool ground=abs(p.y-rise)<tide_grain && n.y>0;
    float3 axis=dry ? ember_sun/ember_sun.y : tide_sun/tide_sun.y;
    float3 foot=ground ? p : p-p.y*axis;
    float2 extent=dry ? float2(ember_sx,ember_sz) : float2(tide_sx,tide_sz);
    float2 at=float2(foot.x,-foot.z)-(dry ? float2(ember_left,ember_back) : float2(tide_left,tide_back));
    float2 pad=min(at,extent-at);
    float cell=dry ? ember_sx/ember_across : tide_sx/tide_across;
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
    float2 gradient=float2(-n.x,n.z)*cell*sign(nl)/max(abs(nl),dry ? ember_spread : tide_spread);
    gradient=clamp(gradient,-cell*2,cell*2);
    float blocked=0;
    [unroll] for(int i=0;i<4;i++) {
        float2 corner=float2(i%2,i/2);
        float2 ba=orm.Load(int3(int2(origin+corner),0)).ba;
        float top=(ba.x*256+ba.y)*((dry ? ember_height : tide_height)/257);
        float h=p.y+dot(corner-f,gradient);
        float2 w=1-abs(corner-f);
        blocked+=w.x*w.y*smoothstep(tide_grain,cell,top-h);
    }
    return float2(1-blocked*saturate(min(pad.x,pad.y)/tide_reach),1);
}

// Bubble walls in an advected slice of spray. Fade the little cells
// at their sampling limit. The broad breaker is a fixed jump cue.
float spume(float2 q,float detail) {
    float grain=veilNoise(q);
    float fine=veilNoise(2*q.yx-grain);
    float ring=1-abs(2*veilNoise(4*q+float2(fine,grain))-1);
    return lerp(.5,lerp(grain,fine,.5)+.5*(ring*ring-.5),detail);
}
float3 whitecaps(float3 p,float3 n,float3 l,float3 dye,float3 sky,float3 sun,float time,float width) {
    float phase=time*sqrt(gravity*2*PI/tide_swell)/(2*PI);
    float2 cell=float2(p.x+p.y,p.z-p.y);
    float2 flow=float2(phase,phase*.5);
    float d=1-smoothstep(tide_grain,tide_kerb,width);
    float grain=spume(cell/(2*tide_kerb)-flow,d);
    float spray=veilNoise(cell/tide_keel+grain+flow);
    float level=p.x>tide_reef ? (p.y-tide_waterLine)/tide_keel : p.y/tide_keel;
    float foam=smoothstep(.5,2,level+grain+spray);
    float side=saturate(.5+.5*dot(l,n));
    float3 base=lerp(tide_deepWater,tide_wash,side*grain);
    float3 bright=dye*sky+sun*side/PI;
    return lerp(base,bright,foam);
}

// Inverse of the rigid launch transform. Rescue decks are stationary
// and their original yaw is already baked into the reflected views.
float3 hullAxes(Transform root,float3 p,bool hull) {
    if(!hull) return p;
    return float3(dot(root.x.xyz,p),dot(root.y.xyz,p),dot(root.z.xyz,p));
}
float4 mirrorImage(float2 uv,float a,uint row) {
    float2 size=float2(tide_mirrorViews,tide_mirrorRows);
    float2 tile=float2(floor(a),row);
    float2 coord=clamp(uv,.5/tide_mirrorTile,1-.5/tide_mirrorTile)+tile;
    float4 left=albedo.SampleLevel(wrap,coord/size,0);
    float4 right=albedo.SampleLevel(wrap,(coord+float2(1,0))/size,0);
    return lerp(left,right,frac(a));
}

// Intersect one perturbed water ray with a plane facing the reflected
// eye. Only the azimuth is sampled discretely. Perspective, pitch, roll,
// the elevation of the eye and the wave are continuous.
float3 waterline(float3 p,float3 ray,float3 sky,uint first,
                 float grain,float fuzz,out float cover,out float white) {
    float3 virtualEye=frame.eyeTime.xyz;
    virtualEye.y=2*p.y-virtualEye.y;
    cover=0;
    white=0;
    [loop] for(uint row=0;row<tide_mirrorRows;row++) {
        Transform root=instances[first+row].world;
        bool hull=row<tide_launches;
        float3 delta=p-root.w.xyz;
        float3 local=hullAxes(root,delta,hull);
        float2 q=local.xz;
        [branch] if(hull && abs(q.y)<2*tide_spanHull) {
            float u=saturate(.5-q.y/tide_spanHull);
            float radius=.5*tide_beamHull*(1-tide_entry.x*pow5(1-u)-tide_entry.y*u*u*u);
            float beam=abs(q.x);
            float2 sunShift=hullAxes(root,tide_sun,hull).xz*tide_bridge/tide_sun.y;
            float2 silhouette=abs(q+sunShift);
            float height=max(silhouette.x-tide_beamHull/2,silhouette.y-.5*tide_spanHull);
            float h=min(height,max(beam-radius,abs(q.y)-.5*tide_spanHull));
            float longShade=1-smoothstep(-tide_keel,tide_bridge+fuzz,h);
            cover=max(cover,longShade);
            // A bow wave, then feathered white water from the propellers.
            float trail=max(0,-q.y-tide_spanHull/2);
            float spread=radius+trail*(tide_beamHull/tide_spanHull);
            float churn=1-smoothstep(tide_keel,tide_bridge+fuzz,abs(beam-spread));
            float run=1-smoothstep(0,tide_spanHull*2,trail);
            float wake=1-smoothstep(tide_keel,tide_bridge+fuzz,q.y-tide_spanHull/2);
            float foam=smoothstep(tide_kerb,1,churn*grain+grain*grain);
            white=max(white,foam*churn*run*wake);
        } else if(!hull) {
            float2 edge=abs(q-tide_sun.xz*local.y/tide_sun.y)-tide_hut/2;
            float shadow=1-smoothstep(0,tide_deck+fuzz,max(edge.x,edge.y));
            cover=max(cover,shadow);
        }
        float3 d=unit(hullAxes(root,virtualEye-root.w.xyz,hull)*-1+
                      float3(0,hull ? tide_bridge : tide_deck,0));
        float3 from=local-float3(0,hull ? tide_bridge : tide_deck,0);
        float depth=-dot(from,d);
        float3 r=hullAxes(root,ray,hull);
        float den=dot(r,d);
        [branch] if(depth<=0 || den<=tide_grain) continue;
        float3 at=from+r*(depth/den);
        [branch] if(dot(at,at)>=squareOf(tide_mirrorSpan)*.5) continue;
        float3 side=unit(float3(-d.z,0,d.x));
        float2 uv=.5+float2(dot(side,at),dot(cross(side,d),at))/tide_mirrorSpan;
        float a=atan2(max(0,d.x),-d.z)*((tide_mirrorViews-1)/PI);
        float4 image=mirrorImage(uv,a,row);
        sky=sky*(1-image.a)+tide_mirrorGain*image.rgb;
    }
    return sky;
}

float3 beachWater(float3 p,float3 v,float3 n,float3 l,float3 light,
                  float time,float width,float rough,float travel,uint mirrors) {
    float2 uv=p.xz/tide_swell;
    float omega=sqrt(gravity*2*PI/tide_swell);
    float phase=time*omega;
    float drift=phase/(2*PI);
    float wave=veilNoise(uv+float2(drift,0));
    float ripple=veilNoise(uv*tide_disc+float2(-drift,drift)+wave);
    float detail=1-smoothstep(tide_grain,tide_swell/tide_disc,width);
    float scale=1-smoothstep(tide_grain,tide_kerb,width);
    float grain=lerp(.5,ripple,detail);
    float fine=spume(p.xz/(2*tide_kerb)+float2(drift-wave,wave),scale);
    grain=saturate(grain+fine-.5);
    float2 edge=float2(tide_edgeSand,tide_channel)-float2(p.x,-p.z);
    float shore=max(p.x-tide_reef,0);
    shore=min(shore,length(min(edge,0)));
    float swell=sin(2*PI*(uv.x+uv.y*tide_kerb)+phase+wave);
    float runup=tide_reach*(wave+.5+.5*swell);
    float line=shore-runup;
    float fuzz=min(tide_reach,width);
    float lace=1-smoothstep(0,tide_keel+fuzz,abs(line));
    float wash=1-smoothstep(0,tide_kerb+fuzz,line);
    float foam=wash*smoothstep(tide_kerb,1,grain+lace-wave*.5);
    foam*=saturate(fine+.5*grain);
    // Tilt long swells under the filtered capillary spectrum. Use
    // the normal variance in the highlight even after slopes vanish.
    float wavelet=.5*(1-smoothstep(tide_grain,tide_reach,width));
    n=unit(float3(n.x*wavelet+tide_spread*swell*detail,n.y,n.z*wavelet));
    float3 ray=reflect(-v,n);
    float f0=squareOf((waterIndex-1)/(waterIndex+1));
    float f=f0+(1-f0)*pow5(1-saturate(dot(n,v)));
    float shade, spray;
    float3 sky=atlantic(ray,travel);
    float lineWeight=smoothstep(-tide_kerb,tide_kerb,ray.y);
    sky=lerp(tide_skyline,sky,lineWeight);
    float3 incoming=waterline(p+float3(0,0,travel),ray,sky,mirrors,
                               grain,fuzz,shade,spray);
    float sand=exp2(-shore/tide_front);
    float3 water=lerp(tide_deepWater,tide_sea,saturate(sand+wave*.5));
    float caustic=1-abs(2*grain-1);
    water=lerp(water,tide_wash,sand*caustic*caustic);
    float3 sun=light*specular(n,v,l,max(tide_waterRough,rough),waterIndex);
    // Below the horizon, unresolved wind chop scatters some of the
    // sky return. Sample the reef colour through the lost coverage.
    float3 body=lerp(water,incoming,f*lerp(tide_fill,1,detail))*(1-tide_storm*shade)+sun*(1-shade);
    return lerp(body,tide_foam*(1-shade*tide_storm),max(foam,saturate(spray*fine)));
}
