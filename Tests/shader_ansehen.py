"""Zeigt die Shader aus Content/Python/calloway_shader.py ohne Unreal: uebersetzt HLSL nach WebGL und schreibt eine HTML-Seite.
Aufruf: python3 Tests/shader_ansehen.py ziel.html   (im Browser oeffnen, ?szene=auslage|boden|regen|schild|fern)"""
import base64
import os
import re
import sys

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(W, "Content", "Python"))
import calloway_shader as s  # noqa: E402

KOPF = """#version 300 es
precision highp float; precision highp int;
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define int2 ivec2
#define lerp mix
#define saturate(x) clamp(x,0.0,1.0)
#define atan2 atan
#define fmod mod
#define frac fract
#define Texture2DSample(t,s,u) texture(t,u)
#define Feucht 1.0
#define Regen 1.0
#define Licht 1.0
#define Lampen 1.0
#define Menge .75
in vec3 wp; in vec2 ua; flat in vec2 ub; flat in vec2 uc; flat in vec3 nn; out vec4 aus; uniform vec3 Cam; uniform float T; uniform sampler2D Vorn, Hinten, Bild; uniform vec3 Ton;
"""


def funktion(name, typ, code):
    """Macht aus dem Baustein eine GLSL-Funktion. Die Hilfen aus struct Z bekommen den Namen als Vorsatz, damit sich nichts beisst."""
    kopf = ""
    if "struct Z {" in code:
        i = code.index("} z;"); kopf, code = code[:i].replace("struct Z {", ""), code[i + 4:]
        namen = re.findall(r"\b(?:float|float2|float3) (\w+)\((?=float2|int2)", kopf); muster = "|".join(sorted(namen, key=len, reverse=True))
        kopf = re.sub(r"(?<![\w.])(%s)\(" % muster, name + r"_\1(", kopf); code = re.sub(r"\bz\.(%s)\(" % muster, name + r"_\1(", code)
    return kopf, "%s %s(){ vec3 Pos=wp, Nrm=nn; vec2 UvA=ua, UvB=ub, UvC=uc; vec3 Ring=RINGWERT; %s }\n".replace("RINGWERT", "ring()" if name.endswith("norm") else "vec3(0.0)") % (typ, name, code)


def seite():
    teile = [("auslage", "vec3", s.AUSLAGE), ("schildl", "vec3", s.SCHILD_LICHT), ("schildb", "vec3", s.SCHILD_BLECH), ("regen", "float", s.REGEN)]
    f = lambda c, weg="0.0": c.replace("WEG", weg).replace("GROESSE", ".11").replace("FARBE", ".018,.019,.023").replace("NASS", ".04").replace("TROCKEN", ".46")
    h = lambda c: c.replace("WEG", "1.0").replace("GROESSE", ".19").replace("FARBE", ".07,.068,.066").replace("NASS", ".09").replace("TROCKEN", ".55")
    teile += [("ring", "vec3", s.BODEN_NORMALE), ("bfunke", "vec3", s.BODEN_FUNKE)]
    for n, k in (("b", f), ("g", h)):
        teile += [(n + "farbe", "vec3", k(s.BODEN_FARBE)), (n + "rau", "float", k(s.BODEN_RAU)), (n + "norm", "vec3", k(s.BODEN_RELIEF))]
    g = lambda c: (s.FENSTER + c).replace("Ton", "vec3(1.0)").replace("MUSTER", s.MUSTER["A"]).replace("LEER", "vec3(0.0)").replace("BREITE", "2.6").replace("RAHMEN", ".56").replace("ANTEIL", ".34").replace("WAND", ".075,.045,.034")
    teile += [("fensterl", "vec3", g(s.FENSTER_LICHT)), ("fensterw", "vec3", g(s.FENSTER_WAND))]
    teile += [("bfern", "vec3", f(s.LATERNEN).replace("STARK", ".34")), ("gfern", "vec3", h(s.LATERNEN).replace("STARK", ".55")), ("dachf", "vec3", s.DACH_FARBE), ("dachl", "vec3", s.DACH_LICHT), ("dachr", "float", s.DACH_RAU)]
    zufall, alle = "", ""
    for t in teile:
        k, r = funktion(*t); alle += k + "\n" + r
    haupt = """uniform int Szene; void main(){ vec3 c=vec3(0.0);
    if(Szene==0) c=auslage(); else if(Szene==1) c=schildl()+schildb()*.3; else if(Szene==2){ bool weg=min(abs(wp.x-floor(wp.x/8000.0+.5)*8000.0),abs(wp.y-floor(wp.y/8000.0+.5)*8000.0))>1000.0; vec3 n=weg?gnorm():bnorm(), fa=weg?gfarbe():bfarbe(); float ro=max(weg?grau():brau(),.045); vec3 V=normalize(Cam-wp);
      // Laternen wie im Spiel alle 34 bis 46 Meter, dazu Leuchtschild und Himmel
      c=fa*vec3(.10,.14,.26)*(.4+.6*n.z); for(int i=0;i<10;i++){ vec3 P=vec3(-1700.0+float(i/2)*(1700.0+2300.0*float(i/2%2)),float(i%2)*2240.0-1120.0,530.0); vec3 fl=vec3(1.0,.62,.30); if(i==5){ P=vec3(1500.0,1500.0,330.0); fl=vec3(1.2,.12,.18); }
        P.y+=floor(Cam.y/8000.0+.5)*8000.0; vec3 L=P-wp; float d2=dot(L,L)/10000.0; L=normalize(L); vec3 H=normalize(L+V); float a=ro*ro, a2=a*a+.0006, nh=max(dot(n,H),0.0), q=nh*nh*(a2-1.0)+1.0, D=a2/(3.1416*q*q), F=.04+.96*pow(1.0-max(dot(V,H),0.0),5.0), nl=max(dot(n,L),0.0), nv=max(dot(n,V),.05);
        c+=fl*(fa*nl/3.1416+D*F*nl/(4.0*max(nl*nv,.02))*nl)*150.0/d2; } c+=bfunke(); c*=1.6; }
    else if(Szene==3){ c=fensterl()+fensterw()*.8; } else if(Szene==5){ vec3 mond=vec3(.10,.14,.26)*.5; if(nn.z<.5) c=fensterl()+fensterw()*mond; else if(wp.z>750.0) c=dachl()+dachf()*mond+vec3(.05,.08,.16)*.18*smoothstep(.4,.1,dachr()); else { bool weg=min(abs(wp.x-floor(wp.x/8000.0+.5)*8000.0),abs(wp.y-floor(wp.y/8000.0+.5)*8000.0))>1000.0; c=weg?gfarbe()*mond+gfern():bfarbe()*mond+bfern(); } float dunst=1.0-exp(-length(Cam-wp)/90000.0); c=mix(c,vec3(.009,.021,.062)*1.4,dunst)*1.5; } if(Szene==4){ float a=regen(); aus=vec4(vec3(.5,.6,.75)*a,a); return; } aus=vec4(pow(c/(1.0+c*.25),vec3(1.0/2.2)),1.0); }"""
    bild = lambda n: "data:image/%s;base64,%s" % ("png" if n.endswith("png") else "jpeg", base64.b64encode(open(os.path.join(W, "Rohdaten/Texturen", n), "rb").read()).decode()) if os.path.exists(os.path.join(W, "Rohdaten/Texturen", n)) else ""
    js = open(os.path.join(W, "Tests", "shader_ansehen.js"), encoding="utf-8").read()
    return "<!doctype html><meta charset=utf-8><style>body{margin:0;background:#000}</style><canvas id=c width=1600 height=900></canvas><script>const FS=%r+%r+%r+%r;const BILD={Vorn:%r,Hinten:%r,Bild:%r};%s</script>" % (KOPF, zufall, alle, haupt, bild("T_Auslage_Vorn.png"), bild("T_Auslage_Hinten.jpg"), bild("T_Schilder.png"), js)


if __name__ == "__main__":
    open(sys.argv[1], "w", encoding="utf-8").write(seite())
