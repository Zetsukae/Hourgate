import bpy, math, sys, random
from mathutils import Vector, Matrix
out=sys.argv[sys.argv.index('--')+1]; RES=int(sys.argv[sys.argv.index('--')+2]); SPP=int(sys.argv[sys.argv.index('--')+3])
bpy.ops.wm.read_factory_settings(use_empty=True); S=bpy.context.scene; R=random.Random(4)
# ---- materials
def mat(name,build):
    m=bpy.data.materials.new(name); m.use_nodes=True; n=m.node_tree; n.nodes.clear(); o=n.nodes.new('ShaderNodeOutputMaterial'); build(n,o); return m
def noise(n,scale,detail=6,rough=.6,dist=0):
    c=n.nodes.new('ShaderNodeTexCoord'); t=n.nodes.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value=scale; t.inputs['Detail'].default_value=detail; t.inputs['Roughness'].default_value=rough; t.inputs['Distortion'].default_value=dist; n.links.new(c.outputs['Object'],t.inputs['Vector']); return t.outputs[0]
def ramp(n,src,stops):
    r=n.nodes.new('ShaderNodeValToRGB'); e=r.color_ramp.elements
    while len(e)<len(stops): e.new(.5)
    for x,(p,c) in zip(e,stops): x.position=p; x.color=(*c,1)
    n.links.new(src,r.inputs[0]); return r.outputs[0]
def lin(h): h=h.lstrip('#'); return tuple((int(h[i:i+2],16)/255)**2.2 for i in(0,2,4))
def bump(n,src,s,d=.02):
    b=n.nodes.new('ShaderNodeBump'); b.inputs['Strength'].default_value=s; b.inputs['Distance'].default_value=d; n.links.new(src,b.inputs['Height']); return b.outputs[0]
def gold(n,o):
    p=n.nodes.new('ShaderNodeBsdfPrincipled'); n.links.new(ramp(n,noise(n,9,8,.7),[(.28,lin('a8641c')),(.5,lin('e6a63c')),(.7,lin('ffda7c'))]),p.inputs['Base Color']); p.inputs['Metallic'].default_value=1; p.inputs['Roughness'].default_value=.3
    n.links.new(bump(n,noise(n,55,6,.7),.35),p.inputs['Normal']); n.links.new(p.outputs[0],o.inputs[0])
def enamel(stops,scale,rough=.22,glow=None,coat=1):
    def f(n,o):
        p=n.nodes.new('ShaderNodeBsdfPrincipled'); c=ramp(n,noise(n,scale,9,.68,.6),stops); n.links.new(c,p.inputs['Base Color']); p.inputs['Roughness'].default_value=rough; p.inputs['Specular IOR Level'].default_value=.5*coat; p.inputs['Coat Weight'].default_value=coat; p.inputs['Coat Roughness'].default_value=.06
        n.links.new(bump(n,noise(n,16,5),.12),p.inputs['Normal'])
        if glow: n.links.new(c,p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=glow
        n.links.new(p.outputs[0],o.inputs[0])
    return f
def wingmat(n,o):
    # lit from the body outwards: the leaf glows where it joins the light
    a=n.nodes.new('ShaderNodeAttribute'); a.attribute_name='along'; x=n.nodes.new('ShaderNodeMath'); x.operation='MULTIPLY_ADD'; n.links.new(noise(n,5,8,.7,.8),x.inputs[0]); x.inputs[1].default_value=.55; y=n.nodes.new('ShaderNodeMath'); y.operation='SUBTRACT'; n.links.new(a.outputs['Fac'],y.inputs[0]); y.inputs[1].default_value=.27; n.links.new(y.outputs[0],x.inputs[2])
    c=ramp(n,x.outputs[0],[(0,lin('fff3c4')),(.3,lin('ffd977')),(.62,lin('e9a43a')),(1,lin('b4561c'))]); p=n.nodes.new('ShaderNodeBsdfPrincipled'); n.links.new(c,p.inputs['Base Color']); n.links.new(c,p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=.38
    p.inputs['Roughness'].default_value=.25; p.inputs['Coat Weight'].default_value=1; p.inputs['Coat Roughness'].default_value=.05; n.links.new(bump(n,noise(n,14,5),.15),p.inputs['Normal']); n.links.new(p.outputs[0],o.inputs[0])
def orb(n,o):
    l=n.nodes.new('ShaderNodeLayerWeight'); l.inputs[0].default_value=.5; p=n.nodes.new('ShaderNodeBsdfPrincipled'); c=ramp(n,l.outputs['Facing'],[(0,lin('fff6d0')),(.22,lin('ffe48a')),(.5,lin('fbb235')),(.8,lin('d56a12')),(1,lin('8a3208'))])
    n.links.new(c,p.inputs['Base Color']); n.links.new(c,p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=.62; p.inputs['Roughness'].default_value=.1; p.inputs['Coat Weight'].default_value=1; n.links.new(p.outputs[0],o.inputs[0])
GOLD=mat('gold',gold); BARK=mat('bark',enamel([(.25,lin('08183c')),(.40,lin('123a7c')),(.53,lin('2468b4')),(.66,lin('5aa4dc')),(.8,lin('c4e8f4'))],3.4))
NIGHT=mat('night',enamel([(.3,lin('070b22')),(.5,lin('121c48')),(.68,lin('27397e')),(.85,lin('4a63b4'))],2.2,.6,.10,0)); WING=mat('wing',wingmat); ORB=mat('orb',orb)
# ---- geometry: a strip along a path, domed, with golden wire on its edges
objs=[]; 
def add(ob,m,parent=None):
    S.collection.objects.link(ob); ob.data.materials.append(m); objs.append(ob); ob.parent=parent; return ob
def strip(path,half,dome,z,m,par=None,cols=17):
    n=len(path); V=[];F=[];al=[];L=[];Rr=[]
    for i,p in enumerate(path):
        t=(path[min(i+1,n-1)]-path[max(i-1,0)]).normalized(); q=Vector((-t.y,t.x)); h=half(i/(n-1))
        for j in range(cols):
            v=j/(cols-1)*2-1; c=p+q*h*v; V.append((c.x,c.y,z+dome*(1-v*v)*min(1,h/.05))); al.append(i/(n-1))
        L.append((*(p+q*h),z)); Rr.append((*(p-q*h),z))
    for i in range(n-1):
        for j in range(cols-1): a=i*cols+j; F.append((a,a+cols,a+cols+1,a+1))
    me=bpy.data.meshes.new('s'); me.from_pydata(V,[],F); at=me.attributes.new('along','FLOAT','POINT'); at.data.foreach_set('value',al)
    for f in me.polygons: f.use_smooth=True
    add(bpy.data.objects.new('s',me),m,par); return L,Rr
def wire(pts,r,m=GOLD,par=None,cyc=False,flat=1):
    c=bpy.data.curves.new('w','CURVE'); c.dimensions='3D'; c.bevel_depth=1; c.bevel_resolution=5; s=c.splines.new('POLY'); s.points.add(len(pts)-1)
    for i,(k,p) in enumerate(zip(s.points,pts)): k.co=(*p,1); k.radius=r(i/(len(pts)-1)) if callable(r) else r
    s.use_cyclic_u=cyc; s.use_smooth=True; return add(bpy.data.objects.new('w',c),m,par)
def bez(p0,p1,p2,p3,n=40): return [Vector(p0)*(1-t)**3+3*Vector(p1)*(1-t)**2*t+3*Vector(p2)*(1-t)*t*t+Vector(p3)*t**3 for t in[i/(n-1) for i in range(n)]]
def framed(path,half,dome,z,m,rim,par=None):
    a,b=strip(path,half,dome,z,m,par); wire(a+b[::-1],rim,GOLD,par,True); return a,b
# the night between the trees
N=96; me=bpy.data.meshes.new('d'); V=[(0,0,-.12)]+[(.86*math.cos(2*math.pi*i/N),.86*math.sin(2*math.pi*i/N),-.12) for i in range(N)]; me.from_pydata(V,[],[(0,i+1,(i+1)%N+1) for i in range(N)]); add(bpy.data.objects.new('d',me),NIGHT)
wire([(.86*math.cos(2*math.pi*i/N),.86*math.sin(2*math.pi*i/N),-.10) for i in range(N)],.022,cyc=True)
for sd in (1,-1):
    f=lambda x,y:Vector((x*sd,y))
    P=[]
    for i in range(80):
        t=i/79; a=math.radians(-118+t*(190 if sd>0 else 196)); q=.88+.016*math.sin(9*t+sd)-.05*t*t-(.10*max(0,.2-t)/.2 if sd>0 else -.04*max(0,.2-t)/.2); P.append(f(math.cos(a)*q,math.sin(a)*q))
    half=lambda t:.172*min(1,(max(0,t)/.30))**.62*max(0,(1-max(0,(t-.45)/.55)**2.2))*(1+.05*math.sin(23*t+sd))+.004
    ZZ=0 if sd>0 else .05; framed(P,half,.075,ZZ,BARK,.029)
    for k,(t0,t1,v,w) in enumerate(((.16,.40,-.42,.016),(.13,.30,.30,.015),(.50,.74,-.42,.016),(.58,.84,.18,.014))):
        L=[]
        for i in range(24):
            t=t0+(t1-t0)*i/23; j=min(78,int(t*79)); p=P[j].lerp(P[j+1],t*79-j); d=(P[j+1]-P[j]).normalized(); vv=v+.12*math.sin(i*.35+k); q=p+Vector((-d.y,d.x))*sd*half(t)*vv; L.append((q.x,q.y,ZZ+.075*(1-vv*vv)+.002))
        wire(L,lambda t,w=w:w*math.sin(math.pi*t)**.8+.0005)
    # a knot in the wood: the grain runs round it
    for w in (1,.45):
        L=[]
        for i in range(40):
            b=2*math.pi*i/40; t=.425+.052*w*math.cos(b); vv=.12+.40*w*math.sin(b); j=int(t*79); p=P[j].lerp(P[j+1],t*79-j); d=(P[j+1]-P[j]).normalized(); q=p+Vector((-d.y,d.x))*sd*half(t)*vv; L.append((q.x,q.y,ZZ+.075*(1-vv*vv)+.002))
        wire(L,.0115,cyc=True)
# ---- the sword of time, asleep in its stone
def steel(n,o):
    # bright and cold: each side of the ridge takes another part of the light
    a=n.nodes.new('ShaderNodeAttribute'); a.attribute_name='side'; c=ramp(n,a.outputs['Fac'],[(0,lin('f4f8ff')),(.24,lin('dfe8f8')),(.27,lin('a9bbde')),(.49,lin('c3d0ea')),(.51,lin('8398c6')),(.73,lin('6c82b4')),(.76,lin('c2d2ee')),(1,lin('eef4ff'))])
    p=n.nodes.new('ShaderNodeBsdfPrincipled'); n.links.new(c,p.inputs['Base Color']); n.links.new(c,p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=.34; p.inputs['Metallic'].default_value=.35; p.inputs['Roughness'].default_value=.24; n.links.new(p.outputs[0],o.inputs[0])
def smooth(stops,scale=4,rough=.32,em=.12,met=0):
    def f(n,o):
        p=n.nodes.new('ShaderNodeBsdfPrincipled'); c=ramp(n,noise(n,scale,4,.5),stops); n.links.new(c,p.inputs['Base Color']); n.links.new(c,p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=em; p.inputs['Roughness'].default_value=rough; p.inputs['Metallic'].default_value=met; p.inputs['Coat Weight'].default_value=.35; n.links.new(p.outputs[0],o.inputs[0])
    return f
def stone(n,o):
    p=n.nodes.new('ShaderNodeBsdfPrincipled'); n.links.new(ramp(n,noise(n,5,10,.72,.4),[(.3,lin('4d5870')),(.5,lin('8390a6')),(.68,lin('b9c3d0')),(.85,lin('e6ebee'))]),p.inputs['Base Color']); p.inputs['Roughness'].default_value=.8; n.links.new(bump(n,noise(n,22,8,.7),.45),p.inputs['Normal']); n.links.new(p.outputs[0],o.inputs[0])
def halo(n,o):
    c=n.nodes.new('ShaderNodeTexCoord'); v=n.nodes.new('ShaderNodeVectorMath'); v.operation='LENGTH'; n.links.new(c.outputs['Object'],v.inputs[0]); a=ramp(n,v.outputs['Value'],[(0,(1,)*3),(.20,(.80,)*3),(.42,(.42,)*3),(.70,(.15,)*3),(1,(0,)*3)])
    e=n.nodes.new('ShaderNodeEmission'); n.links.new(ramp(n,v.outputs['Value'],[(0,lin('fffbe8')),(.26,lin('ffeeb4')),(.46,lin('d9d8c8')),(.68,lin('7fa6e4')),(1,lin('2c55b0'))]),e.inputs[0]); t=n.nodes.new('ShaderNodeBsdfTransparent'); m=n.nodes.new('ShaderNodeMixShader'); n.links.new(a,m.inputs[0]); n.links.new(t.outputs[0],m.inputs[1]); n.links.new(e.outputs[0],m.inputs[2]); n.links.new(m.outputs[0],o.inputs[0])
STEEL=mat('steel',steel); HILT=mat('hilt',smooth([(.3,lin('231a5e')),(.5,lin('35288a')),(.7,lin('4a3cb0'))])); GROOVE=mat('groove',smooth([(.3,lin('6a5fd0')),(.7,lin('8f86ea'))])); DEEP=mat('deep',smooth([(.3,lin('140e3c')),(.7,lin('1f1656'))])); GEM=mat('gem',smooth([(.3,lin('e8a014')),(.5,lin('ffc832')),(.7,lin('ffe678'))],6,.15,.35)); STONE=mat('stone',stone); SHADE=mat('shade',smooth([(.3,lin('1c2338')),(.7,lin('333d58'))],4,.9,0)); HALO=mat('halo',halo)
mark=len(objs); IDS=[]
root=bpy.data.objects.new('sw',None); S.collection.objects.link(root); root.location=(0,0,.34)
def part(V,F,m,smoothed=True,side=None,idc=None):
    me=bpy.data.meshes.new('p'); me.from_pydata(V,[],F)
    if side: at=me.attributes.new('side','FLOAT','POINT'); at.data.foreach_set('value',side)
    for f in me.polygons: f.use_smooth=smoothed
    o=add(bpy.data.objects.new('p',me),m,root); IDS.append((o,idc)); return o
def across(rows,m,prof,cols=33,idc=None,side=False,z=0):
    """A form given by its left and right edge row by row, its thickness by a profile over the width."""
    V=[];F=[];sd=[]
    for (ax,ay),(bx,by),d in rows:
        for j in range(cols): u=j/(cols-1); V.append((ax+(bx-ax)*u,ay+(by-ay)*u,z+d*prof(u*2-1))); sd.append(u)
    for i in range(len(rows)-1): F+=[(i*cols+j,(i+1)*cols+j,(i+1)*cols+j+1,i*cols+j+1) for j in range(cols-1)]
    return part(V,F,m,not side,sd if side else None,idc)
SL=(.35,.35,.95,1); BL_=(.85,.9,1.,1); GM=(1.,.75,.1,1); GR=(.1,.1,.45,1); ST=(.55,.6,.6,1)
# the blade: a narrow neck, wide shoulders, then straight down into the stone
B=[(.44,.070),(.33,.066),(.295,.072),(.215,.128),(.19,.130),(-.505,.112)]; H=[]
for (y0,w0),(y1,w1) in zip(B,B[1:]):
    k=max(2,int((y0-y1)/.02)); H+=[(y0+(y1-y0)*i/k,w0+(w1-w0)*i/k) for i in range(k)]
H.append(B[-1])
across([((-w,y),(w,y),.075) for y,w in H],STEEL,lambda v:(1-abs(v))*.55+.45*min(1,(1-abs(v))/.5),65,BL_,True)
# grip: ribbed, a little fuller in the middle; and its cap
G=[]
for i in range(141): t=i/140; y=.53+.36*t; w=.052+.020*math.sin(math.pi*min(1,t*1.1))**1.2; G.append(((-w,y),(w,y),.075+.013*abs(math.sin(math.pi*t*7))))
across(G,HILT,lambda v:math.sqrt(max(0,1-v*v)),33,GR)
for k in range(1,7):
    y=.53+.36*k/7; w=.050+.020*math.sin(math.pi*min(1,k/7*1.1))**1.2; wire([(w*math.sin(a),y+.008*math.cos(a),.077*math.cos(a)+.004) for a in [math.pi*(i/20-.5) for i in range(21)]],.0065,DEEP,root); IDS.append((objs[-1],GR))
P=[(.885,.050),(.905,.082),(.93,.088),(.965,.074),(1.0,.040),(1.022,.004)]; Q=[]
for (y0,w0),(y1,w1) in zip(P,P[1:]): Q+=[((-(w0+(w1-w0)*i/5),y0+(y1-y0)*i/5),((w0+(w1-w0)*i/5),y0+(y1-y0)*i/5),.05+(w0+(w1-w0)*i/5)*.6) for i in range(5)]
across(Q,HILT,lambda v:math.sqrt(max(0,1-v*v)),25,GR)
# the guard: two folded wings, up from the middle, then down past the neck
for s in (-1,1):
    C=[Vector((x*s,y)) for x,y in ((0,.49),(.07,.515),(.15,.575),(.235,.610),(.315,.575),(.365,.490),(.395,.385))]; T=[]
    for i in range(len(C)-1):
        p0,p1,p2,p3=C[max(0,i-1)],C[i],C[i+1],C[min(len(C)-1,i+2)]
        for k in range(16): t=k/16; T.append(.5*((2*p1)+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*p1-p0-3*p2+p3)*t**3))
    T.append(C[-1]); n=len(T); W_=lambda t:.056+.040*math.sin(math.pi*min(1,t*.92)**1.5)+.012*t
    def fr(i,v):
        d=(T[min(i+1,n-1)]-T[max(i-1,0)]).normalized(); q=Vector((-d.y,d.x))*s; w=W_(i/(n-1)); e=d*(.045*v if i==n-1 else .045*v*max(0,(i/(n-1)-.8)/.2)); return T[i]+q*w*v+e
    R_=[(tuple(fr(i,-1)),tuple(fr(i,1)),.085-.02*i/n) for i in range(n)]
    across(R_,HILT,lambda v:max(0,1-abs(v)**3.2)*.85+.15*(1-abs(v)),33,GR,z=.012)
    for v in (-.42,.02,.46): # three feathers cut into it
        L=[fr(i,v) for i in range(int(n*.30),int(n*(.97-.03*abs(v))))]; wire([(p.x,p.y,.088-.012*i/len(L)) for i,p in enumerate(L)],lambda t:.0066*math.sin(math.pi*min(1,.12+t*.86))**.7,GROOVE,root); IDS.append((objs[-1],GR))
# the gold stone in the middle
c=(0,.475); r=(.062,.082); part([(c[0],c[1]+r[1],.10),(c[0]+r[0],c[1],.10),(c[0],c[1]-r[1],.10),(c[0]-r[0],c[1],.10),(c[0],c[1],.165)],[(4,1,0),(4,2,1),(4,3,2),(4,0,3)],GEM,False,None,GM)
# its bed: a cut block, light on top
def block(poly,z,m,idc): part([(x,y,z_) for (x,y),z_ in zip(poly,z)],[tuple(range(len(poly)))],m,False,None,idc)
root.location=(0,0,.34)
zz=-.37; TOP=(.80,.85,.85,1); RIM=(.65,.7,.7,1); FRONT=(.45,.5,.5,1)
block([(-.30,-.42),(-.41,-.585),(.41,-.585),(.30,-.42)],[zz+.01]*4,STONE,TOP); block([(-.41,-.585),(-.42,-.625),(.42,-.625),(.41,-.585)],[zz+.012]*4,STONE,RIM); block([(-.42,-.625),(-.56,-.92),(.56,-.92),(.42,-.625)],[zz]*4,STONE,FRONT)
for a,b in (((-.265,-.443),(.265,-.443)),((-.355,-.565),(.355,-.565)),((-.265,-.443),(-.355,-.565)),((.265,-.443),(.355,-.565))): wire([(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,zz+.014) for t in (0,.5,1)],.0045,SHADE,root); IDS.append((objs[-1],TOP))
# the slot it stands in
part([(.150*math.cos(2*math.pi*i/40),-.507+.026*math.sin(2*math.pi*i/40),zz+.02) for i in range(40)],[tuple(range(40))],SHADE,False,None,(.2,.2,.2,1))
# light behind it
N_=64; me=bpy.data.meshes.new('h'); me.from_pydata([(0,0,0)]+[(math.cos(2*math.pi*i/N_),math.sin(2*math.pi*i/N_),0) for i in range(N_)],[],[(0,i+1,(i+1)%N_+1) for i in range(N_)]); HO=bpy.data.objects.new('h',me); S.collection.objects.link(HO); HO.location=(0,.12,-.06); HO.scale=(.80,.84,1); HO.data.materials.append(HALO)
for loc,e,col in (((-.7,.9,1.5),12,(1,.97,.9)),((.6,-.2,1.3),4,(.6,.75,1)),((0,-.45,.7),1.2,(1,.85,.6))):
    l=bpy.data.lights.new('g','POINT'); l.energy=e; l.color=col; l.shadow_soft_size=.25; g_=bpy.data.objects.new('g',l); g_.location=loc; S.collection.objects.link(g_)
SOFT=[]; BARE=[]
# ---- camera and lights
c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=2.22; co=bpy.data.objects.new('c',c); co.location=(0,.02,6); S.collection.objects.link(co); S.camera=co
def area(loc,size,e,col=(1,1,1),sy=None):
    l=bpy.data.lights.new('a','AREA'); l.energy=e; l.size=size; l.color=col
    if sy: l.shape='RECTANGLE'; l.size_y=sy
    b=bpy.data.objects.new('a',l); b.location=loc; b.rotation_euler=(-Vector(loc)).to_track_quat('-Z','Y').to_euler(); S.collection.objects.link(b)
area((-3,3.4,3.6),1.6,230,(1,.96,.88)); area((3.6,-1.5,2.2),1,70,(.55,.72,1)); area((0,-4,2),3,45,(1,.62,.3),.5); area((-.5,1,5.5),1.2,38)
W=bpy.data.worlds.new('w'); S.world=W; W.use_nodes=True; n=W.node_tree; bg=n.nodes['Background']; tc=n.nodes.new('ShaderNodeTexCoord'); se=n.nodes.new('ShaderNodeSeparateXYZ'); n.links.new(tc.outputs['Generated'],se.inputs[0]); n.links.new(ramp(n,se.outputs['Y'],[(0,(.05,.03,.02)),(.45,(.10,.09,.09)),(.7,(.7,.66,.58)),(1,(.2,.24,.3))]),bg.inputs[0]); bg.inputs[1].default_value=.75
S.render.engine='CYCLES'; S.cycles.device='CPU'; S.render.threads_mode='FIXED'; S.render.threads=11; S.cycles.samples=SPP; S.cycles.use_denoising=True; S.cycles.max_bounces=5
S.render.film_transparent=True; S.render.resolution_x=S.render.resolution_y=RES; S.view_settings.view_transform='Standard'; S.view_settings.look='None'
S.render.image_settings.file_format='PNG'; S.render.image_settings.color_mode='RGBA'
S.render.filepath=out+'_c.png'; bpy.ops.render.render(write_still=True)
# ---- a flat colour for each piece, to find where the dark lines go
m=mat('id',lambda n,o:(lambda i,e:(n.links.new(i.outputs['Color'],e.inputs[0]),n.links.new(e.outputs[0],o.inputs[0])))(n.nodes.new('ShaderNodeObjectInfo'),n.nodes.new('ShaderNodeEmission')))
for o in objs: o.color=(R.random(),R.random(),R.random(),1)
# what is not glass has no lines inside it
for o,k in IDS: o.color=k
for o in SOFT: o.color=(.5,.5,.5,1)
for o in BARE: o.color=(0,1,0,1)
for o in bpy.data.objects:
    if o.type=='MESH' and o not in objs: o.hide_render=True
bpy.context.view_layer.material_override=m; S.cycles.samples=1; S.cycles.use_denoising=False; S.cycles.pixel_filter_type='BOX'; S.view_settings.view_transform='Raw'
S.render.resolution_x=S.render.resolution_y=2048; S.render.filepath=out+'_i.png'; bpy.ops.render.render(write_still=True)
