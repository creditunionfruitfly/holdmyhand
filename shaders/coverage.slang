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

Resolved psResolve(float4 position:SV_Position) {
    [branch] if (frame.temporal.z<0) return standardResolve(position);
    int2 pixel = int2(position.xy);
    float3 c = gatherSamples(pixel);
    float4 mv = motion.Load(pixel,0);
    [branch] if (frame.finishBloom.w>0) {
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
        float3 x = gatherSamples(int2(adj.x,pixel.y));
        float3 y = gatherSamples(int2(pixel.x,adj.y));
        float3 xy = gatherSamples(adj);
        float3 lo = min(min(c,x),min(y,xy));
        float3 hi = max(max(c,x),max(y,xy));
        c = lerp(lerp(c,x,f.x),lerp(y,xy,f.x),f.y);
        // At a mixed edge use the visible foreground for reprojection. Limit
        // history to this frame's support and reject disoccluded surfaces.
        [unroll] for (int k=1;k<4;++k) {
            float4 n = motion.Load(pixel,k);
            if (n.w>0 && (n.w<mv.w || mv.w==0)) mv=n;
        }
        float2 uv = position.xy*frame.screen.zw+mv.xy;
        if (frame.temporal.x>0 && mv.z>0 && all(uv>=0) && all(uv<1)) {
            float4 sample = previous.SampleLevel(linearClamp,uv,0);
            if (abs(sample.w-mv.z)<max(absoluteDepth,relativeDepth*mv.z)) {
                float speed = length(mv.xy*frame.screen.xy);
                float weight = frame.temporal.x/(1+velocityWeight*speed);
                c = lerp(c,clamp(sample.rgb,lo,hi),weight);
            }
        }
    }
    Resolved outValue;
    outValue.history = float4(c,mv.w);
    outValue.display = float4(toFinishedDisplay(expandColour(c)*frame.ambientExposure.w,frame.finishTone),1);
    return outValue;
}
