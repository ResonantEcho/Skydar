"""Build the simplified regional linework. U.S. Census TIGER/Line 2024."""
from pathlib import Path
import subprocess, hashlib, re, shapefile
from shapely.geometry import shape, box
from shapely.ops import linemerge, unary_union
area=box(-123.68,35.72,-118.45,39.82)
groups=[[],[],[]]
def records(region,kind):
    name=f"tl_2024_{region}_{kind}.zip"
    url=f"https://www2.census.gov/geo/tiger/TIGER2024/{kind.upper()}/{name}"
    if not Path(name).exists():
        subprocess.run(["curl","-fsSL","--retry","2","--max-time","60",url,"-o",name],check=True)
    print(name,hashlib.sha256(Path(name).read_bytes()).hexdigest(),flush=True)
    with shapefile.Reader(name) as reader:
        for item in reader.iterShapeRecords(bbox=area.bounds):
            yield item.record,item.shape
for rec,s in records("06","prisecroads"):
    name=rec.FULLNAME or ""
    if rec.MTFCC!="S1100" and not re.search(r"(Hwy|Highway|Rte|Route|Fwy|Freeway|Exp[yw]|^I-|^US-|^State |^CA-)",name,re.I):
        continue
    groups[int(rec.MTFCC=="S1100")].append(shape(s).intersection(area))
for county in ("06099","06077","06047","06009","06109","06067","06039","06019"):
    for rec,s in records(county,"linearwater"):
        if re.match(r"^(Stanislaus|Tuolumne|San Joaquin|Merced|Calaveras|Sacramento|Mokelumne|American|Cosumnes|Fresno|Chowchilla|Kings|Delta-Mendota|California Aqueduct|CA Aqueduct)",rec.FULLNAME or "",re.I):
            groups[2].append(shape(s).intersection(area))
with open("valley.txt","w") as f:
    for i,lines in enumerate(groups):
        merged=linemerge(unary_union(lines))
        for line in merged.geoms:
            if line.length<.003: continue
            coords=line.simplify(.0015,False).coords
            f.write(str(i)+" "+" ".join(f"{x:.5f},{y:.5f}" for x,y in coords)+"\n")
        print(i,len(lines),len(merged.geoms))
