from base import *
# arceau de verrière
pr=profil(.05,.075,.014)
arc=[Vector((.62*math.cos(math.radians(a)),.62,-.18+.60*math.sin(math.radians(a)))) for a in range(-12,193,8)]
tube(arc,.02,NOIR,prof=pr); arc2=[p*1.0+Vector((0,.045,0)) for p in arc]; tube([Vector((p.x*.94,p.y-.03,-.18+(p.z+.18)*.94)) for p in arc],.006,CAOUT)
for a in range(0,181,12): p=Vector((.585*math.cos(math.radians(a)),.585,-.18+.565*math.sin(math.radians(a)))); boulon(F(p,0),0,0,0,.004)
# rétroviseurs
for s in (-1,1): r=F(Vector((s*.27,.56,.315)),-8,s*-10,s*-22); box(r,0,0,0,.115,.042,.014,NOIR,.006); box(r,0,0,.014,.10,.030,.001,mat('miroir'+str(s),(.75,.8,.85),.03,1,grain=0,mottle=0),.0004)
# rails latéraux
for s in (-1,1): tube([Vector((s*.60,.75,-.20)),Vector((s*.56,.5,-.20)),Vector((s*.52,.2,-.22))],.035,GRIS); tube([Vector((s*.55,.72,-.165)),Vector((s*.51,.45,-.165))],.008,CAOUT)
# casquette
cap=[P(.09,.70,.58),P(.20,.655,.68),P(.33,.615,.76),P(.5,.600,.78),P(.67,.615,.76),P(.80,.655,.68),P(.91,.70,.58)]; tube(cap,.02,GLARE,prof=profil(.045,.17,.014))
d=F(P(.5,.755,.62),22); prism(d,[(-.62,-.35),(.62,-.35),(.52,.055),(.34,.092),(-.34,.092),(-.52,.055)],-.03,.03,GRIS,.004)
mfd(d,-.225,.0,.135,.125,0,0); mfd(d,.225,.0,.135,.125,0,2)
# collimateur
b=F(P(.5,.612,.60),8); box(b,0,-.005,-.06,.17,.05,.12,PLAST,.010); box(b,0,.021,-.03,.12,.004,.07,mat('lentille',(.02,.05,.04),.05,grain=0),.002)
for s in (-1,1): tube([b.at(s*.088,-.01,0).translation,b.at(s*.092,.09,-.02).translation,b.at(s*.086,.17,-.045).translation],.006,NOIR,prof=profil(.008,.026,.003))
h=F(b.at(0,.105,-.02).translation,14); prism(h,rr(0,0,.172,.165,.018),0,.004,HUDV,0); tube([h.at(x,y0,.002).translation for x,y0 in rr(0,0,.174,.167,.018)],.0016,SOMBRE,True,False)
z=.005; t=.0006
def l(x0,y0,x1,y1): tube([h.at(x0,y0,z).translation,h.at(x1,y1,z).translation],t,LVERT,smooth=False)
tube([h.at(.007*math.cos(i*.3),.007*math.sin(i*.3)+.01,z).translation for i in range(21)],t,LVERT,True,False); l(-.022,.01,-.007,.01); l(.007,.01,.022,.01); l(0,.017,0,.025)
for k in (-.045,-.018,.037): 
    for s in (-1,1): l(s*.018,k,s*.040,k); l(s*.040,k,s*.040,k-.004)
    txt(h,.047,k,z,.007,str(abs(int(k*300))),LVERT)
for s,n in ((-1,'420'),(1,'8500')):
    l(s*.060,-.045,s*.060,.045)
    for i in range(10): l(s*.060,-.045+i*.01,s*(.066 if i%2 else .070),-.045+i*.01)
    txt(h,s*.067,.056,z,.009,n,LVERT)
l(-.04,.068,.04,.068); 
for i in range(9): l(-.04+i*.01,.068,-.04+i*.01,.072)
txt(h,0,.060,z,.008,'274',LVERT)
# clavier central et instruments
box(d,0,.045,0,.155,.07,.022,PLAST,.005); box(d,-.02,.064,.022,.095,.018,.001,ECRAN,.0005); txt(d,-.02,.064,.0235,.013,'COM1 251.0',LVERT)
for i in range(6):
    for j in range(2): box(d,-.062+i*.0205,.042-j*.017,.022,.015,.012,.004,GRIS,.0015); txt(d,-.062+i*.0205,.042-j*.017,.0263,.008,('1','2','3','4','5','6','7','8','9','0','A','E')[i+j*6])
bouton(d,.058,.060,.022,.009)
horizon(d,0,-.045,.036); cadran(d,-.090,-.052,.026,120,'IAS'); cadran(d,.090,-.052,.026,40,'ALT')
for i in range(4):
    for s in (-1,1): voyant(d,s*(.345+i*.026),.040-i*.004,(LVERT,LAMBRE,LVERT,LROUGE)[i],0,.006); bascule(d,s*(.345+i*.026),.008,0,1.2,i%2==0); bouton(d,s*(.345+i*.030),-.035,0,.009,i*60)
tube([d.at(-.47,-.02,.0).translation,d.at(-.47,-.02,.05).translation],.007,ACIER); cyl(d,-.47,-.02,.05,.022,.012,ROUGE,.004); txt(d,-.47,.012,.001,.010,'TRAIN')
b2=F(d.at(.45,-.02,0).translation,22); box(b2,0,0,0,.075,.022,.002,JAUNE,.001); txt(b2,0,0,.0025,.011,'EJECTION',NOIR)
for x in (-.33,-.12,.12,.33): vis(d,x,.080 if abs(x)>.2 else .085,0,.0035)

box(SOL,0,0,-.03,1.2,2.4,.03,GRIS,0); strie(-.55,.55,-.5,.95)
siege(0,TOILE)
for s in (-1,1): q=F(Vector((s*.17,.70,-.60)),40); box(q,0,0,0,.10,.13,.014,SOMBRE,.005); [box(q,0,-.04+i*.027,.014,.09,.008,.004,CAOUT,.001) for i in range(4)]; tube([q.at(0,0,0).translation,Vector((s*.17,.88,-.40))],.012,ACIER)
for s in (-1,1):
    f=paroi(s*.60,-.90,-.16,-.95,.80,GRIS); k=f.k
    tube([Vector((s*.60,.78,-.15)),Vector((s*.60,-.95,-.15))],.022,NOIR); tube([Vector((s*.57,.7,-.135)),Vector((s*.57,-.95,-.135))],.008,CAOUT)
    c=F(Vector((s*.45,.02,-.36)),78); box(c,0,0,-.5,.26,.95,.5,GRIS,.006)
    for i in range(4):
        y0=.34-i*.21; box(c,0,y0,0,.225,.19,.004,NOIR,.003)
        for dx in (-.1,.1):
            for dy in (-.08,.08): vis(c,dx,y0+dy,.004,.004)
        if i%2==(s>0): 
            for j in range(4): bascule(c,-.075+j*.05,y0+.035,.004,1.5,j%2==0); bouton(c,-.075+j*.05,y0-.035,.004,.012,j*70)
        else: mfd(c,-.03,y0,.09,.09,.004,1+i%2,3); bouton(c,.075,y0+.03,.004,.014); voyant(c,.075,y0-.04,LAMBRE,.004,.008)
    txt(c,0,.445,.0005,.014,'MOTEUR' if s<0 else 'RADIO')
c=F(Vector((-.45,.12,-.36)),78); box(c,-.02,0,0,.03,.24,.01,NOIR,.003); tube([c.at(-.02,.03,0).translation,c.at(-.02,.05,.09).translation],.012,SOMBRE); box(c,-.02,.055,.085,.055,.12,.05,CAOUT,.018)
c=F(Vector((.42,.20,-.36)),75); tube([c.at(0,0,0).translation,c.at(0,.01,.07).translation],.014,SOMBRE); g=F(c.at(0,.015,.10).translation,15); box(g,0,.03,-.02,.042,.12,.042,CAOUT,.018); cyl(g,0,.075,.018,.008,.008,ROUGE,.002)
for z0,r0 in ((-.75,.0),):
    t=[Vector((.60*math.cos(math.radians(a)),-.72,-.18+.60*math.sin(math.radians(a)))) for a in range(-2,183,8)]; tube(t,.02,NOIR,prof=pr)
box(F(Vector((0,-.62,-.75)),0),0,.65,0,.42,1.4,.10,NOIR,.03); a=F(Vector((0,-.60,.0)),0,180); box(a,0,.22,0,.34,.22,.10,CUIR,.04)
fin('avion',(40,0,-30),3.6,.55,.35,9)
