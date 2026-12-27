from base import *
# Hélicoptère d'attaque, place arrière : le pilote voit par-dessus le siège avant, vide.
V=Vector; pm_=profil(.055,.045,.010); pf=profil(.032,.030,.007); pg=profil(.085,.075,.014)
def m(a,p=pm_,mt=NOIR): return tube(a,.02,mt,smooth=False,prof=p)
def vitre(q,mt=VITRE): x=bpy.data.meshes.new('v'); x.from_pydata(q,[],[tuple(range(len(q)))]); obj(x,Matrix.Identity(4),mt)
H,Y0=.32,.78                               # poutre du haut
A=lambda s:V((s*.56,Y0,H)); B=lambda s:V((s*.50,1.52,-.150)); C=lambda s:V((s*.43,1.70,-.36)); Dz=lambda s:V((s*.62,.42,-.34)); E_=lambda s:V((s*.62,-.72,-.34)); T=lambda s:V((s*.52,-.72,.46)); K=lambda s:V((s*.515,.10,.42))
vitre([A(-1),A(1),B(1),B(-1)]); vitre([B(-1),B(1),C(1),C(-1)])
for s in (-1,1):
    m([A(s),B(s)],pm_); m([B(s),C(s)],pf); m([B(s),V((s*.60,1.0,-.27)),Dz(s),E_(s)],pg); m([A(s),K(s),T(s)],pg); m([K(s),Dz(s)],pm_); m([A(s),V((s*.60,1.0,-.27))],pf)
    vitre([A(s),B(s),V((s*.60,1.0,-.27))]); vitre([K(s),A(s),V((s*.60,1.0,-.27)),Dz(s)]); vitre([T(s),K(s),Dz(s),E_(s)])
    # poignées et boulons des montants
    d=(B(s)-A(s)); 
    for i in range(9): boulon(F(A(s)+d*(.04+i*.11)+V((-s*.004,-.028,0)),0),0,0,0,.0045)
    a=A(s)+d*.22+V((-s*.045,-.03,0)); b=A(s)+d*.40+V((-s*.045,-.03,0)); tube([A(s)+d*.20,a,b,A(s)+d*.42],.009,PLAST)
    tube([A(s)+V((-s*.03,-.03,-.02)),A(s)+d*.3+V((-s*.012,-.032,0)),A(s)+d*.7+V((-s*.012,-.032,0)),B(s)+V((-s*.01,-.03,0))],.006,CAOUT)
m([B(-1),B(1)],pf); m([C(-1),C(1)],pm_)
# poutre du haut : large, rivetée, avec sa cornière
f=F(V((0,Y0-.02,H+.05)),-20); box(f,0,0,-.03,1.22,.13,.06,NOIR,.010); box(f,0,-.052,.03,1.06,.018,.016,GRIS,.004); box(f,0,.05,.03,1.06,.014,.012,GRIS,.003)
for i in range(16): boulon(f,-.54+i*.072,.012,.030,.0058)
for x in (-.30,.02,.33): box(f,x,-.015,.03,.06,.035,.018,GRIS,.004); vis(f,x-.018,-.015,.048,.0035); vis(f,x+.018,-.015,.048,.0035)
tube([V((-.46,Y0-.07,H+.01)),V((-.15,Y0-.075,H+.018)),V((.2,Y0-.075,H+.012)),V((.46,Y0-.07,H+.01))],.006,CAOUT)
# essuie-glace sur la vitre avant
e=(B(1)-A(1)).normalized(); n=V((0,-.5,-.85)); tube([V((.02,1.49,-.14)),V((-.08,1.32,-.02)),V((-.16,1.17,.075))],.006,NOIR); tube([V((-.10,1.25,.02)),V((-.22,1.04,.145))],.008,CAOUT)
# poste avant, sans personne : écrans, siège, appuie-tête
g=F(V((0,1.42,-.225)),12); prism(g,[(-.42,-.22),(.42,-.22),(.42,.06),(.30,.085),(-.30,.085),(-.42,.06)],-.03,.03,NOIR,.006)
mfd(g,-.245,-.005,.150,.115,0,2); mfd(g,.245,-.005,.150,.115,0,1)
for s in (-1,1):
    for i in range(4): bascule(g,s*(.37),-.06+i*.032,0,1.1,i%2==0)
    voyant(g,s*.15,.045,LVERT if s<0 else LAMBRE)
box(g,0,-.01,0,.15,.13,.05,PLAST,.012)   # optique du tireur
tube([V((-.44,1.46,-.150)),V((-.2,1.49,-.138)),V((.2,1.49,-.138)),V((.44,1.46,-.150))],.02,GLARE,prof=profil(.07,.02,.008))
q=F(V((0,1.14,-.52)),-8); box(q,0,0,0,.44,.52,.10,CUIR,.05); box(q,0,.335,.012,.24,.135,.075,CUIR,.032); box(q,0,.0,-.012,.36,.40,.02,PLAST,.01)
for s in (-1,1): tube([q.at(s*.07,.24,.05).translation,q.at(s*.07,.30,.05).translation],.010,ACIER); tube([q.at(s*.13,.20,-.03).translation,q.at(s*.12,.05,-.035).translation,q.at(s*.10,-.2,-.03).translation],.016,TOILE)
# séparation entre les deux postes, puis la grande casquette noire du pilote
for s in (-1,1): box(F(V((s*.50,1.10,-.52)),0),0,0,0,.20,.50,.06,GRIS,.01)
cap=[]
import bmesh
NX,NY=28,14; v=[]
for j in range(NY+1):
    for i in range(NX+1):
        x=-1+2*i/NX; y=j/NY; w=.56-.10*y; z=-.205-.10*abs(x)**3-.03*y*y-.06*max(0,.25-y)*(1 if True else 0); v.append((x*w,.60+.36*y,z))
me=bpy.data.meshes.new('cap'); me.from_pydata(v,[],[(j*(NX+1)+i,j*(NX+1)+i+1,(j+1)*(NX+1)+i+1,(j+1)*(NX+1)+i) for j in range(NY) for i in range(NX)]); o=obj(me,Matrix.Identity(4),GLARE); so=o.modifiers.new('s','SOLIDIFY'); so.thickness=.03; so.offset=-1
tube([V((-.555,.605,-.315)),V((-.42,.60,-.262)),V((-.2,.597,-.225)),V((.2,.597,-.225)),V((.42,.60,-.262)),V((.555,.605,-.315))],.010,CAOUT)
h=F(V((0,.86,-.205)),78); box(h,0,0,0,.30,.10,.022,PLAST,.008); [vis(h,x,y,.022) for x in (-.13,.13) for y in (-.035,.035)]
# tableau du pilote
d=F(V((0,.70,-.45)),24); prism(d,[(-.56,-.30),(.56,-.30),(.55,.10),(.40,.17),(-.40,.17),(-.55,.10)],-.03,.03,NOIR,.005)
mfd(d,-.225,.025,.165,.150,0,0); mfd(d,.225,.025,.165,.150,0,2)
box(d,0,.075,0,.15,.065,.006,PLAST,.002)
for i in range(8): box(d,-.045+(i%3)*.045,.095-(i//3)*.02,.006,.040,.015,.004,NOIR,.001); txt(d,-.045+(i%3)*.045,.095-(i//3)*.02,.0103,.0085,('ENG 1','FIRE','ENG 2','HYD','APU','GEN','ROCKET','GUN')[i],(LVERT,LROUGE,LVERT,LVERT,LAMBRE,LVERT,LAMBRE,LVERT)[i])
horizon(d,0,-.02,.038); cadran(d,-.045,-.115,.030,120,'NOEUDS'); cadran(d,.045,-.115,.030,60,'PIEDS')
cadran(d,-.40,.04,.036,150,'NR',zone=(-45,-5,LROUGE)); cadran(d,-.40,-.05,.030,20,'TORQ'); cadran(d,.40,.04,.036,75,'TGT',zone=(-45,-5,LROUGE)); cadran(d,.40,-.05,.030,130,'HUILE')
for s in (-1,1):
    for i in range(4): bascule(d,s*(.475),.075-i*.045,0,1.3,i%2==0); bouton(d,s*(.515),.05-i*.045,0,.009,i*70)
    box(d,s*.28,-.13,0,.20,.045,.004,GRIS,.002); [voyant(d,s*(.21+i*.035),-.13,(LVERT,LAMBRE,LVERT,LROUGE,LVERT)[i],.004,.0045) for i in range(5)]
# manche, collectif, pédales, consoles, siège
a=V((0,.42,-.52)); tube([V((0,.40,-.86)),V((0,.44,-.68)),a+V((0,.01,-.03))],.015,NOIR); g=F(a,20); box(g,0,0,-.02,.038,.095,.038,CAOUT,.016); box(g,0,.055,-.018,.056,.036,.036,PLAST,.013); cyl(g,-.013,.060,.016,.006,.007,ROUGE,.002); cyl(g,.013,.062,.016,.007,.006,GRIS,.002)
box(SOL,0,.3,-.03,1.4,3.4,.03,GRIS,0); strie(-.60,.60,-.5,.75); siege(0,TOILE)
for s in (-1,1): q=F(V((s*.17,.66,-.70)),40); box(q,0,0,0,.10,.13,.014,SOMBRE,.005); [box(q,0,-.04+i*.027,.014,.09,.008,.004,CAOUT,.001) for i in range(4)]
tube([V((-.33,-.05,-.78)),V((-.34,.10,-.64)),V((-.34,.28,-.50))],.016,NOIR); tube([V((-.34,.20,-.565)),V((-.34,.34,-.45))],.021,CAOUT,smooth=False)
for x,s in ((-.66,-1),(.66,1)):
    f=paroi(x,-.90,-.33,-.80,2.05,NOIR); k=f.k
    for i in range(24): boulon(f,k*(-.72+i*.115),-.385,0,.005)
    box(f,k*.0,-.60,0,.7,.20,.035,TOILE,.012); box(f,k*.55,-.47,0,.13,.035,.02,JAUNE,.004); txt(f,k*.55,-.47,.021,.02,'LARGAGE',NOIR)
    c=F(V((s*.49,.10,-.52)),75); box(c,0,0,-.34,.22,.72,.34,GRIS,.008)
    for i in range(6):
        box(c,0,.29-i*.115,0,.20,.100,.006,NOIR,.003); [vis(c,x_,.29-i*.115+y_,.006,.003) for x_ in (-.09,.09) for y_ in (-.04,.04)]
        for j in range(3): (bouton(c,-.05+j*.05,.29-i*.115,.006,.011,i*50+j*30) if (i+j)%2 else bascule(c,-.05+j*.05,.29-i*.115,.006,1.4,j%2==0))
    box(F(V((s*.585,.62,-.30)),0),0,0,0,.05,.09,.08,PLAST,.010); tube([V((s*.585,.58,-.25)),V((s*.575,.55,-.17)),V((s*.56,.57,-.12))],.007,CAOUT)
# toit vitré, arrière
m([T(-1),T(1)],pg); m([K(-1),K(1)],pm_); m([V((0,Y0,H+.03)),V((0,.10,.45)),V((0,-.72,.49))],pm_)
TT=verre('toit',.05,(.60,.80,.72),.05)
for s in (-1,1): vitre([A(s),K(s),V((0,.10,.45)),V((0,Y0,H+.02))],TT); vitre([K(s),T(s),V((0,-.72,.485)),V((0,.10,.45))],TT)
a=F(V((0,-.80,0)),0,180); prism(a,[(-.72,-.9),(.72,-.9),(.72,.52),(-.72,.52)],-.03,.03,NOIR,.004); box(a,0,.12,0,.46,.34,.05,TOILE,.03)
for s in (-1,1): box(a,s*.45,-.05,0,.26,.5,.07,TOILE,.03)
fin('apache',(48,0,-30),3.2,.6,.45,14)
