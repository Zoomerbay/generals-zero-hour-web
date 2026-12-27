from base import *
pr=profil(.055,.03,.008); pg=profil(.075,.05,.012)
def m(a,p=None,mt=NOIR): return tube(a,.02,mt,prof=p or pr)
# verrière : arceaux
m([Vector((-.72,.45,.42)),P(.12,.075,.9),P(.33,.045,1.05),P(.5,.040,1.1),P(.67,.045,1.05),P(.88,.075,.9),Vector((.72,.45,.42))],pg)
for s in (0,1):
    g=lambda u:u if s==0 else 1-u
    m([P(g(.335),.045,1.05),P(g(.30),.33,1.04),P(g(.262),.63,.98)]); m([P(g(.10),.08,.88),Vector(((-1 if s==0 else 1)*.72,.73,.05)),Vector(((-1 if s==0 else 1)*.72,.73,-.45))],pg)
    m([P(g(-.05),.47,.6),P(g(.055),.50,.80),P(g(.27),.605,1.0)]) if False else None
    for v in (.12,.22,.32,.42,.52): boulon(F(P(g(.333-(v-.045)*.115),v,.995),0),0,0,0,.0045)
    for a,b in (((.335,.05,1.0),(.105,.09,.85)),): pass
me=[(.0,.0),(1.,.0)]
for q in (([.335,.05],[.665,.05],[.735,.62],[.265,.62]),([.105,.085],[.33,.05],[.26,.62],[.055,.66]),([.67,.05],[.895,.085],[.945,.66],[.74,.62])):
    x=bpy.data.meshes.new('v'); x.from_pydata([P(a,b,1.08 if .2<a<.8 else .93) for a,b in q],[],[(0,1,2,3)]); obj(x,Matrix.Identity(4),VITRE)
# plafonnier
o=F(P(.5,.0,.62),-38); box(o,0,.03,0,.42,.16,.035,GRIS,.008); 
for i in range(9): bascule(o,-.17+i*.042,.0,.035,1.4,i%3!=1); txt(o,-.17+i*.042,.022,.0355,.0085,('BATT','GEN 1','GEN 2','APU','HYD','ANTI-G','POMPE','PHARE','NAV')[i])
for i in range(8): cyl(o,-.16+i*.045,-.03,.035,.007,.008,PLAST,.001); txt(o,-.16+i*.045,-.043,.0355,.007,str((5,10,15,20)[i%4]))
for s in (-1,1): tube([o.at(s*.10,-.02,.04).translation,o.at(s*.10,-.055,.085).translation],.006,ACIER); cyl(o,0,0,0,.013,.028,JAUNE if s<0 else ROUGE,.004,24,None,o.at(s*.10,-.055,.075))
# compas
c=F(P(.5,.105,.80),0); box(c,0,.05,-.01,.02,.05,.02,NOIR,.004); cyl(c,0,0,-.01,.034,.045,NOIR,.006); cyl(c,0,0,.035,.026,.001,CADRAN,0); box(c,0,0,.0362,.046,.014,.0004,CADRAN,0); txt(c,0,.002,.0368,.013,'N  3  6'); box(c,0,0,.0372,.0012,.03,.0003,ORANGE,0); cyl(c,0,0,.040,.028,.0008,VCAD,0)
# casquette et tableau
d=F(P(.5,.735,.70),20); X=.56
cap=[Vector((-.72,.50,-.30)),P(.10,.675,.70),P(.22,.632,.74),P(.36,.607,.80),P(.5,.600,.82),P(.64,.607,.80),P(.78,.632,.74),P(.90,.675,.70),Vector((.72,.50,-.30))]
tube(cap,.02,GLARE,prof=profil(.05,.13,.012)); 
prism(d,[(-.70,-.35),(.70,-.35),(.62,.055),(.40,.085),(-.40,.085),(-.62,.055)],-.03,.03,GRIS,.004)
mfd(d,-.235,.004,.135,.108,0,2); mfd(d,.235,.004,.135,.108,0,1)
horizon(d,0,.025,.040); cadran(d,-.098,.028,.034,130,'NOEUDS'); cadran(d,.098,.028,.034,60,'PIEDS')
cadran(d,-.10,-.058,.030,30,'TORQ',zone=(-45,-10,LROUGE)); cadran(d,0,-.066,.032,95,'CAP'); cadran(d,.10,-.058,.030,-20,'V/S')
cadran(d,-.40,.015,.038,150,'NR',zone=(-45,-5,LROUGE)); cadran(d,-.40,-.075,.030,20,'TGT'); cadran(d,.40,.015,.038,75,'HUILE',zone=(-45,-5,LROUGE)); cadran(d,.40,-.075,.030,120,'CARB')
for i in range(8): box(d,-.14+i*.04,.077,0,.034,.013,.004,NOIR,.001); txt(d,-.14+i*.04,.077,.0043,.0085,('ENG 1','ENG 2','FIRE','HYD','GEN','FUEL','XMSN','CHIP')[i],(LVERT,LVERT,LROUGE,LVERT,LVERT,LAMBRE,LVERT,LVERT)[i])
for i in range(5):
    for s in (-1,1): bascule(d,s*(.48+i*.03),.02,0,1.2,i%2==0); bouton(d,s*(.48+i*.03),-.03,0,.009,i*70)
for x in (-.59,-.335,-.155,.155,.335,.59): vis(d,x,.045,0); vis(d,x,-.1,0)
# manche cyclique
a=P(.5,.80,.42); tube([Vector((0,.36,-.42)),Vector((.0,.41,-.24)),a+Vector((0,.01,-.03))],.013,NOIR)
g=F(a,20); box(g,0,0,-.02,.036,.085,.036,CAOUT,.016); box(g,0,.05,-.018,.052,.034,.034,PLAST,.013); cyl(g,-.013,.056,.015,.006,.007,ROUGE,.002); cyl(g,.012,.058,.015,.007,.006,GRIS,.002); cyl(g,0,.040,.015,.004,.005,JAUNE,.001)
# harnais de câbles


box(SOL,0,0,-.03,1.5,2.4,.03,GRIS,0); strie(-.70,.70,-.6,.95)
for x in (-.6,-.2,.2,.6): box(SOL,x,.15,0,.02,1.9,.012,SOMBRE,.003)
siege(0,TOILE)
for s in (-1,1): q=F(Vector((s*.17,.66,-.62)),40); box(q,0,0,0,.10,.13,.014,SOMBRE,.005); [box(q,0,-.04+i*.027,.014,.09,.008,.004,CAOUT,.001) for i in range(4)]; tube([q.at(0,0,0).translation,Vector((s*.17,.86,-.40))],.012,ACIER)
for x,s in ((-.72,-1),(.72,1)):
    f=paroi(x,-.90,.56,-.92,.72,GRIS,[(-.45,.60,-.42,.36,.12)]); k=f.k
    box(f,k*.07,-.03,-.02,1.04,.77,.003,VITRE,0)
    for i in range(14): boulon(f,k*(-.62+i*.095),-.50,0,.0055); boulon(f,k*(-.62+i*.095),.41,0,.0055)
    box(f,k*.0,-.62,0,.6,.16,.03,TOILE,.012); box(f,k*.35,-.53,0,.12,.035,.02,JAUNE,.004); txt(f,k*.35,-.53,.021,.02,'LARGAGE',NOIR)
    c=F(Vector((s*.50,.12,-.42)),70); box(c,0,0,-.40,.20,.62,.40,GRIS,.008)
    for i in range(5):
        for j in range(3): (bouton(c,-.055+j*.055,.24-i*.10,0,.012,i*50+j*30) if (i+j)%2 else bascule(c,-.055+j*.055,.24-i*.10,0,1.5,j%2==0))
tube([Vector((-.33,-.05,-.75)),Vector((-.34,.10,-.60)),Vector((-.34,.30,-.44))],.016,NOIR); tube([Vector((-.34,.22,-.51)),Vector((-.34,.36,-.39))],.021,CAOUT,smooth=False)
pl=plafond(.52); prism(pl,[(-.75,-.75),(.75,-.75),(.75,.93),(-.75,.93)],-.03,.03,GRIS,.004,[rr(s*.42,0,.42,.62,.06)[::-1] for s in (-1,1)])
for s in (-1,1): box(pl,s*.42,0,-.02,.44,.64,.003,verre('toit'+str(s),.05,(.55,.80,.68),.05),0)
box(pl,0,-.15,0,.26,.7,.05,GRIS,.01)
for i in range(6):
    for j in range(4): bascule(pl,-.09+j*.06,-.42+i*.09,.05,1.5,(i+j)%3!=0)
a=F(Vector((0,-.90,0)),0,180); prism(a,[(-.75,-.9),(.75,-.9),(.75,.5),(-.75,.5)],-.03,.03,GRIS,.004,[rr(0,.0,.55,.75,.08)[::-1]]); 
for s in (-1,1): box(a,s*.5,0,0,.3,.5,.08,TOILE,.03)
fin('helico',(46,0,-32),3.4,.6,.45,16)
