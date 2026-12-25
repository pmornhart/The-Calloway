"""Erzeugt alle Materialien und importiert Sounds und Stimmen. Laeuft ueber Einrichten.bat, beliebig oft wiederholbar."""
import os
import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
ZIEL = "/Game/Calloway"
ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())


def setze(objekt, name, wert):
    """Manche Schalter heissen je nach Version anders oder fehlen. Dann weiter, aber sichtbar melden."""
    try:
        objekt.set_editor_property(name, wert)
    except Exception as fehler:
        unreal.log_warning(f"Calloway: {name} nicht gesetzt ({fehler})")


class Mat:
    def __init__(self, name):
        pfad = f"{ZIEL}/{name}"
        self.m = EAL.load_asset(pfad) if EAL.does_asset_exist(pfad) else TOOLS.create_asset(name, ZIEL, unreal.Material, unreal.MaterialFactoryNew())
        MEL.delete_all_material_expressions(self.m)
        self.name, self.y = name, 0

    def node(self, klasse, **werte):
        self.y += 140
        n = MEL.create_material_expression(self.m, getattr(unreal, "MaterialExpression" + klasse), -700, self.y)
        for k, v in werte.items():
            n.set_editor_property(k, v)
        return n

    def zahl(self, wert):
        return self.node("Constant", r=wert)

    def farbe(self, r, g, b, param=None):
        c = unreal.LinearColor(r, g, b, 1)
        return self.node("VectorParameter", parameter_name=param, default_value=c) if param else self.node("Constant3Vector", constant=c)

    def an(self, ziel, n, ausgang=""):
        if not MEL.connect_material_property(n, ausgang, ziel):
            unreal.log_error(f"Calloway: {self.name}: {ziel} nicht verbunden")

    def hlsl(self, code, typ, **eingaenge):
        n = self.node("Custom", code=code, output_type=typ, inputs=[self._ein(k) for k in eingaenge])
        for k, q in eingaenge.items():
            if not MEL.connect_material_expressions(q, "", n, k):
                unreal.log_error(f"Calloway: {self.name}: Eingang {k} nicht verbunden")
        return n

    @staticmethod
    def _ein(name):
        e = unreal.CustomInput()
        e.set_editor_property("input_name", name)
        return e

    def weltposition(self):
        w = self.node("WorldPosition")
        kuerzen = getattr(unreal, "MaterialExpressionTruncateLWC", None)
        if not kuerzen:
            return w
        t = MEL.create_material_expression(self.m, kuerzen, -900, self.y)
        MEL.connect_material_expressions(w, "", t, "")
        return t

    def fertig(self):
        for schalter in ("used_with_instanced_static_meshes", "used_with_skeletal_mesh"):
            setze(self.m, schalter, True)
        MEL.recompile_material(self.m)
        EAL.save_loaded_asset(self.m)
        unreal.log(f"Calloway: Material {self.name} fertig")


F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
RAUSCHEN = """
struct Z { float h(float2 p){ return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float n(float2 p){ float2 i=floor(p), f=frac(p); f=f*f*(3-2*f); return lerp(lerp(h(i),h(i+float2(1,0)),f.x), lerp(h(i+float2(0,1)),h(i+float2(1,1)),f.x), f.y); }
float f(float2 p){ return n(p)*.5+n(p*2.03)*.25+n(p*4.01)*.125+n(p*8.1)*.0625; } } z;
"""


def einfach(name, farbe, rau, metall=0.0, leucht=None):
    m = Mat(name)
    m.an(P.MP_BASE_COLOR, m.farbe(*farbe, param="Color"))
    m.an(P.MP_ROUGHNESS, m.zahl(rau))
    m.an(P.MP_METALLIC, m.zahl(metall))
    if leucht:
        m.an(P.MP_EMISSIVE_COLOR, m.farbe(*leucht))
    m.fertig()


def boden(name, farbe, trocken, nass, groesse):
    m = Mat(name)
    pos = m.weltposition()
    m.an(P.MP_BASE_COLOR, m.hlsl(RAUSCHEN + f"float2 p=Pos.xy/100; float s=z.n(p*37)*.35+z.f(p*.8)*.9; return float3({farbe[0]},{farbe[1]},{farbe[2]})*(.55+s);", F3, Pos=pos))
    m.an(P.MP_ROUGHNESS, m.hlsl(RAUSCHEN + f"float2 p=Pos.xy/100; float f=smoothstep(.40,.56,z.f(p*{groesse})); return lerp({nass},{trocken},f)+z.n(p*61)*.05*f;", F1, Pos=pos))
    m.an(P.MP_SPECULAR, m.zahl(.55))
    m.fertig()


FENSTER = RAUSCHEN + """
float3 p=Pos/100; float3 a=abs(Nrm); if(a.z>.5) return 0;
float u=a.x>a.y?p.y:p.x, tiefe=a.x>a.y?p.x:p.y; float2 g=float2(u/BREITE,p.z/3.5), c=floor(g), f=frac(g);
float2 r=float2(.5-RAHMEN*.5,.5-.34); float w=smoothstep(r.x,r.x+.02,f.x)*smoothstep(r.x,r.x+.02,1-f.x)*smoothstep(r.y,r.y+.02,f.y)*smoothstep(r.y,r.y+.02,1-f.y);
w*=step(.03,abs(f.x-.5)); float q=z.h(c+floor(tiefe/9)*17.3), e=step(1-ANTEIL,q), k=z.h(c*3.7+5);
"""


def fassade(name, wand, breite, rahmen, anteil):
    code = FENSTER.replace("BREITE", str(breite)).replace("RAHMEN", str(rahmen)).replace("ANTEIL", str(anteil))
    m = Mat(name)
    pos, nrm = m.weltposition(), m.node("VertexNormalWS")
    licht = "float vorhang=lerp(.35,1,smoothstep(.2,.8,f.y))*lerp(.6,1.2,z.n(float2(u,p.z)*3)); float3 warm=lerp(float3(1,.52,.2),float3(1,.74,.45),k); float3 fa=k>.86?float3(.45,.68,1):warm; return fa*w*e*vorhang*lerp(1.5,7,k*k);"
    m.an(P.MP_EMISSIVE_COLOR, m.hlsl(code + licht, F3, Pos=pos, Nrm=nrm))
    m.an(P.MP_BASE_COLOR, m.hlsl(code.replace("return 0;", "return .03;") + f"float s=.7+z.f(float2(u,p.z)*.7)*.8-smoothstep(.93,1,f.y)*.3; return lerp(float3({wand[0]},{wand[1]},{wand[2]})*s, float3(.006,.008,.012), w);", F3, Pos=pos, Nrm=nrm))
    m.an(P.MP_ROUGHNESS, m.hlsl(code.replace("return 0;", "return .8;") + "return lerp(.62+z.n(float2(u,p.z)*9)*.2,.06,w);", F1, Pos=pos, Nrm=nrm))
    m.fertig()


def materialien():
    boden("M_NasserAsphalt", (.018, .019, .023), .62, .035, .11)
    boden("M_Gehweg", (.07, .068, .066), .7, .10, .19)
    fassade("M_FassadeA", (.075, .045, .034), 2.6, .56, .34)
    fassade("M_FassadeB", (.055, .058, .066), 1.9, .72, .42)
    fassade("M_FassadeC", (.10, .092, .08), 3.2, .5, .28)
    einfach("M_Markierung", (.38, .36, .3), .45)
    einfach("M_Stein", (.06, .056, .052), .7)
    einfach("M_Metall", (.05, .05, .055), .32, .9)
    einfach("M_Autolack", (.004, .004, .006), .09, .2)
    einfach("M_DunklesGlas", (.004, .005, .007), .04)
    einfach("M_Schaufenster", (.02, .012, .008), .2, 0, (3.2, 1.5, .55))
    einfach("M_LampeWarm", (1, .7, .4), .5, 0, (40, 22, 9))
    einfach("M_NeonRot", (.3, 0, .02), .4, 0, (30, .8, 2.4))
    einfach("M_NeonBlau", (0, .05, .3), .4, 0, (1.2, 6, 34))
    einfach("M_Wagenlack", (.05, .05, .06), .14, .35)
    einfach("M_Laub", (.02, .05, .02), .8)
    einfach("M_Buchseite", (.7, .6, .4), .5, 0, (6, 4.4, 1.6))
    einfach("M_Navi", (.1, .3, .9), .4, 0, (.6, 5, 16))
    einfach("M_Kiste", (.2, .1, .03), .55, 0, (.5, .22, .05))

    haut = Mat("M_Haut")
    setze(haut.m, "shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    haut.an(P.MP_BASE_COLOR, haut.farbe(.44, .27, .19, "Color"))
    haut.an(P.MP_ROUGHNESS, haut.zahl(.48))
    haut.an(P.MP_SUBSURFACE_COLOR, haut.farbe(.5, .12, .06))
    haut.fertig()

    stoff = Mat("M_Stoff")
    stoff.an(P.MP_BASE_COLOR, stoff.farbe(.02, .02, .025, "Color"))
    stoff.an(P.MP_ROUGHNESS, stoff.zahl(.82))
    stoff.fertig()

    for name, farbe, deckung in (("M_Regen", (.5, .6, .75), .22), ("M_Lichtstrahl", (3.0, .16, .22), .10)):
        m = Mat(name)
        setze(m.m, "blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        setze(m.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        setze(m.m, "two_sided", True)
        m.an(P.MP_EMISSIVE_COLOR, m.farbe(*farbe))
        m.an(P.MP_OPACITY, m.zahl(deckung))
        m.fertig()

    neon = Mat("M_NeonSchrift")
    setze(neon.m, "blend_mode", unreal.BlendMode.BLEND_MASKED)
    setze(neon.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    setze(neon.m, "two_sided", True)
    schrift = neon.node("FontSampleParameter", parameter_name="Font", font=unreal.load_asset("/Engine/EngineFonts/RobotoDistanceField"))
    hell = neon.node("Multiply")
    MEL.connect_material_expressions(neon.node("VertexColor"), "", hell, "A")
    MEL.connect_material_expressions(neon.zahl(26.0), "", hell, "B")
    neon.an(P.MP_EMISSIVE_COLOR, hell)
    neon.an(P.MP_OPACITY_MASK, schrift, "A")
    neon.fertig()


def importiere(ordner, ziel, schleifen=(), nur_neue=False):
    """Importiert .wav, .ogg, .jpg und .png. Gibt es .wav und .ogg, gewinnt .wav. nur_neue ueberspringt, was schon im Projekt liegt."""
    quelle = os.path.join(ROOT, "Rohdaten", ordner)
    wahl = {}
    for f in sorted(os.listdir(quelle)) if os.path.isdir(quelle) else []:
        name, endung = os.path.splitext(f)
        if endung.lower() in (".wav", ".jpg", ".png") or (endung.lower() == ".ogg" and name not in wahl):
            wahl[name] = f
    dateien = [f for name, f in sorted(wahl.items()) if not (nur_neue and EAL.does_asset_exist(f"{ziel}/{name}"))]
    aufgaben = []
    for f in dateien:
        t = unreal.AssetImportTask()
        for k, v in dict(filename=os.path.join(quelle, f), destination_path=ziel, automated=True, replace_existing=True, save=True).items():
            t.set_editor_property(k, v)
        aufgaben.append(t)
    if aufgaben:
        TOOLS.import_asset_tasks(aufgaben)
    for name in schleifen:
        klang = unreal.load_asset(f"{ziel}/{name}")
        if klang:
            klang.set_editor_property("looping", True)
            EAL.save_loaded_asset(klang)
    fehlt = [n for n in wahl if not EAL.does_asset_exist(f"{ziel}/{n}")]
    unreal.log(f"Calloway: {len(aufgaben)} Dateien nach {ziel} importiert, {len(wahl) - len(fehlt)} von {len(wahl)} im Projekt")
    if fehlt:
        unreal.log_warning(f"Calloway: {len(fehlt)} Dateien aus Rohdaten/{ordner} sind nicht angekommen, z. B. {fehlt[0]}")


materialien()
importiere("Bilder", "/Game/Bilder")
importiere("Sounds", "/Game/Sounds", ("Regen", "Musik", "Klingeln", "Motor", "Sirene", "Radio_Samt", "Radio_Asphalt", "Radio_Neon", "Radio_Tango", "Amb_Stadt", "Amb_Hafen", "Amb_Bahnhof", "Amb_Menge", "Amb_Club", "Amb_Traufe", "Amb_Industrie"))
importiere("Stimmen", "/Game/Stimmen", nur_neue=True)
unreal.log("Calloway: EINRICHTEN FERTIG")
