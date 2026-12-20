// Both Paris profiles share the exposure, history and camera finish.
// Ordinary players still select the unchanged stock path.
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

float4 vectorAt(int2 p,int k) {
#ifdef FOUR_SAMPLES
    return motion.Load(p,k);
#else
    return motion.Load(int3(p,0));
#endif
}
#ifdef FOUR_SAMPLES
float3 gatherSamples(int2 p) {
    float3 total = 0;
    [unroll] for (int k=0;k<4;++k) {
        float4 c = sceneColor.Load(p,k);
        total += compact(sceneUnits(c.rgb) + (1-c.a)*frame.clear.rgb);
    }
    return total*.25;
}

// Each rotated-grid sample is part of its own regular lattice. Reconstruct
// each of the four at the unjittered display position before combining them.
// The four interpolation cells can lie on different sides of the pixel.
// The two attachment values at a covered sample are categorical.
// Clear contributes the backdrop, and the half-alpha tag means the
// sample belongs to the groom or canopy. It is already fully shaded.
float4 colourAt(int2 p,int k) {
    float4 c = sceneColor.Load(p,k);
    bool fine = c.a==.5;
    float3 clear = fine ? float3(0) : (1-c.a)*frame.clear.rgb;
    return float4(compact(sceneUnits(c.rgb)+clear),float(fine));
}
float2 offsetAt(float2 jitter,int k) {
    return jitter-sampleUnit*float2(sampleX[k],sampleY[k]);
}

// For fine edges, keep the variance of the reconstruction footprint
// constant across all jitter phases. These are quadratic B-spline weights
// about the nearest lattice node. Their sum is one, first moment t and
// central second moment 1/4. No ringing or sharpening across an eyelid.
float3 fineEdge(int2 pixel,int2 end,float2 jitter) {
    float3 sum=0;
    [ForceUnroll] for (int k=0;k<4;++k) {
        float2 shift=offsetAt(jitter,k);
        float2 base=floor(shift+.5);
        float2 t=shift-base;
        float2 w[3]={.5*(.5-t)*(.5-t),.75-t*t,.5*(.5+t)*(.5+t)};
        int2 corner=pixel+int2(base)-1;
        [ForceUnroll] for (int y=0;y<3;++y) {
            [ForceUnroll] for (int x=0;x<3;++x) {
                float3 c=colourAt(clamp(corner+int2(x,y),0,end),k).rgb;
                sum+=c*w[y].y*w[x].x;
            }
        }
    }
    return sum*.25;
}

float3 reconstruct(int2 pixel,int2 end,float2 jitter,out float3 lo,out float3 hi) {
    float fine=0;
    float3 sum=0;
    lo=exposedLimit; hi=0;
    [ForceUnroll] for (int k=0;k<4;++k) {
        float2 shift=offsetAt(jitter,k);
        float2 t=frac(shift);
        // A convex blend of linear and Hermite weights preserves a constant
        // field and keeps high contrast edges free of ringing.
        t=lerp(t,t*t*(3-2*t),phaseCubic);
        int2 corner=pixel+int2(floor(shift));
        int2 a=clamp(corner,0,end), b=clamp(corner+1,0,end);
        float4 row0=lerp(colourAt(a,k),colourAt(int2(b.x,a.y),k),t.x);
        float4 row1=lerp(colourAt(int2(a.x,b.y),k),colourAt(b,k),t.x);
        float4 tap=lerp(row0,row1,t.y);
        fine+=tap.a;
        float3 estimate=tap.rgb;
        lo=min(lo,estimate); hi=max(hi,estimate);
        sum+=estimate;
    }
    // Retain the tighter original estimates as limits on temporal history.
    [branch] if (fine>0) return fineEdge(pixel,end,jitter);
    return sum*.25;
}

#else
float4 colourAt(int2 p,int k) {
    float4 c = sceneColor.Load(int3(p,0));
    bool fine = c.a==.5;
    return float4(compact(sceneUnits(c.rgb)+(fine?0:1-c.a)*frame.clear.rgb),float(fine));
}

float3 gatherSamples(int2 p) { return colourAt(p,0).rgb; }

float3 reconstruct(int2 pixel,int2 end,float2 jitter,out float3 lo,out float3 hi) {
    // Nine taps on the single-sample lattice. Constant second moment
    // stabilises subpixel hair, teeth and railing wires. Derive the
    // support for history from this same footprint, no extra fetches.
    float2 w[3] = {.5*(.5-jitter)*(.5-jitter),.75-jitter*jitter,.5*(.5+jitter)*(.5+jitter)};
    float3 sum=0;
    lo=exposedLimit; hi=0;
    [ForceUnroll] for (int y=0;y<3;++y) {
        [ForceUnroll] for (int x=0;x<3;++x) {
            float3 tap=gatherSamples(clamp(pixel+int2(x,y)-1,0,end));
            sum+=tap*w[y].y*w[x].x;
            lo=min(lo,tap); hi=max(hi,tap);
        }
    }
    return sum;
}
#endif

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
        // Recover the detail lost to the current and previous pixel
        // footprints. Only the difference changes. Clamp before feedback.
        sum+=(tap.rgb-centre)*(weights[k]*w*axialGain);
    }
    return sum;
}

// Calibrated with the same display transform as the Cycles quay study.
// Keep display colours out of the compressed radiance history.
float3 quayLinear(float3 radiance) {
    float3 c = whiteBalance(max(0,radiance),quayTemperature)*exp2(quayStops);
    float3 x = max(0,float3(dot(c,inputRed),dot(c,inputGreen),dot(c,inputBlue)));
    float3 t = sqrt(x), p = x*t;
    float3 u = saturate(p*(curveTop.x+t*curveTop.y)/
                        (1+t*curveBase.x+p*(curveBase.y+t*curveBase.z)));
    float3 film = float3(dot(u,outputRed),dot(u,outputGreen),dot(u,outputBlue));
    float3 print = lerp(lerp(u,film,printChroma),c/(1+c),neutralShare);
    float peak = max(c.r,max(c.g,c.b));
    // Preserve the late sun's colour and the detail in the bright sky.
    float shoulder = smoothstep(shoulderRange.x,shoulderRange.y,peak);
    return lerp(print,filmicShoulder(c),shoulder);
}

// The camera finish operates on exposed colour only. No display effect
// enters the temporal history. Use the front sample's motion and reject
// foreground taps on the other side of a depth discontinuity.
float3 shutterColour(float3 centre, float4 mv, int2 pixel, int2 last) {
    float2 line = mv.xy*frame.screen.xy*(frame.optics.z*.5);
    float reach = length(line);
    if (reach<.5 || mv.z<=0 || mv.w<=0) return centre;
    line *= min(1.,frame.optics.w/reach);
    float3 result = centre;
    float total = 1;
    // Four symmetric midpoints along the exposure plus the sharp sample.
    [ForceUnroll] for (int k=0;k<4;++k) {
        int2 at = clamp(pixel+int2(round(line*((k+.5)*.5-1.))),0,last);
        float z = vectorAt(at,k).w;
        float w = 1-smoothstep(0,max(absoluteDepth,relativeDepth*mv.w),abs(z-mv.w));
        result += colourAt(at,k).rgb*w;
        total += w;
    }
    return result/total;
}

float3 finishOptics(float3 colour,float4 mv,int2 pixel) {
    int2 last = int2(frame.screen.xy)-1;
    float3 current = colour;
    [branch] if(frame.optics.z>0) current = shutterColour(colour,mv,pixel,last);
    // The Paris resolve uses the lens spread for lateral colour. The centre
    // stays registered and the separation grows toward the edge of the glass.
    [branch] if(frame.optics.y>0) {
        float2 radial = (float2(pixel)+.5)*frame.screen.zw*2-1;
        float r = length(radial);
        int2 offset = int2(round(radial/max(r,1e-6)));
        float3 outside = gatherSamples(clamp(pixel+offset,0,last));
        float3 inside = gatherSamples(clamp(pixel-offset,0,last));
        current.rb = lerp(current.rb,float2(outside.r,inside.b),saturate(r*r*frame.optics.y));
    }
    return current;
}

float3 displayGuard(float3 base,float3 optics,float edge) {
    // Bound each linear component. Any positive unit-sum luminance
    // weighting satisfies the same bound. Never add a coloured hit flash.
    float3 delta = clamp(optics-base,-effectLimit,effectLimit);
    float3 value = base+delta;
    return saturate(value*(1-effectLimit*edge));
}

Resolved psResolve(float4 position:SV_Position) {
    [branch] if (frame.temporal.z<0) return standardResolve(position);
    int2 pixel = int2(position.xy);
    float3 c;
    float4 mv = vectorAt(pixel,0);
    [branch] if (frame.finishBloom.w>0) {
        c = gatherSamples(pixel);
        // Locked camera and pose. Mixed edges are valid even without depth.
        if (frame.temporal.x>0) {
            float3 old = previous.Load(int3(pixel,0)).rgb;
            c = lerp(old,c,1/max(1,frame.temporal.y));
        }
    } else {
        // Position the current footprint on the unjittered display lattice.
        float2 jitter = frame.jitter.xy*frame.screen.xy;
        int2 end = int2(frame.screen.xy)-1;
        float3 lo,hi;
        c = reconstruct(pixel,end,jitter,lo,hi);
        // At a mixed edge use the visible foreground for reprojection. Limit
        // history to this frame's support and reject disoccluded surfaces.
#ifdef FOUR_SAMPLES
        [ForceUnroll] for (int k=1;k<4;++k) {
            float4 n = motion.Load(pixel,k);
            if (n.w>0 && (n.w<mv.w || mv.w==0)) mv=n;
        }
#endif
        float2 uv = position.xy*frame.screen.zw+mv.xy;
        if (frame.temporal.x>0 && mv.z>0 && all(uv>=0) && all(uv<1)) {
            float4 sample = previous.SampleLevel(linearClamp,uv,0);
            float tolerance = max(absoluteDepth,relativeDepth*mv.z);
            float2 velocity = mv.xy*frame.screen.xy;
            float weight = historyScale*frame.temporal.x/(1+velocityWeight*dot(velocity,velocity));
            float3 value = sample.rgb;
            [branch] if (abs(sample.w-mv.z)<tolerance) {
                value = sharper(uv,value,mv.z,tolerance);
            } else {
                // A mixed depth can hide a still-valid sample from the same
                // surface. Reconstruct those taps only, weighted by support.
                float2 loc = uv*frame.screen.xy-.5;
                float2 f = frac(loc);
                float4 valid = 0;
                [ForceUnroll] for(int i=0;i<4;++i) {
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
    float3 exposed = expandColour(c)*frame.ambientExposure.w;
    float3 rgb;
    [branch] if (frame.reserved[0].w>0) {
        float3 base = quayLinear(exposed);
        float3 optics = base;
        [branch] if (frame.optics.y>0 || frame.optics.z>0) {
            float3 filtered = finishOptics(c,mv,pixel);
            optics = quayLinear(expandColour(filtered)*frame.ambientExposure.w);
        }
        float2 uv = position.xy*frame.screen.zw*2-1;
        float edge = saturate(dot(uv,uv))*frame.finishBloom.x;
        rgb = linearToSrgb(displayGuard(base,optics,edge));
    } else rgb = toFinishedDisplay(exposed,frame.finishTone);
    outValue.display = float4(rgb,1);
    return outValue;
}
