// Coordinate contract with src/render/gi/grids.cpp. The camera stays close
// to the origin, so restore the longitudinal offset before any atlas query.
#include "field.slang"
#include "engine/device/shaders/environment.slang"
[[vk::binding(6,0)]] Texture2D<float4> fieldAtlas : register(t1,space1);
static const float fieldSide = float(field_atlasSize-2);

float3 daylightSky(float3 d) {
    float2 uv = float2(field_phase + atan2(d.x,-d.z)/(2*PI), 2*acos(saturate(d.y))/PI);
    uint w,h;
    albedo.GetDimensions(w,h);
    uv.y = clamp(uv.y,.5/h,1-.5/h);
    return albedo.SampleLevel(wrap,uv,0).rgb*field_skyRange;
}

float3 fieldSample(uint tile, float2 pixel) {
    float2 loc = float2(tile%4,tile/4) + (pixel+1.5)/field_atlasSize;
    return fieldAtlas.SampleLevel(wrap,loc*float2(.25,1./3),0).rgb;
}

float3 irradiance(float3 p,float3 n) {
    float3 r = (float3(p.xy,-p.z)-field_start)/field_stepMetres;
    r = clamp(r,0,float3(field_nx,field_ny,field_nz)-1);
    float2 base = float2(r.z,r.x+floor(r.y)*field_nx);
    float stepY = r.y>=field_ny-1 ? 0 : field_nx;
    float poly[9] = {1,n.x,n.y,n.z,n.x*n.y,n.y*n.z,n.z*n.x,
                     n.x*n.x-n.y*n.y,3*n.z*n.z-1};
    float3 sum = 0;
    [unroll] for (int j=0;j<9;++j) {
        float2 address = base + float2((j%3)*field_nz,(j/3)*field_nx*field_ny);
        float3 a = fieldSample(10,address);
        float3 b = fieldSample(10,address+float2(0,stepY));
        sum += poly[j]*(lerp(a,b,frac(r.y))-(j==0?0:field_coefficientBias));
    }
    return max(0,sum)/PI;
}

float3 localRadiance(float3 r,float rough,bool river) {
    float inner = float(field_reflectionSize-2);
    float2 uv = clamp(envOctahedron(r)*inner-.5,0,inner-1);
    float level = saturate(rough)*9;
    uint a = min(uint(level),8u), b = a+1;
    uint tile = river ? 9u : 8u;
    float3 low = fieldSample(tile,uv+inner*float2(a%4,a/4));
    float3 high = fieldSample(tile,uv+inner*float2(b%4,b/4));
    return lerp(low,high,level-a);
}

// The BRDF table uses endpoint samples on both axes. Keep it at its
// native resolution so the remaining rows can carry ground visibility.
float3 fieldIntegral(float nv, float rough) {
    return fieldSample(11,float2(sqrt(nv),rough)*float(field_reflectionSize-3));
}

// A sphere's fraction of projected sky on a horizontal receiver is
// sin²(angular radius) times the cosine to its centre. For a horizontal
// capsule, use the nearest point of the centre line. Shorten the range
// to the same radius of influence as the static pavement solve.
float movingAccess(float3 receiver, uint mask) {
    float access = 1;
    while (mask!=0u) {
        uint id = uint(firstbitlow(mask));
        mask &= mask-1u;
        Transform volume = instances[id].world;
        float radius = volume.y.y;
        float3 delta = volume.w.xyz-receiver;
        float extent = volume.x.x-radius;
        delta.x -= clamp(delta.x,-extent,extent);
        float d = max(radius,length(delta));
        float fraction = saturate(delta.y/d)*squareOf(radius/d);
        float fade = 1-smoothstep(radius,radius+field_stepMetres,d);
        access *= 1-fraction*fade;
    }
    return access;
}

// Shadow strips are sheared along the sun. The finest level occupies
// spare squares in the two reflection tiles and beside the BRDF table.
// One row overlaps at each transition, including channel boundaries.
static const float roadSide = float(field_reflectionSize-2);
static const float roadSteps = 21*(roadSide-1);
float roadNode(float2 at) {
    float x = clamp(at.x*roadSide-.5,0,roadSide-1);
    float z = at.y/(roadSide-1);
    uint strip = min(20u,uint(z)), block = strip/3;
    uint tile = block<4 ? 8+block/2 : 11;
    float2 base = float2(block<4 ? block%2 : block-3,block<4 ? 3 : 0)*roadSide;
    float3 packed = fieldSample(tile,base+float2(x,(z-float(strip))*(roadSide-1)));
    return float3(packed.x*2-1,packed.y*2,packed.z)[strip%3];
}

float roadMip(float2 at,float across,float along,float2 origin) {
    float n = roadSide/across;
    float stride = ceil(roadSteps/(3*along));
    float2 uv = float2(at.y/along,clamp(at.x*n-.5,0,n-1));
    uint strip = min(2u,uint(uv.x/stride));
    uv.x -= float(strip)*stride;
    return fieldSample(10,origin+uv)[strip];
}

float settsSun(float3 p,float2 dx,float2 dy) {
    float shear = frame.direction.z/frame.direction.x;
    float width = field_stepMetres*(field_nz-1);
    float scale = roadSteps/(width+field_settsWidth*abs(shear));
    float2 axis = float2(shear,-1);
    float z = (dot(axis,p.xz)-field_start.z-.5*width)*scale+.5*roadSteps;
    float2 at = float2(p.x/field_settsWidth+.5,clamp(z,0,roadSteps));
    float size = length(float2(dot(axis,dx),dot(axis,dy)))*scale;
    float2 start = float2(0,3*field_nx*field_ny);
    float2 next = start+float2(0,roadSide/3);
    float2 last = next+float2(ceil(roadSteps/27)+1,0);
    [branch] if (size<=1) return roadNode(at);
    [branch] if (size<=3) return lerp(roadNode(at),roadMip(at,3,3,start),(size-1)/2);
    float mid = roadMip(at,9,9,next);
    [branch] if (size<=9) return lerp(roadMip(at,3,3,start),mid,(size-3)/6);
    return lerp(mid,roadMip(at,9,27,last),saturate((size-9)/18));
}

float groundAccess(float3 p) {
    float along = -p.z-field_start.z;
    float length = field_stepMetres*(field_nz-1);
    float across = p.x-field_pavementX;
    float edge = min(min(across,field_pavementWidth-across),min(along,length-along));
    [branch] if (edge<=0) return 1;
    float columns = .5*fieldSide;
    float rows = float(field_reflectionSize-2);
    float z = along/length*6;
    uint strip = min(5u,uint(z));
    float x = clamp(across/field_pavementWidth*columns-.5,0,columns-1);
    float y = rows + (z-float(strip))*(fieldSide-rows-1);
    float3 packed = fieldSample(11,float2(x+(strip/3)*columns,y));
    float3 access = float3(packed.x*2-1,packed.y*2,packed.z);
    return lerp(1,access[strip%3],saturate(edge/field_stepMetres));
}

float3 streetReflection(Surface s,float3 v,bool river) {
    float nv = saturate(dot(s.n,v));
    float3 lookup = fieldIntegral(nv,s.rough);
    float3 f = lerp(.04,s.base.rgb,s.metal);
    float3 sky = localRadiance(reflect(-v,s.n),s.rough,river);
    return sky*(f*(lookup.x-lookup.y)+lookup.y)*s.ao;
}

// The Paris projection is fetched only with Load. The lower rows
// share their exact significands with the Salt Road solar map. A
// normal half expanded to float has 13 new zero bits in its tail.
uint3 solarWords(float3 v) {
    return (asuint(v)>>13u)-((127u-15u+1u)<<10u);
}

float3 parisDepth(float3 v) {
    uint3 word=solarWords(v)%erg_digits+erg_origin;
    return asfloat((word+((127u-15u)<<10u))<<13u);
}

uint solarDigit(int2 pixel) {
    uint3 digits=solarWords(fieldAtlas.Load(int3(pixel,0)).rgb)/erg_digits;
    return digits.r+4*digits.g+16*digits.b;
}

static const uint halfBlock=2u*(field_atlasSize-2u);
static const uint depthRows=(halfBlock-erg_row0)/erg_folds;
static const uint depthCols=halfBlock*erg_folds;
static const float solarStep=(erg_hiY-erg_loY)/4095;

float solarHeight(int2 cell) {
    uint2 ij=uint2(clamp(cell,int2(0),int2(depthRows-1,depthCols-1)));
    uint2 p=uint2(2u*(ij.y%halfBlock),erg_row0+ij.x+(ij.y/halfBlock)*depthRows);
    int2 at=int2(p+2u*(p/(field_atlasSize-2u))+1u);
    uint packed=solarDigit(at)+64*solarDigit(at+int2(1,0));
    return erg_loY+solarStep*float(packed);
}

float solarAccess(float3 p,float3 n) {
    // Shear along the sun to y=0. The high-resolution strip follows
    // the route and the coarser outer columns cover both shores.
    float3 axis=erg_sun/erg_sun.y;
    float2 uv=float2(p.x,-p.z)-p.y*float2(axis.x,-axis.z);
    float u=abs(uv.x)/erg_innerPitch;
    float edge=erg_plate;
    float x=min(u,edge)+max(0,u-edge)*erg_innerPitch/erg_outerPitch;
    float2 at=float2(float(depthRows/2)+sign(uv.x)*x,(uv.y-erg_startZ)/erg_innerPitch-.5);
    float2 pad=min(at,float2(depthRows-1,depthCols-1)-at);
    float border=min(pad.x,pad.y);
    [branch] if (border<=0) return 1;
    float2 pitch=float2(u>edge ? erg_outerPitch : erg_innerPitch,erg_innerPitch);
    float nl=dot(n,axis);
    float2 gradient=float2(-n.x,n.z)*pitch*sign(nl)/max(abs(nl),erg_innerPitch);
    float bias=max(solarStep,length(pitch)*.5);
    gradient=clamp(gradient,-pitch*2,pitch*2);
    float total=0,weight=0;
    int2 centre=int2(floor(at+.5));
    [unroll] for (int j=-1;j<=1;j++) {
        [unroll] for (int i=-1;i<=1;i++) {
            int2 cell=centre+int2(i,j);
            float2 delta=float2(cell)-at;
            float2 w=max(0,1.5-abs(delta));
            float h=p.y+dot(delta,gradient);
            float blockers=solarHeight(cell)-h;
            total+=w.x*w.y*smoothstep(solarStep,bias+solarStep,blockers);
            weight+=w.x*w.y;
        }
    }
    return 1-(total/weight)*smoothstep(0,float(depthRows/2-erg_plate),border);
}

// Each load supplies three consecutive depths. Correct each receiver to
// its tangent plane before filtering to avoid stripes at grazing incidence.
float mapSun(float3 p, float3 n, float3 sun, bool passage, bool sahara, bool inland, bool seven) {
    float3 axis = sun/sun.x;
    float2 uv = (float2(-p.z,p.y)+p.x*float2(axis.z,-axis.y)-
                 float2(field_u0,field_v0))/float2(field_du,field_dv);
    float border = min(min(uv.x,1-uv.x),min(uv.y,1-uv.y));
    [branch] if (border<=0 || p.x<field_minimumX) return 1;
    float2 size = float2(12,2)*fieldSide;
    float2 cell = float2(field_du,field_dv)/size;
    float2 at = uv*size-.5;
    float2 gradient = float2(n.z,-n.y)*cell/max(abs(dot(n,axis)),cell.y)*sign(dot(n,axis));
    gradient = clamp(gradient,-cell.x*3,cell.x*3);
    float x = p.x-field_minimumX;
    float bias = max(cell.y,x/1024);
    float total = 0, count = 0;
    float2 first = float2(floor((at.x-1)/3)*3,floor(at.y)-1);
    [unroll] for (int j=0;j<4;j++) {
        [unroll] for (int i=0;i<2;i++) {
            float2 q = first+float2(3*i,j);
            float2 index = clamp(q/float2(3,1),0,size/float2(3,1)-1);
            // Replicas are validated word for word before the upload.
            if (passage && index.y<flood_nx*flood_ny &&
                (index.x<flood_first+4*flood_nz ||
                 (index.x>=flood_second && index.x<flood_second+4*flood_nz) ||
                 (index.x>=flood_last && index.x<flood_last+flood_nz) ||
                 (index.x>=flood_gloss && index.x<flood_gloss+4*(flood_side-2))))
                index.x=flood_reference;
            if (sahara && index.y<2*erg_nx*erg_ny &&
                ((index.x>=erg_first && index.x<erg_first+2*erg_nz) ||
                 (index.x>=erg_second && index.x<erg_second+erg_nz)))
                index.x=flood_reference;
            if(seven && index.y<4*wn_face && index.x>=wn_gloss && index.x<wn_gloss+wn_face)
                index.x=flood_reference;
            if(inland && index.y>=ember_stack && index.y<ember_row &&
               index.x>=ember_depthColumn && index.x<ember_depthColumn+ember_half)
                index.x=flood_reference;
            int2 loc = int2(index+2*floor(index/fieldSide)+1);
            float3 mask = fieldAtlas.Load(int3(loc,0)).rgb;
            // Values below the verified minimum in these rows are
            // the inland field. Recover the original depth triple.
            [branch] if(inland && index.y>=ember_row && index.y<erg_row0 && mask.r<ember_threshold)
                mask=fieldAtlas.Load(int3(flood_reference+1,loc.y,0)).rgb;
            if (sahara && index.y>=float(erg_row0)) mask=parisDepth(mask);
            float3 dx = q.x-at.x+float3(0,1,2);
            float dy = q.y-at.y;
            float3 w = saturate(1-dx*dx/9-dy*dy/4);
            float3 limit = x+bias+dx*gradient.x+dy*gradient.y;
            total += dot(w,saturate(1+(limit-mask)/bias));
            count += dot(w,float3(1));
        }
    }
    return lerp(1,total/count,saturate(border*fieldSide));
}

float3 bounceLight(float3 n, float3 position, float diameter, float power, float3 tint) {
    float radius = .5*diameter;
    float d2 = dot(position,position)+radius*radius;
    float area = smoothCosine(dot(n,unit(position)),radius*rsqrt(d2));
    return tint*(area*power*panelScale/(PI*PI*d2));
}

// The installer checks two all-zero pixels all around every rectangle.
bool beachPatch(float2 pixel,float2 at,float2 size) {
    return all(pixel>at-1) && all(pixel<at+size);
}

// The low sun is partly visible between the far roofs. This projection
// covers the river surface, outside the bounds of the street shadow map.
float3 riverSun(float3 p,bool four) {
    float side = 2*float(field_reflectionSize-2);
    float2 uv = (float2(p.x,-p.z)-float2(field_bank,field_start.z)) /
                float2(field_riverWidth,field_crossing-field_start.z);
    float2 pixel=side+clamp(uv*side-.5,0,side-1);
    // Tokyo reuses the all-zero quadrant. Guard the full bilinear tap.
    if(four && all(pixel>=float2(city_left,city_top)-1)) return 0;
    float rows=tide_nx*tide_ny;
    if(beachPatch(pixel,float2(tide_Ax,tide_Ay),float2(tide_nz,4*rows)) ||
       beachPatch(pixel,float2(tide_Bx,tide_By),float2(tide_nz,2*rows)) ||
       beachPatch(pixel,float2(tide_Cx,tide_Cy),float2(tide_nz,2*rows)) ||
       beachPatch(pixel,float2(tide_Dx,tide_Dy),float2(rows,tide_nz)) ||
       beachPatch(pixel,float2(tide_glossx,tide_glossy),float2(2*(flood_side-2)))) return 0;
    return fieldSample(9,pixel);
}

// Two cumulative samples integrate one column of the bridge over the
// vertical reflection footprint. The unused interval sees the far probe.
float4 archIntegral(float x,float y) {
    float rows = float(field_reflectionSize-2);
    float2 uv = 2*rows+float2(x,y);
    return float4(fieldSample(8,uv),fieldSample(8,uv+float2(0,rows)).x);
}

float3 inArches(float3 p, float3 r, float t, float rough, float3 sky) {
    float across = (p.x+t*r.x-field_bank)/field_riverWidth;
    float rows = float(field_reflectionSize-2);
    float x = clamp(across*2*rows-.5,0,2*rows-1);
    float scale = 2*(rows-1)/field_bridgeDeck;
    float h = max(0.,p.y+t*r.y-field_waterY)*scale;
    float blur = max(.5,2*rough*rough*t*scale);
    float a = max(h-blur,0.), b = min(h+blur,rows-1);
    if (b<=a) return sky;
    float4 light = (archIntegral(x,b)-archIntegral(x,a))/max(b-a,1.);
    float fade = saturate((rows-1-a)/(2*blur));
    float3 colour = max(0.,light.rgb) + sky*(1-saturate(light.w));
    return lerp(sky,colour,fade);
}

float3 riverRadiance(float3 p, float3 r, float rough) {
    // The near face of the bridge and the opposite bank bound this reach.
    // Project the reflected direction into the capture's frame of reference.
    float2 delta = float2(field_bank+field_riverWidth-p.x,field_crossing+p.z);
    float2 direction = float2(r.x,-r.z);
    float2 t = delta/max(direction,float2(1e-6));
    float distance = min(t.x,t.y);
    float3 lookup = p + max(0.,distance)*r - float3(field_water.xy,-field_water.z);
    float3 d = distance>0 && any(direction>0) ? unit(lookup) : r;
    float3 sky = localRadiance(d,rough,true);
    [branch] if (t.y>0 && t.y<t.x && direction.y>0) return inArches(p,r,t.y,rough,sky);
    return sky;
}

// Fade each normal into an isotropic distribution of subpixel slopes.
// Bruneton, Neyret & Holzschuch, Real-time realistic ocean lighting, Eq. 4.
float3 waves(float2 p,float time,float2 dx,float2 dy,out float rough) {
    float2 slope = 0;
    float variance = 0;
    [ForceUnroll] for (int j=-wakeBands; j<rippleBands; ++j) {
        float f = 2*PI*rippleScale*exp2(float(j));
        float amplitude = rippleSlope*pow(rippleFalloff,max(float(j),0.));
        [ForceUnroll] for (int band=0; band<2; ++band) {
            float angle = (2*j+band)*goldenAngle+PI*0.5;
            float2 k = float2(cos(angle),sin(angle))*rippleAxes.yx*f;
            float footprint = length(float2(dot(k,dx),dot(k,dy)));
            float lost = smoothstep(.5*PI,PI,footprint);
            float phase = dot(p,k)-time*sqrt(gravity*length(k));
            float a = amplitude*rsqrt(2.);
            slope += normalize(k)*cos(phase+angle)*a*(1-lost);
            float x = a*a*lost*lost;
            variance += x/(1+sqrt(1-x));
        }
    }
    // Split between axes. The GGX slope parameter is roughness squared.
    rough = sqrt(sqrt(squareOf(squareOf(waterRough))+.5*variance));
    return unit(float3(-slope.x,1,-slope.y));
}
