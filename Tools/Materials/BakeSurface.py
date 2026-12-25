"""Generate original seamless, linear PBR height fields for the apartment.
R = sawn timber, G = spackled plaster, B = upholstery, A = mineral flecks.
Each channel is a physical height and reflectance mask, never a lit atlas.
"""
from pathlib import Path
import struct
import numpy as np
rng = np.random.default_rng(321079)
size = 2048
y,x = np.mgrid[0:1:complex(size),0:1:complex(size)].astype('f4')
tau = 2*np.pi

def noise(nx,ny=None):
    if ny is None: ny=nx
    values=rng.standard_normal((ny,nx),dtype=np.float32)
    u,v=x*nx,y*ny
    i,j=u.astype('i4')%nx,v.astype('i4')%ny
    a,b=np.modf(u)[0],np.modf(v)[0]
    a=a*a*(3-2*a)
    b=b*b*(3-2*b)
    return (values[j,i]*(1-a)+values[j,(i+1)%nx]*a)*(1-b)+(values[(j+1)%ny,i]*(1-a)+values[(j+1)%ny,(i+1)%nx]*a)*b

def pack(v):
    return np.clip((v+.5)*255,0,255).astype('u1')

# A small number of cathedral arches and pin knots among long open pores.
line=y+.018*noise(3,6)+.004*noise(6,16)+.00075*noise(9,71)
eyes=0
for cx,cy,rad in [(.4,.15,.044),(.75,.627,.022),(.16,.915,.012),(.052,.443,.019),(.94,.76,.014)]:
    dx,dy=(x-cx)*.55,(y-cy)
    rr=(dx**2+dy**2)/(rad**2)
    line+=dy*.95*np.exp(-rr*.49)
    eyes+=np.exp(-rr*8)*(.26+.085*np.cos(rr*34))
r=70*line+.9*noise(3,14)+.12*noise(9,58)
v=.062*noise(3,19)+.052*noise(4,116)+.056*noise(21,616)
v+=.048*np.sin(tau*r)+.035*np.sin(tau*3*r)-.142*np.clip((np.cos(tau*r)-.68)*3,0,1)**3
v-=.12*np.clip(noise(65,920)-.89,0,2)+eyes
v+=.025*noise(26,1780)+.014*noise(1651)
wood=pack(v)
v=.017*noise(6)+.029*noise(20)+.028*noise(53)+.051*noise(177)+.067*noise(454)+.053*noise(1123)+.042*noise(1957)
v-=.105*np.clip(noise(671)-1.18,0,1)
paint=pack(v)
u=(x+.00035*noise(22,21))*128
w=(y+.00035*noise(21,21))*128
pile=np.cos(tau*u)*np.cos(tau*w)
v=.103*(np.sin(tau*u*2)+np.sin(tau*w*2))+.105*pile+.059*np.cos(tau*(w+u))+.05*noise(1007)+.076*noise(1997)
fabric=pack(v)
n=noise(8)+.42*noise(19)+.21*noise(57)+.11*noise(138)
mineral=.066*n+.048*noise(213)+.108*noise(431)+.073*noise(743)+.047*noise(1691)
mineral-=.115*np.exp(-np.abs(n-.3)*15)+.105*np.clip(noise(227)-.9,0,1)
rock=pack(mineral)
out=Path(__file__).resolve().parents[2]/"Saved/Surface/T_LoftFields.tga"
out.parent.mkdir(parents=True,exist_ok=True)
out.write_bytes(struct.pack("<BBBHHBHHHHBB",0,0,2,0,0,0,0,0,size,size,32,40)+np.dstack((fabric,paint,wood,rock)).tobytes())
print(out,out.stat().st_size)
