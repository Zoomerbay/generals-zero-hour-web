from base import *
# capot dehors
prism(F(P(.5,.60,1.7),84),[(-1.0,-.55),(1.0,-.55),(.92,.5),(-.92,.5)],0,.05,SABLE,.02)
h=F(P(.5,.60,1.7),84)
for s in (-1,1):
    box(h,s*.45,0,.05,.04,.95,.025,SABLE,.01)
    for i in range(7): box(h,s*.22,-.32+i*.09,.05,.26,.03,.012,SABLE,.005)
    boulon(h,s*.8,-.4,.05,.014); boulon(h,s*.8,.35,.05,.014)
# encadrement du pare-brise en deux vitres
f=F(Vector((0,.80,0)),8); y=lambda v:(.5-v)*.8/.9877; X=lambda u:(u-.5)*.8/.5556
def quad(u0,v0,u1,v1): return rr((X(u0)+X(u1))/2,(y(v0)+y(v1))/2,X(u1)-X(u0),y(v0)-y(v1),.035)
Q=((.045,.045,.62,.625),(.642,.045,1.60,.625))
prism(f,[(-.70,-.95),(1.64,-.95),(1.64,.8),(-.70,.8)],0,.03,SABLE,.006,[quad(*a)[::-1] for a in Q])
for q in Q:
    p=quad(*q); tube([f.at(a,b,.03).translation for a,b in p],.006,CAOUT,True,False); box(f,(X(q[0])+X(q[2]))/2,(y(q[1])+y(q[3]))/2,.012,X(q[2])-X(q[0]),y(q[1])-y(q[3]),.004,VITRE,0)
for v in (.12,.22,.33,.44,.55):
    boulon(f,X(.631),y(v),.03,.006,SABLE)
# essuie-glaces dehors
for u in (.30,.80): tube([P(u-.09,.60,.86),P(u+.03,.50,.86)],.004,NOIR); tube([P(u-.03,.585,.857),P(u+.10,.43,.857)],.006,CAOUT)
# toit et pare-soleil
box(F(P(.5,.0,.60),70),0,.09,0,1.7,.24,.03,TOILE,.012)
for u in (.27,.76): o=F(P(u,.035,.52),25); box(o,0,0,0,.30,.075,.014,CUIR,.006); tube([o.at(-.17,.03,.005).translation,o.at(.17,.03,.005).translation],.005,ACIER)
# montants de porte
for x in (-.69,1.65): tube([Vector((x,.66,.62)),Vector((x,.76,.1)),Vector((x,.80,-.5))],.022,SABLE)
# tableau de bord
d=F(P(.5,.70,.66),24)
prism(d,[(-1,-.35),(1.7,-.35),(1.7,.045),(.35,.045),(.32,.07),(-.60,.07),(-.63,.045),(-1,.045)],-.03,.03,SABLE,.004)
box(F(P(.5,.645,.70),86),0,.05,-.01,1.9,.16,.02,GLARE,.01)
tube([d.at(-.60,.072,.004).translation,d.at(.32,.072,.004).translation],.011,CAOUT)
box(d,-.205,-.03,0,.50,.17,.008,NOIR,.004)
for x,a,l,r in ((-.37,150,'KM/H',.047),(-.255,60,'TR/MIN',.047)): cadran(d,x,-.02,r,a,l,.008)
for x,y0,a,l in ((-.165,.012,100,'HUILE'),(-.165,-.062,40,'TEMP'),(-.092,.012,20,'VOLTS'),(-.092,-.062,140,'CARB')): cadran(d,x,y0,.028,a,l,.008,5,(-45,0,LROUGE))
for i,m in enumerate((LVERT,LAMBRE,LROUGE)): voyant(d,-.03,.03-i*.035,m,.008)
for x in (-.44,.03): vis(d,x,.04,.008); vis(d,x,-.1,.008)
# radio au milieu
r=F(d.at(.20,-.02,.0).translation,20); box(r,0,-.01,0,.27,.155,.055,VERT,.006); 
box(r,-.05,.030,.055,.10,.032,.002,ECRAN,.001); txt(r,-.05,.030,.0575,.020,'47.250',LAMBRE)
for i in range(3): bouton(r,.035+i*.038,.032,.055,.011,30+i*70)
for i in range(4): bouton(r,-.10+i*.033,-.030,.055,.009,90-i*50)
for i in range(4): box(r,.035+i*.021,-.018,.055,.015,.012,.004,PLAST,.002); box(r,.035+i*.021,-.038,.055,.015,.012,.004,PLAST,.002)
for a in (-.125,.125): 
    for b in (-.078,.058): vis(r,a,b,.055)
    tube([r.at(a*1.02,.055,.056).translation,r.at(a*1.02,.055,.09).translation,r.at(a*1.02,-.07,.09).translation,r.at(a*1.02,-.07,.056).translation],.005,ACIER,smooth=False)
txt(r,0,.058,.0555,.010,'RT-1523E  SINCGARS')
# combiné et fil torsadé
k=F(d.at(.46,.0,.02).translation,18,0,-12); box(k,0,0,0,.05,.19,.03,PLAST,.013); box(k,0,.075,.02,.06,.055,.03,PLAST,.014); box(k,0,-.075,.02,.06,.055,.03,PLAST,.014); spirale(k.at(0,-.1,.02).translation,r.at(.11,-.05,.06).translation)
# poignée et plaque
tube([d.at(.60,-.05,0).translation,d.at(.60,-.03,.05).translation,d.at(.86,-.03,.05).translation,d.at(.86,-.05,0).translation],.012,CAOUT)
box(d,.73,.016,0,.20,.035,.002,JAUNE,.001); txt(d,.73,.016,.0025,.015,'MAX 88 KM/H',NOIR)
for i in range(5): bascule(d,-.72+i*.032,.0,0,1.3,i%2==0); 
for i in range(5): txt(d,-.72+i*.032,.026,.0005,.008,('FEUX','AUX','VENT','BO','ESS')[i])
# volant
v=F(P(.335,.86,.50),32); tor(v,0,0,.02,.205,.0135,CUIR,96); tor(v,0,0,.02,.205,.0138,CUIR,96)
for a in (90,210,330):
    t=math.radians(a); tube([v.at(.03*math.cos(t),.03*math.sin(t),-.015).translation,v.at(.11*math.cos(t),.11*math.sin(t),-.004).translation,v.at(.20*math.cos(t),.20*math.sin(t),.02).translation],.0095,NOIR)
cyl(v,0,0,-.03,.05,.035,NOIR,.008); cyl(v,0,0,.004,.034,.012,PLAST,.005)

# habitacle
box(SOL,.5,.0,-.03,2.6,2.2,.03,CAOUT,0); strie(-.72,.05,-.5,.6)
box(SOL,.52,.22,0,.55,1.25,.50,SABLE,.03); box(SOL,.52,.22,.50,.50,1.15,.02,TOILE,.01)
box(SOL,.40,.30,.52,.10,.20,.10,NOIR,.02); tube([Vector((.40,.30,-.28)),Vector((.40,.34,-.18)),Vector((.40,.32,-.10))],.008,ACIER); cyl(W,.40,.32,-.12,.024,.045,CAOUT,.012)
box(SOL,.60,.05,.52,.26,.34,.19,VERT,.008); txt(F(Vector((0,0,0))),0,0,-5,.01,' ')
for i in range(3): cyl(W,.52+i*.08,.12,-.17,.013,.015,PLAST,.003)
siege(-.02,TOILE); siege(1.12,TOILE)
for i,x in enumerate((-.22,-.02,.12)): q=F(Vector((x,.60,-.62)),35); box(q,0,0,0,.075,.10,.012,CAOUT,.004); tube([q.at(0,0,0).translation,Vector((x,.80,-.45))],.010,SOMBRE)
for x,s in ((-.62,-1),(1.62,1)):
    f=paroi(x,-.90,.55,-.97,.86,SABLE,[(-.82,.70,-.31,.47,.05)]); k=f.k
    box(f,k*-.06,-.335,.0,1.3,.035,.03,CUIR,.012); box(f,k*.02,-.50,.0,.62,.34,.014,TOILE,.01)
    tube([f.at(k*-.05,-.42,.0).translation,f.at(k*-.05,-.43,.045).translation,f.at(k*.12,-.43,.045).translation,f.at(k*.12,-.42,.0).translation],.009,CAOUT); box(f,k*.28,-.42,0,.10,.05,.02,SOMBRE,.005); cyl(f,k*.30,-.42,.02,.010,.05,ACIER,.003)
    for a in (-.6,-.3,.47,.74):
        for c in (-.80,-.38): boulon(f,k*a,c,0,.008,SABLE)
    box(f,k*-.06,.08,-.02,1.5,.76,.003,VITRE,0)
pl=plafond(.52); box(pl,.5,0,-.02,2.6,2.0,.02,TOILE,0)
for y0 in (-.45,-.05,.35): tube([Vector((-.62,y0,.47)),Vector((-.3,y0,.505)),Vector((1.3,y0,.505)),Vector((1.62,y0,.47))],.018,SABLE)
cyl(pl,.35,.10,0,.05,.02,SOMBRE,.005); cyl(pl,.35,.10,.02,.036,.012,LAMBRE,.004)
a=F(Vector((.5,-.95,0)),0,180); prism(a,[(-1.3,-.9),(1.3,-.9),(1.3,.55),(-1.3,.55)],-.03,.03,SABLE,.004,[rr(0,.14,1.5,.36,.05)[::-1]]); box(a,-.6,-.45,0,.4,.3,.12,VERT,.01); box(a,.55,-.40,0,.3,.4,.1,TOILE,.03)
fin('jeep',(48,0,28),3.4,.6,.55,22)
