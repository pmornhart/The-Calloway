"""Shader-Bausteine (HLSL) fuer calloway_einrichten.py. Eigene Datei, damit sie sich auch ohne Unreal ansehen lassen (Tests/shader_ansehen.py).

Der Zufall rechnet mit ganzen Zahlen. Die uebliche Fassung frac(sin(x) * 43758) springt an Rasterlinien, weil der Shader-Compiler die
Rechnung umstellt und anders rundet. Genau das war die harte Kante quer durch den nassen Asphalt."""

ZUFALL = """
struct Z { float h(int2 p){ uint n=uint(p.x)*1597334677u ^ uint(p.y)*3812015801u; n=(n^(n>>15u))*2246822519u; n^=n>>13u; return float(n&16777215u)/16777216.0; }
float n(float2 p){ float2 g=floor(p), f=p-g; int2 i=int2(g); f=f*f*(3.0-2.0*f); return lerp(lerp(h(i),h(i+int2(1,0)),f.x), lerp(h(i+int2(0,1)),h(i+int2(1,1)),f.x), f.y); }
float f(float2 p){ return n(p)*.5+n(p*2.03+7.1)*.25+n(p*4.01+3.7)*.125+n(p*8.1+1.3)*.0625; } } z;
"""

# --- Boden: trockene und nasse Stellen, Ringe der Regentropfen (nur nah an der Kamera)
# Belag: WEG 0 ist die grosse Platte unter der Stadt und jede Kreuzung (geflickter Asphalt), 1 der Gehweg (Platten), 2 eine Strasse. Strassen haben eigene
# Koordinaten: p.x laengs, p.y quer in Metern, dazu i = halbe Breite und Art (0 Asphalt, 1 Kopfsteinpflaster, 2 Treppe, 3 mit Mittelstrich, 4 Boulevard).
# Feucht 0 bis 1: wie nass die Stadt ist. Regen 0 bis 1: Tropfenringe. Lampen 0 bis 1: Strassenlicht. Alles kommt aus Core/CallowayWetter.cpp.
# belag() gibt Hoehe, Zufallswert des Steins und Art zurueck: 0 Asphalt, 1 Pflaster, 2 Platte, 3 Stufe, 4 Flicken.

# --- Lage: Jedes Haus steht anders gedreht (Core/CallowayLage.h). Damit Fenster, Ziegel und Quader gerade sitzen, bringt jedes Stueck vier Zahlen mit
# (BuildPieces in CallowayCity.cpp): Kosinus und Sinus der Drehung und die Verschiebung in Zentimetern. Lg ist der Ort auf dem Bauplan und die Drehung.
LAGE = "return float4(Lg.x*Pos.x+Lg.y*Pos.y+Lg.z,Lg.x*Pos.y-Lg.y*Pos.x+Lg.w,Lg.x,Lg.y);"
LAGE_ORT = "return float3(Lg.xy,Pos.z-Hebung);"  # Hebung: Hier oben steht ein Haus noch einmal, vor den Scheiben eines Zimmers
LAGE_CAM = "float2 d=Cam.xy-Pos.xy; return float3(Lg.xy+float2(d.x*Lg.z+d.y*Lg.w,d.y*Lg.z-d.x*Lg.w),Cam.z-Hebung);"
LAGE_NRM = "return float3(Nrm.x*Lg.z+Nrm.y*Lg.w,Nrm.y*Lg.z-Nrm.x*Lg.w,Nrm.z);"
BELAG = ZUFALL.replace("} z;", """float2 stein(float2 p, float2 g, float rund, float schief){ float reihe=floor(p.y/g.y); float x=p.x/g.x+reihe*.5+h(int2(int(reihe),7))*schief; float s=floor(x); float zu=h(int2(int(s),int(reihe)));
float2 r=float2(min(x-s,1.0-x+s)*g.x, min(p.y/g.y-reihe,1.0-p.y/g.y+reihe)*g.y)-(zu*.004+.004); float d=min(r.x,r.y)-saturate(1.0-length(r)/(rund+.001))*rund*.35; return float2(smoothstep(0.0,rund,d)*(1.0-zu*.18*step(.02,rund)),zu); }
float2 kopf(float2 p, float2 g){ float reihe=floor(p.y/g.y), zr=h(int2(int(reihe),7)); float x=p.x/g.x+reihe*.5+zr*.35+n(p*2.3)*.12; float s=floor(x); float zu=h(int2(int(s),int(reihe))); float2 u=float2(x-s,p.y/g.y-reihe)*2.0-1.0; u=u*(1.0+zu*.10)+(n(p*19.0)-.5)*.14; u*=u; u*=u;
return float2(saturate(1.0-u.x)*saturate(1.0-u.y)*(1.0-zu*.16),zu); }
float3 belag(float2 p, float2 i){ if(WEG>.5&&WEG<1.5) return float3(stein(p,float2(1.2,.8),.007,0.0),2.0);
if(WEG>1.5){ float kante=i.x-abs(p.y); if(i.y>1.5&&i.y<2.5) return float3(stein(p.yx,float2(1.7,.42),.02,0.0),3.0); if(i.y>.5&&i.y<1.5) return float3(kopf(kante<.55?p:p.yx,float2(.19,.135)),1.0);}
float2 f=floor(p/float2(6.7,5.3)), l=p-f*float2(6.7,5.3); float zf=h(int2(int(f.x)+311,int(f.y))); float2 ga=float2(1.2+zf*4.0,.9+h(int2(int(f.x),int(f.y)+57))*2.8); if(zf<.24&&l.x>.6&&l.y>.5&&l.x<.6+ga.x&&l.y<.5+ga.y){ float r=min(min(l.x-.6,.6+ga.x-l.x),min(l.y-.5,.5+ga.y-l.y)); return float3(.62+smoothstep(.0,.05,r)*.12,zf*4.0,4.0); }
float riss=abs(n(p*.55+n(p*2.1)*.9+n(p*7.0)*.16)-.5); return float3(.55+n(p*90.0)*.16-smoothstep(.007,.0,riss)*.5*step(.45,n(p*.21+31.0)),.5,0.0); } } z;""")
BELAG += "float2 o=Pos.xy/100.0, p=MUSTERORT, i=ANGABEN; float nah=saturate(1.0-(length(Cam-Pos)-400.0)/3200.0); float3 b=z.belag(p,i); if(b.z>.5&&b.z<1.5) nah=saturate(1.0-(length(Cam-Pos)-500.0)/1700.0); float tr=(1.0-Feucht)*.62; float w=smoothstep(.31-tr,.53-tr,z.f(o*GROESSE)); float pegel=lerp(b.z>.5&&b.z<1.5?.72:1.2,-.05,w); float nass=smoothstep(-.10,.10,pegel-b.x); "
BODEN_FARBE = BELAG + """float s=z.n(o*37.0)*.35+z.f(o*.8)*.9; float3 fa=float3(FARBE); float fuge=lerp(.62,smoothstep(.0,.42,b.x),nah); float ton=lerp(.5,b.y,nah);
if(b.z>.5&&b.z<1.5) fa=lerp(float3(.030,.030,.034),float3(.066,.060,.054),ton)*lerp(.28,1.0,fuge)*(.8+z.n(p*140.0)*.4); else if(b.z>1.5&&b.z<2.5) fa*=lerp(.72,1.25,ton)*lerp(.35,1.0,fuge); else if(b.z>2.5&&b.z<3.5) fa=float3(.105,.102,.098)*lerp(.85,1.1,ton)*lerp(.35,1.0,fuge); else if(b.z>3.5) fa*=.62; else fa*=lerp(.35,1.0,smoothstep(.1,.5,b.x))*(.82+z.n(p*150.0)*.4);
STRICHE return fa*(.55+s)*lerp(1.0,.55,nass);"""
BODEN_RAU = BELAG + "float t=TROCKEN; if(b.z>.5&&b.z<1.5) t=.30+b.y*.12; if(b.z>3.5) t=.34; return lerp(t+(z.n(p*61.0)-.5)*.10,NASS,lerp(1.0-w,nass,nah));"
TROPFEN = ZUFALL + """
float2 p=Pos.xy/100.0; float nah=saturate(1.0-(length(Cam-Pos)-300.0)/1300.0); float2 neig=float2(0.0,0.0); float funke=0.0;
if(nah>0.0) for(int k=0;k<3;k++){ float2 q=p*(3.2+float(k)*1.3)+float(k)*11.3; int2 c=int2(floor(q)); float2 f=q-floor(q)-.5; float h=z.h(c+k*97); float t=T*(1.0+h*.7)+h*7.0; int lauf=int(floor(t)); t=t-floor(t);
float2 d=f-(float2(z.h(c+int2(lauf,31)),z.h(c+int2(57,lauf)))-.5)*.5; float r=max(length(d),.004), x=r-t*.24; float ring=sin(x*95.0)*exp(-abs(x)*34.0)*(1.0-t)*(1.0-t); neig+=d/r*ring; funke+=smoothstep(.035,.0,r)*smoothstep(.10,.0,t); }
"""
BODEN_NORMALE = TROPFEN + "return normalize(float3(neig*.30*nah*Regen,1.0));"
# Tropfenringe nur im Wasser, sonst die Woelbung der Steine. Normale in Weltrichtung, Seitenflaechen bleiben glatt.
BODEN_RELIEF = BELAG + """if(abs(Nrm.z)<.5) return Nrm; float2 g=float2(0.0,0.0); if(nah>0.0){ float e=.007; g=float2(z.belag(p+float2(e,0.0),i).x-b.x,z.belag(p+float2(0.0,e),i).x-b.x)/e*(b.z>.5&&b.z<1.5?.022:(b.z<.5?.0045:.010)); g=clamp(g,-.9,.9)*nah*nah*(1.0-nass); }
HERUM return normalize(float3(Ring.xy*nass-g,1.0));"""
BODEN_FUNKE = TROPFEN + "return float3(.55,.65,.8)*funke*nah*.10*Regen;"
# Laternen in der Ferne: Echtes Licht haben nur die 72 naechsten (UpdateLights in CallowayCity.cpp). Weiter weg malt der Boden den Schein selbst, sonst sind
# die Strassen von oben schwarz. Auf der Strasse zaehlt UvB.x die Laternen mit (sie stehen bei n + .5), UvB.y sagt, auf welcher Seite sie stehen: 0 oder 1 fuer die
# geraden Nummern rechts oder links, 2 auf beiden Seiten, -1 keine.
LATERNEN = ZUFALL + """
float weit=smoothstep(6500.0,11500.0,length(Cam-Pos)); if(weit<=0.0||abs(Nrm.z)<.5) return float3(0.0,0.0,0.0); float2 p=Pos.xy/100.0; float hell=.14;
if(WEG>1.5){ hell=UvB.y<-.5?.10:.02; for(int k=-1;k<2;k++) for(int j=0;j<2;j++){ float nr=floor(UvB.x)+float(k), l=(UvB.x-nr-.5)*28.0, dran=abs(nr-2.0*floor(nr*.5)-UvB.y); if(UvB.y<-.5||(UvB.y<1.5&&abs(dran-float(j))>.5)) continue; float q=Uv.y-(j==0?1.0:-1.0)*max(UvA.x-.75,0.0), g=34.0/(l*l+q*q+34.0); hell+=g*sqrt(g); } }
float tr=(1.0-Feucht)*.62; float w=smoothstep(.36-tr,.58-tr,z.f(p*GROESSE)); return float3(1.0,.60,.28)*weit*Lampen*(hell*(.55+z.f(p*.8)*.7)*STARK*lerp(1.7,1.0,w)+.004);"""


def _strasse(code, striche="", herum=""):
    """Strasse: dieselben Bausteine mit eigenen Koordinaten, dazu die Striche. Ton ist die Fahrtrichtung (Kosinus und Sinus, je 0 bis 1)."""
    return code.replace("MUSTERORT", "Uv").replace("ANGABEN", "UvA").replace("WEG", "2.0").replace("STRICHE", striche).replace("HERUM", herum)


STRASSE_FARBE = _strasse(BODEN_FARBE, "if(i.y>2.5){ float fein=max(fwidth(p.y),.004), aq=abs(p.y); float t=p.x/6.0-floor(p.x/6.0); float strich=i.y>3.5?saturate((.065-abs(aq-.14))/fein+.5):saturate((.065-aq)/fein+.5)*step(t,.5); strich=max(strich,saturate((.045-abs(aq-i.x+1.95))/fein+.5)*.8); fa=lerp(fa,float3(.24,.23,.20),strich*step(z.f(o*1.7),.70)*.85); }")
STRASSE_RAU = _strasse(BODEN_RAU)
STRASSE_RELIEF = _strasse(BODEN_RELIEF, "", "float2 v=normalize(Ton.xy*2.0-1.0+float2(.00001,0.0)); g=v*g.x+float2(-v.y,v.x)*g.y;")
STRASSE_LATERNEN = _strasse(LATERNEN)
BODEN_FARBE, BODEN_RAU, BODEN_RELIEF = (_c.replace("MUSTERORT", "o").replace("ANGABEN", "float2(0.0,0.0)").replace("STRICHE ", "").replace("HERUM ", "") for _c in (BODEN_FARBE, BODEN_RAU, BODEN_RELIEF))
# --- Autobahn, Rampen und Landstrassen (Core/CallowayRing.h, Netz). Uv: quer und laengs in Metern, UvA: Art (0 Autobahn, 1 Rampe, 2 Landstrasse) und halbe Breite.
RINGBAHN = ZUFALL + "float2 p=Uv, o=Pos.xy/100.0; float art=floor(UvA.x+.5), aq=abs(p.x), nahe=saturate(1.0-length(Cam-Pos)/7000.0); float korn=z.n(o*23.0), fleck=z.f(p*float2(.55,.13)+o*.02); float mitte=art<.5?4.3:UvA.y*.5, spur=art>.5&&art<1.5?abs(aq-.8):min(abs(aq-mitte+1.75),abs(aq-mitte-1.75)); spur=smoothstep(1.0,.2,spur); float2 fw=max(fwidth(p),float2(.003,.003)); float t=p.y/12.0-floor(p.y/12.0), strich=0.0; if(art<.5){ strich=saturate((.075-abs(aq-4.3))/fw.x+.5)*step(t,.4); float seitig=p.x>0.0?step(.1,UvA.x)*(1.0-step(.2,UvA.x))+step(.4,UvA.x):step(.2,UvA.x); strich=max(strich,saturate((.09-abs(aq-7.95))/fw.x+.5)*(1.0-seitig*step(.5,p.y/6.0-floor(p.y/6.0)))); strich=max(strich,saturate((.09-abs(aq-.72))/fw.x+.5)); } else if(art<1.5) strich=saturate((.08-abs(aq-2.55))/fw.x+.5); else { strich=saturate((.065-aq)/fw.x+.5)*step(t,.5); strich=max(strich,saturate((.055-abs(aq-UvA.y+.3))/fw.x+.5)); } strich*=step(z.f(o*1.7),.72); float fuge=art<1.5?smoothstep(.10,.05,abs(p.y/40.0-floor(p.y/40.0+.5))*40.0):0.0; float nassf=lerp(1.0,smoothstep(.62,.40,z.f(o*.16+5.0)),Feucht); "
RINGBAHN_FARBE = RINGBAHN + "float3 c=float3(.028,.029,.032)*(.70+fleck*.6+korn*.25*nahe)*(1.0-spur*.17); c=lerp(c,float3(.36,.35,.32),strich*.85); c=lerp(c,float3(.05,.05,.055),fuge); return c*lerp(1.0,lerp(.55,.85,nassf),Feucht);"
RINGBAHN_RAU = RINGBAHN + "return lerp(.74,lerp(.09,.44,nassf)+strich*.08,Feucht)*(1.0-fuge*.4);"
RINGBAHN_LICHT = RINGBAHN + "if(art>1.5) return float3(0.0,0.0,0.0); float weit=smoothstep(5200.0,9500.0,length(Cam-Pos)), takt=art<.5?27.0:38.0; float n=(p.y-13.0)/takt, k=floor(n+.5), seite=art<.5?(k-2.0*floor(k*.5)>.5?8.3:-8.3):0.0; float2 e=float2(p.x-seite,(n-k)*takt); float g=34.0/(dot(e,e)+34.0); return float3(1.0,.66,.36)*Lampen*weit*(g*sqrt(g)*.42+.012)*(.7+fleck*.5);"
# --- Rasen und Laub: Halme aus der Naehe, Flecken aus der Ferne. Nass etwas dunkler und mit Glanz.
RASEN = ZUFALL + "float2 p=Pos.xy/100.0; float nah=saturate(1.0-(length(Cam-Pos)-300.0)/2600.0); float halm=z.n(float2(p.x*46.0+z.n(p*3.0)*5.0,p.y*17.0))*.6+z.n(p.yx*float2(52.0,19.0))*.4; float fleck=z.f(p*.23), klee=smoothstep(.60,.72,z.f(p*1.3+9.0)); "
RASEN_FARBE = RASEN + "float3 c=lerp(float3(.018,.046,.014),float3(.046,.074,.020),fleck); c=lerp(c,float3(.060,.056,.026),smoothstep(.60,.80,z.f(p*.09+40.0))*.55); c=lerp(c,float3(.014,.056,.020),klee*.5); return c*lerp(.95,.45+halm*1.15,nah)*lerp(1.0,.72,Feucht);"
RASEN_RAU = RASEN + "return lerp(.94,.72+halm*.2,Feucht*.8);"
RASEN_NORMALE = RASEN + "if(abs(Nrm.z)<.5) return Nrm; float2 g=float2(z.n(p*float2(46.0,17.0)+3.0),z.n(p.yx*float2(46.0,17.0)+11.0))-.5; return normalize(float3(g*1.1*nah,1.0));"
# --- Gelaende rings um die Stadt: Wiese, am Wasser Sand und Kies, an steilen Haengen Fels
GELAENDE = RASEN + "float sand=smoothstep(-90.0,-190.0,Pos.z+(z.f(p*.11)-.5)*110.0), fels=smoothstep(.86,.74,Nrm.z+(z.f(p*.35)-.5)*.14); "
GELAENDE_FARBE = GELAENDE + "float3 c=lerp(float3(.018,.046,.014),float3(.046,.074,.020),fleck); c=lerp(c,float3(.070,.062,.028),smoothstep(.50,.74,z.f(p*.031+40.0))*.65); c=lerp(c,float3(.014,.056,.020),klee*.5)*lerp(.95,.45+halm*1.15,nah); float3 kies=lerp(float3(.150,.128,.092),float3(.215,.190,.145),z.f(p*.7))*lerp(1.0,.72+z.n(p*31.0)*.5,nah); kies*=lerp(.42,1.0,smoothstep(-330.0,-230.0,Pos.z)); float2 q=float2((p.x+p.y)*.32,Pos.z*.011); float3 stein=float3(.110,.106,.100)*(.45+z.f(q*3.0+z.f(p*.6)*1.4)*1.05); c=lerp(c,stein,fels); c=lerp(c,kies,sand*(1.0-fels*.6)); return c*lerp(1.0,.72,Feucht);"
GELAENDE_RAU = GELAENDE + "return lerp(.94,lerp(.72+halm*.2,.5,max(sand,fels)),Feucht*.8);"
LAUB = ZUFALL + "float3 p=Pos/100.0; float baum=z.h(int2(floor(p.xy/6.5))), t=z.f(p.xy*.9+p.z*.7); float tief=floor(Uv.x); float3 c=Texture2DSample(Bild,BildSampler,Uv).rgb; c=lerp(dot(c,float3(.30,.59,.11))*float3(1.0,1.0,.82),c,.62); return c*lerp(float3(.70,.80,.56),float3(1.02,.92,.54),baum*.7+t*.3)*(.40+t*.42)*(1.0-tief*.09);"
# Wolkendecke hinter der Landschaft vor dem Zugfenster: unten der Schein der Doerfer, oben fast schwarz. Uv in Metern (v = 1 - Hoehe).
NACHTHIMMEL = ZUFALL + "float h=1.0-Uv.y; float2 p=float2(Uv.x*.012,h*.030); float w=z.f(p)*.6+z.f(p*2.7+5.0)*.4; float3 c=lerp(float3(.046,.045,.050),float3(.0075,.011,.024),pow(saturate((h+4.0)/120.0),.55)); return c*(.62+w*.80);"
# Licht, das durch die Blaetter faellt: gelblicher als die Oberseite. Sonst ist jede Krone von unten schwarz.
LAUB_DURCH = LAUB.replace("return c*", "return c*float3(1.35,1.45,.55)*")
# 256 Kennzeichen auf einem Bild, acht nebeneinander. Nr waehlt das Feld (Tools/kennzeichen_malen.py)
KENNZEICHEN = "float n=floor(clamp(Nr,0.0,255.0)+.5); return Texture2DSample(Bild,BildSampler,(float2(fmod(n,8.0),floor(n/8.0))+clamp(Uv,.006,.994))/float2(8.0,32.0)).rgb*.66;"
LAUB_DECKT = "return Texture2DSample(Bild,BildSampler,Uv).a;"
RINDE = ZUFALL + "float3 p=Pos/100.0; float w=(p.x+p.y)*9.0; float r=z.n(float2(w*2.2,p.z*3.0))*.6+z.n(float2(w*6.0,p.z*11.0))*.4; return float3(.052,.040,.030)*(.35+r*1.3);"
# --- Stein: Simse, Pfosten und Daecher. Auf Daechern liegt Teerpappe mit Naehten, Pfuetzen und hier und da ein Oberlicht.
DACH = ZUFALL + "float3 p=Pos/100.0; bool dach=Nrm.z>.5&&p.z>7.5&&p.z<300.0; float2 q=p.xy; float2 k=floor(q/float2(13.0,11.0)), l=q-k*float2(13.0,11.0)-float2(6.5,5.5); float los=z.h(int2(k)+int2(int(p.z*3.0),41)); float2 e=abs(l)-float2(1.9,1.2); float licht=dach&&los<.07?step(max(e.x,e.y),0.0):0.0; float rand=dach&&los<.07?step(max(e.x,e.y),.16)-licht:0.0; float nass=dach?smoothstep(.56,.70,z.f(q*.27+p.z))*.9:0.0; "
DACH_FARBE = DACH + "if(!dach) return float3(.06,.056,.052)*(.75+z.f(float2(p.x+p.y,p.z)*1.7)*.55); float naht=smoothstep(.0,.05,abs(frac(q.x/1.05)-.5)-.44); float ton=.7+z.f(q*.5)*.7+(z.h(int2(int(floor(q.x/1.05+.5)),int(floor(q.y/8.0))))-.5)*.22; return lerp(lerp(float3(.050,.052,.058)*ton,float3(.020,.021,.024),naht*.6)*lerp(1.0,.5,nass),float3(.10,.10,.10),rand);"
DACH_RAU = DACH + "return !dach?.7:(licht>.5?.12:lerp(.62,.06,nass));"
DACH_LICHT = DACH + "if(licht<.5) return float3(0.0,0.0,0.0); float2 s=abs(frac(l/float2(.95,1.2))-.5); float steg=step(max(s.x,s.y),.46); return lerp(float3(1.0,.62,.30),float3(.55,.75,1.0),step(.055,los))*steg*(.18+z.n(q*1.3)*.28);"

# --- Fassaden
FENSTER = ZUFALL + """
float3 p=Pos/100.0; float3 a=abs(Nrm); if(a.z>.5) return LEER;
float u=a.x>a.y?p.y:p.x, tiefe=a.x>a.y?p.x:p.y; float2 g=float2(u/BREITE,p.z/3.5), c=floor(g), f=g-c; int2 ci=int2(c);
float2 r=float2(.5-RAHMEN*.5,.5-.34); float w=smoothstep(r.x,r.x+.02,f.x)*smoothstep(r.x,r.x+.02,1.0-f.x)*smoothstep(r.y,r.y+.02,f.y)*smoothstep(r.y,r.y+.02,1.0-f.y);
w*=step(.03,abs(f.x-.5)); float q=z.h(ci+int2(int(floor(tiefe/9.0))*17,0)), e=step(1.0-ANTEIL*Licht,q), k=z.h(ci+int2(531,977));
"""
FENSTER_LICHT = "float vorhang=lerp(.30,1.0,smoothstep(.2,.8,f.y))*lerp(.55,1.2,z.n(float2(u,p.z)*3.0)); float3 warm=lerp(float3(1.0,.46,.15),float3(1.0,.68,.36),k); float3 fa=k>.93?float3(.42,.62,1.0):warm; float weit=smoothstep(6500.0,11500.0,length(Cam-Pos)); float3 wand=float3(WAND)*(.6+z.f(float2(u,p.z)*.7)*.8)*weit; return fa*w*e*vorhang*lerp(.35,2.6,k*k)+wand*(1.0-w)*Ton*(float3(1.0,.60,.28)*exp(-p.z/7.0)*1.6*Lampen+float3(.10,.14,.26)*.35);"
# mu faerbt die Wand je nach Bauart (MUSTER), zu kommt obendrauf. nahe: feine Fugen nur aus der Naehe, sonst flimmern sie.
FENSTER_WAND = """float nahe=saturate(1.0-(length(Cam-Pos)-900.0)/3200.0), mu=1.0; float3 zu=float3(0.0,0.0,0.0); float seit=abs(f.x-.5), halb=RAHMEN*.5; MUSTER
float s=.7+z.f(float2(u,p.z)*.7)*.8-smoothstep(.93,1.0,f.y)*.3; float lauf=z.f(float2(u*2.3,p.z*.16)); return lerp(float3(WAND)*Ton*s*lerp(.55,1.15,lauf)*mu+zu, float3(.006,.008,.012), w);"""
ZIEGELWAND = "float reihe=floor(p.z/.078); float2 zg=float2(u/.25+reihe*.5,p.z/.078); float2 zf=zg-floor(zg); float fu=smoothstep(.0,.10,min(zf.x*3.2,min((1.0-zf.x)*3.2,min(zf.y,1.0-zf.y)))); mu*=lerp(1.0,lerp(1.55,.80+z.h(int2(floor(zg)))*.42,fu),nahe); "
MUSTER = {
    # A Ziegel mit hellem Sturz und Fensterbank, B Beton mit Schalungsfugen, C Sandsteinquader
    "A": ZIEGELWAND + "float sturz=step(seit,halb+.05)*(smoothstep(.845,.85,f.y)*smoothstep(.93,.925,f.y)+smoothstep(.115,.12,f.y)*smoothstep(.16,.155,f.y)); mu=lerp(mu,2.1,sturz*.8);",
    "B": "float2 qb=float2(u/BREITE,p.z/1.17); float2 qf=abs(qb-floor(qb)-.5); mu*=lerp(1.0,.62,step(.488,max(qf.x,qf.y))*lerp(.45,1.0,nahe))*(.88+z.h(int2(floor(qb)))*.22); mu*=lerp(1.0,.72,step(.94,f.y));",
    "C": "float qr=floor(p.z/.5); float2 qb=float2(u/1.05+qr*.5,p.z/.5), qf=qb-floor(qb); float fu=min(min(qf.x*2.1,(1.0-qf.x)*2.1),min(qf.y,1.0-qf.y)); mu*=lerp(.94,lerp(.5,.86+z.h(int2(floor(qb)))*.26,smoothstep(.0,.05,fu)),nahe); mu*=1.0+.35*step(.955,f.y); if(p.z<4.2) mu*=lerp(1.0,.55,smoothstep(.09,.02,fu));",
    # D Klinker mit hellen Baendern und Bogen ueber den Fenstern
    "D": ZIEGELWAND + "float bogen=length(float2(seit*BREITE,(f.y-.70)*3.5)); float rb=BREITE*halb+.42; mu=lerp(mu,1.75,step(bogen,rb)*step(rb-.24,bogen)*step(.80,f.y)); zu+=float3(.115,.105,.088)*(step(.955,f.y)+step(f.y,.03))*(.8+z.n(float2(u,p.z)*5.0)*.4); if(fmod(floor(p.z/.624),2.0)>.5) mu*=.84;",
    # E heller Kalkstein: Pfeiler laufen durch, unter jedem Fenster eine vertiefte Platte
    "E": "float pf=smoothstep(halb+.035,halb+.055,seit); mu*=lerp(.72,1.22,pf); float rille=abs(seit-.455); mu*=1.0-.5*pf*smoothstep(.012,.004,rille); float2 tf=float2(seit/halb,abs(f.y-.075)/.055); float pl=step(max(tf.x,tf.y),.82); mu*=lerp(1.0,.58,(1.0-pf)*step(f.y,.15)*(1.0-pl)); if(p.z<4.6){ float qz=abs(frac(p.z/.52)-.5); mu*=lerp(1.0,.45,step(.46,qz)); }",
    # F dunkles Art deco: Messinglisenen und Zickzack in den Bruestungen
    "F": "float ls=step(.462,seit); float zick=abs(frac(p.z/.44+seit*BREITE*1.5)-.5); float br=step(seit,halb)*(step(f.y,.15)+step(.86,f.y)); zu+=float3(.30,.185,.062)*(ls*(.55+.45*step(.485,seit))+br*step(.36,zick)*.75)*(.7+z.f(float2(u*3.0,p.z*.5))*.6); mu*=lerp(1.0,1.7,br*step(zick,.12));",
}

FENSTER_RAU = "return lerp(.62+z.n(float2(u,p.z)*9.0)*.2,.06,w);"

# --- Schaufenster: Blick in einen Raum. Vorn steht die Ware (mit Durchsicht), hinten der Laden, dazwischen echte Tiefe.
# UvB.y ist die Helligkeit. Negativ: dasselbe Geschaeft, anderer Ausschnitt (nur Regale, Ware gespiegelt), fuer das Fenster daneben.
AUSLAGE = """
float3 N=normalize(Nrm); if(dot(N,Cam-Pos)<0.0) N=-N; float3 V=normalize(Pos-Cam), R=normalize(cross(float3(0,0,1),-N)); float vor=max(dot(V,-N),.12); float2 m=float2(dot(V,R),-V.z)/vor;
float2 g=UvC, o=UvA*g; float2 zelle=float2(fmod(UvB.x+.5,4.0)-.5,floor((UvB.x+.5)/4.0)), rand=float2(.004,.008);
float tv=.30, th=1.55; float2 grenze=float2(m.x>0.0?(g.x-o.x)/max(m.x,.0001):o.x/max(-m.x,.0001), m.y>0.0?(g.y-o.y)/max(m.y,.0001):o.y/max(-m.y,.0001)); float t=min(th,min(grenze.x,grenze.y));
float wechsel=step(UvB.y,0.0); float2 a=(o+m*t)/g; a.x=lerp(a.x,abs(a.x-.5)*.74+.004,wechsel); float3 hinten=Texture2DSample(Hinten,HintenSampler,(floor(zelle+.5)+clamp(a,rand,1.0-rand))/4.0).rgb; hinten*=t<th-.001?lerp(.12,.62,t/th):1.0;
float2 b=(o+m*tv)/g; float drin=step(0.0,b.x)*step(b.x,1.0)*step(0.0,b.y)*step(b.y,1.0); b.x=lerp(b.x,1.0-b.x,wechsel); float4 ware=Texture2DSample(Vorn,VornSampler,(floor(zelle+.5)+clamp(b,rand,1.0-rand))/4.0); ware.a*=drin;
float2 e=(o+m*tv*1.6)/g+float2(.012,-.012); e.x=lerp(e.x,1.0-e.x,wechsel); float schatten=Texture2DSample(Vorn,VornSampler,(floor(zelle+.5)+clamp(e,rand,1.0-rand))/4.0).a;
float3 bild=lerp(hinten*(1.0-.45*schatten),ware.rgb,ware.a); float2 k=smoothstep(float2(0.0,0.0),float2(.03,.05),UvA)*smoothstep(float2(0.0,0.0),float2(.03,.05),1.0-UvA); return bild*lerp(.35,1.0,k.x*k.y)*abs(UvB.y);
"""

# --- Leuchtschild: R = Roehre, G = Schein auf dem Blech, B = Blech
SCHILD_LICHT = "float3 b=Texture2DSample(Bild,BildSampler,UvA).rgb; float heiss=smoothstep(.55,1.0,b.r); float3 fa=Ton*Ton; return (lerp(fa,float3(1.0,1.0,1.0),heiss*.35)*b.r*7.0+fa*b.g*.9)*UvB.y;"
# Acht Plakate in einem Bild (Tools/plakate_malen.py). Uv.x zaehlt die Felder weiter, Los wuerfelt je Stueck den Anfang.
PLAKAT = "float n=floor(Uv.x)+floor(Los*7.99); n-=8.0*floor(n/8.0); float zeile=floor(n/4.0); float2 q=float2((n-zeile*4.0+frac(Uv.x))*.25,(zeile+saturate(Uv.y))*.5); return Texture2DSample(Bild,BildSampler,q).rgb*Stark;"
# Bildschirm eines Telefons, das daliegt oder in der Hand leuchtet: Abendhimmel ueber dem Hafen, Uhrzeit, eine Nachricht. Uv.y zaehlt von oben.
SPERRBILD = ZUFALL.replace("} z;", """float strich(float2 p, float2 a, float2 b, float r){ float2 u=p-a, v=b-a; return smoothstep(r+.006,r-.004,length(u-v*saturate(dot(u,v)/dot(v,v)))); }
float ziffer(float2 p, int maske){ float s=0.0, r=.013; float2 e[6]; e[0]=float2(0.0,0.0); e[1]=float2(.09,0.0); e[2]=float2(0.0,.085); e[3]=float2(.09,.085); e[4]=float2(0.0,.17); e[5]=float2(.09,.17);
if((maske&1)!=0) s=max(s,strich(p,e[0],e[1],r)); if((maske&2)!=0) s=max(s,strich(p,e[1],e[3],r)); if((maske&4)!=0) s=max(s,strich(p,e[3],e[5],r)); if((maske&8)!=0) s=max(s,strich(p,e[4],e[5],r)); if((maske&16)!=0) s=max(s,strich(p,e[2],e[4],r)); if((maske&32)!=0) s=max(s,strich(p,e[0],e[2],r)); if((maske&64)!=0) s=max(s,strich(p,e[2],e[3],r)); return s; }
float kasten(float2 p, float2 a, float2 b, float r){ float2 m=(a+b)*.5, h2=(b-a)*.5-r, q=abs(p-m)-h2; return smoothstep(.006,-.004,length(max(q,0.0))+min(max(q.x,q.y),0.0)-r); } } z;""") + """
float2 p=float2(Uv.x,Uv.y*2.1); float t=Uv.y; float3 c=lerp(float3(.014,.022,.060),float3(.120,.052,.050),smoothstep(.10,.74,t)); c=lerp(c,float3(.004,.006,.014),smoothstep(.735,.745,t+.018*z.n(float2(p.x*9.0,2.0))*step(.35,z.h(int2(int(p.x*13.0),4)))));
c+=float3(.75,.42,.16)*step(.93,z.h(int2(int(p.x*46.0),int(t*110.0))))*smoothstep(.735,.76,t)*smoothstep(.90,.78,t)*.5; float2 q=p-float2(.17,.30); float s=max(z.ziffer(q,91),z.ziffer(q-float2(.17,0.0),79)); s=max(s,max(z.ziffer(q-float2(.40,0.0),102),z.ziffer(q-float2(.57,0.0),127)));
s=max(s,max(smoothstep(.018,.010,length(q-float2(.33,.05))),smoothstep(.018,.010,length(q-float2(.33,.125))))); c=lerp(c,float3(.95,.93,.90),s); float k=z.kasten(p,float2(.07,.98),float2(.93,1.27),.05); c=lerp(c,float3(.15,.16,.19),k*.85); c=lerp(c,float3(.80,.52,.20),z.kasten(p,float2(.12,1.05),float2(.25,1.19),.03));
c=lerp(c,float3(.85,.85,.85),max(z.kasten(p,float2(.30,1.055),float2(.60,1.085),.012),.55*max(z.kasten(p,float2(.30,1.125),float2(.86,1.150),.010),z.kasten(p,float2(.30,1.175),float2(.70,1.200),.010)))); c=lerp(c,float3(.7,.7,.7),z.kasten(p,float2(.36,2.03),float2(.64,2.045),.007)); return c*1.35;"""
STADTPLAN = "return Texture2DSample(Bild,BildSampler,Uv.xy).rgb*Stark;"  # der gerahmte Plan im Buero
SCHILD_BLECH = "return Texture2DSample(Bild,BildSampler,UvA).bbb*float3(.10,.11,.13);"

# --- Himmel: eine Kuppel um die Kamera. Zenit und Horizont, Sonne, Mond, Wolken und Sterne kommen aus Core/CallowayWetter.cpp.
# Sonne und Mond sind Richtungen von der Kamera weg. Phase 0 Neumond, .5 Vollmond. Blitz 0 bis 1.
HIMMEL = ZUFALL + """
float3 d=normalize(Pos-Cam); float h=d.z, hoch=saturate(h); float3 c=lerp(Zenit,Horizont,pow(1.0-hoch,3.2)); if(h<0.0) return Horizont;
float s=dot(d,Sonne); float ss=saturate(s); c+=SonneFa*(pow(ss,420.0)*.55+pow(ss,46.0)*.16+pow(ss,7.0)*.045); float3 scheibe=SonneFa*smoothstep(.99986,.99992,s)*22.0;
float3 sterne=float3(0.0,0.0,0.0); if(Sterne>.01){ float3 a=abs(d); float2 g; int seite=0; if(a.z>=a.x&&a.z>=a.y) g=d.xy/a.z; else if(a.x>=a.y){ g=d.yz/a.x; seite=d.x>0.0?1:2; } else { g=d.xz/a.y; seite=d.y>0.0?3:4; }
for(int k=0;k<2;k++){ float2 q=g*(k==0?26.0:64.0); float2 zi=floor(q); int2 i=int2(zi)+int2(seite*211+k*57,k*389); float los=z.h(i); float2 o=float2(z.h(i+int2(71,13)),z.h(i+int2(19,97)))*.7+.15; float r=length(q-zi-o); float gr=k==0?.042:.066; float hell=step(k==0?.62:.58,los)*(k==0?.30+pow(los,14.0)*3.4:.34);
float fl=.78+.22*sin(T*(2.0+los*5.0)+los*60.0); sterne+=lerp(float3(1.0,.80,.62),float3(.70,.82,1.0),z.h(i+int2(5,41)))*smoothstep(gr,gr*.25,r)*hell*fl; }
float band=dot(d,float3(.52,-.61,.60)); float milch=exp(-band*band*26.0)*smoothstep(.30,.75,z.f(d.xy*3.6+d.z*2.0)); sterne+=float3(.045,.052,.080)*milch; sterne*=Sterne*smoothstep(.02,.22,h)*.55; }
float3 mond=float3(0.0,0.0,0.0); float md=dot(d,Mond); if(md>.9){ float3 rr=normalize(cross(float3(0.0,0.0,1.0),Mond)), oo=cross(Mond,rr); float2 m=float2(dot(d,rr),dot(d,oo))/lerp(.027,.010,saturate(Tag*2.0)); float m2=dot(m,m), w=Phase*6.2831853; float voll=.5-.5*cos(w); float3 L=float3(sin(w),.12,-cos(w));
if(m2<1.0){ float3 n=float3(m,sqrt(1.0-m2)); float2 k=m*(1.0+m2*.22); float meer=smoothstep(.40,.60,z.f(k*1.35+float2(3.1,8.7))); float krater=0.0; for(int j=0;j<2;j++){ float2 q=k*(j==0?3.4:7.0)+float(j)*9.0; float2 zi=floor(q); int2 i=int2(zi)+int2(400,j*77); float2 o=float2(z.h(i),z.h(i+int2(31,7)))*.5+.25; float r=length(q-zi-o)/(.10+z.h(i+int2(3,59))*.22); krater+=(smoothstep(1.0,.82,r)*-.16+smoothstep(.72,1.0,r)*smoothstep(1.35,1.0,r)*.22)*(j==0?1.0:.6); }
float licht=smoothstep(-.04,.22,dot(n,normalize(L))); mond=float3(1.0,.95,.84)*(.92-meer*.34+krater)*(.012+licht)*smoothstep(1.0,.965,m2)*1.5; sterne*=0.0; } else { float ab=sqrt(m2)-1.0; c+=float3(.55,.66,.95)*(exp(-ab*1.1)*.060+exp(-ab*.22)*.012)*voll*(1.0-Tag); }
mond*=lerp(1.0,.16,Tag); }
float2 p=d.xy/(h+.16)*1.35+float2(T*.0042,T*.0019); float warp=z.f(p*.9+5.0); float f=z.f(p*1.25+warp*.9), grenze=lerp(.70,.16,Wolken); float dicht=smoothstep(grenze,grenze+.26,f)*smoothstep(.015,.17,h);
float3 li=Tag>.02||SonneFa.r>.05?Sonne:Mond; float2 zug=li.xy/(length(li.xy)+.001)*.11; float f2=z.f((p+zug)*1.25+warp*.9); float kante=saturate(.42+(f-f2)*3.4), nahsonne=pow(saturate(dot(d,li)),6.0);
float3 dunkel=lerp(Zenit,Horizont,.55)*lerp(.72,.95,z.f(p*2.7)), hell2=lerp(Zenit,Horizont,.8)*1.22+SonneFa*(.10+nahsonne*.30)+float3(.60,.68,.90)*(1.0-Tag)*nahsonne*.030*(.5-.5*cos(Phase*6.2831853)); float3 wo=lerp(dunkel,hell2,kante*lerp(1.0,.45,Wolken));
wo+=Horizont*float3(1.25,.92,.70)*(1.0-Tag)*exp(-hoch*5.0)*.55; c=lerp(c+scheibe+mond+sterne,wo,dicht*lerp(.86,.985,Wolken)); float wo2=z.h(int2(int(floor(T*3.0))&1023,7))*6.2831853; float nahe=dot(d.xy,float2(cos(wo2),sin(wo2)))*.5+.5; c+=float3(.42,.52,.85)*Blitz*(.18+dicht*nahe*nahe*nahe*(.35+1.1*z.f(d.xy*5.0+d.z*3.0))*1.1);
return lerp(Horizont,c,smoothstep(0.0,.045,h)*(1.0-Dunst*lerp(.97,.72,hoch)));
"""

# --- Meer rund um die Stadt: bewegte Wellen, in der Ferne glatt
MEER_NORMALE = ZUFALL + "if(abs(Nrm.z)<.5) return Nrm; float2 p=Pos.xy/100.0; float weg=length(Cam-Pos)/100.0; float e=.12+weg*.004; float2 a=p*.23+float2(T*.10,T*.045), b=p*.71+float2(-T*.16,T*.11), g=float2(0.0,0.0); g+=float2(z.f(a+float2(e,0.0))-z.f(a-float2(e,0.0)),z.f(a+float2(0.0,e))-z.f(a-float2(0.0,e)))/e*.20; g+=float2(z.n(b+float2(e,0.0))-z.n(b-float2(e,0.0)),z.n(b+float2(0.0,e))-z.n(b-float2(0.0,e)))/e*.075; return normalize(float3(-g*saturate(1.1-weg/1600.0),1.0));"

# --- Dachziegel und Schiefer: Reihen nach der Hoehe, Farbe je Stein. Farbe kommt aus dem Material.
ZIEGELDACH = ZUFALL + "float3 p=Pos/100.0; float3 a=abs(Nrm); float u=a.x>a.y?p.y:p.x; float nahe=saturate(1.0-(length(Cam-Pos)-2500.0)/9000.0); float r=floor(p.z/.24), x=u/.30+r*.5; float s=floor(x); float2 f=float2(x-s,p.z/.24-r); float zu=z.h(int2(int(s),int(r))); float fuge=smoothstep(.0,.10,f.x)*smoothstep(.0,.10,1.0-f.x)*lerp(.45,1.0,smoothstep(.0,.35,f.y)); float moos=smoothstep(.56,.74,z.f(float2(u,p.z)*.55)); return lerp(Farbe*(.70+z.f(float2(u,p.z)*.8)*.7)*lerp(.86,(.66+zu*.70)*lerp(.35,1.0,fuge),nahe),float3(.030,.040,.018),moos*.45);"

# --- Anderes Ufer: ein einziges Netz (BuildFar in CallowayWestbruecke.cpp). Uv: Meter auf der Wand, UvA: Breite und Hoehe der Wand, UvB: Nummer des Hauses und Stil, Ton: Wandfarbe.
# Stil 0 Altbau, 1 Buero, 2 Glas, 3 Wohnblock, 4 Art deco, 5 Lager, 6 Kai, 7 Uferstrasse mit fahrenden Lichtern, 9 Huegel. Weit weg gehen einzelne Fenster in Gruppen ueber, damit nichts flimmert.
FERN = ZUFALL + """
float3 p=Pos/100.0; int hs=int(floor(UvB.x+.5)); float stil=floor(UvB.y+.5); bool wand=abs(Nrm.z)<.5; float2 mass=max(UvA,float2(.5,.5)); int seite=abs(Nrm.x)>abs(Nrm.y)?(Nrm.x>0.0?1:2):(Nrm.y>0.0?3:4);
float2 m=stil<.5?float2(3.1,3.3):(stil<1.5?float2(3.4,3.6):(stil<2.5?float2(1.8,3.8):(stil<3.5?float2(3.9,3.0):(stil<4.5?float2(2.5,3.6):float2(6.0,4.6))))); float4 o=stil<.5?float4(.26,.74,.24,.78):(stil<1.5?float4(.03,.97,.34,.84):(stil<2.5?float4(.05,.95,.10,.90):(stil<3.5?float4(.14,.86,.22,.80):(stil<4.5?float4(.22,.78,.14,.86):float4(.30,.70,.45,.75)))));
float2 zahl=max(floor(mass/m),float2(1.0,1.0)), g=Uv/mass*zahl, c=floor(g), f=g-c, fw=max(fwidth(g),float2(.0005,.0005)); float fein=saturate(1.35-max(fw.x,fw.y)*1.5); int2 i=int2(c)+int2(hs*37+seite*401,hs*11);
float flaeche=(o.y-o.x)*(o.w-o.z); float schaerfe=saturate((f.x-o.x)/fw.x+.5)*saturate((o.y-f.x)/fw.x+.5)*saturate((f.y-o.z)/fw.y+.5)*saturate((o.w-f.y)/fw.y+.5); float fenster=wand&&stil<5.5&&mass.y>2.5?lerp(flaeche,schaerfe,fein):0.0; float haus=z.h(int2(hs,77)), hell0=z.h(int2(hs,191));
"""
FERN_FARBE = FERN + """
if(stil>8.5){ float w=z.f(p.xy*.011+p.z*.02); return lerp(float3(.020,.042,.018),float3(.070,.088,.036),w*w)*(.75+.5*z.f(p.xy*.05)); }
if(stil>6.5) return Ton*.7; if(stil>5.5) return wand?Ton*(.55+.5*z.f(float2(Uv.x*.4,Uv.y*1.3)))*lerp(.35,1.0,smoothstep(3.0,8.0,Uv.y)):lerp(float3(.045,.048,.046),float3(.040,.066,.026),smoothstep(.45,.62,z.f(p.xy*.012)));
if(!wand) return lerp(float3(.075,.070,.066),Ton,.35)*(.6+.7*z.f(p.xy*.21));
float alt=.78+.44*z.f(float2(Uv.x*.10,Uv.y*.16)+haus*37.0); float3 mauer=Ton*alt*(.72+.28*smoothstep(0.0,14.0,Uv.y));
float band=lerp(.5,step(f.y,o.z*.55),fein); if(stil<.5) mauer*=lerp(1.0,1.22,band*.6); else if(stil<1.5) mauer*=lerp(.92,1.12,step(f.y,.30)*fein+.5*(1.0-fein)); else if(stil<2.5) mauer*=.55; else if(stil<3.5) mauer=lerp(mauer,float3(.42,.41,.38)*alt,band*.75); else if(stil<4.5) mauer*=lerp(1.0,1.30,(1.0-step(o.x,f.x)*step(f.x,o.y))*fein*.8);
float los=z.h(i+int2(211,17)); float3 glas=lerp(float3(.020,.028,.038),float3(.085,.125,.165),.25+.6*z.f(float2(Uv.x*.05+haus*9.0,Uv.y*.035)))*(.6+.8*lerp(.5,los,fein)); if(stil>1.5&&stil<2.5) glas=lerp(glas,Ton*1.25,.55); else glas=lerp(glas,float3(.30,.27,.22),step(.82,los)*.5*fein);
float sturz=lerp(.35,1.0,smoothstep(0.0,.28,o.w-f.y)); float3 c0=lerp(mauer*lerp(1.0,.80,smoothstep(.10,0.0,o.z-f.y)*step(f.y,o.z)*fein),glas*lerp(1.0,sturz,fein),fenster);
float oben=mass.y-Uv.y; c0=lerp(c0,Ton*1.18,smoothstep(1.5,1.1,oben)*step(6.0,mass.y)*.85); c0*=lerp(1.0,.45,smoothstep(.5,0.0,abs(oben-1.7))*step(6.0,mass.y)); float fuge=mass.y>40.0?smoothstep(.6,.0,abs(Uv.y-floor(Uv.y/39.0+.5)*39.0))*.35:0.0; return c0*(1.0-fuge);
"""
FERN_RAU = FERN + "return lerp(.82,stil>1.5&&stil<2.5?.16:.24,fenster);"
SKYLINE = FERN + """
if(stil>8.5){ float2 k=floor(p.xy/float2(46.0,46.0)); int2 j=int2(k)+int2(4096,4096); float2 e=p.xy/46.0-k-.5; float licht=step(.90,z.h(j))*smoothstep(.10,.02,length(e))*step(p.z,170.0); return float3(1.0,.62,.30)*licht*1.4*Licht; }
if(!wand) return float3(1.0,.62,.32)*.010*Lampen; float unten=p.z-2.2;
if(stil>6.5){ float3 l=float3(0.0,0.0,0.0); for(int k=0;k<4;k++){ float weg0=(k<2?-1.0:1.0)*(11.0+float(k)*2.3)*T+float(k)*173.0, x=(Uv.x+weg0)/(47.0+float(k)*13.0), n=floor(x); float da=step(z.h(int2(int(n)&8191,k*31)),.44), d=abs(x-n-.5)*(47.0+float(k)*13.0); l+=(k<2?float3(1.0,.90,.72)*5.0:float3(1.0,.07,.03)*3.2)*da*smoothstep(1.5,.3,d); } return l*Lampen*smoothstep(1.3,.6,abs(Uv.y-1.2)); }
if(stil>5.5) return float3(1.0,.60,.28)*Lampen*(exp(-(mass.y-Uv.y)/2.6)*(.05+.40*pow(.5+.5*cos(Uv.x/56.0*6.2831853),14.0))+.006);
float quote=stil<.5?.34:(stil<1.5?.30:(stil<2.5?.30:(stil<3.5?.42:(stil<4.5?.32:.05)))); float etage=z.h(int2(int(c.y)+hs*7,hs)); if(stil>.5&&stil<2.5) quote=etage>.70?.88:(etage<.30?.06:.26); quote*=(.6+.8*hell0)*Licht;
float takt=z.h(i+int2(97,13)), q=z.h(i); if(takt<.18) q=z.h(i+int2((int(floor(T/(18.0+takt*260.0)+takt*61.0))&1023)*131,7)); float k2=z.h(i+int2(531,977)); float an=step(1.0-quote,q);
float3 warm=lerp(float3(1.0,.50,.19),float3(1.0,.76,.46),k2), kalt=lerp(float3(1.0,.84,.62),float3(.66,.82,1.0),haus>.55?k2:.25+k2*.4); float3 fa=stil>.5&&stil<2.5?kalt:warm; if(k2>.955) fa=float3(.30,.50,1.0); else if(k2<.012) fa=float3(1.0,.20,.30); float gruppe=z.h(int2(floor(c/float2(4.0,2.0)))+int2(hs*19+seite*7,hs*5));
float3 l=fa*an*fenster*lerp(.55,2.7,k2*k2); l=lerp(fa*fenster*quote*lerp(.25,2.6,gruppe*gruppe)*1.25,l,fein);
float3 schmuck=haus<.16?float3(1.0,.62,.22):(haus<.32?float3(.20,.55,1.0):(haus<.46?float3(1.0,.16,.30):(haus<.58?float3(.10,.95,.70):(haus<.70?float3(.70,.28,1.0):float3(1.0,.86,.62))))); float oben=mass.y-Uv.y, hoch=smoothstep(26.0,44.0,mass.y);
l+=schmuck*Lampen*hoch*step(.42,hell0)*(exp(-oben/3.2)*1.5+smoothstep(.9,.4,oben)*2.2); if(stil>1.5&&stil<2.5&&hell0>.60) l+=schmuck*Lampen*hoch*smoothstep(.9,.35,min(Uv.x,mass.x-Uv.x))*1.6; if(stil>3.5&&stil<4.5) l+=float3(1.0,.70,.38)*Lampen*exp(-Uv.y/11.0)*.34*(.35+.65*(1.0-fenster));
if(unten<5.0&&Uv.y<5.0&&stil<4.5){ float n=floor(Uv.x/7.5), s=z.h(int2(int(n)+hs*13,hs*3+seite)); float3 laden=s<.25?float3(1.0,.30,.16):(s<.45?float3(.25,.60,1.0):(s<.6?float3(.95,.20,.75):float3(1.0,.72,.40))); l+=laden*Lampen*step(.35,z.h(int2(int(n)+hs*17,7)))*smoothstep(.4,.9,Uv.y)*smoothstep(4.4,3.8,Uv.y)*(s>.6?1.0:1.7); }
return l+float3(1.0,.56,.25)*Lampen*(exp(-max(unten,0.0)/12.0)*.085+.0030);
"""
# --- Hafenwasser: am Tag gruenblau, nachts spiegeln sich die Lichter der Ufer als lange, zitternde Streifen (die echte Spiegelung reicht nicht so weit).
MEER_FARBE = ZUFALL + "float2 p=Pos.xy/100.0; float tief=z.f(p*.006+3.0), zug=z.f(float2(p.x*.02+p.y*.006,p.y*.035)); return lerp(float3(.003,.010,.015),lerp(float3(.004,.017,.025),float3(.009,.036,.042),tief),Tag)*(.72+.56*zug);"
MEER_GLANZ = ZUFALL + """
if(abs(Nrm.z)<.5) return float3(0.0,0.0,0.0); float2 p=Pos.xy/100.0; float3 V=normalize(Pos-Cam); float flach=max(length(V.xy),.02), weg=length(Cam-Pos)/100.0; float2 r=V.xy/flach; float steil=max(-V.z,.0004)/flach, ruhe=saturate(weg/900.0);
float2 a=p*.085+float2(T*.05,T*.03), b=p*.36+float2(-T*.13,T*.10); float w1=z.f(a)-.47, w2=z.n(b)-.5; r=normalize(r+float2(-r.y,r.x)*(w1*.16+w2*.07*(1.0-ruhe*.7)));
float t=100000.0, u=0.0; if(r.x<-.02){ float s=(-2425.0-p.x)/r.x; if(s>0.0&&s<t){ t=s; u=p.y+r.y*s; } } if(r.y<-.02){ float s=(-1865.0-p.y)/r.y; if(s>0.0&&s<t){ t=s; u=p.x+r.x*s+9000.0; } } if(r.y>.02){ float s=(1980.0-p.y)/r.y; if(s>0.0&&s<t){ t=s; u=p.x+r.x*s+18000.0; } } if(r.x>.02&&p.x<-1400.0){ float s=(-1400.0-p.x)/r.x; if(s<t){ t=s; u=p.y+r.y*s+27000.0; } }
if(t>5200.0) return float3(0.0,0.0,0.0); float hoch=t*steil*.42+weg*0.0; float3 l=float3(0.0,0.0,0.0);
for(int k=0;k<3;k++){ float br=k==0?15.0:(k==1?31.0:67.0), x=u/br+float(k)*.37, n=floor(x), e=x-n; int2 i=int2(int(n)+20000,k*57); float s=z.h(i), h=z.h(i+int2(311,5)); float3 fa=s<.52?float3(1.0,.58,.26):(s<.72?float3(1.0,.80,.55):(s<.83?float3(.36,.62,1.0):(s<.91?float3(1.0,.16,.26):(s<.96?float3(.16,.95,.66):float3(.72,.30,1.0))))); float hh=lerp(7.0,k==2?90.0:46.0,h*h*h); l+=fa*smoothstep(.5,.12,abs(e-.5))*exp(-hoch/hh)*step(.32,z.h(i+int2(97,401)))*(k==2?.55:1.0); }
float glitzer=lerp(smoothstep(.40,.72,z.f(p*float2(.55,.55)+float2(T*.31,-T*.23))),.42,saturate(weg/420.0)); float streu=lerp(1.0,.45+1.1*z.f(p*.05+T*.03),.6); return l*Licht*(.10+.55*glitzer)*streu*.62*pow(1.0-saturate(-V.z),4.0)*(1.0-smoothstep(3600.0,5200.0,t));
"""
# --- Westbruecke: rostroter Stahl mit Platten und Nietreihen, nachts von unten angestrahlt. Laengs ist die Richtung der Bruecke (Core/CallowayBruecke.cpp).
STAHL = ZUFALL + "float3 p=Pos/100.0; float u=dot(p.xy,float2(.9707,.2402)), q=dot(p.xy,float2(-.2402,.9707)); float2 w=abs(Nrm.z)>.6?float2(u,q):float2(u+q,p.z); float nahe=saturate(1.0-length(Cam-Pos)/9000.0); float2 k=floor(w/float2(2.4,1.9)), l=w-k*float2(2.4,1.9); float rand=min(min(l.x,2.4-l.x),min(l.y,1.9-l.y)); float fuge=smoothstep(.0,.035,rand); float2 niet=float2(l.x-floor(l.x/.2+.5)*.2,l.y-floor(l.y/.19+.5)*.19); float niete=step(rand,.17)*step(.06,rand)*smoothstep(.045,.025,length(niet))*nahe; "
STAHL_FARBE = STAHL + "float rost=smoothstep(.52,.78,z.f(float2(w.x*.9,w.y*.22)+7.0)); float3 c=Farbe*(.80+.40*z.f(w*.35)); c=lerp(c,float3(.105,.050,.026),rost*.45); return c*lerp(1.0,.55+.45*fuge,nahe)*(1.0+niete*.45);"
STAHL_RAU = STAHL + "return .46+.22*z.f(w*.7)-niete*.1;"
STAHL_LICHT = STAHL + "if(abs(Nrm.z)>.6) return float3(0.0,0.0,0.0); float h=p.z-21.0; float strahl=h>0.0?exp(-h/30.0)*.50+exp(-abs(h-54.0)/9.0)*.16+.05:.030*exp(h/9.0); return Farbe*float3(3.2,2.2,1.7)*strahl*Lampen*(.75+.5*z.f(w*.12));"
# Fahrbahn: Uv ist quer und laengs in Metern, UvA.x die Art (0 Fahrbahn, 1 Gehweg, 2 Wendeplatz, 3 Bordstein und Rand). Ab 65 Metern malt sie den Schein der Laternen selbst.
FAHRBAHN = ZUFALL + "float2 p=Uv; float art=floor(UvA.x+.5), nahe=saturate(1.0-length(Cam-Pos)/7000.0), aq=abs(p.x); float korn=z.n(p*23.0), fleck=z.f(p*float2(.55,.16)); float spur=smoothstep(.9,.2,abs(aq-4.3))+smoothstep(.9,.2,abs(aq-6.1)); float s40=p.y-floor(p.y/40.0+.5)*40.0; float dehn=art<.5?smoothstep(.24,.18,abs(s40-20.0)):0.0; float2 fw=max(fwidth(p),float2(.002,.002)); float strich=0.0; if(art<.5&&p.y>18.0){ strich=saturate((.075-abs(aq-7.0))/fw.x+.5)*step(z.f(p*1.7),.72); float t=p.y/9.0-floor(p.y/9.0); strich=max(strich,saturate((.075-aq)/fw.x+.5)*step(t,.45)); } if(art>1.5&&art<2.5){ float b=p.y-floor(p.y/2.8)*2.8; strich=step(26.0,aq)*step(aq,31.5)*step(abs(b-1.4),.06)+step(abs(aq-31.5),.06)*step(1022.0,p.y)*step(p.y,1090.0); } float nassf=lerp(1.0,smoothstep(.62,.40,z.f(p*float2(.30,.11)+5.0)),Feucht); "
FAHRBAHN_FARBE = FAHRBAHN + "float3 c=float3(.026,.027,.030)*(.72+fleck*.55+korn*.25*nahe)*(1.0-spur*.16); if(art>.5&&art<1.5){ float t=p.y-floor(p.y/1.5)*1.5; c=float3(.115,.112,.104)*(.75+z.f(p*1.6)*.5)*lerp(1.0,.55,step(t,.03)*nahe); } if(art>2.5) c=float3(.15,.145,.135)*(.7+z.f(p*2.0)*.5); c=lerp(c,float3(.34,.33,.30),strich*.85); c=lerp(c,float3(.05,.05,.055)*(1.0+.8*step(frac(p.x*2.5),.5)),dehn); return c*lerp(1.0,lerp(.55,.85,nassf),Feucht);"
FAHRBAHN_RAU = FAHRBAHN + "return lerp(art<.5||art>1.5?.72:.80,lerp(.08,.42,nassf)+strich*.08,Feucht)*(1.0-dehn*.4);"
FAHRBAHN_LICHT = FAHRBAHN + "if(abs(Nrm.z)<.5||p.y<20.0) return float3(0.0,0.0,0.0); float weit=smoothstep(5200.0,9500.0,length(Cam-Pos)); float2 d=float2(aq-8.4,s40); if(art>1.5) d=float2(length(p-float2(0.0,1057.0))-3.0,0.0); float g=34.0/(dot(d,d)+34.0); return float3(1.0,.66,.36)*Lampen*weit*(g*sqrt(g)*.42+.012)*(.7+fleck*.5);"
BETON_FARBE = ZUFALL + "float3 p=Pos/100.0; float u=dot(p.xy,float2(.9707,.2402))+dot(p.xy,float2(-.2402,.9707)); float nahe=saturate(1.0-length(Cam-Pos)/9000.0); float brett=z.h(int2(int(floor(p.z/.32))+400,int(floor(u/3.6))+9000)); float lauf=z.f(float2(u*.8,p.z*.10)); float3 c=float3(.215,.205,.188)*(.66+lauf*.62)*lerp(1.0,.88+brett*.24,nahe); float nass=smoothstep(-1.9,-2.9,p.z+z.f(float2(u*.4,1.0))*.8); c=lerp(c,float3(.040,.050,.036),nass*.85); return c*(abs(Nrm.z)>.5?.8:1.0);"
BAKE_FARBE = "float3 p=Pos/100.0; float w=dot(p.xy,float2(-.2402,.9707))+p.z; bool mast=p.z>60.0; float t=mast?p.z/14.0:w/.9; t=t-floor(t); return t<.5?float3(.52,.030,.022):float3(.62,.61,.57);"

# --- Wahrzeichen (Tools/werke_bauen.py): Blech mit Rostfahnen und Nieten, heller Haustein mit Fugen und Schmutz unter den Gesimsen
WERK = ZUFALL + "float3 p=Pos/100.0; float2 w=abs(Nrm.z)>.6?p.xy:float2(abs(Nrm.x)>abs(Nrm.y)?p.y:p.x,p.z); float nahe=saturate(1.0-length(Cam-Pos)/9000.0); "
WERK_FARBE = WERK + "float fahne=z.f(float2(w.x*1.7,w.y*.16)+3.0), fleck=z.f(w*.45+11.0); float rost=smoothstep(.50,.80,fahne*.65+fleck*.45); float2 k=w/float2(2.4,1.5), l=k-floor(k); float fuge=smoothstep(.0,.02,min(l.x,1.0-l.x))*smoothstep(.0,.03,min(l.y,1.0-l.y)); float3 c=Farbe*(.72+.55*fleck)*(.94+.12*z.h(int2(floor(k)))); c=lerp(c,float3(.105,.046,.022),rost*Rost); return c*lerp(1.0,.6+.4*fuge,nahe);"
HAUSTEIN_FARBE = WERK + "float r=floor(w.y/.62); float2 k=float2(w.x/1.25+.5*(r-2.0*floor(r*.5)),w.y/.62), l=k-floor(k); float fuge=smoothstep(.0,.022,min(l.x,1.0-l.x))*smoothstep(.0,.045,min(l.y,1.0-l.y)); float schmutz=smoothstep(.45,.85,z.f(float2(w.x*1.1,w.y*.13)+5.0)); float3 c=Farbe*(.80+.38*z.f(w*.5))*(.93+.14*z.h(int2(floor(k)))); return c*lerp(1.0,.62,schmutz*.7)*lerp(1.0,.68+.32*fuge,nahe);"

# --- Warnlicht auf Tuermen und Kraenen, jedes blinkt in eigenem Takt
WARNLICHT = ZUFALL + "float eigen=z.h(int2(floor(Pos.xy/900.0))); float t=T*(.42+eigen*.12)+eigen; t=t-floor(t); return float3(16.0,.55,.30)*(.10+smoothstep(.0,.08,t)*smoothstep(.52,.36,t));"

# --- Regen: drei Zylinder um die Kamera, jeder mit eigenen feinen Faeden
REGEN = ZUFALL + """
float3 d=Pos-Cam; float r=length(d.xy); int L=r<360.0?0:(r<950.0?1:2); float bahnen=L==0?190.0:(L==1?430.0:780.0), P=L==0?230.0:(L==1?300.0:380.0);
float x=(atan2(d.y,d.x)/6.2831853+.5)*bahnen; float c=floor(x), h=z.h(int2(int(c),L*71+3)); float y=(Pos.z+T*(950.0+h*350.0))/P+h*37.0; float q=floor(y), f=y-q; float s=z.h(int2(int(c)+L*977,int(q)));
float breit=max(L==0?.016:.03,fwidth(x)*.75); float faden=smoothstep(breit,0.0,abs(x-c-.5-(s-.5)*.7)); float lang=lerp(.07,.16,s); float zug=smoothstep(0.0,lang*.25,f)*smoothstep(lang,lang*.45,f);
return faden*zug*step(.30,s)*(L==0?.26:(L==1?.34:.38))*smoothstep(2.0,1.0,abs(d.z)/max(r,1.0))*step(z.h(int2(int(c),L*13+5)),.25+Menge*.75)*(.35+Menge*.65);
"""

# --- Ziel am Boden: niedriger Ring aus weichem Licht. Die Hoehe zaehlt ab der Strasse, die Deckel des Zylinders bleiben leer.
ZIEL = "float seite=smoothstep(.5,.2,abs(normalize(Nrm).z)); float h=saturate(Pos.z/115.0); float saum=pow(1.0-h,2.6), kante=smoothstep(.22,.12,h); return float3(1.0,.56,.16)*seite*(saum*.42+kante*.7)*(.86+.14*sin(T*1.4));"

# --- Figuren: Stoff umfaerben, ohne Hemd, Krawatte und Knoepfe zu treffen. Stark 0 = Bild unveraendert.
TUCH = "float l=dot(Bild,float3(.30,.59,.11)), hoch=max(Bild.r,max(Bild.g,Bild.b)), tief=min(Bild.r,min(Bild.g,Bild.b)); float tuch=smoothstep(.17,.10,l)*smoothstep(.78,.55,(hoch-tief)/max(hoch,.001)); return lerp(Bild,Farbe*clamp(l/.035,.35,2.2),Stark*tuch);"
# Wolle: feiner Flaum am Rand der Figur, damit der Anzug nicht wie Plastik glaenzt
# Blut 0 bis 1: ein kleiner dunkler Fleck auf Brusthoehe nach einem Treffer. Leib ist die Mitte der Figur.
TUCH_WOLLE = ZUFALL + TUCH.replace("return ", "float3 c=") + " if(Blut>.01){ float hoch2=(Pos.z-Leib.z-30.0)/7.0; float fleck=smoothstep(.66,.76,z.f(Uv*13.0)*.62+exp(-hoch2*hoch2)*.40); c=lerp(c,float3(.032,.0012,.0010),fleck*saturate(Blut)*.85); } if(Trauer>.01){ float hell=dot(c,float3(.3,.59,.11)); float bunt=max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b)); float hemd=smoothstep(.30,.50,hell)*(1.0-smoothstep(.25,.45,bunt)); c=lerp(c,lerp(float3(.008,.008,.010)+hell*.10,float3(hell,hell,hell)*.95,hemd),saturate(Trauer)); } float3 V=normalize(Cam-Pos); float rand=pow(1.0-saturate(dot(normalize(Nrm),V)),3.0); return (c+(c*.7+.006)*rand)*Relief.b;"
# Koepergewebe: schraege Rippen, nur aus der Naehe. Dazu Naehte und Falten aus dem Reliefbild (Tools/falten_bauen.py)
# Liest Unreal das Bild trotz allem als Farbe (sRGB), waere flach .216 statt .5: Dann kippt jedes Stoffstueck in seine eigene Richtung und wird schwarz. Deshalb zurueckrechnen.
TUCH_NORMALE = ZUFALL + "float2 rg=Relief.rg; if(rg.x+rg.y<.64) rg=1.055*pow(max(rg,.0031308),1.0/2.4)-.055; float2 zug=(rg-.5019608)*2.0; zug/=sqrt(max(.12,1.0-dot(zug,zug))); float nah=saturate(1.0-(length(Cam-Pos)-70.0)/170.0); if(nah<=0.0) return normalize(float3(zug,1.0)); float2 p=Uv*420.0; float w=(p.x+p.y)*6.2831853+z.n(p*.7)*1.6; float2 g=float2(1.0,1.0)*cos(w)*.16+(float2(z.n(p*3.1),z.n(p*3.1+17.3))-.5)*.22; return normalize(float3(zug+g*nah,1.0));"
# Haut: Poren und feine Unebenheit aus der Naehe, Lippen glaenzen etwas mehr
HAUT_HOEHE = ZUFALL.replace("} z;", "float pore(float2 p){ return n(p)*.55+n(p*2.3+5.1)*.30+n(p*.23+9.7)*.9; } } z;")
HAUT_NORMALE = HAUT_HOEHE + "float nah=saturate(1.0-(length(Cam-Pos)-45.0)/230.0); if(nah<=0.0) return float3(0.0,0.0,1.0); float2 p=Uv*620.0; float a=z.pore(p); float2 g=float2(z.pore(p+float2(.35,0.0))-a,z.pore(p+float2(0.0,.35))-a); return normalize(float3(g*-.52*nah,1.0));"
# Hautfarbe: lebende Haut ist nie gleichmaessig. Etwas mehr und weniger Blut in Flecken, Poren aus der Naehe einen Hauch dunkler.
HAUT_FARBE = HAUT_HOEHE + "float nah=saturate(1.0-(length(Cam-Pos)-45.0)/230.0); float blut=z.f(Uv*31.0)-.47, fein=z.f(Uv*140.0+7.0)-.47; float3 c=Bild*(1.0+blut*float3(.10,-.06,-.05)+fein*.07); float2 rachen=smoothstep(float2(.745,.850),float2(.757,.862),Uv)*step(Uv.x,.94); c*=lerp(float3(1,1,1),float3(.20,.13,.12),rachen.x*rachen.y); return c*(1.0-smoothstep(.62,.30,z.pore(Uv*620.0)/1.75)*.10*nah);"
# Zaehne: in der Vorlage grau mit schwarzen Fugen. Hier warm elfenbeinfarben, vorn hell, zu den Backenzaehnen hin im Mundschatten. Zahnfleisch bleibt rot, aber dunkler.
ZAEHNE_FARBE = "float hell=dot(Bild,float3(.3,.59,.11)), rot=saturate((Bild.r-Bild.g)*4.0-.12); float vorn=saturate(dot(normalize(Nrm),normalize(Cam-Pos))); float3 zahn=float3(.62,.56,.46)*lerp(.62,1.0,smoothstep(.10,.55,hell)); return lerp(zahn,Bild*float3(.55,.42,.42),rot)*lerp(.22,1.0,vorn*vorn);"
ZUNGE_FARBE = "float vorn=saturate(dot(normalize(Nrm),normalize(Cam-Pos))); return Bild*float3(.42,.27,.26)*lerp(.35,1.0,vorn);"
# Glanz am Rand: Bei Haut und Haar liegt Flaum davor. Ohne das blitzen Ohrkanten und Haarspitzen im Gegenlicht weiss auf.
HAAR_FARBE = "float l=max(dot(Bild,float3(.3,.59,.11)),.001); return Bild*lerp(1.0,(.30+(l-.36)*.45)/l,smoothstep(.12,.26,l));"  # graues und weisses Haar: weniger Streifen, nicht ueberstrahlt
RANDGLANZ = "float vorn=saturate(dot(normalize(Nrm),normalize(Cam-Pos))); return Voll*lerp(.12,1.0,smoothstep(.05,.55,vorn));"
HAUT_RAU = ZUFALL + "float lippe=saturate((Bild.r-Bild.g*1.9)*5.0); return lerp(.50,.42,lippe)+(z.f(Uv*46.0)-.47)*.24+(z.n(Uv*620.0)-.5)*.10;"
SCHUH = "float l=dot(Bild,float3(.30,.59,.11)); return lerp(Bild,Farbe*clamp(l/.03,.4,2.0),Stark);"

# --- Beulen im Wagen. Beule1 bis 8: Laenge, Breite (cm im Wagen) und Tiefe in cm, die Hoehe ist immer die Guertellinie. Muss zu ACallowayCar::Bash passen.
# Lo ist der Punkt im Wagen. Ergebnis: Verschiebung im Wagen (xyz) und wie stark der Punkt getroffen ist (w).
BEULEN_KERN = """float3 b[8]={Beule1,Beule2,Beule3,Beule4,Beule5,Beule6,Beule7,Beule8}; float3 weg=float3(0.0,0.0,0.0); float wucht=0.0;
for(int i=0;i<8;i++){ float tief=b[i].z; if(tief<.5) continue; float3 d=Lo-float3(b[i].xy,58.0); d.z*=.55; float r=length(d)/(46.0+tief*1.9); if(r>=1.0) continue;
float k=1.0-r*r; k=k*k*(3.0-2.0*k); float2 lage=abs(b[i].xy)/float2(235.0,92.0); float quer=smoothstep(-.12,.12,lage.y-lage.x); float3 rein=normalize(float3(-sign(b[i].x)*(1.0-quer)*1.0001,-sign(b[i].y)*quer*1.0001,-.06));
float falte=sin(Lo.y*.082+Lo.z*.045+b[i].x)*sin(Lo.x*.071-Lo.z*.093+b[i].y)+.28*sin(Lo.y*.19-Lo.z*.12+Lo.x*.16+b[i].y); weg+=rein*tief*lerp(1.0,.62,quer)*k*(.84+.26*falte); weg.z+=tief*.20*k*(falte+.25)*smoothstep(45.0,85.0,Lo.z)*(1.0-quer); wucht=max(wucht,k*saturate(tief/16.0)); }
"""
# Vor den Raedern gibt das Blech kaum nach, sonst steckt der Reifen in der Stossstange.
BEULEN_WEG = BEULEN_KERN + "float frei=max(smoothstep(46.0,84.0,abs(abs(Lo.x)-157.0)),smoothstep(66.0,40.0,abs(Lo.y))); weg*=lerp(.12,1.0,frei); float lang=length(weg); return lang>30.0?weg*30.0/lang:weg;"
# Geknicktes Blech: Dort zaehlt die Flaeche selbst statt der weichen Normale, und der Lack ist zerkratzt.
BEULEN_NORMALE = BEULEN_KERN + "float3 f=cross(ddx(Pos),ddy(Pos)); float l=length(f); if(l<1e-6||wucht<=.02) return normalize(Nrm); f/=l; if(dot(f,Nrm)<0.0) f=-f; return normalize(lerp(normalize(Nrm),f,saturate(wucht*.75)));"
BEULEN_FARBE = BEULEN_KERN + "float strich=sin(Lo.x*1.9+Lo.z*4.3)*sin(Lo.x*.7-Lo.z*2.9+Lo.y*3.1); float kratz=smoothstep(.35,.75,strich)*smoothstep(.25,.75,wucht); return lerp(Farbe*(1.0-.35*wucht),float3(.16,.16,.165),kratz*.8);"
BEULEN_LICHT = BEULEN_KERN + "return Farbe*(1.0-smoothstep(.12,.4,wucht));"
BEULEN_RAU = BEULEN_KERN + "return lerp(Rau,.55,saturate(wucht*1.1));"

# --- Autoglas mit Einschuessen: Loch1 bis 6 in cm im Bauteil, unbenutzte liegen weit weg. Seite 0 = Front und Heck, 1 = Seitenscheiben. Weg 1 = herausgefallen, Zacken bleiben am Rahmen.
# Ergebnis: Deckkraft (x), Helligkeit der Risse (y)
GLAS_BRUCH = ZUFALL + """float3 l[6]={Loch1,Loch2,Loch3,Loch4,Loch5,Loch6}; float2 p=Seite>.5?float2(Lo.x,Lo.z*1.05):float2(Lo.y,Lo.z*1.7-Lo.x*.55); float riss=0.0, offen=0.0, matt=0.0;
for(int i=0;i<6;i++){ if(l[i].z<-900.0) continue; float2 m=Seite>.5?float2(l[i].x,l[i].z*1.05):float2(l[i].y,l[i].z*1.7-l[i].x*.55); float2 d=p-m; float r=length(d), eigen=z.h(int2(int(l[i].x*7.0)+3000,int(l[i].z*7.0+l[i].y*3.0)+3000)); if(r>62.0) continue;
float w=atan2(d.y,d.x)/6.2831853+.5+(z.n(float2(r*.16,eigen*50.0))-.5)*.035; float zahl=11.0+floor(eigen*5.0), s=w*zahl+eigen, nr=floor(s), los=z.h(int2(int(nr)+40,int(eigen*900.0)));
float quer=(.5-abs(frac(s)-.5))*6.2831853*r/zahl, fein=max(.16,fwidth(p.x)+fwidth(p.y)); riss=max(riss,smoothstep(fein+.12,fein*.35,quer)*step(r,16.0+los*44.0)*(1.0-r/75.0));
float ring=r*(1.0+(z.h(int2(int(nr)+90,int(eigen*700.0)))-.5)*.20); float k=min(abs(ring-4.2),min(abs(ring-8.6-eigen*3.0),abs(ring-17.0-eigen*6.0))); riss=max(riss,smoothstep(fein+.10,fein*.3,k)*step(.28,z.h(int2(int(nr),int(floor(ring*.13))+int(eigen*500.0)))));
offen=max(offen,step(r,.85+.35*los)); matt=max(matt,exp(-r*.42)); }
float2 mitte=Seite>.5?float2(MitteS.x,MitteS.z*1.05):float2(MitteS.y,MitteS.z*1.7-MitteS.x*.55); float2 halb=Seite>.5?float2(HalbS.x,HalbS.z*1.05):float2(HalbS.y,HalbS.z*1.7+HalbS.x*.55); float2 e=halb-abs(p-mitte); float rand=min(e.x,e.y); float zacke=abs(frac((p.x+p.y*.6)*.11+z.n(p*.05)*2.0)-.5)*2.0;
if(Weg>.5&&rand>1.2+zacke*zacke*8.5) return float2(0.0,0.0); if(offen>.5) return float2(0.0,0.0); float hell=saturate(riss*.9+matt*.75); return float2(max(.42,hell),hell);"""

# --- Glas: von vorn klar, am Rand dicht und hell
GLAS_DICHTE = "float k=1.0-saturate(abs(dot(normalize(Nrm),normalize(Cam-Pos)))); return lerp(Mitte,Rand,pow(k,2.2));"
GLAS_GLANZ = "float k=1.0-saturate(abs(dot(normalize(Nrm),normalize(Cam-Pos)))); return Farbe*Leucht*(.35+1.4*k*k);"

# --- Dampf ueber dem Gully: Mantel eines Zylinders, weich an den Raendern, zieht nach oben
DAMPF = ZUFALL + """
if(abs(Nrm.z)>.5) return 0.0; float3 V=normalize(Pos-Cam); float rand=abs(dot(normalize(Nrm.xy+.0001),normalize(V.xy+.0001))); float h=1.0-Uv.y; float2 p=float2(Pos.x+Pos.y,Pos.z)/100.0;
float w=z.f(p*float2(1.6,.9)-float2(0.0,T*.75))+z.f(p*float2(3.1,1.7)+float2(T*.12,-T*1.3))*.5; return smoothstep(.50,1.05,w)*smoothstep(.15,.9,rand)*smoothstep(0.0,.12,h)*smoothstep(1.0,.25,h)*.30;
"""

# --- Innenraeume der Story-Szenen. Die Zimmer stehen gerade in der Welt, deshalb reicht die Weltlage in Metern. a, b: Lage auf der Flaeche.
FLAECHE = ZUFALL + "float3 p=Pos/100.0, N=abs(Nrm); float2 q=N.z>.5?p.xy:(N.x>.5?p.yz:p.xz); "
MASER = "float zug=z.f(float2(e.x*1.3,e.y*26.0)+los*31.0); float ring=.5+.5*sin((e.y*9.0+z.f(float2(e.x*.8,e.y*3.0)+los*17.0)*5.0)*6.2831853); float ton=.62+zug*.75+ring*.22; "
INNEN_DIELEN = FLAECHE + "float r=floor(q.y/.14), los=z.h(int2(int(r),3)); float laenge=q.x/2.2+los*5.0; float s=floor(laenge); los=z.h(int2(int(s),int(r))); float2 e=q; " + MASER + "float fuge=smoothstep(.0,.05,min(frac(q.y/.14),1.0-frac(q.y/.14)))*smoothstep(.0,.004,min(frac(laenge),1.0-frac(laenge))); return Farbe*ton*(.75+los*.5)*lerp(.15,1.0,fuge);"
INNEN_HOLZ = FLAECHE + "float los=z.h(int2(int(floor(q.x/.55)),int(floor(p.z/1.2)))); float2 e=N.z>.5?q:q.yx; " + MASER + "return Farbe*ton*(.85+los*.3);"
INNEN_TAPETE = FLAECHE + "float2 g=q/float2(.32,.46); g.x+=frac(floor(g.y)*.5)>.25?.5:0.0; float2 l=frac(g)-.5; float w=atan2(l.y,l.x), d=length(l*float2(1.0,1.15)); float blatt=smoothstep(.02,-.02,d-.30-.11*cos(w*4.0)-.05*cos(w*8.0)); float kern=smoothstep(.02,-.02,abs(d-.17)-.025); float streif=.5+.5*cos(q.x/.32*12.566); float m=saturate(blatt-kern*.7); return Farbe*(.82+.18*streif+z.n(q*90.0)*.12)*lerp(1.0,1.75,m*.55)*lerp(.75,1.05,saturate(z.f(q*.9)*1.4));"
INNEN_KACHEL = FLAECHE + "float g=N.z>.5?.30:.15; float2 c=q/g; float2 i=floor(c), l=min(frac(c),1.0-frac(c)); float fuge=smoothstep(.0,.05,min(l.x,l.y)); float los=z.h(int2(i)); float schach=N.z>.5&&frac((i.x+i.y)*.5)>.25?.09:1.0; return lerp(Farbe*.30,Farbe*schach*(.86+los*.24),fuge);"
INNEN_MARMOR = FLAECHE + "float2 v=q*2.6+float2(z.f(q*1.9),z.f(q*1.9+9.0))*1.5; float ader=1.0-abs(2.0*z.f(v)-1.0)*1.0; ader=pow(saturate(ader),34.0); float fein=pow(saturate(1.0-abs(2.0*z.f(v*2.7+4.0)-1.0)),22.0); return Farbe*(.75+z.f(q*3.0)*.5)+float3(.42,.38,.32)*(ader*.24+fein*.09);"
INNEN_STOFF = FLAECHE + "float2 f=q*140.0; float web=.5+.25*sin(f.x*6.2831853)+.25*sin(f.y*6.2831853); float2 m=abs(frac(q/float2(.62,.62))-.5); float raute=smoothstep(.02,.0,abs(m.x+m.y-.36)-.02)+smoothstep(.02,.0,abs(m.x+m.y-.22)-.008); return Farbe*(.75+web*.3+z.f(q*6.0)*.4)+float3(.16,.10,.035)*saturate(raute)*(N.z>.5?1.0:0.0);"
INNEN_BILD = FLAECHE + "float2 g=q*float2(1.4,2.4); float wolke=z.f(g*1.7+z.f(g*3.0)*1.5); float berg=z.f(float2(q.x*2.2,3.0))*.5; float unten=smoothstep(.015,-.015,q.y-401.62-berg*.34); float3 himmel=lerp(float3(.10,.085,.05),float3(.36,.24,.11),wolke); float3 land=lerp(float3(.018,.022,.012),float3(.07,.055,.025),z.f(g*4.0)); return lerp(himmel,land,unten)*(.8+z.n(q*160.0)*.25);"
