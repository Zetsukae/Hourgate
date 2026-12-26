import os, sys
here=os.path.dirname(os.path.abspath(__file__)); src=open(os.path.join(here,'emblem_tael.py'),encoding='utf-8').read()
forest=open(os.path.join(here,'forest.py'),encoding='utf-8').read()
exec(src.split('# the night between the trees')[0])             # materials and wire work of the emblem
W2,H2=1672/941,1; FX,FY=(.77-.5)*2*W2,.26                       # the fairy flies where the launcher keeps its middle
exec(forest[forest.index('def far('):forest.index('BARK2=')]); exec(forest[forest.index('def sky('):forest.index("SKY=mat(")].replace("(0,lin('f9c766')),(.12,lin('ec9f3c')),(.26,lin('c56f26')),(.42,lin('8a4a2c')),(.58,lin('44365a')),(.78,lin('1a2656'))","(0,lin('ffb49a')),(.12,lin('f0644e')),(.26,lin('b8324a')),(.42,lin('78235c')),(.58,lin('431f62')),(.78,lin('1b1547'))"))
SKY=mat('sky',sky); me=bpy.data.meshes.new('d'); me.from_pydata([(-2,-1.2,-1),(2,-1.2,-1),(2,1.2,-1),(-2,1.2,-1)],[],[(0,1,2,3)]); add(bpy.data.objects.new('d',me),SKY)
exec(forest[forest.index('def ground('):forest.index('# far trees')])
FAR=mat('far',far('140c34','2a1a58','4a2c76','7a4a8c')); WALL=mat('wall',far('1a1036','38205c','5c3a7c','94689c')); WALL2=mat('wall2',far('2a1430','55284c','84466a','b87a86')); ROOF=mat('roof',far('0e2438','17465c','2a7078','5aa79a')); ROOF2=mat('roof2',far('30101c','68202c','9a3c36','d07a52'))
BEAM=mat('beam',far('1c0e14','3c1c1c','6a3424','a0603a')); STREET=mat('street',enamel([(.25,lin('150c2c')),(.45,lin('2c1c4c')),(.62,lin('4c3468')),(.82,lin('86607c'))],3.0,.8,None,0))
def glow(n,o): e=n.nodes.new('ShaderNodeEmission'); n.links.new(ramp(n,noise(n,9,4),[(.3,lin('e07818')),(.5,lin('ffb440')),(.75,lin('ffe89a'))]),e.inputs[0]); e.inputs[1].default_value=.95; n.links.new(e.outputs[0],o.inputs[0])
GLOW=mat('glow',glow)
def plate(poly,z,m,rim,puff=.03,rings=5):
    """A pane of glass in a closed outline, a little raised in its middle."""
    D=[]
    for i,p in enumerate(poly):
        e=poly[(i+1)%len(poly)]; k=max(1,int(math.dist(p,e)/.06)); D+=[(p[0]+(e[0]-p[0])*a/k,p[1]+(e[1]-p[1])*a/k) for a in range(k)]
    poly=D; n=len(poly); cx=sum(p[0] for p in poly)/n; cy=sum(p[1] for p in poly)/n; V=[];F=[]
    for k in range(rings+1):
        f=1-k/rings; V+=[(cx+(x-cx)*f,cy+(y-cy)*f,z+puff*(1-f*f)) for x,y in poly]
    for k in range(rings): F+=[(k*n+i,k*n+(i+1)%n,(k+1)*n+(i+1)%n,(k+1)*n+i) for i in range(n)]
    me=bpy.data.meshes.new('p'); me.from_pydata(V,[],F); [setattr(f,'use_smooth',True) for f in me.polygons]; add(bpy.data.objects.new('p',me),m); wire([(x,y,z+.004) for x,y in poly],rim,cyc=True)
def ln(a,b,z,r,bow=.006,n=14): wire([(a[0]+(b[0]-a[0])*t+bow*math.sin(math.pi*t),a[1]+(b[1]-a[1])*t+bow*math.sin(math.pi*t),z) for t in [i/(n-1) for i in range(n)]],r)
def ring(x,y,r,k=48): return [(x+r*math.cos(2*math.pi*i/k),y+r*math.sin(2*math.pi*i/k)) for i in range(k)]
def window(x,y,w,h,z,rim,lit=True):
    P=[(x-w,y-h),(x+w,y-h),(x+w,y+h*.4)]+[(x+w*math.cos(a),y+h*.4+w*1.1*math.sin(a)) for a in [math.pi*i/10 for i in range(1,10)]]+[(x-w,y+h*.4)]
    plate(P,z,GLOW if lit else DARKW,rim,.004,2); ln((x,y-h),(x,y+h*.4+w),z+.012,rim*.6,0); ln((x-w,y),(x+w,y),z+.012,rim*.6,0)
DARKW=mat('darkw',far('0a0820','14103a','241a54','3c2c70'))
def house(x,w,base,eave,top,z,wall,roof,rim,seed,lean=0.,wins=2,lit=.7):
    q=random.Random(seed); j=lambda s=.012:q.uniform(-s,s)
    edge=lambda sg:[(x+sg*w*(1.0+.09*t-.10*math.sin(math.pi*t))+lean*.5*t,base+(eave-base)*t) for t in [i/12 for i in range(13)]]; plate(edge(1)+edge(-1)[::-1],z,wall,rim,.05)
    # timber on the wall
    ln((x-w*.94,base+(eave-base)*.52),(x+w*.96,base+(eave-base)*.52),z+.045,rim*.7,.014*w/.3)
    for s in (-1,1): ln((x+s*w*.86,base+(eave-base)*.56),(x+s*w*.50+lean*.4,eave-.02),z+.05,rim*.55,.02*s*w/.3)
    for k in range(wins):
        a=x+(-w*.5+w*(k/(wins-1) if wins>1 else .5)); window(a,base+(eave-base)*.27,w*.15,(eave-base)*.13,z+.052,rim*.6,q.random()<lit)
    window(x+lean*.3,base+(eave-base)*.75,w*.16,(eave-base)*.12,z+.052,rim*.6,q.random()<lit)
    o=w*.22; peak=(x+lean,top); L=(x-w-o+lean*.4,eave-.03); Rr=(x+w+o+lean*.4,eave-.03)
    side=lambda a,b,s:[(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t-s*math.sin(math.pi*t)) for t in [i/12 for i in range(13)]]; S_=.11*w/.3
    plate(side(L,peak,S_)+side(peak,Rr,S_)[1:]+side(Rr,L,-.012)[1:-1],z+.05,roof,rim,.035)
    for k in range(1,4):   # rows of tiles
        t=k/4.6; a=(L[0]+(peak[0]-L[0])*t,L[1]+(peak[1]-L[1])*t-S_*math.sin(math.pi*t)); b=(Rr[0]+(peak[0]-Rr[0])*t,a[1]); n=26
        wire([(a[0]+(b[0]-a[0])*(i/n),a[1]-.012*w/.3*abs(math.sin(i/n*math.pi*(9-2*k))),z+.09) for i in range(n+1)],rim*.5)
# ---- the moon, low over the town
exec(src.split('# ---- the fairy')[1].split('\n',1)[1].split('# ---- camera and lights')[0]); root.location=(FX,FY,.30); root.scale=(.46,)*3; bpy.data.objects.remove(g_)
# ---- the town: walls far off, roofs before them, the clock tower between
top=lambda x:-.27-.02*math.sin(x*1.7)
for i in range(19): x=-1.98+.22*i; plate([(x,top(x)-.01),(x+.10,top(x+.10)-.01),(x+.10,top(x+.10)+.05),(x,top(x)+.05)],-.52,FAR,.006,.005,2)
ground(top,-2,2,-.50,FAR,.007,.6)
for tx in (-1.30,-.22,1.62): plate([(tx-.075,-.7),(tx+.075,-.7),(tx+.07,-.12),(tx+.10,-.10),(tx+.10,-.06),(tx-.10,-.06),(tx-.10,-.10),(tx-.07,-.12)],-.47,FAR,.007); plate([(tx-.12,-.06),(tx+.12,-.06),(tx,.10)],-.46,ROOF,.007); window(tx,-.22,.018,.04,-.43,.004)
for hx,w,e,t,s,rf in ((-1.02,.14,-.30,-.06,1,ROOF2),(-.66,.12,-.36,-.14,2,ROOF),(-.36,.11,-.32,-.10,3,ROOF2),(.62,.11,-.42,-.22,4,ROOF),(.90,.13,-.46,-.24,5,ROOF2),(1.20,.12,-.42,-.20,6,ROOF),(1.52,.14,-.38,-.12,7,ROOF2)): house(hx,w,-.80,e,t,-.40+.01*s,WALL,rf,.0075,s,0,2)
# the clock tower
T=.16; Z=-.12
plate([(T-.23,-.86),(T+.23,-.86),(T+.165,.16),(T-.165,.16)],Z,WALL2,.012,.06)
for k,yy in enumerate((-.62,-.44,-.26)): w=.215-.06*(yy+.86); ln((T-w,yy),(T+w,yy),Z+.062,.0065)
for yy,xs in ((-.71,(-.10,.06)),(-.53,(-.03,.12)),(-.35,(-.09,.05))):
    for a in xs: ln((T+a,yy-.09),(T+a,yy+.09),Z+.066,.005)
plate([(T-.215,.14),(T+.215,.14),(T+.20,.20),(T-.20,.20)],Z+.05,BEAM,.010,.02)
for a in (-.145,.145): plate([(T+a-.022,.20),(T+a+.022,.20),(T+a+.020,.42),(T+a-.020,.42)],Z+.03,BEAM,.007,.01)
plate([(T-.05,.235),(T+.05,.235),(T+.043,.26),(T+.030,.33),(T,.352),(T-.030,.33),(T-.043,.26)],Z+.03,GLOW,.007,.03); ln((T,.35),(T,.42),Z+.03,.006,0)
P=[(T-.23,.41),(T+.23,.41)]+[(T+.20*math.cos(a)*(1-.15*math.sin(a)),.43+.19*math.sin(a)) for a in [math.pi*i/20 for i in range(1,20)]]; plate(P,Z+.05,ROOF,.011,.05)
for a in (-.11,-.04,.04,.11): ln((T+a,.42),(T+a*.25,.61),Z+.10,.005,.004*(1 if a>0 else -1))
ln((T,.61),(T,.72),Z+.06,.008,0); plate(ring(T,.735,.022,20),Z+.06,GLOW,.006,.01,3)
# its face: a sun and a moon share the day
CY=-.035; plate(ring(T,CY,.185),Z+.075,DARKW,.014,.02); plate(ring(T,CY,.128),Z+.10,GLOW,.008,.01); plate(ring(T,CY,.052,30),Z+.116,ROOF2,.006,.012)
for i in range(12):
    a=math.pi*i/6; ln((T+.135*math.cos(a),CY+.135*math.sin(a)),(T+.172*math.cos(a),CY+.172*math.sin(a)),Z+.105,.0075 if i%3==0 else .0045,0)
for i in range(8):
    a=math.pi*i/4+.2; d=.10; plate([(T+.060*math.cos(a-d*2.4),CY+.060*math.sin(a-d*2.4)),(T+.112*math.cos(a),CY+.112*math.sin(a)),(T+.060*math.cos(a+d*2.4),CY+.060*math.sin(a+d*2.4))],Z+.118,ROOF2,.004,.004,2)
ln((T,CY),(T-.012,CY+.150),Z+.150,.009,0); ln((T,CY),(T-.055,CY+.085),Z+.150,.011,0)
# near houses, dark at the left where the pages lie, one at the right edge
ground(lambda x:-.76+.02*math.sin(1.7*x+1),-2,2,-.02,STREET,.011,.6)
house(-1.38,.36,-.86,.10,.66,.02,WALL2,ROOF,.014,21,-.05,2,.6); house(-.66,.24,-.86,-.16,.24,.06,WALL,ROOF2,.013,22,.03,2,.8); house(1.80,.26,-.86,-.10,.36,.02,WALL2,ROOF2,.014,23,-.05,2,.9)
ground(lambda x:-.86+.03*math.sin(2.1*x+.8),-2,2,.16,STREET,.013)
exec(forest[forest.index('def leaf('):forest.index('def ground(')]); LEAF=mat('leaf',enamel([(.25,lin('0c2f34')),(.45,lin('1a5f5c')),(.62,lin('4a9a78')),(.82,lin('b8d88a'))],3.6))
q=random.Random(9)
for x,sp in ((-1.74,1.),(-.98,.9),(-.38,.7),(.46,.55),(1.50,.8),(1.68,1.)):
    for a in (-52,-26,0,26,52): leaf((x+a*.0006,-.95),90-a+q.uniform(-7,7),q.uniform(.20,.30)*sp*(1-abs(a)/170),.040*sp,.28+.001*abs(a),LEAF,.0075,3)
# flags for the carnival, from the houses to the tower
def flags(a,b,sag,z,k,seed):
    q=random.Random(seed); f=lambda t:(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t-sag*4*t*(1-t)); wire([(*f(i/40),z) for i in range(41)],.005)
    for i in range(k):
        t=(i+.6)/(k+.2); x,y=f(t); w=.026; plate([(x-w,y-.002),(x+w,y-.002),(x+q.uniform(-.008,.008),y-.085)],z,(ROOF2,GLOW,ROOF)[i%3],.0045,.006,2)
flags((-.50,.0),(-.02,.13),.10,.10,7,1); flags((.32,.13),(1.56,-.10),.17,.10,15,2)
q=random.Random(12)
for i in range(30):
    x,y=q.uniform(-1.7,1.7),q.uniform(-.1,.97)
    if math.hypot(x-FX,y-FY)<.40: continue
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=q.uniform(.003,.008),location=(x,y,-.95)); o=bpy.context.object; o.data.materials.append(ORB); objs.append(o); bpy.ops.object.shade_smooth()
# ---- camera and lights, as in the forest
end=forest[forest.index('# ---- camera and lights'):].replace('lamp((FX,FY,1.15),25,(1,.68,.32),.14); lamp((FX,FY,-.45),9,(1,.62,.25),.1)','lamp((FX,FY,1.25),24,(1,.42,.34),.14); lamp((FX,FY,-.45),7,(1,.36,.26),.1); lamp((FX-.5,FY+.6,1.6),9,(.9,1,.98),.3); lamp((-1.0,.1,1.0),6,(.75,.55,1),.4); lamp((T,CY,.45),2.2,(1,.7,.3),.08); lamp((FX,-.25,-.1),5,(1,.5,.25),.2)')
end=end.replace('for o in objs: o.color=(R.random(),R.random(),R.random(),1)','for o in objs: o.color=(R.random(),R.random(),R.random(),1)\nfor o in SOFT: o.color=(.5,.5,.5,1)\nfor o in BARE: o.color=(0,1,0,1)\nfor o in bpy.data.objects:\n    if o.type==\'MESH\' and o not in objs: o.hide_render=True')
exec(end)
