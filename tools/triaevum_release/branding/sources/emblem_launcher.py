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
NIGHT=mat('night',enamel([(.3,lin('070b22')),(.5,lin('121c48')),(.68,lin('27397e')),(.85,lin('4a63b4'))],2.2,.6,.10,0)); WING=mat('wing',wingmat); ORB=mat('orb',orb)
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
# ---- the light
GOLD=WIREGOLD
root=bpy.data.objects.new('fly',None); S.collection.objects.link(root); root.location=(.0,-.12,.34); root.rotation_euler=(math.radians(-8),math.radians(10),math.radians(-19)); root.scale=(1.04,)*3
def wing(deg,ln,w,bend,z,lift):
    a=math.radians(deg); u=Vector((math.cos(a),math.sin(a))); q=Vector((-u.y,u.x))
    P=bez(u*.17,u*ln*.42+q*bend*.5,u*ln*.75+q*bend,u*ln+q*bend*.35,60); half=lambda t:w*(math.sin(math.pi*t**.78)**.85*(1-.1*t))+.004
    e=bpy.data.objects.new('w',None); S.collection.objects.link(e); e.parent=root; e.rotation_euler=Matrix.Rotation(-math.radians(lift),3,Vector((q.x,q.y,0))).to_euler()
    a_,b_=framed(P,half,.055,z,WING,.0235,e)
    mid=[(p.x,p.y,z+.057) for p in P[2:-3]]; wire(mid,lambda t:.017*(1-t)**.7+.003,GOLD,e)
    for k in range(5):
        t0=.2+k*.125
        for s in(1,-1):
            i0=int(t0*59); L=[]
            for j in range(14):
                r=j/13; x=min(57.9,i0+r*10*ln+r*r*3); i=int(x); tt=x/59; d=(P[i+1]-P[i]).normalized(); v=s*.86*r; p=P[i].lerp(P[i+1],x-i); qq=p+Vector((-d.y,d.x))*half(tt)*v; L.append((qq.x,qq.y,z+.055*(1-v*v)+.003))
            wire(L,lambda t:.0115*(1-t)**.8+.002,GOLD,e)
wing(47,1.12,.205,.05,.03,9); wing(133,1.12,.205,-.05,.03,9); wing(-30,.70,.135,-.12,-.03,5); wing(210,.70,.135,.12,-.03,5)
for s_ in (1,-1):
    L=[]
    for i in range(70):
        t=i/69
        if t<.5: u=t/.5; x,y=.05+.01*u+.03*u*u,.19+.46*u
        else: u=(t-.5)/.5; g=math.pi-u*math.pi*2.5; q=.076*(1-u)**.7+.012; x,y=.09+.088+math.cos(g)*q,.65+math.sin(g)*q
        L.append((x*s_,y,.13+.10*t))
    wire(L,lambda t:.024-.009*t,GOLD,root)
bpy.ops.mesh.primitive_uv_sphere_add(segments=64,ring_count=32,radius=.205,location=(0,0,.10)); o=bpy.context.object; o.parent=root; o.data.materials.append(ORB); objs.append(o); bpy.ops.object.shade_smooth()
wire([(.212*math.cos(2*math.pi*i/64),.212*math.sin(2*math.pi*i/64),.115) for i in range(64)],.026,GOLD,root,True)
# small lights drifting up behind it
for x,y,r in ((-.20,-.50,.027),(-.07,-.62,.018),(.045,-.47,.014)):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=12,radius=r,location=(x,y,-.06)); o=bpy.context.object; o.data.materials.append(ORB); objs.append(o); bpy.ops.object.shade_smooth()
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
bpy.context.view_layer.material_override=m; S.cycles.samples=1; S.cycles.use_denoising=False; S.cycles.pixel_filter_type='BOX'; S.view_settings.view_transform='Raw'
S.render.resolution_x=S.render.resolution_y=2048; S.render.filepath=out+'_i.png'; bpy.ops.render.render(write_still=True)
