import sys
src=open(__file__.replace('scene.py','emblem.py'),encoding='utf-8').read()
exec(src.split('# the night between the trees')[0])            # materials and wire work of the emblem
W2,H2=1672/941,1; FX,FY=(.77-.5)*2*W2,.10                      # the light stands where the launcher keeps its middle
def far(a,b,c,d): return enamel([(.28,lin(a)),(.45,lin(b)),(.62,lin(c)),(.82,lin(d))],2.6,.35,None,.6)
BARK2=mat('bark2',far('06231f','0c4238','17664f','3f8f69')); BARK3=mat('bark3',far('0b1838','14305a','1f4c72','3f7a8c'))
LEAF=mat('leaf',enamel([(.25,lin('0c3f2c')),(.45,lin('1d7348')),(.62,lin('5fa64c')),(.82,lin('c9d873'))],3.6)); LEAF2=mat('leaf2',far('07282a','0d463f','1b6a55','4a9a6a'))
MOSS=mat('moss',enamel([(.25,lin('0a2a22')),(.45,lin('14513f')),(.62,lin('2f7d4a')),(.82,lin('8fb35a'))],3.0,.75,None,0))
def sky(n,o):
    # night blue, warmed by the light: rays of paler glass run outwards from it
    c=n.nodes.new('ShaderNodeTexCoord'); v=n.nodes.new('ShaderNodeVectorMath'); v.operation='SUBTRACT'; v.inputs[1].default_value=(FX,FY,-1); n.links.new(c.outputs['Object'],v.inputs[0])
    l=n.nodes.new('ShaderNodeVectorMath'); l.operation='LENGTH'; n.links.new(v.outputs[0],l.inputs[0]); sx=n.nodes.new('ShaderNodeSeparateXYZ'); n.links.new(v.outputs[0],sx.inputs[0])
    cb=n.nodes.new('ShaderNodeVectorMath'); cb.operation='NORMALIZE'; n.links.new(v.outputs[0],cb.inputs[0]); t=n.nodes.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value=5; t.inputs['Detail'].default_value=3; n.links.new(cb.outputs[0],t.inputs['Vector'])
    f=n.nodes.new('ShaderNodeMath'); f.operation='MULTIPLY_ADD'; n.links.new(t.outputs[0],f.inputs[0]); f.inputs[1].default_value=-.42; n.links.new(l.outputs['Value'],f.inputs[2])
    g=n.nodes.new('ShaderNodeMath'); g.operation='MULTIPLY_ADD'; n.links.new(noise(n,3,8,.7,1),g.inputs[0]); g.inputs[1].default_value=.22; n.links.new(f.outputs[0],g.inputs[2])
    k=ramp(n,g.outputs[0],[(0,lin('c4f6ff')),(.12,lin('62cdf6')),(.26,lin('2c8fd6')),(.42,lin('1f5fa8')),(.58,lin('1d3c7a')),(.78,lin('141d4c'))])
    e=n.nodes.new('ShaderNodeEmission'); n.links.new(k,e.inputs[0]); e.inputs[1].default_value=.95; n.links.new(e.outputs[0],o.inputs[0])
SKY=mat('sky',sky)
me=bpy.data.meshes.new('d'); me.from_pydata([(-2,-1.2,-1),(2,-1.2,-1),(2,1.2,-1),(-2,1.2,-1)],[],[(0,1,2,3)]); add(bpy.data.objects.new('d',me),SKY)
def trunk(x,w,z,m,rim,lean=0,bow=0,grain=4,seed=0,roots=True,low=-1.0,knot=None):
    q=random.Random(seed); ph=q.random()*6
    P=[Vector((x+lean*t+bow*math.sin(math.pi*t)+.012*math.sin(11*t+ph),low+(2.25+(-1.0-low))*t)) for t in [i/89 for i in range(90)]]
    half=lambda t:w*(1+.9*math.exp(-t*11)+.35*max(0,t-.72)**1.2*3)*(1+.035*math.sin(17*t+ph))
    dome=min(.11,w*.8); framed(P,half,dome,z,m,rim)
    def on(t,v): j=min(88,int(t*89)); p=P[j].lerp(P[j+1],t*89-j); d=(P[j+1]-P[j]).normalized(); c=p+Vector((-d.y,d.x))*half(t)*v; return (c.x,c.y,z+dome*(1-v*v)+.003)
    for k in range(grain):
        t0=q.uniform(.02,.62); t1=t0+q.uniform(.16,.34); v=(-.7+1.4*(k+.5)/grain)+q.uniform(-.1,.1)
        if knot and abs(v-knot[1])<.42: t0,t1=(t0,min(t1,knot[0]-.05)) if t0<knot[0]-.12 else (knot[0]+.06,max(t1,knot[0]+.2))
        wire([on(t0+(t1-t0)*i/29,v+.10*math.sin(i*.22+k+ph)) for i in range(30)],lambda t:rim*.55*math.sin(math.pi*t)**.8+.0004)
    if knot:
        for s in (1,.45): wire([on(knot[0]+.050*s*math.cos(b)+.012*s*math.sin(b),knot[1]+.24*s*math.sin(b)) for b in [2*math.pi*i/40 for i in range(40)]],rim*.5,cyc=True)
def leaf(p,ang,ln,w,z,m,rim,veins=4):
    a=math.radians(ang); u=Vector((math.cos(a),math.sin(a))); n_=Vector((-u.y,u.x)); p=Vector(p); P=bez(p,p+u*ln*.4+n_*ln*.10,p+u*ln*.75+n_*ln*.12,p+u*ln,36); half=lambda t:w*(math.sin(math.pi*t**.75)**.9)+.002
    framed(P,half,.02,z,m,rim); wire([(c.x,c.y,z+.022) for c in P[:-2]],lambda t:rim*.8*(1-t)**.7+.001)
    for k in range(veins):
        i0=int(6+k*5.4)
        for s in(1,-1):
            L=[]
            for j in range(8):
                r=j/7; i=min(34,int(i0+r*6)); d=(P[i+1]-P[i]).normalized(); v=s*.85*r; c=P[i]+Vector((-d.y,d.x))*half(i/35)*v; L.append((c.x,c.y,z+.02*(1-v*v)+.002))
            wire(L,lambda t:rim*.5*(1-t)+.0006)
def ground(ys,x0,x1,z,m,rim,depth=.5):
    N=120; top=[(x0+(x1-x0)*i/(N-1),ys(x0+(x1-x0)*i/(N-1))) for i in range(N)]; V=[];F=[]
    for x,y in top: V+=[(x,y,z),(x,y-.05,z+.05),(x,y-.16,z+.075),(x,y-depth,z+.08)]
    for i in range(N-1):
        for j in range(3): a=i*4+j; F.append((a,a+1,a+5,a+4))
    me=bpy.data.meshes.new('g'); me.from_pydata(V,[],F); [setattr(f,'use_smooth',True) for f in me.polygons]; add(bpy.data.objects.new('g',me),m); wire([(x,y,z+.005) for x,y in top],rim)
    g=random.Random(int(z*100)+7)
    for k in range(0):
        a=x0+(x1-x0)*(k+g.random())/9; y0=ys(a)-g.uniform(.03,.16)
        for d in (-.028,-.010,.012,.030): h=g.uniform(.035,.075); wire([(a+d*(.4+1.3*u*u),y0+h*u,z+.09) for u in [i/11 for i in range(12)]],lambda t:rim*.5*(1-t)**.7+.0005)
# far trees, against the light
for x,w,l,b,s in ((-1.55,.045,.05,.02,1),(-1.12,.06,-.04,.03,2),(-.62,.05,.06,-.02,3),(-.18,.055,-.03,.02,4),(.30,.05,.05,.02,5),(.66,.034,-.03,.015,6),(1.24,.036,.04,-.015,7),(1.47,.05,-.05,.02,8)): trunk(x,w,-.8,BARK3,.006,l,b,2,s)
ground(lambda x:-.44+.05*math.sin(2.1*x+.6)+.02*math.sin(6*x),-2,2,-.62,mat('g3',enamel([(.28,lin('0b1838')),(.45,lin('17384a')),(.62,lin('2f6450')),(.82,lin('7a9a5a'))],2.6,.8,None,0)),.008)
for x,w,l,b,s,k in ((-1.36,.095,.08,-.04,11,None),(-.36,.085,-.06,.05,12,None),(.44,.075,-.10,.05,13,None),(1.57,.085,.06,-.07,14,None)): trunk(x,w,-.45,BARK2,.010,l,b,5,s,knot=k)
ground(lambda x:-.60+.06*math.sin(1.7*x+2.2)+.025*math.sin(5*x+1),-2,2,-.28,MOSS,.011)
# the two near trees make the doorway the light stands in
trunk(-1.02,.20,-.1,BARK,.017,-.16,.09,9,21,knot=(.60,.20)); trunk(.02,.13,-.05,BARK,.016,.12,-.09,7,22); trunk(1.84,.19,-.05,BARK,.017,-.10,-.14,9,23,knot=(.36,.30))
ground(lambda x:-.80+.05*math.sin(2.3*x-.4)+.02*math.sin(7*x),-2,2,.10,MOSS,.014)
q=random.Random(9)
# leaves of the roof, thickest at the trees and open above the light
for i in range(84):
    x=-1.95+3.9*i/83+q.uniform(-.03,.03); open_=math.exp(-((x-FX)/.34)**2); near=i%2; y=1.06+(.09*q.random() if near else -.10*q.random())+.20*open_
    leaf((x,y),-90+q.uniform(-34,34)+22*(1 if x<FX else -1)*open_,q.uniform(.20,.40)*(1-.45*open_),q.uniform(.042,.07),.30 if near else .18,LEAF if near else LEAF2,.0085)
# ferns at the feet of the trees
for x,sp in ((-1.62,1),(-.55,1),(.20,.8),(.42,.6),(1.50,.8),(1.66,1)):
    for a in (-52,-26,0,26,52): leaf((x+a*.0006,-.92),90-a+q.uniform(-7,7),q.uniform(.22,.34)*sp*(1-abs(a)/170),.042*sp,.24+.001*abs(a),LEAF,.0075,3)
# the fairy of the emblem
exec(src.split('# ---- the fairy')[1].split('\n',1)[1].split('# ---- camera and lights')[0]); root.location=(FX,FY,.40); root.scale=(.36,)*3; bpy.data.objects.remove(g_)
q=random.Random(10)
for i in range(26):
    a=q.uniform(0,6.28); d=q.uniform(.20,.85)*(1 if i%3 else 1.7); x,y=FX+math.cos(a)*d,FY+math.sin(a)*d*.8
    if abs(x)>1.7 or y<-.75: continue
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16,ring_count=8,radius=q.uniform(.0035,.0095),location=(x,y,.2)); o=bpy.context.object; o.data.materials.append(ORB); objs.append(o)
# ---- camera and lights
c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=2*W2; co=bpy.data.objects.new('c',c); co.location=(0,0,6); S.collection.objects.link(co); S.camera=co
def lamp(loc,e,col,size): l=bpy.data.lights.new('p','POINT'); l.energy=e; l.color=col; l.shadow_soft_size=size; b=bpy.data.objects.new('p',l); b.location=loc; S.collection.objects.link(b)
lamp((FX,FY,1.15),22,(.42,.80,1),.14); lamp((FX,FY,-.45),9,(.3,.72,1),.1)
def area(loc,size,e,col): l=bpy.data.lights.new('a','AREA'); l.energy=e; l.size=size; l.color=col; b=bpy.data.objects.new('a',l); b.location=loc; b.rotation_euler=(-Vector(loc)).to_track_quat('-Z','Y').to_euler(); S.collection.objects.link(b)
area((-2.5,3,4),2.5,34,(.55,.70,1)); area((2.5,2.5,3.5),1.5,40,(.95,.95,.9))
W=bpy.data.worlds.new('w'); S.world=W; W.use_nodes=True; W.node_tree.nodes['Background'].inputs[0].default_value=(.10,.13,.22,1); W.node_tree.nodes['Background'].inputs[1].default_value=.55
S.render.engine='CYCLES'; S.cycles.device='CPU'; S.render.threads_mode='FIXED'; S.render.threads=11; S.cycles.samples=SPP; S.cycles.use_denoising=True; S.cycles.max_bounces=4
S.render.resolution_x=RES; S.render.resolution_y=round(RES*941/1672); S.view_settings.view_transform='Standard'; S.render.image_settings.file_format='PNG'; S.render.filepath=out+'_c.png'; bpy.ops.render.render(write_still=True)
m=mat('id',lambda n,o:(lambda i,e:(n.links.new(i.outputs['Color'],e.inputs[0]),n.links.new(e.outputs[0],o.inputs[0])))(n.nodes.new('ShaderNodeObjectInfo'),n.nodes.new('ShaderNodeEmission')))
for o in objs: o.color=(R.random(),R.random(),R.random(),1)
for o in SOFT: o.color=(.5,.5,.5,1)
for o in BARE: o.color=(0,1,0,1)
for o in bpy.data.objects:
    if o.type=='MESH' and o not in objs: o.hide_render=True
bpy.context.view_layer.material_override=m; S.cycles.samples=1; S.cycles.use_denoising=False; S.cycles.pixel_filter_type='BOX'; S.view_settings.view_transform='Raw'; S.render.filepath=out+'_i.png'; bpy.ops.render.render(write_still=True)
