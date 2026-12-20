// Four-sample review only. Retain the stock path for an ordinary player
// configured with four scene samples. The game never changes the engine tree.
#define psResolve standardResolve
#include "engine/device/shaders/resolve.slang"
#undef psResolve
#include "portrait.slang"

// A small HDR highlight must not dominate an entire railing or hair tip.
// A reversible luminance compression keeps the weights bounded.
float3 compact(float3 c) { return c/(1+yCoCg(c).x); }
float3 expandColour(float3 c) {
    return c/max(1-yCoCg(c).x,1./exposedLimit);
}

float3 gatherSamples(int2 p) {
    float3 total = 0;
    [unroll] for (int k=0;k<4;++k) {
        float4 c = sceneColor.Load(p,k);
        total += compact(sceneUnits(c.rgb) + (1-c.a)*frame.clear.rgb);
    }
    return total*.25;
}

// The four-sample pattern is a rotated grid. Offset each interpolation
// weight by its sample's displacement from the pixel centre. The symmetric
// first moments and xy product sum to zero. A fully covered pixel retains
// exactly the same cubic response. The correction peaks at the half-pixel
// crossing and vanishes at either endpoint, like the derivative of smoothstep.
float3 colourAt(int2 p,int k) {
    float4 c = sceneColor.Load(p,k);
    return compact(sceneUnits(c.rgb)+(1-c.a)*frame.clear.rgb);
}

float3 stratum(int2 p,int2 q,float2 r,float2 offset,
               out float3 a,out float3 x,out float3 y,out float3 xy) {
    const float2 grid[4] = {float2(-1,-3),float2(3,-1),float2(-3,1),float2(1,3)};
    float2 delta = 4*offset*(1-abs(offset))*sampleUnit;
    float3 result = 0;
    a=0; x=0; y=0; xy=0;
    [unroll] for (int k=0;k<4;++k) {
        float3 c00=colourAt(p,k), c10=colourAt(int2(q.x,p.y),k);
        float3 c01=colourAt(int2(p.x,q.y),k), c11=colourAt(q,k);
        float2 t = r-grid[k]*delta;
        result += lerp(lerp(c00,c10,t.x),lerp(c01,c11,t.x),t.y);
        a+=c00; x+=c10; y+=c01; xy+=c11;
    }
    a*=.25; x*=.25; y*=.25; xy*=.25;
    return result*.25;
}

// Cubic reconstruction over the reprojected history. Combine the two
// positive central weights on each axis in hardware. The four axial taps
// restore detail without asking a disoccluded surface for a sharpening halo.
float3 sharper(float2 uv,float3 centre,float z,float threshold) {
    float2 at=uv*frame.screen.xy-.5;
    float2 base=floor(at)+.5;
    float4 x=catmullWeights(frac(at.x));
    float4 y=catmullWeights(frac(at.y));
    float2 major=float2(x.y+x.z,y.y+y.z);
    float2 p=base+float2(x.z,y.z)/major;
    float2 positions[4]={float2(base.x-1,p.y),float2(base.x+2,p.y),
                         float2(p.x,base.y-1),float2(p.x,base.y+2)};
    float4 weights=float4(x.x*major.y,x.w*major.y,y.x*major.x,y.w*major.x);
    float3 sum=previous.SampleLevel(linearClamp,p*frame.screen.zw,0).rgb;
    [unroll] for (int k=0;k<4;++k) {
        float4 tap=previous.SampleLevel(linearClamp,positions[k]*frame.screen.zw,0);
        float w=1-smoothstep(0,threshold,abs(tap.w-z));
        sum+=(tap.rgb-centre)*(weights[k]*w);
    }
    return sum;
}

Resolved psResolve(float4 position:SV_Position) {
    [branch] if (frame.temporal.z<0) return standardResolve(position);
    int2 pixel = int2(position.xy);
    float3 c;
    float4 mv = motion.Load(pixel,0);
    [branch] if (frame.finishBloom.w>0) {
        c = gatherSamples(pixel);
        // Locked pose and camera. The Halton period contains four coverage
        // samples per phase. Mixed edges are valid here even without depth.
        if (frame.temporal.x>0) {
            float3 old = previous.Load(int3(pixel,0)).rgb;
            c = lerp(old,c,1/max(1,frame.temporal.y));
        }
    } else {
        // Position the current footprint on the unjittered display lattice.
        float2 jitter = frame.jitter.xy*frame.screen.xy;
        float2 f = abs(jitter);
        int2 adj = clamp(pixel+int2(sign(jitter)),0,int2(frame.screen.xy)-1);
        float4 wx = catmullWeights(f.x), wy = catmullWeights(f.y);
        float2 r = float2(wx.z,wy.z)/float2(wx.y+wx.z,wy.y+wy.z);
        float3 x,y,xy;
        float3 base = stratum(pixel,adj,r,jitter,c,x,y,xy);
        float3 lo = min(min(c,x),min(y,xy));
        float3 hi = max(max(c,x),max(y,xy));
        // Restore the negative cubic shoulders along each jitter axis.
        // The four immediate samples bound the response at a silhouette.
        int2 step = int2(sign(jitter));
        int2 end = int2(frame.screen.xy)-1;
        float3 ax = gatherSamples(clamp(pixel-int2(step.x,0),0,end));
        float3 ay = gatherSamples(clamp(pixel-int2(0,step.y),0,end));
        float3 bx = gatherSamples(clamp(pixel+int2(2*step.x,0),0,end));
        float3 by = gatherSamples(clamp(pixel+int2(0,2*step.y),0,end));
        float3 centre = lerp(lerp(c,x,r.x),lerp(y,xy,r.x),r.y);
        float3 shoulders = wx.x*(ax-centre)+wx.w*(bx-centre)
                         + wy.x*(ay-centre)+wy.w*(by-centre);
        c = clamp(base+shoulders,lo,hi);
        // At a mixed edge use the visible foreground for reprojection. Limit
        // history to this frame's support and reject disoccluded surfaces.
        [unroll] for (int k=1;k<4;++k) {
            float4 n = motion.Load(pixel,k);
            if (n.w>0 && (n.w<mv.w || mv.w==0)) mv=n;
        }
        float2 uv = position.xy*frame.screen.zw+mv.xy;
        if (frame.temporal.x>0 && mv.z>0 && all(uv>=0) && all(uv<1)) {
            float4 sample = previous.SampleLevel(linearClamp,uv,0);
            float tolerance = max(absoluteDepth,relativeDepth*mv.z);
            float2 velocity = mv.xy*frame.screen.xy;
            float weight = frame.temporal.x/(1+velocityWeight*dot(velocity,velocity));
            float3 value = sample.rgb;
            [branch] if (abs(sample.w-mv.z)<tolerance) {
                value = sharper(uv,value,mv.z,tolerance);
            } else {
                // A mixed depth can hide a still-valid sample from the same
                // surface. Reconstruct those taps only, weighted by support.
                float2 loc = uv*frame.screen.xy-.5;
                float2 f = frac(loc);
                float4 valid = 0;
                [unroll] for(int i=0;i<4;++i) {
                    int2 id = int2(i%2,i/2);
                    float4 tap = previous.Load(int3(clamp(int2(floor(loc))+id,0,end),0));
                    float2 w = 1-abs(float2(id)-f);
                    if (abs(tap.w-mv.z)<tolerance) valid += float4(tap.rgb,1)*(w.x*w.y);
                }
                value = valid.rgb/max(valid.w,1e-6);
                weight *= valid.w;
            }
            c = lerp(c,clamp(value,lo,hi),weight);
        }
    }
    Resolved outValue;
    outValue.history = float4(c,mv.w);
    outValue.display = float4(toFinishedDisplay(expandColour(c)*frame.ambientExposure.w,frame.finishTone),1);
    return outValue;
}
