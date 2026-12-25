"""Erzeugt alle Materialien und importiert Sounds und Stimmen. Laeuft ueber Einrichten.bat, beliebig oft wiederholbar."""
import importlib
import os
import sys
import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.MaterialProperty
ZIEL = "/Game/Calloway"
ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(ROOT, "Content", "Python"))
import calloway_shader as S  # noqa: E402
importlib.reload(S)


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
        return self.kurz(self.node("WorldPosition"))

    def kamera(self):
        return self.kurz(self.node("CameraPositionWS"))

    def kurz(self, w):
        """Unreal rechnet Weltpunkte in doppelter Genauigkeit, eigener HLSL-Code braucht einfache."""
        kuerzen = getattr(unreal, "MaterialExpressionTruncateLWC", None)
        if not kuerzen:
            return w
        t = MEL.create_material_expression(self.m, kuerzen, -900, self.y)
        MEL.connect_material_expressions(w, "", t, "")
        return t

    def bild(self, name):
        n = self.node("TextureObjectParameter", parameter_name=name)
        textur = unreal.load_asset(f"{ZIEL}/{name}")
        if textur:
            n.set_editor_property("texture", textur)
        else:
            unreal.log_error(f"Calloway: {self.name}: Bild {name} fehlt")
        return n

    def uv(self, nr):
        return self.node("TextureCoordinate", coordinate_index=nr)

    def fertig(self):
        for schalter in ("used_with_instanced_static_meshes", "used_with_skeletal_mesh"):
            setze(self.m, schalter, True)
        MEL.recompile_material(self.m)
        EAL.save_loaded_asset(self.m)
        unreal.log(f"Calloway: Material {self.name} fertig")


F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3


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
    pos, cam, zeit = m.weltposition(), m.kamera(), m.node("Time")

    def fuell(code):
        return code.replace("GROESSE", str(groesse)).replace("FARBE", "%s,%s,%s" % farbe).replace("NASS", str(nass)).replace("TROCKEN", str(trocken))
    m.an(P.MP_BASE_COLOR, m.hlsl(fuell(S.BODEN_FARBE), F3, Pos=pos))
    m.an(P.MP_ROUGHNESS, m.hlsl(fuell(S.BODEN_RAU), F1, Pos=pos))
    m.an(P.MP_NORMAL, m.hlsl(S.BODEN_NORMALE, F3, Pos=pos, Cam=cam, T=zeit))
    m.an(P.MP_EMISSIVE_COLOR, m.hlsl(S.BODEN_FUNKE, F3, Pos=pos, Cam=cam, T=zeit))
    m.an(P.MP_SPECULAR, m.zahl(.5))
    m.fertig()


def fassade(name, wand, breite, rahmen, anteil):
    m = Mat(name)
    pos, nrm = m.weltposition(), m.node("VertexNormalWS")

    def code(ende, leer):
        t = S.FENSTER + ende
        return t.replace("BREITE", str(breite)).replace("RAHMEN", str(rahmen)).replace("ANTEIL", str(anteil)).replace("WAND", "%s,%s,%s" % wand).replace("LEER", leer)
    m.an(P.MP_EMISSIVE_COLOR, m.hlsl(code(S.FENSTER_LICHT, "float3(0,0,0)"), F3, Pos=pos, Nrm=nrm))
    m.an(P.MP_BASE_COLOR, m.hlsl(code(S.FENSTER_WAND, "float3(.03,.03,.03)"), F3, Pos=pos, Nrm=nrm))
    m.an(P.MP_ROUGHNESS, m.hlsl(code(S.FENSTER_RAU, ".8"), F1, Pos=pos, Nrm=nrm))
    m.fertig()


def materialien():
    boden("M_NasserAsphalt", (.018, .019, .023), .46, .04, .11)
    boden("M_Gehweg", (.07, .068, .066), .55, .09, .19)
    fassade("M_FassadeA", (.075, .045, .034), 2.6, .56, .34)
    fassade("M_FassadeB", (.055, .058, .066), 1.9, .72, .42)
    fassade("M_FassadeC", (.10, .092, .08), 3.2, .5, .28)
    einfach("M_Markierung", (.20, .19, .165), .4)
    einfach("M_Rahmen", (.012, .022, .018), .28)
    einfach("M_Messing", (.62, .40, .14), .24, 1.0)
    einfach("M_Stein", (.06, .056, .052), .7)
    einfach("M_Metall", (.05, .05, .055), .32, .9)
    einfach("M_Autolack", (.004, .004, .006), .09, .2)
    einfach("M_DunklesGlas", (.004, .005, .007), .04)
    einfach("M_LampeWarm", (1, .7, .4), .5, 0, (15, 9.2, 4.4))
    einfach("M_NeonRot", (.3, 0, .02), .4, 0, (13, .4, 1.1))
    einfach("M_NeonBlau", (0, .05, .3), .4, 0, (.6, 3, 15))
    einfach("M_Wagenlack", (.05, .05, .06), .14, .35)
    einfach("M_Laub", (.02, .05, .02), .8)
    einfach("M_Buchseite", (.7, .6, .4), .5, 0, (6, 4.4, 1.6))
    einfach("M_Navi", (.1, .3, .9), .4, 0, (.6, 5, 16))
    einfach("M_Kiste", (.2, .1, .03), .55, 0, (.5, .22, .05))

    stoff = Mat("M_Stoff")
    stoff.an(P.MP_BASE_COLOR, stoff.farbe(.02, .02, .025, "Color"))
    stoff.an(P.MP_ROUGHNESS, stoff.zahl(.82))
    stoff.fertig()

    for name in ("M_Regen", "M_Lichtstrahl"):
        m = Mat(name)
        setze(m.m, "blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        setze(m.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        setze(m.m, "two_sided", True)
        if name == "M_Regen":
            m.an(P.MP_EMISSIVE_COLOR, m.farbe(.58, .70, .90))
            m.an(P.MP_OPACITY, m.hlsl(S.REGEN, F1, Pos=m.weltposition(), Cam=m.kamera(), T=m.node("Time")))
        else:
            m.an(P.MP_EMISSIVE_COLOR, m.farbe(3.0, .16, .22))
            m.an(P.MP_OPACITY, m.zahl(.10))
        m.fertig()

    laden = Mat("M_Auslage")
    setze(laden.m, "two_sided", True)
    laden.an(P.MP_EMISSIVE_COLOR, laden.hlsl(S.AUSLAGE, F3, Pos=laden.weltposition(), Cam=laden.kamera(), Nrm=laden.node("VertexNormalWS"), UvA=laden.uv(0), UvB=laden.uv(1), UvC=laden.uv(2),
                                             Vorn=laden.bild("T_Auslage_Vorn"), Hinten=laden.bild("T_Auslage_Hinten")))
    laden.an(P.MP_BASE_COLOR, laden.farbe(.004, .005, .006))
    laden.an(P.MP_ROUGHNESS, laden.zahl(.06))
    laden.fertig()

    # Ersatzschrift fuer Namen ohne gezeichnetes Schild. Die Maske steht im Rotkanal, der Alphakanal der Schrift ist ueberall 1.
    neon = Mat("M_NeonSchrift")
    setze(neon.m, "blend_mode", unreal.BlendMode.BLEND_MASKED)
    setze(neon.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    setze(neon.m, "two_sided", True)
    schrift = neon.node("FontSampleParameter", parameter_name="Font", font=unreal.load_asset("/Engine/EngineFonts/RobotoDistanceField"))
    hell = neon.node("Multiply")
    MEL.connect_material_expressions(neon.node("VertexColor"), "", hell, "A")
    MEL.connect_material_expressions(neon.zahl(6.0), "", hell, "B")
    neon.an(P.MP_EMISSIVE_COLOR, hell)
    neon.an(P.MP_OPACITY_MASK, schrift, "R")
    neon.fertig()

    schild = Mat("M_Schild")
    setze(schild.m, "two_sided", True)
    blatt, uv0, uv1 = schild.bild("T_Schilder"), schild.uv(0), schild.uv(1)
    schild.an(P.MP_EMISSIVE_COLOR, schild.hlsl(S.SCHILD_LICHT, F3, Bild=blatt, UvA=uv0, UvB=uv1, Ton=schild.node("VertexColor")))
    schild.an(P.MP_BASE_COLOR, schild.hlsl(S.SCHILD_BLECH, F3, Bild=blatt, UvA=uv0))
    schild.an(P.MP_ROUGHNESS, schild.zahl(.35))
    schild.fertig()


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


importiere("Texturen", ZIEL)  # zuerst, die Materialien brauchen die Bilder
materialien()
importiere("Bilder", "/Game/Bilder")
importiere("Sounds", "/Game/Sounds", ("Regen", "Musik", "Klingeln", "Motor", "Sirene", "Radio_Samt", "Radio_Asphalt", "Radio_Neon", "Radio_Tango", "Amb_Stadt", "Amb_Hafen", "Amb_Bahnhof", "Amb_Menge", "Amb_Club", "Amb_Traufe", "Amb_Industrie"))
importiere("Stimmen", "/Game/Stimmen", nur_neue=True)
unreal.log("Calloway: EINRICHTEN FERTIG")
