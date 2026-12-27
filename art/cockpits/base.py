import bpy, math, random, sys
from mathutils import Vector, Matrix, Euler
random.seed(4)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene; col=sc.collection
def P(u,v,d): return Vector(((u-.5)*d/.5556, d, (.5-v)*d/.9877))   # point vu à l'écran en (u,v), à la distance d
# ---------- matières
def mat(name,color,rough=.5,metal=0,wear=0,dust=0,grain=.15,gscale=400,edge=(.32,.31,.29),spec=.5,emit=None,estr=0,mottle=.25):
    m=bpy.data.materials.new(name); m.use_nodes=True; n=m.node_tree; N=n.nodes; L=n.links; N.clear()
    out=N.new('ShaderNodeOutputMaterial'); b=N.new('ShaderNodeBsdfPrincipled'); L.new(b.outputs[0],out.inputs[0])
    b.inputs['Metallic'].default_value=metal; b.inputs['Specular IOR Level'].default_value=spec
    if emit: b.inputs['Emission Color'].default_value=(*emit,1); b.inputs['Emission Strength'].default_value=estr
    tc=N.new('ShaderNodeTexCoord'); geo=N.new('ShaderNodeNewGeometry')
    def noise(s,d=6,r=.6):
        t=N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value=s; t.inputs['Detail'].default_value=d; t.inputs['Roughness'].default_value=r; L.new(geo.outputs['Position'],t.inputs['Vector']); return t.outputs[0]
    def ramp(x,a,b_):
        r=N.new('ShaderNodeMapRange'); r.inputs[1].default_value=a; r.inputs[2].default_value=b_; L.new(x,r.inputs[0]); return r.outputs[0]
    def mix(f,a,b_):
        x=N.new('ShaderNodeMix'); x.data_type='RGBA'; 
        if isinstance(f,float): x.inputs[0].default_value=f
        else: L.new(f,x.inputs[0])
        for i,c in ((6,a),(7,b_)):
            if isinstance(c,tuple): x.inputs[i].default_value=(*c,1)
            else: L.new(c,x.inputs[i])
        return x.outputs[2]
    def mth(op,a,b_):
        x=N.new('ShaderNodeMath'); x.operation=op; x.use_clamp=True
        for i,c in enumerate((a,b_)):
            if isinstance(c,(int,float)): x.inputs[i].default_value=c
            else: L.new(c,x.inputs[i])
        return x.outputs[0]
    c=mix(ramp(noise(38),.3,.75),tuple(x*(1-mottle) for x in color),tuple(min(1,x*(1+mottle)) for x in color))
    ro=ramp(noise(22),.2,.8); rm=N.new('ShaderNodeMapRange'); L.new(ro,rm.inputs[0]); rm.inputs[3].default_value=max(.05,rough-.12); rm.inputs[4].default_value=min(1,rough+.12); ro=rm.outputs[0]
    if wear:
        bv=N.new('ShaderNodeBevel'); bv.samples=4; bv.inputs[0].default_value=.004
        dt=N.new('ShaderNodeVectorMath'); dt.operation='DOT_PRODUCT'; L.new(bv.outputs[0],dt.inputs[0]); L.new(geo.outputs['Normal'],dt.inputs[1])
        e=ramp(dt.outputs['Value'],.985,.90); w=mth('MULTIPLY',e,ramp(noise(45,8,.7),.62-wear*.25,.72-wear*.2))
        sp=ramp(noise(70,10,.75),.74-wear*.05,.76-wear*.05); w=mth('ADD',w,sp)
        c=mix(w,c,edge); L.new(mth('MULTIPLY',w,.85),b.inputs['Metallic'])
    if dust:
        sx=N.new('ShaderNodeSeparateXYZ'); L.new(geo.outputs['Normal'],sx.inputs[0]); up=ramp(sx.outputs[2],.2,.95)
        du=mth('MULTIPLY',mth('MULTIPLY',up,ramp(noise(14,8,.7),.35,.7)),dust); c=mix(du,c,(.36,.28,.19)); ro=mth('ADD',ro,mth('MULTIPLY',du,.4))
    L.new(c,b.inputs['Base Color']); L.new(ro,b.inputs['Roughness'])
    if grain:
        bp=N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=grain; bp.inputs['Distance'].default_value=.001; L.new(noise(gscale,3),bp.inputs['Height']); L.new(bp.outputs[0],b.inputs['Normal'])
    return m
VERT=mat('vert',(.050,.064,.033),.5,wear=1.3,dust=.22,grain=.3,mottle=.2); SABLE=mat('sable',(.21,.155,.09),.55,wear=1.1,dust=.3,grain=.3,mottle=.2)
GRIS=mat('gris',(.045,.05,.054),.5,wear=1.1,dust=.15,grain=.3,mottle=.18); NOIR=mat('noir',(.018,.018,.019),.5,wear=.5,dust=.2); PLAST=mat('plast',(.022,.022,.023),.62,grain=.5,gscale=900,dust=.25)
CAOUT=mat('caout',(.012,.012,.012),.8,grain=.35,dust=.25); ACIER=mat('acier',(.42,.41,.39),.35,1,grain=.08); SOMBRE=mat('sombre',(.09,.09,.085),.4,1); CADRAN=mat('cadran',(.008,.009,.009),.7,grain=0)
TOLE=mat('tole',(.10,.10,.095),.45,.8,wear=1.3,dust=.4,grain=.3,mottle=.4)
CUIR=mat('cuir',(.02,.018,.016),.6,grain=.8,gscale=260,dust=.15); TOILE=mat('toile',(.10,.10,.065),.95,grain=.9,gscale=1200); GLARE=mat('glare',(.012,.012,.013),.95,grain=.6,gscale=1500,dust=.45)
ROUGE=mat('rouge',(.42,.02,.012),.4,wear=.3); JAUNE=mat('jaune',(.62,.36,.02),.45,wear=.4)
def emi(name,c,s): return mat(name,(c[0]*.5,c[1]*.5,c[2]*.5),.5,emit=c,estr=s,grain=0,mottle=0)
BLANC=emi('blanc',(.85,.86,.78),.35); ORANGE=emi('orange',(1,.36,.04),.9); LVERT=emi('lvert',(.12,1,.3),1.1); LROUGE=emi('lrouge',(1,.05,.02),1.6); LAMBRE=emi('lambre',(1,.45,.03),1.4); LBLEU=emi('lbleu',(.2,.6,1),1.)
CIEL=emi('ciel',(.07,.22,.42),.35); TERRE=emi('terre',(.22,.10,.035),.35); ECRAN=mat('ecran',(.004,.007,.006),.18,grain=0,emit=(.02,.07,.045),estr=.25)
def verre(name,amount=.05,tint=(1,1,1),dirt=.06):
    m=bpy.data.materials.new(name); m.use_nodes=True; n=m.node_tree; N=n.nodes; L=n.links; N.clear(); o=N.new('ShaderNodeOutputMaterial')
    t=N.new('ShaderNodeBsdfTransparent'); t.inputs[0].default_value=(*tint,1); g=N.new('ShaderNodeBsdfGlossy'); g.inputs['Roughness'].default_value=.03; d=N.new('ShaderNodeBsdfDiffuse'); d.inputs[0].default_value=(.5,.45,.36,1)
    fr=N.new('ShaderNodeFresnel'); fr.inputs[0].default_value=1.35; k=N.new('ShaderNodeMath'); k.operation='MULTIPLY'; k.inputs[1].default_value=amount*10; L.new(fr.outputs[0],k.inputs[0])
    a=N.new('ShaderNodeMixShader'); L.new(k.outputs[0],a.inputs[0]); L.new(t.outputs[0],a.inputs[1]); L.new(g.outputs[0],a.inputs[2])
    geo=N.new('ShaderNodeNewGeometry'); z=N.new('ShaderNodeTexNoise'); z.inputs['Scale'].default_value=11; z.inputs['Detail'].default_value=12; z.inputs['Roughness'].default_value=.75; L.new(geo.outputs['Position'],z.inputs['Vector'])
    r=N.new('ShaderNodeMapRange'); r.inputs[1].default_value=.48; r.inputs[2].default_value=.8; r.inputs[4].default_value=dirt; L.new(z.outputs[0],r.inputs[0])
    b=N.new('ShaderNodeMixShader'); L.new(r.outputs[0],b.inputs[0]); L.new(a.outputs[0],b.inputs[1]); L.new(d.outputs[0],b.inputs[2]); L.new(b.outputs[0],o.inputs[0]); return m
VITRE=verre('vitre',.03); VCAD=verre('vcad',.10,dirt=.05); HUDV=verre('hudv',.05,(.80,.95,.86),.02)
# ---------- formes ; F : repère d'un panneau (origine, x à droite, y vers le haut du panneau, z vers le pilote)
class F:
    def __init__(s,o,tilt=0,yaw=0,roll=0): s.m=Matrix.Translation(o)@Euler((0,0,math.radians(yaw))).to_matrix().to_4x4()@Euler((math.radians(90-tilt),0,0)).to_matrix().to_4x4()@Euler((0,0,math.radians(roll))).to_matrix().to_4x4()
    def at(s,x,y,z=0): return s.m@Matrix.Translation((x,y,z))
W=F(Vector((0,0,0)),90)   # repère du monde
W.m=Matrix.Identity(4)
def obj(me,M,mt,bev=0,smooth=True,seg=3):
    o=bpy.data.objects.new('o',me); col.objects.link(o); o.matrix_world=M; me.materials.append(mt)
    if smooth:
        for p in me.polygons: p.use_smooth=True
    if bev:
        b=o.modifiers.new('b','BEVEL'); b.width=bev; b.segments=seg; b.limit_method='ANGLE'; b.harden_normals=True
    return o
def box(f,x,y,z,l,h,e,mt,bev=.003,rot=0):
    """centre x,y ; posé de z à z+e ; l large, h haut"""
    me=bpy.data.meshes.new('b'); v=[(sx*l/2,sy*h/2,sz) for sz in (0,e) for sy in (-1,1) for sx in (-1,1)]
    me.from_pydata(v,[],[(0,2,3,1),(4,5,7,6),(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5)]); M=f.at(x,y,z)@Euler((0,0,math.radians(rot))).to_matrix().to_4x4(); return obj(me,M,mt,min(bev,l*.45,h*.45,e*.45))
def prism(f,pts,z,e,mt,bev=.003,holes=()):
    """contour extrudé, avec trous"""
    cu=bpy.data.curves.new('p','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'; cu.extrude=max(1e-4,e/2-bev); cu.bevel_depth=bev; cu.bevel_resolution=2; cu.resolution_u=1
    for q in (pts,*holes):
        s=cu.splines.new('POLY'); s.points.add(len(q)-1)
        for i,p in enumerate(q): s.points[i].co=(p[0],p[1],0,1)
        s.use_cyclic_u=True
    o=bpy.data.objects.new('p',cu); col.objects.link(o); o.matrix_world=f.at(0,0,z+e/2); cu.materials.append(mt); return o
def rr(x,y,l,h,r,n=6):
    q=[]
    for cx,cy,a in ((x+l/2-r,y+h/2-r,0),(x-l/2+r,y+h/2-r,90),(x-l/2+r,y-h/2+r,180),(x+l/2-r,y-h/2+r,270)):
        for i in range(n+1): t=math.radians(a+90*i/n); q.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return q
def cyl(f,x,y,z,r,e,mt,bev=.001,n=40,r2=None,M=None):
    r2=r if r2 is None else r2; v=[(r*math.cos(2*math.pi*i/n),r*math.sin(2*math.pi*i/n),0) for i in range(n)]+[(r2*math.cos(2*math.pi*i/n),r2*math.sin(2*math.pi*i/n),e) for i in range(n)]
    me=bpy.data.meshes.new('c'); me.from_pydata(v,[],[tuple(range(n))[::-1],tuple(range(n,2*n))]+[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)]); return obj(me,f.at(x,y,z) if M is None else M,mt,bev)
def tor(f,x,y,z,R,r,mt,n=64,k=16,arc=None):
    v=[];q=[]
    for i in range(n):
        a=2*math.pi*i/n
        for j in range(k): b=2*math.pi*j/k; v.append(((R+r*math.cos(b))*math.cos(a),(R+r*math.cos(b))*math.sin(a),r*math.sin(b)))
    for i in range(n):
        for j in range(k): q.append((i*k+j,((i+1)%n)*k+j,((i+1)%n)*k+(j+1)%k,i*k+(j+1)%k))
    me=bpy.data.meshes.new('t'); me.from_pydata(v,[],q); return obj(me,f.at(x,y,z),mt)
def tube(pts,r,mt,cyc=False,smooth=True,prof=None):
    cu=bpy.data.curves.new('t','CURVE'); cu.dimensions='3D'; cu.bevel_depth=r; cu.bevel_resolution=6; cu.resolution_u=10; cu.use_fill_caps=True
    s=cu.splines.new('BEZIER' if smooth else 'POLY')
    if smooth:
        s.bezier_points.add(len(pts)-1)
        for b,p in zip(s.bezier_points,pts): b.co=p; b.handle_left_type=b.handle_right_type='AUTO'
    else:
        s.points.add(len(pts)-1)
        for b,p in zip(s.points,pts): b.co=(*p,1)
    s.use_cyclic_u=cyc
    if prof: cu.bevel_mode='OBJECT'; cu.bevel_object=prof
    o=bpy.data.objects.new('t',cu); col.objects.link(o); cu.materials.append(mt); return o
def profil(l,h,r):
    cu=bpy.data.curves.new('pr','CURVE'); cu.dimensions='2D'; s=cu.splines.new('POLY'); q=rr(0,0,l,h,r,5); s.points.add(len(q)-1)
    for b,p in zip(s.points,q): b.co=(*p,0,1)
    s.use_cyclic_u=True; o=bpy.data.objects.new('pr',cu); col.objects.link(o); o.hide_render=True; return o
FONT=bpy.data.fonts.load('/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf') if __import__('os').path.exists('/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Bold.ttf') else None
def txt(f,x,y,z,s,t,mt=None):
    c=bpy.data.curves.new('x','FONT'); c.body=t; c.size=s; c.align_x='CENTER'; c.align_y='CENTER'; c.extrude=.0002
    if FONT: c.font=FONT
    o=bpy.data.objects.new('x',c); col.objects.link(o); o.matrix_world=f.at(x,y,z); c.materials.append(mt or BLANC); return o
def vis(f,x,y,z=0,r=.004): cyl(f,x,y,z,r,.0018,SOMBRE,.0005,20); box(f,x,y,z+.0014,r*1.5,r*.28,.0006,NOIR,0,random.uniform(0,180))
def boulon(f,x,y,z=0,r=.009,mt=None): cyl(f,x,y,z,r*1.45,.0015,mt or SOMBRE,.0005,28); cyl(f,x,y,z+.0015,r,.006,mt or SOMBRE,.0012,6)
def cadran(f,x,y,r,a,label='',z=0,unit=9,zone=None,mt=BLANC,cadre=None,nums=True):
    tor(f,x,y,z+.004,r*1.10,r*.10,cadre or NOIR); cyl(f,x,y,z,r*1.05,.002,CADRAN,0)
    for i in range(unit*4-3):
        t=math.radians(225-270*i/(unit*4-4)); g=i%4==0; R=r*(.84 if g else .88); box(f,x+R*math.cos(t),y+R*math.sin(t),z+.0021,r*(.17 if g else .09),r*(.035 if g else .018),.0003,mt,0,math.degrees(t))
        if g and nums and r>.024: txt(f,x+r*.62*math.cos(t),y+r*.62*math.sin(t),z+.0022,r*.2,str(i//4*10),mt)
    if zone:
        for i in range(14): t=math.radians(zone[0]+(zone[1]-zone[0])*i/13); box(f,x+r*.96*math.cos(t),y+r*.96*math.sin(t),z+.0022,r*.05,r*.09,.0003,zone[2],0,math.degrees(t))
    if label: txt(f,x,y-r*.42,z+.0022,r*.19,label,mt)
    t=math.radians(a); box(f,x+r*.3*math.cos(t),y+r*.3*math.sin(t),z+.004,r*.95,r*.05,.0006,ORANGE if mt is BLANC else BLANC,0,a); cyl(f,x,y,z+.003,r*.1,.003,NOIR,.0005,20); cyl(f,x,y,z+.0065,r*1.02,.0006,VCAD,0)
def horizon(f,x,y,r,z=0,roll=8):
    tor(f,x,y,z+.004,r*1.10,r*.10,NOIR); a=math.radians(roll); n=40
    for s,mt in ((0,CIEL),(1,TERRE)): prism(f,[(x+r*1.02*math.cos(a+math.pi*(s+i/n)),y+r*1.02*math.sin(a+math.pi*(s+i/n))) for i in range(n+1)],z+.0005,.0006,mt,0)
    box(f,x,y,z+.0014,r*2,r*.03,.0004,BLANC,0,roll)
    for k,l in ((.25,.35),(.5,.6),(-.25,.35),(-.5,.6)): box(f,x-math.sin(a)*r*k,y+math.cos(a)*r*k,z+.0014,r*l,r*.025,.0003,BLANC,0,roll)
    box(f,x-r*.45,y,z+.003,r*.4,r*.06,.0006,ORANGE,0); box(f,x+r*.45,y,z+.003,r*.4,r*.06,.0006,ORANGE,0); cyl(f,x,y,z+.003,r*.05,.0006,ORANGE,0,12); cyl(f,x,y,z+.0065,r*1.02,.0006,VCAD,0)
def bascule(f,x,y,z=0,s=1,up=True,mt=None):
    cyl(f,x,y,z,.006*s,.003*s,SOMBRE,.0006,6); cyl(f,x,y,z+.003*s,.0042*s,.003*s,ACIER,.0004,20); M=f.at(x,y,z+.005*s)@Euler((math.radians(-28 if up else 28),0,0)).to_matrix().to_4x4(); cyl(f,0,0,0,.0016*s,.013*s,mt or ACIER,.0006,16,.0026*s,M)
def bouton(f,x,y,z=0,r=.009,a=40):
    cyl(f,x,y,z,r*1.25,.002,NOIR,.0005); cyl(f,x,y,z+.002,r,.011,PLAST,.0015,18,r*.88); box(f,x+math.cos(math.radians(a))*r*.45,y+math.sin(math.radians(a))*r*.45,z+.0128,r*.8,r*.14,.0005,BLANC,0,a)
def voyant(f,x,y,mt,z=0,r=.005): cyl(f,x,y,z,r*1.35,.003,SOMBRE,.0006,24); cyl(f,x,y,z+.002,r,.003,mt,.0012,20,r*.8)
def mfd(f,x,y,l,h,z=0,page=0,touches=5):
    b=.017; prism(f,rr(x,y,l+2*b,h+2*b,.008),z,.012,PLAST,.0015,[rr(x,y,l,h,.003)[::-1]]); box(f,x,y,z+.001,l+.002,h+.002,.004,ECRAN,0); w=z+.0052
    for i in range(touches):
        k=(i+.5)/touches-.5
        for sx,sy in ((k*l,h/2+b*.55),(k*l,-h/2-b*.55)): box(f,x+sx,y+sy,z+.011,.010,.0075,.003,GRIS,.001)
        for sx in (-1,1): box(f,x+sx*(l/2+b*.55),y+k*h,z+.011,.0075,.010,.003,GRIS,.001)
    vert=LVERT; t=.0008
    if page==0:   # radar
        for R in (.25,.5,.75):
            q=[f.at(x+R*l*.62*math.cos(a),y-h*.4+R*h*1.1*math.sin(a),w)@Vector((0,0,0)) for a in [math.radians(35+110*i/20) for i in range(21)]]; tube(q,t*.6,vert,smooth=False)
        for a in (35,62,90,118,145): a=math.radians(a); tube([f.at(x,y-h*.4,w).translation,f.at(x+l*.5*math.cos(a),y-h*.4+h*.86*math.sin(a),w).translation],t*.5,vert,smooth=False)
        for px,py,mt in ((-.2,.18,LAMBRE),(.13,.05,LAMBRE),(.24,.27,LROUGE),(-.05,-.1,vert)): box(f,x+px*l,y+py*h,w,l*.035,l*.035,.0004,mt,0,45)
        txt(f,x-l*.38,y+h*.42,w,h*.085,'RDR',vert); txt(f,x+l*.38,y+h*.42,w,h*.085,'20 KM',vert)
    elif page==1: # moteurs
        for i,(v,mt) in enumerate(((.7,vert),(.66,vert),(.45,LAMBRE),(.82,vert),(.3,vert))):
            px=x+(i-2)*l*.18; box(f,px,y-h*.02,w,l*.09,h*.62,.0002,CADRAN,0); box(f,px,y-h*.33+h*.31*v,w+.0002,l*.07,h*.62*v,.0003,mt,0); txt(f,px,y-h*.41,w,h*.075,('N1','N2','TGT','NR','OIL')[i],vert); txt(f,px,y+h*.36,w,h*.075,str(int(v*100)),vert)
    else:         # carte
        for q in (((-.45,-.2),(-.2,.0),(.05,-.05),(.3,.25),(.45,.3)),((-.3,-.45),(-.2,.0),(-.1,.42)),((.05,-.05),(.2,-.42))): tube([f.at(x+a*l,y+b_*h,w).translation for a,b_ in q],t*.7,vert)
        for px,py,mt in ((-.3,.2,LBLEU),(-.34,.1,LBLEU),(.3,-.1,LROUGE),(.36,-.2,LROUGE),(0,0,LAMBRE)): box(f,x+px*l,y+py*h,w,l*.04,l*.03,.0004,mt,0)
        txt(f,x,y+h*.42,w,h*.085,'GRID 38S MB 412',vert)
    cyl(f,x-l/2-b*.4,y-h/2-b*.4,z+.011,.005,.006,PLAST,.001,16); box(f,x,y,z+.006,l,h,.0005,VCAD,0)
def cable(a,b,sag=.05,r=.0045,mt=None,n=4):
    q=[a.lerp(b,i/n)+Vector((0,0,-sag*math.sin(math.pi*i/n)))+Vector((random.uniform(-1,1)*.004,random.uniform(-1,1)*.004,0)) for i in range(n+1)]; return tube(q,r,mt or CAOUT)
def spirale(a,b,R=.007,r=.0022,turns=26,sag=.06):
    q=[];n=turns*12; d=(b-a).normalized(); u=d.cross(Vector((0,1,0))).normalized(); w=d.cross(u)
    for i in range(n+1): t=i/n; g=2*math.pi*turns*t; q.append(a.lerp(b,t)+Vector((0,0,-sag*math.sin(math.pi*t)))+u*R*math.cos(g)+w*R*math.sin(g))
    return tube(q,r,CAOUT,smooth=False)

G,D_=-1,1
def paroi(x,z0,z1,y0,y1,mt,trous=(),e=.03):
    """cloison verticale de côté, vue de l'intérieur ; coordonnées (y, z)"""
    s=1 if x>0 else -1; f=F(Vector((x,0,0)),0,90*-s if s>0 else 90)
    k=-1 if s>0 else 1
    prism(f,[(k*a,c) for a,c in ((y0,z0),(y1,z0),(y1,z1),(y0,z1))],-e,e,mt,.004,[rr(k*(q[0]+q[1])/2,(q[2]+q[3])/2,q[1]-q[0],q[3]-q[2],q[4])[::-1] for q in trous])
    for q in trous: tube([f.at(a,c,.0).translation for a,c in rr(k*(q[0]+q[1])/2,(q[2]+q[3])/2,q[1]-q[0],q[3]-q[2],q[4])],.009,CAOUT,True,False)
    f.k=k; return f
SOL=F(Vector((0,0,-.88)),90); SOL.m=Matrix.Translation((0,0,-.88))
def plafond(z): f=F(Vector((0,0,z))); f.m=Matrix.Translation((0,0,z))@Euler((math.pi,0,0)).to_matrix().to_4x4(); return f   # y inversé
def strie(x0,x1,y0,y1,z=0):
    for i in range(int((x1-x0)/.055)):
        for j in range(int((y1-y0)/.055)): box(SOL,x0+.03+i*.055,y0+.03+j*.055,z,.032,.006,.003,TOLE,.001,45 if (i+j)%2 else -45)
def siege(x,mt=TOILE):
    box(SOL,x,-.10,.30,.50,.50,.12,mt,.05); f=F(Vector((x,-.42,-.12)),-12); f.m=Matrix.Translation((x,-.50,-.12))@Euler((math.radians(90-10),0,0)).to_matrix().to_4x4(); box(f,0,0,0,.48,.80,.12,mt,.05); box(f,0,.50,.0,.28,.17,.10,mt,.04)
def fin(nom,sun=(55,0,-35),ss=3.2,ws=.45,expo=0,fill=6,verticale=None):
    cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); col.objects.link(co); cam.lens=18; cam.sensor_width=36; cam.clip_start=.01; sc.camera=co
    w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; n=w.node_tree; n.nodes.clear(); bg=n.nodes.new('ShaderNodeBackground'); o=n.nodes.new('ShaderNodeOutputWorld'); n.links.new(bg.outputs[0],o.inputs[0]); tc=n.nodes.new('ShaderNodeTexCoord'); sp=n.nodes.new('ShaderNodeSeparateXYZ'); cr=n.nodes.new('ShaderNodeValToRGB'); mr=n.nodes.new('ShaderNodeMapRange'); mr.inputs[1].default_value=-1; n.links.new(tc.outputs['Generated'],sp.inputs[0]); n.links.new(sp.outputs[2],mr.inputs[0]); n.links.new(mr.outputs[0],cr.inputs[0])
    e=cr.color_ramp.elements; e[0].position=.46; e[0].color=(.20,.14,.085,1); e[1].position=1; e[1].color=(.28,.42,.72,1); k=e.new(.51); k.color=(.95,.86,.72,1); k=e.new(.65); k.color=(.55,.68,.88,1); n.links.new(cr.outputs[0],bg.inputs[0]); bg.inputs[1].default_value=ws*2
    s=bpy.data.lights.new('s','SUN'); s.energy=ss; s.angle=.02; s.color=(1,.92,.8); so=bpy.data.objects.new('s',s); col.objects.link(so); so.rotation_euler=[math.radians(a) for a in sun]
    a=bpy.data.lights.new('a','AREA'); a.energy=fill; a.size=1.6; a.color=(.9,.95,1); ao=bpy.data.objects.new('a',a); col.objects.link(ao); a2=bpy.data.lights.new('a2','POINT'); a2.energy=fill*.35; a2.shadow_soft_size=.3; a2.color=(1,.95,.88); o2=bpy.data.objects.new('a2',a2); col.objects.link(o2); o2.location=(0,.05,-.1); o2.visible_glossy=False; o2.visible_camera=False
    ao.location=(-.2,-.25,.42); ao.rotation_euler=(math.radians(35),0,0); ao.visible_glossy=False; ao.visible_camera=False
    r=sc.render; r.engine='CYCLES'; r.film_transparent=True; sc.cycles.film_transparent_glass=True; quick='vite' in sys.argv; sc.cycles.samples=12 if quick else 20; sc.cycles.use_denoising=True; sc.cycles.denoiser='OPENIMAGEDENOISE'; sc.cycles.max_bounces=6; sc.cycles.transparent_max_bounces=16; sc.cycles.use_adaptive_sampling=True; sc.cycles.adaptive_threshold=.03 if not quick else .1
    r.use_persistent_data=True
    sc.view_settings.view_transform='AgX'; sc.view_settings.look='AgX - High Contrast'; sc.view_settings.exposure=expo; r.image_settings.file_format='PNG'; r.image_settings.color_mode='RGBA'
    import os
    voulues=[a for a in sys.argv[1:] if a!='vite'] or list('fgdhba')
    for k,(rot,T) in {'f':((90,0,0),2560),'g':((90,0,90),1024),'d':((90,0,-90),1024),'a':((90,0,180),1024),'h':((180,0,0),1024),'b':((0,0,0),1024)}.items():
        if k not in voulues: continue
        co.rotation_euler=[math.radians(a) for a in rot]; r.resolution_x=r.resolution_y=240 if quick else T; r.filepath=f'{__import__("os").getcwd()}/r/{nom}-{k}.png'; bpy.ops.render.render(write_still=True)
