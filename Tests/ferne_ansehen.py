"""Zeigt Bruecke, anderes Ufer und Wasser ohne Unreal: echte Bauteile aus dem Spielkern, echte Shader aus Content/Python/calloway_shader.py, gezeichnet mit WebGL.
Licht, Dunst und Farben kommen aus Core/CallowayWetter.cpp. Schatten, Spiegelungen und Lumen fehlen, im Spiel sieht es weicher aus.
Aufruf: python3 Tests/ferne_ansehen.py <bildtest> <bild.png> <stunde> <wetter> x,y,z x,y,z [zoom]   Kamera und Blickziel in Metern, bildtest ist das Programm aus Tests/stadtbild_test.cpp"""
import base64
import json
import os
import shutil
import subprocess
import sys
import tempfile

W = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(W, "Content", "Python")); sys.path.insert(0, os.path.join(W, "Tests")); sys.dont_write_bytecode = True
import calloway_shader as s  # noqa: E402
from shader_ansehen import funktion  # noqa: E402

KOPF = """#version 300 es
precision highp float; precision highp int;
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define int2 ivec2
#define lerp mix
#define saturate(x) clamp(x,0.0,1.0)
#define atan2 atan
#define frac fract
#define Ton farbe
#define Farbe farbe
in vec3 wp; in vec2 a0; in vec2 a1; flat in vec2 a2; flat in vec3 farbe; flat in float stoff; in vec3 nn; out vec4 aus; uniform vec3 Cam; uniform float T, Tag, Licht, Lampen, Feucht, Regen, Wolken, Sterne, Phase, Dunst, Blitz, Dichte, Stark; uniform vec3 Zenit, Horizont, Sonne, Mond, SonneFa, LichtTon, LichtZu; vec3 gp;
"""
HAUPT = """
vec3 himmelbei(vec3 d){ gp=Cam+d*1000.0; return himmel(); }
void main(){ gp=wp; int S=int(floor(stoff+.5)); vec3 V=normalize(Cam-wp), N=normalize(nn), c, e=vec3(0.0); float ro=.7; if(S<0){ aus=vec4(himmelbei(-V),1.0); } else {
if(S==0){ c=fernfarbe(); ro=fernrau(); e=skyline(); } else if(S==1){ c=meerfarbe(); N=normalize(meerwelle()); ro=.11; e=meerglanz(); } else if(S==2){ c=stahlf(); ro=stahlr(); e=stahll(); } else if(S==3){ c=bahnf(); ro=bahnr(); e=bahnl(); }
else if(S==4) c=beton(); else if(S==5){ c=vec3(1.0,.7,.4); e=vec3(15.0,9.2,4.4)*max(Lampen,.04); } else if(S==6){ c=vec3(.2,.01,.01); e=warnlicht(); } else if(S==7) c=bake(); else if(S==8) c=vec3(.05); else if(S==9) c=farbe; else if(S==10){ c=vec3(.035); e=vec3(1.0,.6,.28)*.02*Lampen; } else c=vec3(.020,.060,.042);
float nl=max(dot(N,LichtZu),0.0); vec3 himmelslicht=lerp(vec3(.020,.045,.16)*1.1,mix(Horizont,Zenit,.35)*1.9,Tag); vec3 b=c*(LichtTon*nl*Stark/3.1416*1.25+himmelslicht*(.55+.45*N.z)*(Tag>.5?1.0:.55));
vec3 H=normalize(V+LichtZu); float al=ro*ro, a2=al*al+.0004, nh=max(dot(N,H),0.0), q=nh*nh*(a2-1.0)+1.0, F=.04+.96*pow(1.0-max(dot(V,N),0.0),5.0); b+=LichtTon*Stark*.25*F*a2/(3.1416*q*q)*step(0.0,dot(N,LichtZu))*(S==1?.25:1.0);
if(ro<.4){ vec3 r=reflect(-V,N); r.z=abs(r.z)+.02; b+=himmelbei(normalize(r))*F*(1.0-ro*2.0)*(S==1?1.0:.7); }
gp=wp; float weit=length(Cam-wp), durch=exp2(-Dichte*.001*weit); c=mix(Horizont,b+e,durch); aus=vec4(c,1.0); }
c=aus.rgb*mix(.60,1.02,Tag); c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14); aus=vec4(pow(clamp(c,0.0,1.0),vec3(1.0/2.2)),1.0); }
"""
JS = """
const gl=c.getContext("webgl2",{preserveDrawingBuffer:true,antialias:true}); const VS=`#version 300 es
in vec3 p,n,k; in vec2 u,a,b; in float m; uniform vec3 Cam,F,R,U; uniform float Zoom; out vec3 wp,nn; out vec2 a0,a1; flat out vec2 a2; flat out vec3 farbe; flat out float stoff;
void main(){ wp=p; nn=n; a0=u; a1=a; a2=b; farbe=k; stoff=m; vec3 v=p-Cam; float z=dot(v,F); gl_Position=vec4(dot(v,R)*Zoom*.5625,dot(v,U)*Zoom,z*(1.0-2e-7)-60.0,z); }`;
const bau=(t,s)=>{const x=gl.createShader(t);gl.shaderSource(x,s);gl.compileShader(x);if(!gl.getShaderParameter(x,gl.COMPILE_STATUS)){document.title="FEHLER "+gl.getShaderInfoLog(x);throw document.title;}return x;};
const pr=gl.createProgram();gl.attachShader(pr,bau(gl.VERTEX_SHADER,VS));gl.attachShader(pr,bau(gl.FRAGMENT_SHADER,FS));gl.linkProgram(pr);if(!gl.getProgramParameter(pr,gl.LINK_STATUS))document.title="FEHLER "+gl.getProgramInfoLog(pr);gl.useProgram(pr);
const roh=Uint8Array.from(atob(NETZ),x=>x.charCodeAt(0)); const alle=new Float32Array(roh.buffer); const K=[]; const g=9e6; // Himmel als grosser Kasten
const ecke=(x,y,z)=>K.push(CAM[0]+x*g,CAM[1]+y*g,CAM[2]+z*g,0,0,1,0,0,0,0,0,0,0,0,0,-1,0); for(const [o,a,b] of [[0,1,2],[1,2,0],[2,0,1]]) for(const v of [-1,1]) for(const [s,t] of [[-1,-1],[1,-1],[1,1],[-1,-1],[1,1],[-1,1]]){ const P=[0,0,0]; P[o]=v; P[a]=s; P[b]=t; ecke(...P); }
const D=new Float32Array(alle.length+K.length); D.set(alle); D.set(K,alle.length); gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER,D,gl.STATIC_DRAW);
[["p",3,0],["n",3,12],["u",2,24],["a",2,32],["b",2,40],["k",3,48],["m",1,60]].forEach(([n,k,o])=>{const l=gl.getAttribLocation(pr,n);if(l<0)return;gl.enableVertexAttribArray(l);gl.vertexAttribPointer(l,k,gl.FLOAT,false,68,o);});
const norm=a=>{const l=Math.hypot(...a);return a.map(x=>x/l);},kr=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],F=norm(ZU.map((x,i)=>x-CAM[i])),R=norm(kr([0,0,1],F)),U=kr(F,R); WERT.F=F;WERT.R=R;WERT.U=U;WERT.Cam=CAM;
for(const [n,v] of Object.entries(WERT)){const o=gl.getUniformLocation(pr,n);if(!o)continue;if(Array.isArray(v))gl.uniform3f(o,...v);else gl.uniform1f(o,v);}
gl.enable(gl.DEPTH_TEST);gl.viewport(0,0,c.width,c.height);gl.drawArrays(gl.TRIANGLES,0,D.length/17);gl.finish();if(!document.title)document.title="fertig";
"""


def bild(test, ziel, stunde, wetter, cam, zu, zoom=1.2, zeit=7.3):
    welt = json.loads(subprocess.run([test, "welt", str(stunde), str(wetter)], capture_output=True, text=True, check=True).stdout)
    teile = [("fernfarbe", "vec3", s.FERN_FARBE), ("fernrau", "float", s.FERN_RAU), ("skyline", "vec3", s.SKYLINE), ("meerfarbe", "vec3", s.MEER_FARBE), ("meerwelle", "vec3", s.MEER_NORMALE), ("meerglanz", "vec3", s.MEER_GLANZ), ("stahlf", "vec3", s.STAHL_FARBE), ("stahlr", "float", s.STAHL_RAU), ("stahll", "vec3", s.STAHL_LICHT),
             ("bahnf", "vec3", s.FAHRBAHN_FARBE), ("bahnr", "float", s.FAHRBAHN_RAU), ("bahnl", "vec3", s.FAHRBAHN_LICHT), ("beton", "vec3", s.BETON_FARBE), ("bake", "vec3", s.BAKE_FARBE), ("warnlicht", "vec3", s.WARNLICHT), ("himmel", "vec3", s.HIMMEL)]
    alle = ""
    for t in teile:
        k, r = funktion(*t); alle += k + "\n" + r.replace("vec3 Pos=wp, Nrm=nn; vec2 UvA=ua, UvB=ub, UvC=uc;", "vec3 Pos=gp, Nrm=nn; vec2 Uv=a0, UvA=a1, UvB=a2;").replace("vec3 Ring=vec3(0.0);", "")
    import math
    zu_licht = lambda hoch, seit: [-math.cos(math.radians(hoch)) * math.cos(math.radians(seit)), -math.cos(math.radians(hoch)) * math.sin(math.radians(seit)), math.sin(math.radians(hoch))]
    tag = welt["Tag"]; stark = welt["Stark"] / 7.5 if tag > .02 else 0
    wert = {"T": zeit, "Tag": tag, "Licht": welt["Fenster"], "Lampen": welt["Laternen"], "Feucht": welt["Nass"], "Regen": welt["Regen"], "Wolken": welt["Wolken"], "Sterne": welt["Sterne"], "Phase": welt["Phase"], "Dunst": welt["Nebel"], "Blitz": 0, "Zoom": zoom, "Stark": welt["Stark"],
            "Dichte": (.0045 + (.003 - .0045) * tag) * (1 - min(1, max(welt["Regen"] * 1.33, welt["Wolken"] * .22))) + .028 * min(1, max(welt["Regen"] * 1.33, welt["Wolken"] * .22)) + .055 * welt["Nebel"] ** 2,
            "Zenit": welt["Zenit"], "Horizont": welt["Horizont"], "Sonne": zu_licht(welt["SonneHoch"], welt["SonneSeit"]), "Mond": zu_licht(welt["MondHoch"], welt["MondSeit"]), "SonneFa": [k * stark for k in welt["Licht"]], "LichtTon": welt["Licht"], "LichtZu": zu_licht(welt["Hoch"], welt["Seit"])}
    with tempfile.TemporaryDirectory() as t:
        netz = os.path.join(t, "netz.bin"); subprocess.run([test, "ferne", netz], check=True, capture_output=True); roh = base64.b64encode(open(netz, "rb").read()).decode()
        seite = os.path.join(t, "s.html"); open(seite, "w", encoding="utf-8").write("<!doctype html><meta charset=utf-8><style>body{margin:0;background:#000}</style><canvas id=c width=1920 height=1080></canvas><script>const FS=%s,CAM=%s,ZU=%s,WERT=%s,NETZ='%s';%s</script>" % (json.dumps(KOPF + alle + HAUPT), [k * 100 for k in cam], [k * 100 for k in zu], json.dumps(wert), roh, JS))
        chrom = next(p for p in ("/opt/pw-browsers/chromium", shutil.which("chromium"), shutil.which("google-chrome")) if p and os.path.exists(p))
        if os.path.isdir(chrom):
            chrom = shutil.which("google-chrome")
        e = subprocess.run([chrom, "--headless=new", "--no-sandbox", "--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist", "--hide-scrollbars", "--window-size=1920,1080", "--virtual-time-budget=60000", "--timeout=240000", "--screenshot=" + ziel, "--enable-logging=stderr", "file://" + seite], capture_output=True, text=True)
        fehler = [z for z in e.stderr.splitlines() if "FEHLER" in z]
        print(ziel, fehler[:3] if fehler else "ok")


if __name__ == "__main__":
    a = sys.argv[1:]; punkt = lambda k: [float(x) for x in k.split(",")]
    bild(a[0], a[1], a[2], a[3], punkt(a[4]), punkt(a[5]), float(a[6]) if len(a) > 6 else 1.2)
