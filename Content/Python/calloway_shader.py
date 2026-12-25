"""Shader-Bausteine (HLSL) fuer calloway_einrichten.py. Eigene Datei, damit sie sich auch ohne Unreal ansehen lassen (Tests/shader_ansehen.py).

Der Zufall rechnet mit ganzen Zahlen. Die uebliche Fassung frac(sin(x) * 43758) springt an Rasterlinien, weil der Shader-Compiler die
Rechnung umstellt und anders rundet. Genau das war die harte Kante quer durch den nassen Asphalt."""

ZUFALL = """
struct Z { float h(int2 p){ uint n=uint(p.x)*1597334677u ^ uint(p.y)*3812015801u; n=(n^(n>>15u))*2246822519u; n^=n>>13u; return float(n&16777215u)/16777216.0; }
float n(float2 p){ float2 g=floor(p), f=p-g; int2 i=int2(g); f=f*f*(3.0-2.0*f); return lerp(lerp(h(i),h(i+int2(1,0)),f.x), lerp(h(i+int2(0,1)),h(i+int2(1,1)),f.x), f.y); }
float f(float2 p){ return n(p)*.5+n(p*2.03+7.1)*.25+n(p*4.01+3.7)*.125+n(p*8.1+1.3)*.0625; } } z;
"""

# --- Boden: trockene und nasse Stellen, Ringe der Regentropfen (nur nah an der Kamera)
# Belag aus der Lage in der Stadt: Kopfsteinpflaster in jeder zweiten Strasse, sonst geflickter Asphalt mit Pflasterrinne am Rand,
# Gehwegplatten mit Randsteinen. FELD ist der Abstand der Strassen in Metern, HALB die halbe Strassenbreite (CallowayCore.h, CallowayCity.h).
# belag() gibt Hoehe, Zufallswert des Steins und Art zurueck: 0 Asphalt, 1 Pflaster, 2 Platte, 3 Randstein, 4 Flicken.
FELD, HALB = 80.0, 10.0
BELAG = ZUFALL.replace("} z;", """float2 stein(float2 p, float2 g, float rund, float schief){ float reihe=floor(p.y/g.y); float x=p.x/g.x+reihe*.5+h(int2(int(reihe),7))*schief; float s=floor(x); float zu=h(int2(int(s),int(reihe)));
float2 r=float2(min(x-s,1.0-x+s)*g.x, min(p.y/g.y-reihe,1.0-p.y/g.y+reihe)*g.y)-(zu*.004+.004); float d=min(r.x,r.y)-saturate(1.0-length(r)/(rund+.001))*rund*.35; return float2(smoothstep(0.0,rund,d)*(1.0-zu*.18*step(.02,rund)),zu); }
float2 kopf(float2 p, float2 g){ float reihe=floor(p.y/g.y), zr=h(int2(int(reihe),7)); float x=p.x/g.x+reihe*.5+zr*.35+n(p*2.3)*.12; float s=floor(x); float zu=h(int2(int(s),int(reihe))); float2 u=float2(x-s,p.y/g.y-reihe)*2.0-1.0; u=u*(1.0+zu*.10)+(n(p*19.0)-.5)*.14; u*=u; u*=u;
return float2(saturate(1.0-u.x)*saturate(1.0-u.y)*(1.0-zu*.16),zu); }
float3 belag(float2 p){ float2 k=floor(p/FELD+.5), d=p-k*FELD, a=abs(d); 
if(WEG>.5){ bool quer=abs(a.x-HALB)<abs(a.y-HALB); float rand=min(a.x,a.y)-HALB; if(a.x<HALB+.34||a.y<HALB+.34){ float2 q=a.x<HALB+.34?p.yx:p; return float3(stein(float2(q.x,.5),float2(1.25,1.0),.012,0.0),3.0); } return float3(stein(quer?p.yx:p,float2(1.2,.8),.007,0.0),2.0); }
bool sx=a.x<HALB, sy=a.y<HALB; bool px=h(int2(int(k.x),91))<.5, py=h(int2(int(k.y),92))<.5; bool pf=(sx&&sy)?(px&&py):(sx?px:py); float kante=HALB-(sx?a.x:a.y);
if((sx||sy)&&(pf||(kante<.95&&!(sx&&sy)))) return float3(kopf(((sx&&!sy)!=(pf==false))?p:p.yx,float2(.19,.135)),1.0);
float2 f=floor(p/float2(6.7,5.3)), l=p-f*float2(6.7,5.3); float zf=h(int2(int(f.x)+311,int(f.y))); float2 ga=float2(1.2+zf*4.0,.9+h(int2(int(f.x),int(f.y)+57))*2.8); if(zf<.24&&l.x>.6&&l.y>.5&&l.x<.6+ga.x&&l.y<.5+ga.y){ float r=min(min(l.x-.6,.6+ga.x-l.x),min(l.y-.5,.5+ga.y-l.y)); return float3(.62+smoothstep(.0,.05,r)*.12,zf*4.0,4.0); }
float riss=abs(n(p*.55+n(p*2.1)*.9+n(p*7.0)*.16)-.5); return float3(.55+n(p*90.0)*.16-smoothstep(.007,.0,riss)*.5*step(.45,n(p*.21+31.0)),.5,0.0); } } z;""").replace("FELD", str(FELD)).replace("HALB", str(HALB))
BELAG += "float2 p=Pos.xy/100.0; float nah=saturate(1.0-(length(Cam-Pos)-400.0)/3200.0); float3 b=z.belag(p); if(b.z>.5&&b.z<1.5) nah=saturate(1.0-(length(Cam-Pos)-500.0)/1700.0); float w=smoothstep(.36,.58,z.f(p*GROESSE)); float pegel=lerp(b.z>.5&&b.z<1.5?.72:1.2,-.05,w); float nass=smoothstep(-.10,.10,pegel-b.x); "
BODEN_FARBE = BELAG + """float s=z.n(p*37.0)*.35+z.f(p*.8)*.9; float3 fa=float3(FARBE); float fuge=lerp(.62,smoothstep(.0,.42,b.x),nah); float ton=lerp(.5,b.y,nah);
if(b.z>.5&&b.z<1.5) fa=lerp(float3(.030,.030,.034),float3(.066,.060,.054),ton)*lerp(.28,1.0,fuge)*(.8+z.n(p*140.0)*.4); else if(b.z>1.5&&b.z<2.5) fa*=lerp(.72,1.25,ton)*lerp(.35,1.0,fuge); else if(b.z>2.5&&b.z<3.5) fa=float3(.105,.102,.098)*lerp(.85,1.1,ton)*lerp(.35,1.0,fuge); else if(b.z>3.5) fa*=.62; else fa*=lerp(.35,1.0,smoothstep(.1,.5,b.x))*(.82+z.n(p*150.0)*.4);
return fa*(.55+s)*lerp(1.0,.55,nass);"""
BODEN_RAU = BELAG + "float t=TROCKEN; if(b.z>.5&&b.z<1.5) t=.30+b.y*.12; if(b.z>3.5) t=.34; return lerp(t+(z.n(p*61.0)-.5)*.10,NASS,lerp(1.0-w,nass,nah));"
TROPFEN = ZUFALL + """
float2 p=Pos.xy/100.0; float nah=saturate(1.0-(length(Cam-Pos)-300.0)/1300.0); float2 neig=float2(0.0,0.0); float funke=0.0;
if(nah>0.0) for(int k=0;k<3;k++){ float2 q=p*(3.2+float(k)*1.3)+float(k)*11.3; int2 c=int2(floor(q)); float2 f=q-floor(q)-.5; float h=z.h(c+k*97); float t=T*(1.0+h*.7)+h*7.0; int lauf=int(floor(t)); t=t-floor(t);
float2 d=f-(float2(z.h(c+int2(lauf,31)),z.h(c+int2(57,lauf)))-.5)*.5; float r=max(length(d),.004), x=r-t*.24; float ring=sin(x*95.0)*exp(-abs(x)*34.0)*(1.0-t)*(1.0-t); neig+=d/r*ring; funke+=smoothstep(.035,.0,r)*smoothstep(.10,.0,t); }
"""
BODEN_NORMALE = TROPFEN + "return normalize(float3(neig*.30*nah,1.0));"
# Tropfenringe nur im Wasser, sonst die Woelbung der Steine. Normale in Weltrichtung, Seitenflaechen bleiben glatt.
BODEN_RELIEF = BELAG + """if(abs(Nrm.z)<.5) return Nrm; float2 g=float2(0.0,0.0); if(nah>0.0){ float e=.007; g=float2(z.belag(p+float2(e,0.0)).x-b.x,z.belag(p+float2(0.0,e)).x-b.x)/e*(b.z>.5&&b.z<1.5?.022:(b.z<.5?.0045:.010)); g=clamp(g,-.9,.9)*nah*nah*(1.0-nass); }
return normalize(float3(Ring.xy*nass-g,1.0));"""
BODEN_FUNKE = TROPFEN + "return float3(.55,.65,.8)*funke*nah*.10;"
# Laternen in der Ferne: Echtes Licht haben nur die 72 naechsten (UpdateLights in CallowayCity.cpp). Weiter weg malt der Boden den Schein
# selbst, sonst sind die Strassen von oben schwarz. ORT der Laternen in Metern ab der Kreuzung: 23 entlang, 9.25 quer (wie in Build).
LATERNEN = ZUFALL + """
float weit=smoothstep(6500.0,11500.0,length(Cam-Pos)); if(weit<=0.0||abs(Nrm.z)<.5) return float3(0.0,0.0,0.0); float2 p=Pos.xy/100.0, d=p-floor(p/FELD+.5)*FELD;
float2 a=float2(abs(d.x)-23.0,d.y-9.25), b=float2(d.x-9.25,abs(d.y)-23.0); float ga=34.0/(dot(a,a)+34.0), gb=34.0/(dot(b,b)+34.0); float hell=ga*sqrt(ga)+gb*sqrt(gb);
float w=smoothstep(.36,.58,z.f(p*GROESSE)); float3 V=normalize(Pos-Cam); float2 q=p+V.xy/max(-V.z,.06)*5.3, r=normalize(V.xy+.0001); q-=floor(q/FELD+.5)*FELD; a=float2(abs(q.x)-23.0,q.y-9.25); b=float2(q.x-9.25,abs(q.y)-23.0);
float2 la=float2(dot(a,r),dot(a,float2(-r.y,r.x))), lb=float2(dot(b,r),dot(b,float2(-r.y,r.x))); la*=la; lb*=lb; float glanz=(exp(-la.x*.012-la.y*.5)+exp(-lb.x*.012-lb.y*.5))*lerp(.12,.9,w);
return float3(1.0,.60,.28)*weit*(hell*(.55+z.f(p*.8)*.7)*STARK+glanz*STARK*1.5+.004);""".replace("FELD", str(FELD))
# --- Stein: Simse, Pfosten und Daecher. Auf Daechern liegt Teerpappe mit Naehten, Pfuetzen und hier und da ein Oberlicht.
DACH = ZUFALL + "float3 p=Pos/100.0; bool dach=Nrm.z>.5&&p.z>7.5&&p.z<300.0; float2 q=p.xy; float2 k=floor(q/float2(13.0,11.0)), l=q-k*float2(13.0,11.0)-float2(6.5,5.5); float los=z.h(int2(k)+int2(int(p.z*3.0),41)); float2 e=abs(l)-float2(1.9,1.2); float licht=dach&&los<.16?step(max(e.x,e.y),0.0):0.0; float rand=dach&&los<.16?step(max(e.x,e.y),.16)-licht:0.0; float nass=dach?smoothstep(.56,.70,z.f(q*.27+p.z))*.9:0.0; "
DACH_FARBE = DACH + "if(!dach) return float3(.06,.056,.052)*(.75+z.f(float2(p.x+p.y,p.z)*1.7)*.55); float naht=smoothstep(.0,.05,abs(frac(q.x/1.05)-.5)-.44); float ton=.7+z.f(q*.5)*.7+(z.h(int2(int(floor(q.x/1.05+.5)),int(floor(q.y/8.0))))-.5)*.22; return lerp(lerp(float3(.050,.052,.058)*ton,float3(.020,.021,.024),naht*.6)*lerp(1.0,.5,nass),float3(.10,.10,.10),rand);"
DACH_RAU = DACH + "return !dach?.7:(licht>.5?.12:lerp(.62,.06,nass));"
DACH_LICHT = DACH + "if(licht<.5) return float3(0.0,0.0,0.0); float2 s=abs(frac(l/float2(.95,1.2))-.5); float steg=step(max(s.x,s.y),.46); return lerp(float3(1.0,.62,.30),float3(.55,.75,1.0),step(.13,los))*steg*(.35+z.n(q*1.3)*.5);"

# --- Fassaden
FENSTER = ZUFALL + """
float3 p=Pos/100.0; float3 a=abs(Nrm); if(a.z>.5) return LEER;
float u=a.x>a.y?p.y:p.x, tiefe=a.x>a.y?p.x:p.y; float2 g=float2(u/BREITE,p.z/3.5), c=floor(g), f=g-c; int2 ci=int2(c);
float2 r=float2(.5-RAHMEN*.5,.5-.34); float w=smoothstep(r.x,r.x+.02,f.x)*smoothstep(r.x,r.x+.02,1.0-f.x)*smoothstep(r.y,r.y+.02,f.y)*smoothstep(r.y,r.y+.02,1.0-f.y);
w*=step(.03,abs(f.x-.5)); float q=z.h(ci+int2(int(floor(tiefe/9.0))*17,0)), e=step(1.0-ANTEIL,q), k=z.h(ci+int2(531,977));
"""
FENSTER_LICHT = "float vorhang=lerp(.30,1.0,smoothstep(.2,.8,f.y))*lerp(.55,1.2,z.n(float2(u,p.z)*3.0)); float3 warm=lerp(float3(1.0,.46,.15),float3(1.0,.68,.36),k); float3 fa=k>.93?float3(.42,.62,1.0):warm; float weit=smoothstep(6500.0,11500.0,length(Cam-Pos)); float3 wand=float3(WAND)*(.6+z.f(float2(u,p.z)*.7)*.8)*weit; return fa*w*e*vorhang*lerp(.35,2.6,k*k)+wand*(1.0-w)*(float3(1.0,.60,.28)*exp(-p.z/7.0)*1.6+float3(.10,.14,.26)*.35);"
FENSTER_WAND = "float s=.7+z.f(float2(u,p.z)*.7)*.8-smoothstep(.93,1.0,f.y)*.3; float lauf=z.f(float2(u*2.3,p.z*.16)); return lerp(float3(WAND)*s*lerp(.55,1.15,lauf), float3(.006,.008,.012), w);"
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
SCHILD_BLECH = "return Texture2DSample(Bild,BildSampler,UvA).bbb*float3(.10,.11,.13);"

# --- Regen: drei Zylinder um die Kamera, jeder mit eigenen feinen Faeden
REGEN = ZUFALL + """
float3 d=Pos-Cam; float r=length(d.xy); int L=r<360.0?0:(r<950.0?1:2); float bahnen=L==0?190.0:(L==1?430.0:780.0), P=L==0?230.0:(L==1?300.0:380.0);
float x=(atan2(d.y,d.x)/6.2831853+.5)*bahnen; float c=floor(x), h=z.h(int2(int(c),L*71+3)); float y=(Pos.z+T*(950.0+h*350.0))/P+h*37.0; float q=floor(y), f=y-q; float s=z.h(int2(int(c)+L*977,int(q)));
float breit=max(L==0?.016:.03,fwidth(x)*.75); float faden=smoothstep(breit,0.0,abs(x-c-.5-(s-.5)*.7)); float lang=lerp(.07,.16,s); float zug=smoothstep(0.0,lang*.25,f)*smoothstep(lang,lang*.45,f);
return faden*zug*step(.30,s)*(L==0?.26:(L==1?.34:.38))*smoothstep(2.0,1.0,abs(d.z)/max(r,1.0));
"""

# --- Figuren: Stoff umfaerben, ohne Hemd, Krawatte und Knoepfe zu treffen. Stark 0 = Bild unveraendert.
TUCH = "float l=dot(Bild,float3(.30,.59,.11)), hoch=max(Bild.r,max(Bild.g,Bild.b)), tief=min(Bild.r,min(Bild.g,Bild.b)); float tuch=smoothstep(.17,.10,l)*smoothstep(.78,.55,(hoch-tief)/max(hoch,.001)); return lerp(Bild,Farbe*clamp(l/.035,.35,2.2),Stark*tuch);"
# Wolle: feiner Flaum am Rand der Figur, damit der Anzug nicht wie Plastik glaenzt
TUCH_WOLLE = TUCH.replace("return ", "float3 c=") + " float3 V=normalize(Cam-Pos); float rand=pow(1.0-saturate(dot(normalize(Nrm),V)),3.0); return c+(c*.8+.010)*rand;"
# Koepergewebe: schraege Rippen, nur aus der Naehe
TUCH_NORMALE = ZUFALL + "float nah=saturate(1.0-(length(Cam-Pos)-70.0)/170.0); if(nah<=0.0) return float3(0.0,0.0,1.0); float2 p=Uv*420.0; float w=(p.x+p.y)*6.2831853+z.n(p*.7)*1.6; float2 g=float2(1.0,1.0)*cos(w)*.16+(float2(z.n(p*3.1),z.n(p*3.1+17.3))-.5)*.22; return normalize(float3(g*nah,1.0));"
# Haut: Poren und feine Unebenheit aus der Naehe, Lippen glaenzen etwas mehr
HAUT_HOEHE = ZUFALL.replace("} z;", "float pore(float2 p){ return n(p)*.55+n(p*2.3+5.1)*.30+n(p*.23+9.7)*.9; } } z;")
HAUT_NORMALE = HAUT_HOEHE + "float nah=saturate(1.0-(length(Cam-Pos)-45.0)/230.0); if(nah<=0.0) return float3(0.0,0.0,1.0); float2 p=Uv*620.0; float a=z.pore(p); float2 g=float2(z.pore(p+float2(.35,0.0))-a,z.pore(p+float2(0.0,.35))-a); return normalize(float3(g*-.38*nah,1.0));"
HAUT_RAU = ZUFALL + "float lippe=saturate((Bild.r-Bild.g*1.9)*5.0); return lerp(.50,.38,lippe)+(z.f(Uv*46.0)-.47)*.20+(z.n(Uv*620.0)-.5)*.06;"
SCHUH = "float l=dot(Bild,float3(.30,.59,.11)); return lerp(Bild,Farbe*clamp(l/.03,.4,2.0),Stark);"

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
INNEN_MARMOR = FLAECHE + "float2 v=q*1.6+float2(z.f(q*1.1),z.f(q*1.1+9.0))*2.2; float ader=1.0-abs(2.0*z.f(v)-1.0)*1.0; ader=pow(saturate(ader),14.0); float fein=pow(saturate(1.0-abs(2.0*z.f(v*2.7+4.0)-1.0)),22.0); return Farbe*(.7+z.f(q*3.0)*.6)+float3(.42,.38,.32)*(ader*.55+fein*.25);"
INNEN_STOFF = FLAECHE + "float2 f=q*140.0; float web=.5+.25*sin(f.x*6.2831853)+.25*sin(f.y*6.2831853); float2 m=abs(frac(q/float2(.62,.62))-.5); float raute=smoothstep(.02,.0,abs(m.x+m.y-.36)-.02)+smoothstep(.02,.0,abs(m.x+m.y-.22)-.008); return Farbe*(.75+web*.3+z.f(q*6.0)*.4)+float3(.16,.10,.035)*saturate(raute)*(N.z>.5?1.0:0.0);"
INNEN_BILD = FLAECHE + "float2 g=q*float2(1.4,2.4); float wolke=z.f(g*1.7+z.f(g*3.0)*1.5); float berg=z.f(float2(q.x*2.2,3.0))*.5; float unten=smoothstep(.02,-.02,frac(q.y/1.3)-.32-berg*.5); float3 himmel=lerp(float3(.10,.085,.05),float3(.36,.24,.11),wolke); float3 land=lerp(float3(.018,.022,.012),float3(.07,.055,.025),z.f(g*4.0)); return lerp(himmel,land,unten)*(.8+z.n(q*160.0)*.25);"
