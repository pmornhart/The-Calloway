"""Shader-Bausteine (HLSL) fuer calloway_einrichten.py. Eigene Datei, damit sie sich auch ohne Unreal ansehen lassen (Tests/shader_ansehen.py).

Der Zufall rechnet mit ganzen Zahlen. Die uebliche Fassung frac(sin(x) * 43758) springt an Rasterlinien, weil der Shader-Compiler die
Rechnung umstellt und anders rundet. Genau das war die harte Kante quer durch den nassen Asphalt."""

ZUFALL = """
struct Z { float h(int2 p){ uint n=uint(p.x)*1597334677u ^ uint(p.y)*3812015801u; n=(n^(n>>15u))*2246822519u; n^=n>>13u; return float(n&16777215u)/16777216.0; }
float n(float2 p){ float2 g=floor(p), f=p-g; int2 i=int2(g); f=f*f*(3.0-2.0*f); return lerp(lerp(h(i),h(i+int2(1,0)),f.x), lerp(h(i+int2(0,1)),h(i+int2(1,1)),f.x), f.y); }
float f(float2 p){ return n(p)*.5+n(p*2.03+7.1)*.25+n(p*4.01+3.7)*.125+n(p*8.1+1.3)*.0625; } } z;
"""

# --- Boden: trockene und nasse Stellen, Ringe der Regentropfen (nur nah an der Kamera)
BODEN_FARBE = ZUFALL + "float2 p=Pos.xy/100.0; float s=z.n(p*37.0)*.35+z.f(p*.8)*.9; float w=smoothstep(.36,.58,z.f(p*GROESSE)); return float3(FARBE)*(.55+s)*lerp(.55,1.0,w);"
BODEN_RAU = ZUFALL + "float2 p=Pos.xy/100.0; float w=smoothstep(.36,.58,z.f(p*GROESSE)); return lerp(NASS,TROCKEN,w)+(z.n(p*61.0)-.5)*.10*w;"
TROPFEN = ZUFALL + """
float2 p=Pos.xy/100.0; float nah=saturate(1.0-(length(Cam-Pos)-300.0)/1300.0); float2 neig=float2(0.0,0.0); float funke=0.0;
if(nah>0.0) for(int k=0;k<3;k++){ float2 q=p*(3.2+float(k)*1.3)+float(k)*11.3; int2 c=int2(floor(q)); float2 f=q-floor(q)-.5; float h=z.h(c+k*97); float t=T*(1.0+h*.7)+h*7.0; int lauf=int(floor(t)); t=t-floor(t);
float2 d=f-(float2(z.h(c+int2(lauf,31)),z.h(c+int2(57,lauf)))-.5)*.5; float r=max(length(d),.004), x=r-t*.24; float ring=sin(x*95.0)*exp(-abs(x)*34.0)*(1.0-t)*(1.0-t); neig+=d/r*ring; funke+=smoothstep(.035,.0,r)*smoothstep(.10,.0,t); }
"""
BODEN_NORMALE = TROPFEN + "return normalize(float3(neig*.30*nah,1.0));"
BODEN_FUNKE = TROPFEN + "return float3(.55,.65,.8)*funke*nah*.10;"

# --- Fassaden
FENSTER = ZUFALL + """
float3 p=Pos/100.0; float3 a=abs(Nrm); if(a.z>.5) return LEER;
float u=a.x>a.y?p.y:p.x, tiefe=a.x>a.y?p.x:p.y; float2 g=float2(u/BREITE,p.z/3.5), c=floor(g), f=g-c; int2 ci=int2(c);
float2 r=float2(.5-RAHMEN*.5,.5-.34); float w=smoothstep(r.x,r.x+.02,f.x)*smoothstep(r.x,r.x+.02,1.0-f.x)*smoothstep(r.y,r.y+.02,f.y)*smoothstep(r.y,r.y+.02,1.0-f.y);
w*=step(.03,abs(f.x-.5)); float q=z.h(ci+int2(int(floor(tiefe/9.0))*17,0)), e=step(1.0-ANTEIL,q), k=z.h(ci+int2(531,977));
"""
FENSTER_LICHT = "float vorhang=lerp(.30,1.0,smoothstep(.2,.8,f.y))*lerp(.55,1.2,z.n(float2(u,p.z)*3.0)); float3 warm=lerp(float3(1.0,.46,.15),float3(1.0,.68,.36),k); float3 fa=k>.93?float3(.42,.62,1.0):warm; return fa*w*e*vorhang*lerp(.35,2.6,k*k);"
FENSTER_WAND = "float s=.7+z.f(float2(u,p.z)*.7)*.8-smoothstep(.93,1.0,f.y)*.3; float lauf=z.f(float2(u*2.3,p.z*.16)); return lerp(float3(WAND)*s*lerp(.55,1.15,lauf), float3(.006,.008,.012), w);"
FENSTER_RAU = "return lerp(.62+z.n(float2(u,p.z)*9.0)*.2,.06,w);"

# --- Schaufenster: Blick in einen Raum. Vorn steht die Ware (mit Durchsicht), hinten der Laden, dazwischen echte Tiefe.
AUSLAGE = """
float3 N=normalize(Nrm); if(dot(N,Cam-Pos)<0.0) N=-N; float3 V=normalize(Pos-Cam), R=normalize(cross(float3(0,0,1),-N)); float vor=max(dot(V,-N),.12); float2 m=float2(dot(V,R),-V.z)/vor;
float2 g=UvC, o=UvA*g; float2 zelle=float2(fmod(UvB.x+.5,4.0)-.5,floor((UvB.x+.5)/4.0)), rand=float2(.004,.008);
float tv=.30, th=1.55; float2 grenze=float2(m.x>0.0?(g.x-o.x)/max(m.x,.0001):o.x/max(-m.x,.0001), m.y>0.0?(g.y-o.y)/max(m.y,.0001):o.y/max(-m.y,.0001)); float t=min(th,min(grenze.x,grenze.y));
float2 a=(o+m*t)/g; float3 hinten=Texture2DSample(Hinten,HintenSampler,(floor(zelle+.5)+clamp(a,rand,1.0-rand))/4.0).rgb; hinten*=t<th-.001?lerp(.12,.62,t/th):1.0;
float2 b=(o+m*tv)/g; float drin=step(0.0,b.x)*step(b.x,1.0)*step(0.0,b.y)*step(b.y,1.0); float4 ware=Texture2DSample(Vorn,VornSampler,(floor(zelle+.5)+clamp(b,rand,1.0-rand))/4.0); ware.a*=drin;
float2 e=(o+m*tv*1.6)/g+float2(.012,-.012); float schatten=Texture2DSample(Vorn,VornSampler,(floor(zelle+.5)+clamp(e,rand,1.0-rand))/4.0).a;
float3 bild=lerp(hinten*(1.0-.45*schatten),ware.rgb,ware.a); float2 k=smoothstep(float2(0.0,0.0),float2(.03,.05),UvA)*smoothstep(float2(0.0,0.0),float2(.03,.05),1.0-UvA); return bild*lerp(.35,1.0,k.x*k.y)*UvB.y;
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
