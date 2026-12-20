// Perspective, reversed-depth photometric review. The pipeline owns both
// attachments, history and exposure. Use the engine's differential vertex ABI.
#define TRANSPORT 1
#include "engine/device/shaders/mesh.slang"
#include "engine/device/shaders/bounce.slang"
#include "portrait.slang"

float squareOf(float x) { return x*x; }
float cone(float width,float3 centre) {
    return width * rsqrt(width*width + 4*dot(centre,centre));
}
float smoothCosine(float x,float r) {
    // Integral over a uniform segment of slopes. Continuous at the terminator.
    float v = clamp(x+r,0,2*r);
    return v*v/(4*r) + max(0,x-r);
}
#include "daylight.slang"

float filteredSun(float3 p, float3 n) {
    float4 f = frame.filterData;
    float4 clip = frame.sun.apply(float4(p+n*f.z,1));
    float2 xy = projectUV(clip)*f.x - .5;
    float edge = max(abs(clip.x),max(abs(clip.y),abs(clip.z*2-1)));
    if (edge>=1 || f.w<0) return 1;
    float texel = 2*f.y/f.x;
    float bias = max(f.z,texel);
    float width = bias*(2-saturate(dot(n,frame.direction.xyz)));
    // Receiver plane in light texels. Without this correction the floor
    // turns into parallel bands at low sun angles, especially in the grip view.
    float2 gradient = float2(dot(n,frame.inverseSun.x.xyz),-dot(n,frame.inverseSun.y.xyz))/f.y;
    gradient /= max(dot(frame.direction.xyz,n),1/f.x);
    gradient *= min(1, 4/max(length(gradient),1e-6));
    float sum = 0, weight = 0;
    float2 origin = floor(xy);
    [unroll] for (int y=-1;y<=2;++y) {
        [unroll] for (int x=-1;x<=2;++x) {
            float2 sampleXY = origin + float2(x,y);
            float2 delta = sampleXY - xy;
            float w = squareOf(max(0,1-dot(delta,delta)/4));
            int2 pos = int2(clamp(sampleXY,0,f.x-1));
            float4 tap = normalDepth.Load(int3(pos,0));
            float separation = (clip.z - casterDepth(tap))*2*f.y + dot(gradient,delta)*texel;
            sum += w*(tap.w==0 ? 1 : 1-smoothstep(bias,bias+width,separation));
            weight += w;
        }
    }
    return lerp(sum/weight,1,smoothstep(1-4*f.w/f.x,1,edge));
}
float specular(float3 n,float3 v,float3 l,float rough,float ior) {
    float3 h = unit(l+v);
    float nl = saturate(dot(n,l)), nv = saturate(dot(n,v));
    float a2 = squareOf(squareOf(rough));
    float d = a2/(PI*squareOf(1+(a2-1)*squareOf(saturate(dot(n,h)))));
    float lambda = nl*sqrt(nv*nv*(1-a2)+a2) + nv*sqrt(nl*nl*(1-a2)+a2);
    float f0 = squareOf((ior-1)/(ior+1));
    float f = lerp(f0,1,pow5(1-saturate(dot(l,h))));
    return d*f*nl/max(2*lambda,1e-6);
}
float3 locks(Surface s, float3 t, float3 v, float3 l, float3 diffuse, float shadow) {
    // A guide's axis, unlike its facing ribbon, is independent of the camera.
    float lv = dot(t,v), ll = dot(t,l);
    float lengthL = sqrt(saturate(1-ll*ll));
    float sinH = dot(t,unit(l+v));
    float variance = fibreBase*fibreBase;
    float shine = exp(-sinH*sinH/variance);
    float scatter = lerp(1,lengthL,1-fibreBase);
    float3 key = frame.radiance.rgb*shadow/PI;
    return s.base.rgb*(diffuse+key*scatter) +
           key*shine*fibreBase*(s.base.rgb+pow5(abs(lv)));
}

struct Sample {
    float4 hdr : SV_Target0;
    float4 motion : SV_Target1;
    uint coverage : SV_Coverage;
};
Sample psScene(Varying i,bool front:SV_IsFrontFace) {
    Instance a = instances[i.id];
    uint kind = uint(a.detail.x*256);
    const bool outside = frame.reserved[0].w>0;
    float3 p = i.position-float3(0,0,a.detail.y);
    a.detail.xy = 0;
    bool fibre = kind==SURFACE_groom;
    bool canopy = kind==SURFACE_canopy;
    if (fibre || canopy) a.surface.w = 0;
    float4 tint = i.coveredTint;
    // RGB8 carries tint, coverage phase and the dense/loose distinction.
    float2 strand = tint.gb;
    if (fibre) tint.rgb = tint.rrr;
    float visibility = 1;
    if (motionPacked(i.id) && !fibre && kind!=SURFACE_eye && kind!=SURFACE_iris) {
        // The inside normal of a folded cuff can be fully occluded by its
        // outer shell. Treat both sides as cloth in open air there.
        if (kind==SURFACE_face || kind==SURFACE_hand || kind==SURFACE_enamel || kind==SURFACE_mouth)
            visibility = saturate(tint.r);
        tint.rgb = 1;
    }
    Surface s = readSurface(i.uv,tint,i.normal,i.tangent,front,a);
    Sample o;
    o.coverage = 0xffffffffu;
    if (fibre || canopy) {
        float alpha = saturate(s.base.a);
        if (fibre) alpha *= lerp(fibreBase,1,strand.y);
        uint count = uint(round(alpha*4));
        uint bits = count==0 ? 0u : count==1 ? 1u : count==2 ? 9u : count==3 ? 13u : 15u;
        // Adjacent locks must not all hide the same MSAA subsamples.
        uint roll = fibre ? uint(strand.x*4)&3u : 0u;
        o.coverage = ((bits<<roll)|(bits>>(4u-roll)))&15u;
        if (count==0) discard;
    }
    float3 v = unit(frame.eyeTime.xyz-i.position);
    float3 l = frame.direction.xyz;
    float3 n = s.n;
    float3 colour = s.base.rgb;
    float2 dpdx=ddx(p.xz), dpdy=ddy(p.xz);
    bool vault = kind==SURFACE_sky;
    bool river = kind==SURFACE_river;
    if (river) {
        s.n = n = waves(p.xz,frame.eyeTime.w,dpdx,dpdy);
        s.rough = waterRough;
        s.metal = 0;
        colour *= waterTint;
    }
    float3 geometric = unit(i.normal)*(front?1:-1);
    float shadow = filteredSun(i.position,geometric);
    [branch] if (outside && !vault) shadow *= mapSun(p,geometric,l);
    float3 direct = shadow*frame.radiance.rgb;
    float cavity = sqrt(visibility);
    if (kind==SURFACE_hand || kind==SURFACE_face)
        cavity = lerp(cavity,1,skinReturn);
    s.ao *= cavity;
    direct *= sqrt(cavity);
    float3 fill = unit(fillVector);
    float spread = cone(fillDiameter,fillVector);
    float keySpread = cone(keyDiameter,keyVector);
    float side = smoothCosine(dot(n,fill),spread);
    float3 sky = skyColour*skyIntensity;
    float3 ambient = lerp(floorColour*skyIntensity,sky,n.y*.5+.5) + floorColour*sky;
    float upper = smoothCosine(dot(n,unit(topVector)),cone(topDiameter,topVector));
    float3 diffuse = ambient + (side*fillTint*fillWatts + upper*topTint*topWatts*
                                 dot(keyVector,keyVector)/dot(topVector,topVector))/(PI*keyWatts);
    [branch] if (outside && !vault) {
        diffuse = irradiance(p,n);
        [branch] if (motionPacked(i.id)) {
            diffuse += bounceLight(n,panel,panelWidth,panelPower,panelTint)
                     + bounceLight(n,silk,topDiameter,silkPower,silkTint);
        }
    }
    float3 result;
    if (vault) {
        result = daylightSky(-v);
    } else if (river) {
        float3 reflection = localRadiance(reflect(-v,n),s.rough,true);
        float f0 = squareOf((waterIndex-1)/(waterIndex+1));
        float f = lerp(f0,1,pow5(1-saturate(dot(v,n))));
        result = lerp(colour*diffuse,reflection,f) +
                 direct*specular(n,v,l,s.rough,waterIndex);
    } else if (canopy) {
        float transmission = lerp(saturate(dot(n,l)),abs(dot(n,l)),leafTransmit);
        result = colour*(diffuse + transmission*direct/PI);
    } else if (kind==SURFACE_face || kind==SURFACE_hand) {
        // Preserve warm diffuse return at grazing angles without a white rim.
        float nl = dot(n,l);
        float3 scatter = float3(smoothCosine(nl,keySpread),smoothCosine(nl,keySpread*skinRadius.y),
                                smoothCosine(nl,keySpread*skinRadius.z));
        float width = kind==SURFACE_hand ? palmRoughness : s.rough;
        float rough = sqrt(lerp(width*width,1,keySpread*keySpread));
        result = colour*(diffuse*s.ao+direct*scatter/PI) +
                 direct*(2*skinGloss*specular(n,v,l,rough,skinIOR));
    } else if (kind==SURFACE_eye || kind==SURFACE_iris) {
        float3 r = reflect(-v,n);
        float nv = saturate(dot(n,v));
        float d = length(r-unit(eyeVector));
        float size = cone(eyeDiameter,eyeVector);
        float glint = (1-smoothstep(size,size+filmRoughness,d))*eyeWatts;
        float window = 1-smoothstep(0,spread,length(r-fill));
        float gloss = specular(n,v,l,s.rough,eyeIOR);
        float3 rim = colour*(diffuse + direct*saturate(dot(n,l))/PI);
        result = rim*sqrt(nv) + (glint+window*fillTint*skinGloss+direct*gloss)*nv*nv;
    } else if (fibre) {
        result = locks(s,unit(cross(i.normal,i.tangent.xyz)),v,l,diffuse,shadow);
    } else {
        result = colour*diffuse*s.ao*(1-s.metal) + direct*litSurface(s,a,v,l);
        [branch] if (outside) result += streetReflection(s,v,river);
        // Soft return from the open lip line. The arch occludes the tongue.
        float facing = saturate(dot(n,v));
        if (kind==SURFACE_mouth) result = colour*cavity*(skyIntensity*pow5(facing)+skyIntensity*skyIntensity);
        if (kind==SURFACE_enamel) result = colour*cavity*(skyIntensity+facing*facing*skyIntensity+
                                                    dot(diffuse,float3(1./3))*skinGloss);
        if (kind==SURFACE_lash) result = colour*(1+side);
    }
    if (a.detail.w>0) result = colour;
    result += a.emissive.rgb;
    float transmittance = exp(-frame.fog.w*length(frame.eyeTime.xyz-i.position));
    if (!vault) result = lerp(frame.fog.rgb,result,transmittance);
    o.hdr = float4(min(result*frame.reserved[1].x*frame.reserved[1].w,exposedLimit),1);

    // Differential motion stores delta clip XYW and previous depth. Both
    // endpoints must refer to the same material point on a moving surface.
    float2 q = i.clip.xy*frame.screen.zw*float2(2,-2) + float2(-1,1);
    float2 motion = (i.previous.xy-q*i.previous.z)*float2(.5,-.5)/max(i.previous.w,1e-6);
    o.motion = i.previous.w>0 ? float4(motion+frame.jitter.zw,i.previous.w,i.viewDepth)
                              : float4(0,0,0,i.viewDepth);
    return o;
}
