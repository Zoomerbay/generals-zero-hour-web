from base import *
D=.62; f=F(Vector((0,D,0)),0); y=lambda v:(.5-v)*D/.9877; X=lambda u:(u-.5)*D/.5556
def q(u0,v0,u1,v1,r=.03): return rr((X(u0)+X(u1))/2,(y(v0)+y(v1))/2,X(u1)-X(u0),y(v0)-y(v1),r)
B=((.185,.05,.815,.60),(-.03,.07,.155,.585),(.845,.07,1.03,.585))
prism(f,[(-1.2,-.95),(1.2,-.95),(1.2,.7),(-1.2,.7)],-.05,.05,VERT,.008,[q(*b)[::-1] for b in B])
# blocs de vision : cadre d'acier, joint, tunnel de verre teinté
for b in B:
    cx,cy,l,h=(X(b[0])+X(b[2]))/2,(y(b[1])+y(b[3]))/2,X(b[2])-X(b[0]),y(b[1])-y(b[3])
    prism(f,rr(cx,cy,l+.055,h+.055,.04),0,.016,VERT,.004,[rr(cx,cy,l,h,.028)[::-1]])
    prism(f,rr(cx,cy,l+.012,h+.012,.034),.012,.016,CAOUT,.006,[rr(cx,cy,l-.012,h-.012,.024)[::-1]])
    if 0: prism(F(f.at(0,0,-.17).translation,0),rr(cx*1.0,cy,l+.03,h+.03,.03),0,.08,NOIR,.003,[rr(cx,cy,l+.004,h+.004,.02)[::-1]])
    box(f,cx,cy,-.04,l+.02,h+.02,.004,verre('vb'+str(cx),.05,(.80,.93,.87),.09),0)
    n=max(3,int(l/.075)); m=max(3,int(h/.075))
    for i in range(n+1):
        for s in (-1,1): boulon(f,cx+(i/n-.5)*(l+.005),cy+s*(h/2+.017),.016,.0052)
    for i in range(1,m):
        for s in (-1,1): boulon(f,cx+s*(l/2+.017),cy+(i/m-.5)*(h+.005),.016,.0052)
# boudin de front
br=tube([f.at(X(.25),y(.055),.05).translation,f.at(0,y(.04),.07).translation,f.at(X(.75),y(.055),.05).translation],.026,CUIR)
# soudures
for u in (.035,.965): tube([f.at(X(u)+random.uniform(-.0015,.0015),y(i/40),.001).translation for i in range(41)],.005,VERT)
# plafond : câbles, lampe, volant de tourelle
for i,(r,m) in enumerate(((.007,CAOUT),(.005,CAOUT),(.009,CAOUT))): tube([f.at(X(.02),y(.0)-i*.017,.02).translation,f.at(X(.2),y(.018)-i*.012,.02).translation,f.at(X(.23),y(-.03),.03).translation],r,m)
for u in (.09,.16): box(f,X(u),y(.018)-.004,.0,.016,.07,.035,SOMBRE,.003)
box(f,X(.87),y(.045),0,.15,.05,.04,GRIS,.006); cyl(f,X(.90),y(.045),.04,.016,.006,LROUGE,.002); bascule(f,X(.845),y(.045),.04,1.3); txt(f,X(.87),y(.085),.001,.012,'ECLAIRAGE')
# pupitre
p=F(P(.5,.70,.52),30); prism(p,[(-.70,-.30),(.70,-.30),(.70,.055),(.40,.055),(.37,.078),(-.37,.078),(-.40,.055),(-.70,.055)],-.05,.05,VERT,.005)
box(p,0,-.015,0,.27,.155,.01,NOIR,.004); mfd(p,-.065,-.012,.094,.088,.010,2,4); mfd(p,.065,-.012,.094,.088,.010,0,4)
for x,a,l in ((-.185,150,'TR/MIN'),(-.265,70,'KM/H')): cadran(p,x,.015,.032,a,l,0,7,cadre=SOMBRE)
for x,a,l in ((.185,110,'HUILE'),(.265,35,'CARB')): cadran(p,x,.015,.032,a,l,0,7,(-45,5,LROUGE),cadre=SOMBRE)
for i in range(6): voyant(p,-.62+i*.028,.028,(LVERT,LVERT,LAMBRE,LROUGE,LVERT,LAMBRE)[i],0,.007); bascule(p,-.62+i*.028,-.012,0,1.4,i%3!=0); txt(p,-.62+i*.028,.008,.0004,.0075,('NBC','STAB','TIR','INC','RAD','POMPE')[i])
for i in range(4): bouton(p,.42+i*.05,.005,0,.014,40+i*60); txt(p,.42+i*.05,.034,.0004,.0085,('SITE','AZIM','GAIN','FREQ')[i])
box(p,.50,-.05,0,.2,.03,.002,JAUNE,.001); txt(p,.50,-.05,.0025,.014,'DANGER  CULASSE',NOIR)
for x in (-.66,-.42,-.32,.32,.40,.62): vis(p,x,.045,0,.005)
# guidon du conducteur
g=F(P(.5,.80,.40),25)
for s in (-1,1): tube([g.at(0,-.05,0).translation,g.at(s*.07,-.03,.01).translation,g.at(s*.12,.0,.02).translation],.011,SOMBRE); tube([g.at(s*.115,-.003,.02).translation,g.at(s*.20,.028,.025).translation],.0165,CAOUT,smooth=False); cyl(g,s*.10,.0,.03,.008,.008,ROUGE,.002)
cable(f.at(X(.30),y(.615),.02).translation,p.at(-.35,.06,.01).translation,.03,.007); cable(f.at(X(.70),y(.615),.02).translation,p.at(.38,.055,.01).translation,.02,.006)

box(SOL,0,0,-.03,2.2,2.6,.03,TOLE,0); strie(-.85,.85,-.6,.75)
siege(0,CUIR)
for x,s in ((-.80,-1),(.80,1)):
    f=paroi(x,-.90,.50,-.95,.72,VERT,[(-.64,.46,-.15,.40,.05)],.05); k=f.k
    prism(f,rr(k*-.09,.125,1.15,.60,.06),0,.014,VERT,.004,[rr(k*-.09,.125,1.095,.545,.045)[::-1]]); box(f,k*-.09,.125,-.03,1.13,.58,.004,verre('vl'+str(s),.05,(.80,.93,.87),.09),0)
    for i in range(11):
        for c in (-.162,.412): boulon(f,k*(-.63+i*.108),c,.014,.006)
    if s<0:
        for i in range(5): cyl(f,0,0,0,.045,.42,JAUNE if i%2 else SOMBRE,.01,32,None,f.at(k*(-.5+i*.115),-.70,.06)@Euler((math.radians(-90),0,0)).to_matrix().to_4x4()); 
        box(f,k*-.27,-.36,0,.66,.03,.13,VERT,.004); box(f,k*-.27,-.60,0,.66,.03,.13,VERT,.004)
        box(f,k*.32,-.32,0,.22,.26,.10,GRIS,.008); bouton(f,k*.27,-.26,.10,.013); bouton(f,k*.36,-.26,.10,.013,120); cadran(f,k*.32,-.36,.036,60,'BAR',.10,6)
    else:
        box(f,k*.05,-.32,0,.50,.26,.12,VERT,.008); box(f,k*-.05,-.26,.12,.20,.05,.002,ECRAN,.001); txt(f,k*-.05,-.26,.123,.03,'36.800',LAMBRE)
        for i in range(4): bouton(f,k*(-.12+i*.09),-.36,.12,.014,i*80)
        cyl(f,k*-.45,-.55,.0,.07,.05,ROUGE,.01); box(f,k*.25,-.68,0,.3,.24,.10,TOILE,.03)
    for i in range(3): tube([f.at(k*-.9,-.205-i*.016,.02).translation,f.at(k*-.45,-.20-i*.016,.025).translation,f.at(k*.1,-.205-i*.016,.02).translation,f.at(k*.7,-.19-i*.016,.03).translation],.006+i*.001,CAOUT)
pl=plafond(.48); prism(pl,[(-1,-1.1),(1,-1.1),(1,1.1),(-1,1.1)],-.05,.05,VERT,.004)
tor(pl,0,.05,.01,.30,.022,VERT); cyl(pl,0,.05,0,.285,.02,VERT,.008,64); box(pl,0,.05,.02,.40,.05,.02,GRIS,.006); tor(pl,.0,-.13,.03,.05,.008,ACIER)
for i in range(16): t=i*math.pi/8; boulon(pl,.345*math.cos(t),.05+.345*math.sin(t),0,.010)
tube([Vector((-.8,-.6,.44)),Vector((-.4,-.5,.45)),Vector((-.36,.4,.45)),Vector((-.5,.7,.44))],.010,CAOUT)
a=F(Vector((0,-.95,0)),0,180); prism(a,[(-.9,-.9),(.9,-.9),(.9,.5),(-.9,.5)],-.06,.06,VERT,.004); box(a,-.35,.1,0,.4,.3,.10,GRIS,.01); box(a,.35,.05,0,.4,.4,.08,VERT,.01); cyl(a,.35,.05,.08,.08,.03,SOMBRE,.008)
for i in range(6): bascule(a,-.48+i*.05,.12,.10,1.8,i%2==0)
fin('char',(42,0,14),4.0,.7,.55,30)
