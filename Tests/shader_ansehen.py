"""Zeigt die Shader aus Content/Python/calloway_shader.py ohne Unreal: uebersetzt HLSL nach WebGL und schreibt eine HTML-Seite.
Aufruf: python3 Tests/shader_ansehen.py ziel.html   (im Browser oeffnen, ?szene=auslage|boden|regen|schild)"""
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
#define Texture2DSample(t,s,u) texture(t,u)
in vec3 wp; in vec2 ua; flat in vec2 ub; flat in vec2 uc; flat in vec3 nn; out vec4 aus; uniform vec3 Cam; uniform float T; uniform sampler2D Vorn, Hinten, Bild; uniform vec3 Ton;
"""


def funktion(name, typ, code):
    code = re.sub(r"struct Z \{", "", code).replace("} z;", "")
    kopf, rest = (code[:code.index("} \n") if "} \n" in code else 0], code)
    m = re.search(r"float f\(float2 p\)\{.*?\}\s", code)
    if m:
        kopf, rest = code[:m.end()], code[m.end():]
    else:
        kopf, rest = "", code
    kopf = re.sub(r"\b([hnf])\(", r"z_\1(", kopf); rest = re.sub(r"\bz\.([hnf])\(", r"z_\1(", rest)
    return kopf, "%s %s(){ vec3 Pos=wp, Nrm=nn; vec2 UvA=ua, UvB=ub, UvC=uc; %s }\n" % (typ, name, rest)


def seite():
    teile = [("auslage", "vec3", s.AUSLAGE), ("schildl", "vec3", s.SCHILD_LICHT), ("schildb", "vec3", s.SCHILD_BLECH), ("regen", "float", s.REGEN)]
    f = lambda c: c.replace("GROESSE", ".11").replace("FARBE", ".018,.019,.023").replace("NASS", ".04").replace("TROCKEN", ".46")
    teile += [("bfarbe", "vec3", f(s.BODEN_FARBE)), ("brau", "float", f(s.BODEN_RAU)), ("bnorm", "vec3", s.BODEN_NORMALE), ("bfunke", "vec3", s.BODEN_FUNKE)]
    g = lambda c: (s.FENSTER + c).replace("LEER", "vec3(0.0)").replace("BREITE", "2.6").replace("RAHMEN", ".56").replace("ANTEIL", ".34").replace("WAND", ".075,.045,.034")
    teile += [("fensterl", "vec3", g(s.FENSTER_LICHT)), ("fensterw", "vec3", g(s.FENSTER_WAND))]
    zufall, alle = "", ""
    for t in teile:
        k, r = funktion(*t); zufall = zufall or k; alle += r
    haupt = """uniform int Szene; void main(){ vec3 c=vec3(0.0);
    if(Szene==0) c=auslage(); else if(Szene==1) c=schildl()+schildb()*.3; else if(Szene==2){ vec3 n=bnorm(); vec3 V=normalize(wp-Cam); vec3 r=reflect(V,n); float glanz=1.0-brau()/.5; float bar=smoothstep(.12,.0,abs(fract(r.x/r.z*1.3)-.5)); c=bfarbe()*2.0+vec3(1.0,.6,.3)*bar*glanz*.35+bfunke(); }
    else if(Szene==3){ c=fensterl()+fensterw()*.8; } if(Szene==4){ float a=regen(); aus=vec4(vec3(.5,.6,.75)*a,a); return; } aus=vec4(pow(c/(1.0+c*.25),vec3(1.0/2.2)),1.0); }"""
    bild = lambda n: "data:image/%s;base64,%s" % ("png" if n.endswith("png") else "jpeg", base64.b64encode(open(os.path.join(W, "Rohdaten/Texturen", n), "rb").read()).decode()) if os.path.exists(os.path.join(W, "Rohdaten/Texturen", n)) else ""
    js = open(os.path.join(W, "Tests", "shader_ansehen.js"), encoding="utf-8").read()
    return "<!doctype html><meta charset=utf-8><style>body{margin:0;background:#000}</style><canvas id=c width=1600 height=900></canvas><script>const FS=%r+%r+%r+%r;const BILD={Vorn:%r,Hinten:%r,Bild:%r};%s</script>" % (KOPF, zufall, alle, haupt, bild("T_Auslage_Vorn.png"), bild("T_Auslage_Hinten.jpg"), bild("T_Schilder.png"), js)


if __name__ == "__main__":
    open(sys.argv[1], "w", encoding="utf-8").write(seite())
