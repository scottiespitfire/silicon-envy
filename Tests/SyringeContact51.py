from pathlib import Path
import math, re
src=Path("Source/Vectra/BenchPrecisionGrip.inl").read_text()
caller=Path("Source/Vectra/BenchProps.inl").read_text()
mesh=Path("Tools/Blender/BenchToolGeometry.inl").read_text()
start,count=map(int,re.search(r'\{3,(\d+),(\d+),\d+,\d+,0\.',mesh).groups())
xyz=[tuple(int(n)*.001 for n in row) for row in re.findall(r'^\{(-?\d+),(-?\d+),(-?\d+),',mesh,re.M)[start:start+count]]
cap=max(p[2] for p in xyz)
radius=max(math.hypot(x,y) for x,y,z in xyz if z==cap)
assert cap==8.81 and radius==0.76
rows=[tuple(map(float, row)) for row in re.findall(r'\{([-.\d]+),([-.\d]+),([-.\d]+)\},([-.\d]+),([-.\d]+)', src.split("Sweep(Thumb,",1)[1].split(");",1)[0])]
def cross(a,b):
 x,y,z=a; i,j,k=b
 return y*k-z*j,z*i-x*k,x*j-y*i
def dot(a,b):return sum(i*j for i,j in zip(a,b))
a=(0.,0.,1.); r=(1.,0.,0.)
points=[]
for i,(x,y,z,w,h) in enumerate(rows):
 delta=tuple(i-j for i,j in zip(rows[min(i+1,len(rows)-1)][:3],rows[max(0,i-1)][:3]))
 b=tuple(d/math.sqrt(dot(delta,delta)) for d in delta)
 v=cross(a,b);u=cross(v,r)
 r=tuple(i+j+k/(1+dot(a,b)) for i,j,k in zip(r,u,cross(v,u)))
 a=b;up=cross(a,r)
 for j in range(12):
  c=math.cos(j*math.pi/6);s=math.sin(j*math.pi/6)
  points.append(tuple(m+w*c*n+h*s*p for m,n,p in zip((x,y,z),r,up)))
pinch=float(re.search(r'Height=.*?Id==3 \? ([\d.]+)',src)[1])
x,y,pad=min(points,key=lambda q:q[2])
assert math.hypot(x,y)<radius and len(points)==120 and pinch==4.84
assert 'Reach40=5.8*(1.-FMath::SmoothStep(0.,.24,Now40-SyringeGripAt40))' in caller
assert '-1.35*FMath::Clamp(SyringePlungerPress,0.f,1.f)' in caller
assert 'PaintingNow=bBenchKeyTool || (ToolDown && bOverDieCanvas)' in Path('Source/Vectra/LabView.inl').read_text()
print(f'Tool-local cm, cap={cap:.3f} pad_rel={pad:.6f} XY=({x:.3f},{y:.3f}) cap_radius={radius:.3f}')
assert 'const double Slide=Id==3 ? 0. : Approach-Press;' in src
assert 'CrownZ=8.81-Height-Stroke' in src and 'PadZ=3.791' in src
def test(ms,stroke,reach_enabled):
    t=min(1.,ms/240.)
    approach=5.8*(1.-t*t*(3.-2.*t)) if reach_enabled else 0.
    target=cap-stroke
    old=pinch+approach+8.58+(pad-8.58)*(1+stroke/(8.58-3.97))-target
    new=pinch+8.58+(pad-8.58)*((8.58-(8.81-pinch-stroke))/(8.58-3.791))-target
    return old*10,new*10
results=[test(ms,s/100.,reach) for ms in range(241) for s in range(136) for reach in (True,False)]
print('All phases, 0-13.5 mm at 0.1 mm intervals, cuff settle enabled and disabled')
print(f'{len(results)} combinations old range (mm)={min(a for a,b in results):.4f}..{max(a for a,b in results):.4f} new max absolute (mm)={max(abs(b) for a,b in results):.6f}')
assert test(0,0,True)[0]>55 and test(120,1.,True)[0]>26 and test(240,1.35,True)[0]<-2.
assert max(abs(b) for a,b in results)<.005
for fps in (30,60,120):
    p=0.
    for frame in range(fps//2):
        ms=1000*frame/fps
        p+=((.25 if ms<90 else 0.)-p)*min(12./fps,1.)
        before,after=test(ms,p*1.35,True)
        assert abs(after)<.005
    print(f'{fps} Hz single short press/release passes')
print('Analytical contact only. No rendering, triangle collision scene or full glove clearance check.')

