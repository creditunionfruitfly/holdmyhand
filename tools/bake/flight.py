"""Original three-layer descent atlas. Run through pnpm bake --stage 9."""
from pathlib import Path
import json
import math
import struct
import sys
import zlib

import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates, zoom

base = Path("data")
settings = json.loads((base / "atmosphere.json").read_text())
side = settings["volume"]["side"]
art = settings["maps"]
rng = np.random.default_rng(json.loads((base / "run.json").read_text())["seed"])
t = (np.arange(side, dtype=np.float32) + .5) / side
u, v = np.meshgrid(t, t)
tau = math.tau


def mix(a, b, weight):
    a, b = np.asarray(a, np.float32), np.asarray(b, np.float32)
    return a + weight[..., None] * (b-a)


def ramp(x, low, high):
    t = np.clip((x-low)/(high-low), 0, 1)
    return t*t*(3-2*t)


def edge(t):
    return t-np.floor(t+.5)


def noise(kind):
    start, layers, persistence = art["octaves"][kind]
    field = np.zeros_like(u)
    for i in range(layers):
        n = start << i
        wave = rng.random((n, n), dtype=np.float32)
        field += persistence**i * zoom(wave, side/n, mode="grid-wrap", grid_mode=True)
    field -= field.min()
    return field / field.max()


def sample(field, x, y):
    return map_coordinates(field, (y*side-.5, x*side-.5), order=1, mode="grid-wrap")


def shade(rgb, factor):
    return rgb * factor[..., None]


def straight(rgb, water):
    return np.concatenate((np.clip(rgb, 0, 1), water[..., None].astype(np.float32)), axis=2)


def earth(bank):
    a = art["atlas"]
    bend = noise("curl")-.5
    cut = noise("curl")-.5
    x = u+a["curl"]*bend
    y = v+a["curl"]*cut
    sea = sample(noise("coast"), x, y)
    hills = abs(sample(noise("ridges"), u+a["curl"]*cut, v+a["curl"]*bend)*2-1)
    ridge = ramp(hills, *a["snow"])
    coast = sea-a["coast"]
    water = ramp(-coast, -1/side, 1/side)
    shoal = mix(a["reef"], a["ocean"], ramp(-coast, 0, a["shelf"]))
    shoal = shade(shoal, art["contrast"]+hills)
    terrain = mix(a["green"], a["clay"], ramp(noise("front"), *a["front"]))
    terrain = mix(terrain, a["rock"], hills)
    terrain = mix(terrain, art["sun"], ridge)
    relief = hills+sea
    dy, dx = np.gradient(relief)
    reflection = (1+dx-dy)/np.sqrt(1+dx*dx+dy*dy)
    colour = mix(shade(terrain, reflection**a["jet"]), shoal, water)
    x = u+a["swirl"]*cut
    y = v+a["swirl"]*bend
    for cx, cy, size, rotation in a["storms"]:
        rx, ry = edge(x-cx), edge(y-cy)
        turn = rotation * np.exp(-(rx*rx+ry*ry)/(size*size))
        c, s = np.cos(turn)-1, np.sin(turn)
        x = x+rx*c-ry*s
        y = y+ry*c+rx*s
    field = noise("front")
    squall = noise("squall")
    band = sample(field, x, y)
    light = np.asarray(art["sun"], np.float32)
    blue = np.asarray(art["sky"], np.float32)
    for i, measure in enumerate(("front", "backing")):
        pace = a["strata"][i]
        shear = a["shear"]/(i+1)
        j, k = ((x-u)*shear+u)*pace+.5*i, ((y-v)*shear+v)*pace
        thin = sample(squall, j, k)
        weight = ramp((band*2+thin)/3, *a[measure])
        fine = sample(squall, x*pace, y*pace)
        high = ramp(fine*thin+band, a["rain"], 1)*a["high"]
        red, green, _, cover = [sample(p, j, k) for p in bank.transpose(2, 0, 1)]
        cloud = shade(light, red)+shade(blue, green**2)+shade(np.asarray(art["shadow"], np.float32), cover)
        plume = weight*cover
        shade_mask = np.roll(plume, a["shadow"], axis=(0, 1))
        colour = shade(colour, 1-shade_mask*art["contrast"])
        colour = shade(colour, 1-weight*cover)+shade(cloud, a["light"][i]*weight)
        colour = mix(colour, light, high)
        water *= (1-high)*(1-plume)
    return straight(mix(colour, a["fog"], np.full_like(u, a["fogMix"])), water)


def quartiers(a):
    """Nearest of nine local districts. Retain both distances for the belt road."""
    n = a["districts"]
    i, j = np.floor(u*n).astype(np.int32), np.floor(v*n).astype(np.int32)
    sites = rng.random((n, n, 3), dtype=np.float32)
    near = np.full_like(u, np.inf)
    far = near.copy()
    x, y, r = np.empty_like(u), np.empty_like(v), np.empty_like(v)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            xx, yy = i+dx, j+dy
            px, py, spin = sites[yy % n, xx % n].transpose(2, 0, 1)
            tx = u*n-xx.astype(np.float32)-px
            ty = v*n-yy.astype(np.float32)-py
            d = tx*tx+ty*ty
            take = d < near
            far = np.minimum(far, np.maximum(d, near))
            near = np.minimum(d, near)
            x[take], y[take], r[take] = tx[take], ty[take], spin[take]
    c, s = np.cos(tau*r), np.sin(tau*r)
    pace = a["block"]/n
    primary = (c*x+s*y)*pace*(1+(s-c)*a["pitchVariation"])
    secondary = (c*y-s*x)*pace*(1+r*a["pitchVariation"])
    return primary+s*secondary*a["bend"], secondary, (np.sqrt(far)-np.sqrt(near))*side/n, r


def city():
    a = art["quays"]
    x, y, belt, district = quartiers(a)
    plazas = noise("alleys")
    x += a["bend"]*(plazas-.5)
    y += a["bend"]*(noise("alleys")-.5)
    dx, dy = abs(edge(x)), abs(edge(y))
    rim = np.maximum(dx, dy)
    division = rng.random((side, side), dtype=np.float32)
    homes = division[(np.floor(x+.5)+district*side).astype(np.int32) % side,
                     (np.floor(y+.5)-district*side).astype(np.int32) % side]
    border = .5-a["width"]*(.5+homes/4)
    road = (rim >= border) | (belt <= a["boulevard"])
    for cx, cy, count, size in a["hubs"]:
        rx, ry = edge(u-cx), edge(v-cy)
        radius = np.hypot(rx, ry)
        spoke = np.sin(count*np.arctan2(rx, ry))
        avenue = (abs(spoke)*radius*side < a["boulevard"]*count/2) | (radius*side < a["arch"])
        ring = abs(edge(radius*a["arcs"]/size))*size*side/a["arcs"] < a["boulevard"]/2
        road |= (radius < size*2) & (avenue | (ring & (radius < size)))
    # Adjacent pitched roofs enclosing open courtyards.
    depth = a["roof"]*border*(.5+homes)
    # Tenements on a common alignment still have separate wings,
    # chimney stacks, rear courts and rows of light wells.
    cell = np.where(dx > dy, y, x)
    slots = (cell*a["pitch"]+homes)
    lots = division[(np.floor(slots)+district*side).astype(np.int32) % side,
                    (homes*side).astype(np.int32)]
    depth = depth*(.5+lots)
    interior = (rim < border-depth)
    wing = (lots < a["wing"]) & (np.minimum(dx, dy) < depth)
    buildings = (~interior | wing) & ~road
    buildings &= (lots > a["chimneys"]) | (rim > border-depth/2)
    eave = slots
    vents = abs(edge(eave)) < a["chimneys"]
    cap = np.maximum(1-2*abs((rim-border)/depth+.5), 0)
    pitched = np.where(dx > dy, edge(x), -edge(y))*(rim > border-depth/2)
    pitched = (pitched+lots-.5)
    tint = noise("woods")
    roof = mix(a["slate"], a["pale"], np.clip(tint+pitched+homes-a["zinc"], 0, 1))
    roof = shade(roof, art["contrast"]+division/2)
    roof = shade(roof, (1+cap/2)*np.where(vents, a["open"], 1).astype(np.float32))
    stone = shade(np.asarray(a["road"], np.float32), a["open"]+tint/2)
    stone[~road] *= (1+homes[~road, None])
    colour = mix(stone, roof, buildings)
    flowers = noise("woods")
    gallery = (np.abs(edge(x*a["pitch"])) < a["alley"]) & (rim < border)
    colour[gallery & ~buildings] = a["pale"]
    forest = plazas > 1-a["islets"]
    trees = ((flowers > a["coppice"]) & ~buildings & ~road) | (forest & (tint > a["width"]))
    trees |= (rim > border-a["alley"]) & (plazas > a["wing"]) & (tint > a["open"])
    buildings &= ~trees
    for cx, cy, w, h, angle in a["parks"]:
        rx, ry = edge(u-cx), edge(v-cy)
        c, s = math.cos(angle), math.sin(angle)
        left = (c*rx-s*ry)/w
        along = (s*rx+c*ry)/h
        d = np.maximum(abs(left), abs(along))
        trail = np.minimum(abs(edge(left*a["arcs"])), abs(edge(along*a["arcs"])))
        garden = d < 1
        trees[garden] = ((trail > a["width"]) & (d > a["podium"]))[garden]
        buildings &= ~garden
        colour[garden] = mix(a["pale"], a["leaf"], ramp(trail[garden], 0, a["width"]))
    river = u-.5
    for i, bend in enumerate(a["sinuosity"], 1):
        river = river-bend*np.sin(tau*v*i)
    bank = (abs(river)-a["water"])*side
    walk, wall, row, road = a["terrace"]
    buildings &= bank > road
    trees[bank <= road] = False
    colour[(bank <= road) & (bank > row)] = a["road"]
    colour[bank <= row] = a["pale"]
    colour[(bank > walk) & (bank <= wall)] = a["road"]
    trees |= (bank > wall) & (bank < row) & (abs(edge(v*side/a["pitch"])) < a["open"])
    trees |= (bank > road) & (bank < a["rows"]+row) & (flowers > a["coppice"])
    water = bank < 0
    colour[water] = shade(np.asarray(a["river"],np.float32), (art["contrast"]+flowers[water]/2))
    edgeway = abs(edge(v*a["piers"]))*side/a["piers"]
    arch = (bank < road) & (edgeway < a["bridge"]/2)
    colour[arch] = mix(a["road"], a["pale"], (edgeway[arch] > a["bridge"]/2-1))
    abutment = (edgeway < a["bridge"]) & (np.abs(bank) < a["bridge"])
    colour[abutment] = a["pale"]
    arch |= abutment
    water &= ~arch
    trees &= ~arch
    buildings &= ~trees
    leaf = mix(a["leaf"], a["pale"], (flowers*tint)**2)
    leaf = shade(leaf, (tint+division))
    colour[trees] = leaf[trees]
    # Cumulative roof, canopy and bridge shadows, softened by one texel at distance.
    shadow = np.zeros_like(v, dtype=bool)
    for k in range(1, a["shadow"]+1):
        occ = buildings if k > a["pitch"] else buildings | trees | arch
        shadow |= np.roll(occ, (round(k*a["offset"][0]/a["offset"][1]), -k), axis=(0, 1))
    dark = gaussian_filter((shadow & ~buildings).astype(np.float32), 1, mode="wrap")
    colour = shade(colour, 1-(1-a["open"])*dark)
    return straight(colour, water)


def levels(pixels, compand):
    layers = []
    n = side
    while True:
        data = pixels.copy()
        if compand:
            data[:, :, :3] = np.sqrt(data[:, :, :3])
        layers.append(np.rint(np.clip(data, 0, 1)*255).astype(np.uint8).tobytes())
        if n == 1:
            return b"".join(layers)
        n //= 2
        pixels = pixels.reshape(n, 2, n, 2, 4).mean(axis=(1, 3))


def bake(raw, out):
    bank = np.fromfile(raw, np.uint8).reshape(side, side, 4).astype(np.float32)/255
    globe = levels(earth(bank), True)
    weather = levels(bank, False)
    paris = levels(city(), True)
    layers = (globe, weather, paris)
    crc = [zlib.crc32(b) for b in layers]
    print("Orrery, cloud coefficients, Seine", side, len(globe), crc)
    with Path(out).open("wb") as f:
        f.write(struct.pack("<4s5I", b"ARC1", side, len(globe), *crc))
        f.writelines(layers)


if __name__ == "__main__":
    bake(*sys.argv[1:])
