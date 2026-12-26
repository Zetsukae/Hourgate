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
GOLD=mat('gold',gold); BARK=mat('bark',enamel([(.25,lin('0a3a30')),(.40,lin('12705a')),(.53,lin('24a57a')),(.66,lin('74d69a')),(.8,lin('d2f5b8'))],3.4))
NIGHT=mat('night',enamel([(.3,lin('0b0a26')),(.5,lin('1a1a52')),(.68,lin('30307c')),(.85,lin('6a5aa8'))],2.2,.6,.10,0)); WING=mat('wing',wingmat); ORB=mat('orb',orb)
def silver(n,o):
    p=n.nodes.new('ShaderNodeBsdfPrincipled'); n.links.new(ramp(n,noise(n,9,8,.7),[(.28,lin('6f7a86')),(.5,lin('b9c3cc')),(.7,lin('f2f6f8'))]),p.inputs['Base Color']); p.inputs['Metallic'].default_value=1; p.inputs['Roughness'].default_value=.3
    n.links.new(bump(n,noise(n,55,6,.7),.35),p.inputs['Normal']); n.links.new(p.outputs[0],o.inputs[0])
WIREGOLD=GOLD; GOLD=mat('silver',silver); BARK=mat('wood',enamel([(.25,lin('2c160c')),(.40,lin('5a2f18')),(.53,lin('8a5028')),(.66,lin('b67c44')),(.8,lin('e0b878'))],3.4))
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
def wire(pts,r,m=None,par=None,cyc=False,flat=1):
    c=bpy.data.curves.new('w','CURVE'); c.dimensions='3D'; c.bevel_depth=1; c.bevel_resolution=5; s=c.splines.new('POLY'); s.points.add(len(pts)-1)
    for i,(k,p) in enumerate(zip(s.points,pts)): k.co=(*p,1); k.radius=r(i/(len(pts)-1)) if callable(r) else r
    m=m or GOLD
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
GOLD=WIREGOLD
# ---- the fairy: a dark violet heart in a red glow, with pale veined wings
def light(n,o):
    l=n.nodes.new('ShaderNodeLayerWeight'); l.inputs[0].default_value=.5; e=n.nodes.new('ShaderNodeEmission'); n.links.new(ramp(n,l.outputs['Facing'],[(0,lin('551f5e')),(.30,lin('541c62')),(.46,lin('721c5e')),(.60,lin('b81c44')),(.74,lin('f03a34')),(1,lin('ff7a5c'))]),e.inputs[0]); e.inputs[1].default_value=1.; n.links.new(e.outputs[0],o.inputs[0])
def halo(n,o):
    c=n.nodes.new('ShaderNodeTexCoord'); v=n.nodes.new('ShaderNodeVectorMath'); v.operation='LENGTH'; n.links.new(c.outputs['Object'],v.inputs[0]); a=ramp(n,v.outputs['Value'],[(.0,(0,0,0)),(.30,(.0,.0,.0)),(.425,(.80,.80,.80)),(.50,(.50,.50,.50)),(.68,(.15,.15,.15)),(1,(0,0,0))])
    e=n.nodes.new('ShaderNodeEmission'); e.inputs[0].default_value=(*lin('ff4426'),1); e.inputs[1].default_value=1.; t=n.nodes.new('ShaderNodeBsdfTransparent'); m=n.nodes.new('ShaderNodeMixShader'); n.links.new(a,m.inputs[0]); n.links.new(t.outputs[0],m.inputs[1]); n.links.new(e.outputs[0],m.inputs[2]); n.links.new(m.outputs[0],o.inputs[0])
def pale(n,o):
    # blue where it leaves the light, white further out, a little see-through
    a=n.nodes.new('ShaderNodeAttribute'); a.attribute_name='along'; c=ramp(n,a.outputs['Fac'],[(0,lin('ef8f8c')),(.20,lin('ecc3c0')),(.45,lin('dbe6f4')),(1,lin('cfeafa'))]); p=n.nodes.new('ShaderNodeBsdfPrincipled'); n.links.new(c,p.inputs['Base Color']); n.links.new(c,p.inputs['Emission Color']); p.inputs['Emission Strength'].default_value=.16
    p.inputs['Roughness'].default_value=.38; p.inputs['Sheen Weight'].default_value=.4; n.links.new(bump(n,noise(n,26,6),.10),p.inputs['Normal']); t=n.nodes.new('ShaderNodeBsdfTransparent'); m=n.nodes.new('ShaderNodeMixShader'); m.inputs[0].default_value=1.; n.links.new(t.outputs[0],m.inputs[1]); n.links.new(p.outputs[0],m.inputs[2]); n.links.new(m.outputs[0],o.inputs[0])
LIGHT=mat('light',light); HALO=mat('halo',halo); PALE=mat('pale',pale); VEIN=mat('vein',enamel([(.3,lin('141a2e')),(.6,lin('26304c')),(.8,lin('3e4c70'))],8,.4,None,.5)); mark=len(objs)
root=bpy.data.objects.new('fly',None); S.collection.objects.link(root); root.location=(-.15,-.17,.36); root.rotation_euler=(math.radians(-6),math.radians(6),0); root.scale=(1.0,)*3
def wing(deg,ln_,w,bend,z,lift,ribs,tip=.62):
    a=math.radians(deg); u=Vector((math.cos(a),math.sin(a))); q=Vector((-u.y,u.x)); P=bez(u*.19,u*ln_*.42+q*bend*.4,u*ln_*.75+q*bend,u*ln_+q*bend*.55,90)
    # narrow at the root, widest past the middle, with a soft point
    half=lambda t:w*(max(0,t)**tip*max(0,1-t)**.78)*2.55+.004
    e=bpy.data.objects.new('w',None); S.collection.objects.link(e); e.parent=root; e.rotation_euler=Matrix.Rotation(-math.radians(lift),3,Vector((q.x,q.y,0))).to_euler()
    n=len(P); C=61; V=[];F=[];al=[]
    for i,p in enumerate(P):
        t=i/(n-1); d=(P[min(i+1,n-1)]-P[max(i-1,0)]).normalized(); s=Vector((-d.y,d.x)); h=half(t)
        for j in range(C):
            v=j/(C-1)*2-1; c=p+s*h*v
            V.append((c.x,c.y,z+.040*(1-v*v)*min(1,h/.06))); al.append(t)
    for i in range(n-1): F+=[(i*C+j,(i+1)*C+j,(i+1)*C+j+1,i*C+j+1) for j in range(C-1)]
    me=bpy.data.meshes.new('wing'); me.from_pydata(V,[],F); at=me.attributes.new('along','FLOAT','POINT'); at.data.foreach_set('value',al)
    for f in me.polygons: f.use_smooth=True
    add(bpy.data.objects.new('wing',me),PALE,e)
    # the veins: one stem, thin branches that part again, a line round the edge
    def at_(t,v):
        x=max(0,min(.9999,t))*(n-1); i=int(x); p=P[i].lerp(P[i+1],x-i); d=(P[i+1]-P[i]).normalized(); h=half(t); q_=p+Vector((-d.y,d.x))*h*v; return (q_.x,q_.y,z+.040*(1-v*v)*min(1,h/.06)+.004)
    E_=[at_(i/70,.985) for i in range(71)]+[at_(i/70,-.985) for i in range(70,-1,-1)]; wire(E_,.0105,VEIN,e,True); wire([at_(.02+.90*i/50,0) for i in range(51)],lambda t:.0100*(1-t)**.6+.0028,VEIN,e)
    for k in range(ribs):
        t0=.16+.60*k/ribs; s_=1 if k%2 else -1; ln2=.20-.05*k/ribs; B=[(t0+ln2*u+.03*u*u,s_*.80*u**.9) for u in [i/16 for i in range(17)]]; wire([at_(a_,b_) for a_,b_ in B],lambda t:.0068*(1-t)**.7+.0022,VEIN,e)
wing(102,1.14,.150,.07,.03,8,6,.80); wing(47,1.20,.205,-.10,.03,8,7,.80); wing(-17,.70,.140,.06,-.02,5,4,1.1); wing(177,.50,.120,-.03,-.02,5,4,1.3)
def ball(x,y,z,r,par=root,h=2.5):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=64,ring_count=32,radius=r,location=(x,y,z)); o=bpy.context.object; o.parent=par; o.data.materials.append(LIGHT); objs.append(o); bpy.ops.object.shade_smooth()
    k=r*h; N_=48; me=bpy.data.meshes.new('h'); me.from_pydata([(0,0,0)]+[(math.cos(2*math.pi*i/N_),math.sin(2*math.pi*i/N_),0) for i in range(N_)],[],[(0,i+1,(i+1)%N_+1) for i in range(N_)]); o=bpy.data.objects.new('h',me); S.collection.objects.link(o); o.parent=par; o.location=(x,y,z+r*1.02 if par is root and r>.1 else z+r*.2); o.scale=(k,k,k); o.data.materials.append(HALO); HAL.append(o)
HAL=[]; ball(0,0,.10,.255,h=2.35)
# what it leaves behind in the air
for x,y,r in ((.10,-.335,.042),(.205,-.395,.024),(.015,-.445,.024),(-.035,-.50,.036),(.05,-.555,.019),(.12,-.65,.016)): ball(x,y,-.02,r)
glowlamp=bpy.data.lights.new('g','POINT'); glowlamp.energy=4; glowlamp.color=(1,.30,.24); glowlamp.shadow_soft_size=.2; g_=bpy.data.objects.new('g',glowlamp); g_.location=(-.15,-.17,.95); S.collection.objects.link(g_)
SOFT=[o for o in objs[mark:] if o.data.materials[0]!=LIGHT]; BARE=[o for o in objs[mark:] if o.data.materials[0]==LIGHT]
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
for o in SOFT: o.color=(.5,.5,.5,1)
for o in BARE: o.color=(0,1,0,1)
for o in bpy.data.objects:
    if o.type=='MESH' and o not in objs: o.hide_render=True
bpy.context.view_layer.material_override=m; S.cycles.samples=1; S.cycles.use_denoising=False; S.cycles.pixel_filter_type='BOX'; S.view_settings.view_transform='Raw'
S.render.resolution_x=S.render.resolution_y=2048; S.render.filepath=out+'_i.png'; bpy.ops.render.render(write_still=True)
