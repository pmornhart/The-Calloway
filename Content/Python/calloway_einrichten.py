"""Erzeugt alle Materialien und importiert Sounds und Stimmen. Laeuft ueber Einrichten.bat, beliebig oft wiederholbar."""
import hashlib
import importlib
import json
import os
import sys
import traceback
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
import calloway_orte as ORTE  # noqa: E402
importlib.reload(ORTE)


def _quellen():
    """Pruefsumme von allem, woraus die Materialien entstehen. Hier zaehlt nur der Teil von class Mat bis def modelle: Am Ablauf kann sich etwas
    aendern, ohne dass Unreal alle Materialien neu umrechnen muss."""
    h = hashlib.md5()
    for f in ("calloway_einrichten.py", "calloway_shader.py", "calloway_orte.py"):
        with open(os.path.join(ROOT, "Content", "Python", f), "rb") as d:
            text = d.read().replace(b"\r\n", b"\n")
        h.update(text[text.index(b"\nclass Mat:"):text.index(b"\ndef modelle():")] if f == "calloway_einrichten.py" else text)
    return h.hexdigest()


GLEICH = {"7e8b31dd62d76e0ab147802912041a52": "022c61b2ddfc1268f12c724645b9cec5"}  # dieselben Materialien, noch mit der Pruefsumme bis 0.5.0 vermerkt


# Merkt sich jeden fertigen Schritt. Bricht der Bau ab, geht es dort weiter. Sind die Skripte gleich geblieben, bleiben auch die
# Materialien liegen, sonst muesste Unreal sie beim Packen alle neu umrechnen.
class Merker:
    def __init__(self):
        self.datei, self.quellen, self.fertig, self.neu = os.path.join(ROOT, "Saved", "Einrichten-stand.json"), _quellen(), set(), set()
        try:
            with open(self.datei, encoding="utf-8") as d:
                w = json.load(d)
            self.neu = set(w["neu"])  # frisch geholte Netze, denen noch die Fernstufen fehlen
            if w["quellen"] in (self.quellen, GLEICH.get(self.quellen)) and EAL.does_asset_exist(f"{ZIEL}/M_Skyline"):
                self.fertig = set(w["fertig"])
        except (OSError, ValueError, KeyError):
            pass  # erster Lauf

    def schreibe(self):
        sichere(self.datei, {"quellen": self.quellen, "fertig": sorted(self.fertig), "neu": sorted(self.neu)})

    def einmal(self, name, tu):
        if name in self.fertig:
            return
        tu()
        self.fertig.add(name)
        self.schreibe()


def sichere(datei, wert):
    """Erst daneben schreiben, dann tauschen: Ein Abbruch hinterlaesst nie eine halbe Datei"""
    os.makedirs(os.path.dirname(datei), exist_ok=True)
    with open(datei + ".neu", "w", encoding="utf-8") as d:
        json.dump(wert, d)
    os.replace(datei + ".neu", datei)


MERKER = Merker()


class Waechter:
    """Stuerzt Unreal an einer Datei ab, steht sie danach noch in Saved/Einrichten-dabei.json. Der naechste Lauf nimmt sie einzeln.
    Reisst sie Unreal auch allein zweimal mit, bleibt sie weg, bis eine neue Fassung kommt. So kostet eine kaputte Datei nie das ganze Spiel."""
    def __init__(self):
        self.datei, self.gesperrt, self.verdacht, self.dabei, self.oft = os.path.join(ROOT, "Saved", "Einrichten-dabei.json"), {}, set(), {}, {}
        try:
            with open(self.datei, encoding="utf-8") as d:
                w = json.load(d)
            self.gesperrt, self.verdacht, dabei = dict(w["gesperrt"]), set(w["verdacht"]), dict(w["dabei"])
            self.oft = dict(w["oft"])
        except (OSError, ValueError, KeyError):
            return
        if len(dabei) == 1:  # erst beim zweiten Mal: Vielleicht hat nur jemand das Fenster geschlossen
            name = next(iter(dabei))
            self.oft[name] = self.oft.get(name, 0) + 1
            if self.oft[name] >= 2:
                self.gesperrt.update(dabei)
        self.verdacht |= set(dabei)
        self.nimmt({})
        if dabei:
            unreal.log_warning(f"Calloway: Der letzte Lauf brach ab bei {', '.join(sorted(dabei)[:40])}")

    def nimmt(self, dateien):
        self.verdacht -= set(self.dabei)  # die sind heil durch
        self.dabei = dateien
        sichere(self.datei, {"gesperrt": self.gesperrt, "verdacht": sorted(self.verdacht), "dabei": dateien, "oft": self.oft})

    def frei(self, name, summe):
        return self.gesperrt.get(name) != summe


WAECHTER = Waechter()


def versuche(was, tu, *werte, **namen):
    """Ein Fehler in einem Schritt haelt die anderen nicht auf"""
    try:
        return tu(*werte, **namen)
    except Exception:
        unreal.log_error(f"Calloway: {was} hat nicht geklappt: {traceback.format_exc()}")
        return None


def stand(prozent):
    """Fuer die Restzeit im Launcher: Melde-Stand in Calloway.ps1 liest diese Zeile"""
    unreal.log(f"CALLOWAY-STAND {round(prozent)} 100")


def melde(wort):
    """Fuer Lege-InhalteAn in Calloway.ps1. Eine eigene Datei, denn unreal.log kommt in der Ausgabe von Unreal nicht an."""
    os.makedirs(os.path.join(ROOT, "Saved"), exist_ok=True)
    with open(os.path.join(ROOT, "Saved", "Einrichten-lauf.txt"), "w", encoding="ascii") as z:
        z.write(wort)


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

    def regler(self, name, wert=1.0):
        """Wert, den das Spiel jederzeit aendern darf (Regen, Naesse, Licht). Die Vorgabe ist die Regennacht vom Anfang."""
        return self.node("ScalarParameter", parameter_name=name, default_value=wert)

    def bild(self, name):
        n = self.node("TextureObjectParameter", parameter_name=name)
        textur = unreal.load_asset(f"{ZIEL}/{name}")
        if textur:
            n.set_editor_property("texture", textur)
        else:
            unreal.log_error(f"Calloway: {self.name}: Bild {name} fehlt")
        return n

    def plus(self, a, b):
        n = self.node("Add")
        MEL.connect_material_expressions(a, "", n, "A")
        MEL.connect_material_expressions(b, "", n, "B")
        return n

    def nur_sichtbar(self, licht):
        """Leuchtet fuer die Kamera, aber nicht fuer das gerechnete Streulicht. Sonst faerben die kleinen Ruecklichter den ganzen Innenraum des Wagens rot."""
        try:
            n = self.node("GIReplace")
            if MEL.connect_material_expressions(licht, "", n, "Default") and MEL.connect_material_expressions(self.farbe(0, 0, 0), "", n, "DynamicIndirect"):
                return n
        except Exception as e:
            unreal.log_warning(f"Calloway: {self.name}: Streulicht bleibt an ({e})")
        return licht

    def uv(self, nr):
        return self.node("TextureCoordinate", coordinate_index=nr)

    def fertig(self):
        for schalter in ("used_with_instanced_static_meshes", "used_with_skeletal_mesh", "used_with_nanite"):
            setze(self.m, schalter, True)
        MEL.recompile_material(self.m)
        EAL.save_loaded_asset(self.m)
        unreal.log(f"Calloway: Material {self.name} fertig")


F1, F2, F3, F4 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT2, unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT4


WAGENLICHT = ("Lampe", "Ruecklicht", "BlinkerL", "BlinkerR", "Blaulicht", "Taxischild", "Led")


def einfach(name, farbe, rau, metall=0.0, leucht=None, regler=False, blech=False):
    """regler: Das Spiel darf die Helligkeit ueber den Wert Hell aendern (Bremslicht, Blaulicht). blech: M_Beule_<Fach> dazu, die verformbare Fassung fuer Wagen."""
    if blech:
        einfach(name, farbe, rau, metall, leucht, regler)
        name = "M_Beule_" + name[2:]
    m = Mat(name)
    ton = m.farbe(*farbe, param="Color")
    m.an(P.MP_BASE_COLOR, ton)
    m.an(P.MP_ROUGHNESS, m.zahl(rau))
    m.an(P.MP_METALLIC, m.zahl(metall))
    licht = None
    if leucht and regler:
        licht = mal = m.node("Multiply")
        MEL.connect_material_expressions(m.farbe(*leucht), "", mal, "A")
        MEL.connect_material_expressions(m.node("ScalarParameter", parameter_name="Hell", default_value=1.0), "", mal, "B")
        m.an(P.MP_EMISSIVE_COLOR, m.nur_sichtbar(mal) if blech or name[2:] in WAGENLICHT else mal)
    elif leucht:
        licht = m.farbe(*leucht)
        m.an(P.MP_EMISSIVE_COLOR, m.nur_sichtbar(licht) if blech or name[2:] in WAGENLICHT else licht)
    if blech:
        beulen(m, ton, rau, licht)
    m.fertig()


def kennzeichen():
    """Jeder Wagen hat seine eigene Nummer. M_Kennzeichen: das Spiel setzt Nummer je Wagen. _Park: geparkte Wagen teilen sich ein Netz, da steht die Nummer an jedem einzelnen."""
    for name in ("M_Kennzeichen", "M_Beule_Kennzeichen", "M_Kennzeichen_Park"):
        m = Mat(name)
        try:
            if name.endswith("Park"):
                nummer = m.node("VertexInterpolator")  # die Einzelwerte gibt es nur je Eckpunkt
                MEL.connect_material_expressions(m.node("PerInstanceCustomData", data_index=0), "", nummer, "")
            else:
                nummer = m.regler("Nummer", 60.0)
            schild = m.hlsl(S.KENNZEICHEN, F3, Bild=m.bild("T_Kennzeichen"), Uv=m.uv(0), Nr=nummer)
        except Exception as fehler:
            unreal.log_error(f"Calloway: {name}: keine Nummer ({fehler})")
            schild = m.farbe(.55, .55, .53)
        m.an(P.MP_BASE_COLOR, schild)
        m.an(P.MP_ROUGHNESS, m.zahl(.4))
        if "Beule" in name:
            beulen(m, schild, .4)
        m.fertig()


BEULEN = [f"Beule{i}" for i in range(1, 9)]


def beulen(m, farbe=None, rau=None, leucht=None):
    try:
        _beulen(m, farbe, rau, leucht)
    except Exception as fehler:  # ohne Beulen faehrt der Wagen trotzdem
        unreal.log_error(f"Calloway: {m.name}: keine Beulen ({fehler})")


def _beulen(m, farbe, rau, leucht):
    """Macht das Blech verformbar. Das Spiel nimmt diese Fassung erst nach dem ersten Unfall, heile Wagen kosten nichts extra."""
    def lokal():
        n = m.node("TransformPosition", transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
        lage_ = m.node("WorldPosition")
        setze(lage_, "world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        MEL.connect_material_expressions(lage_, "", n, "")
        return m.kurz(n)
    ein = {k: m.farbe(0, 0, 0, param=k) for k in BEULEN}
    ort = lokal()
    hin = m.node("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    MEL.connect_material_expressions(m.hlsl(S.BEULEN_WEG, F3, Lo=ort, **ein), "", hin, "")
    m.an(P.MP_WORLD_POSITION_OFFSET, hin)
    if farbe:
        setze(m.m, "tangent_space_normal", False)
        m.an(P.MP_NORMAL, m.hlsl(S.BEULEN_NORMALE, F3, Lo=ort, Pos=m.weltposition(), Nrm=m.node("VertexNormalWS"), **ein))
        m.an(P.MP_BASE_COLOR, m.hlsl(S.BEULEN_FARBE, F3, Lo=ort, Farbe=farbe, **ein))
        m.an(P.MP_ROUGHNESS, m.hlsl(S.BEULEN_RAU, F1, Lo=ort, Rau=m.zahl(rau), **ein))
    if leucht:  # eingedrueckte Lampen gehen aus
        m.an(P.MP_EMISSIVE_COLOR, m.hlsl(S.BEULEN_LICHT, F3, Lo=ort, Farbe=leucht, **ein))
    if not farbe:  # Glas: Einschuesse und Risse, siehe Core/CallowayGlas.h
        loecher = {f"Loch{i}": m.node("VectorParameter", parameter_name=f"Loch{i}", default_value=unreal.LinearColor(0, 0, -9999, 1)) for i in range(1, 7)}
        werte = {k: m.node("ScalarParameter", parameter_name=k, default_value=0.0) for k in ("Seite", "Weg")}
        bruch = m.hlsl(S.GLAS_BRUCH, F2, Lo=ort, MitteS=m.farbe(0, 0, 110, param="MitteS"), HalbS=m.farbe(100, 100, 40, param="HalbS"), **werte, **loecher)
        m.an(P.MP_OPACITY, m.hlsl("return Bruch.x;", F1, Bruch=bruch))
        m.an(P.MP_BASE_COLOR, m.hlsl("return lerp(float3(.006,.008,.011),float3(.62,.68,.70),Bruch.y);", F3, Bruch=bruch))
        m.an(P.MP_ROUGHNESS, m.hlsl("return lerp(.05,.45,Bruch.y);", F1, Bruch=bruch))


def lage(m):
    """Ort, Kamera und Normale auf dem Bauplan des Hauses, damit Fenster und Ziegel gerade sitzen, egal wie es steht. Vier Zahlen je Stueck aus BuildPieces, sonst die Welt selbst."""
    pos, cam, nrm = m.weltposition(), m.kamera(), m.node("VertexNormalWS")
    try:
        zahlen = [m.node("PerInstanceCustomData", data_index=i, const_default_value=1.0 if i == 0 else 0.0) for i in range(4)]
        vier = m.node("VertexInterpolator")  # die Zahlen gibt es nur je Ecke, die Muster rechnen je Bildpunkt
        MEL.connect_material_expressions(m.hlsl("return float4(A,B,C,D);", F4, **dict(zip("ABCD", zahlen))), "", vier, "")
    except Exception as fehler:  # lieber Muster in Himmelsrichtung als graue Haeuser
        unreal.log_error(f"Calloway: Lage je Haus fehlt ({fehler})")
        vier = m.hlsl("return float4(1,0,0,0);", F4)
    l = m.hlsl(S.LAGE, F4, Lg=vier, Pos=pos)
    hebung = m.regler("Hebung", 0.0)
    return m.hlsl(S.LAGE_ORT, F3, Lg=l, Pos=pos, Hebung=hebung), m.hlsl(S.LAGE_CAM, F3, Lg=l, Pos=pos, Cam=cam, Hebung=hebung), m.hlsl(S.LAGE_NRM, F3, Lg=l, Nrm=nrm)


def boden(name, farbe, trocken, nass, groesse, weg, stark):
    """weg: 0 Asphalt der Platte, 1 Gehweg, 2 Strasse mit eigenen Koordinaten (BuildShore in CallowayBoden.cpp)."""
    m = Mat(name)
    setze(m.m, "tangent_space_normal", False)
    pos, cam, nrm, zeit = m.weltposition(), m.kamera(), m.node("VertexNormalWS"), m.node("Time")
    feucht, regen, lampen = m.regler("Feucht"), m.regler("Regen"), m.regler("Lampen")
    art, uv = ("STRASSE", dict(Uv=m.uv(0), UvA=m.uv(1))) if weg == 2 else ("BODEN", {})

    def fuell(code):
        return code.replace("GROESSE", str(groesse)).replace("FARBE", "%s,%s,%s" % farbe).replace("NASS", str(nass)).replace("TROCKEN", str(trocken)).replace("WEG", str(float(weg)))
    m.an(P.MP_BASE_COLOR, m.hlsl(fuell(getattr(S, art + "_FARBE")), F3, Pos=pos, Cam=cam, Feucht=feucht, **uv))
    m.an(P.MP_ROUGHNESS, m.hlsl(fuell(getattr(S, art + "_RAU")), F1, Pos=pos, Cam=cam, Feucht=feucht, **uv))
    ring = m.hlsl(S.BODEN_NORMALE, F3, Pos=pos, Cam=cam, T=zeit, Regen=regen)
    richtung = dict(uv, Ton=m.node("VertexColor")) if uv else {}
    m.an(P.MP_NORMAL, m.hlsl(fuell(getattr(S, art + "_RELIEF")), F3, Pos=pos, Cam=cam, Nrm=nrm, Ring=ring, Feucht=feucht, **richtung))
    schein = m.hlsl(fuell(S.STRASSE_LATERNEN if uv else S.LATERNEN).replace("STARK", str(stark)), F3, Pos=pos, Cam=cam, Nrm=nrm, Feucht=feucht, Lampen=lampen, Uv=m.uv(0), UvA=m.uv(1), UvB=m.uv(2))
    m.an(P.MP_EMISSIVE_COLOR, m.plus(m.hlsl(S.BODEN_FUNKE, F3, Pos=pos, Cam=cam, T=zeit, Regen=regen), schein))
    m.an(P.MP_SPECULAR, m.zahl(.5))
    m.fertig()


def fassade(name, wand, breite, rahmen, anteil):
    """Breite und Rahmen muessen zu Wandart in Core/CallowayStadtbild.cpp passen. Ton faerbt je Haus, Licht ist der Anteil heller Fenster."""
    m = Mat(name)
    pos, cam, nrm = lage(m)
    ton, licht, lampen = m.farbe(1, 1, 1, param="Ton"), m.regler("Licht"), m.regler("Lampen")

    def code(ende, leer):
        t = S.FENSTER + ende.replace("MUSTER", S.MUSTER[name[-1]])
        return t.replace("BREITE", str(breite)).replace("RAHMEN", str(rahmen)).replace("ANTEIL", str(anteil)).replace("WAND", "%s,%s,%s" % wand).replace("LEER", leer)
    m.an(P.MP_EMISSIVE_COLOR, m.hlsl(code(S.FENSTER_LICHT, "float3(0,0,0)"), F3, Pos=pos, Nrm=nrm, Cam=cam, Ton=ton, Licht=licht, Lampen=lampen))
    m.an(P.MP_BASE_COLOR, m.hlsl(code(S.FENSTER_WAND, "float3(.03,.03,.03)"), F3, Pos=pos, Nrm=nrm, Cam=cam, Ton=ton, Licht=licht))
    m.an(P.MP_ROUGHNESS, m.hlsl(code(S.FENSTER_RAU, ".8"), F1, Pos=pos, Nrm=nrm, Licht=licht))
    m.fertig()


def ferne_und_bruecke():
    """Anderes Ufer, Hafenwasser und Westbruecke. Uv, UvA, UvB und Farbe je Eckpunkt schreibt CallowayWestbruecke.cpp in die Netze."""
    fern = Mat("M_Skyline")
    ein = dict(Pos=fern.weltposition(), Nrm=fern.node("VertexNormalWS"), Uv=fern.uv(0), UvA=fern.uv(1), UvB=fern.uv(2))
    licht = dict(Licht=fern.regler("Licht"), Lampen=fern.regler("Lampen"), T=fern.node("Time"))
    ton = fern.node("VertexColor")
    fern.an(P.MP_BASE_COLOR, fern.hlsl(S.FERN_FARBE, F3, Ton=ton, **ein))
    fern.an(P.MP_ROUGHNESS, fern.hlsl(S.FERN_RAU, F1, **ein))
    fern.an(P.MP_EMISSIVE_COLOR, fern.hlsl(S.SKYLINE, F3, **ein, **licht))
    fern.fertig()

    meer = Mat("M_Meer")
    setze(meer.m, "tangent_space_normal", False)
    blick = dict(Pos=meer.weltposition(), Cam=meer.kamera(), Nrm=meer.node("VertexNormalWS"), T=meer.node("Time"))
    meer.an(P.MP_BASE_COLOR, meer.hlsl(S.MEER_FARBE, F3, Pos=blick["Pos"], Tag=meer.regler("Tag", 0.0)))
    meer.an(P.MP_ROUGHNESS, meer.zahl(.11))
    meer.an(P.MP_NORMAL, meer.hlsl(S.MEER_NORMALE, F3, **blick))
    meer.an(P.MP_EMISSIVE_COLOR, meer.hlsl(S.MEER_GLANZ, F3, Licht=meer.regler("Licht"), **blick))
    meer.fertig()

    # Zweimal derselbe Stahl: rostrot fuer die Bruecke, dunkelgruen fuer das Gelaender
    for name, farbe in (("M_Brueckenstahl", (.255, .046, .024)), ("M_Gelaender", (.020, .060, .042))):
        stahl = Mat(name)
        ein = dict(Pos=stahl.weltposition(), Cam=stahl.kamera(), Nrm=stahl.node("VertexNormalWS"))
        rot = stahl.farbe(*farbe, param="Color")
        stahl.an(P.MP_BASE_COLOR, stahl.hlsl(S.STAHL_FARBE, F3, Farbe=rot, **ein))
        stahl.an(P.MP_ROUGHNESS, stahl.hlsl(S.STAHL_RAU, F1, **ein))
        stahl.an(P.MP_METALLIC, stahl.zahl(.25))
        stahl.an(P.MP_EMISSIVE_COLOR, stahl.hlsl(S.STAHL_LICHT, F3, Farbe=rot, Lampen=stahl.regler("Lampen"), **ein))
        stahl.fertig()

    bahn = Mat("M_Fahrbahn")
    ein = dict(Pos=bahn.weltposition(), Cam=bahn.kamera(), Uv=bahn.uv(0), UvA=bahn.uv(1), Feucht=bahn.regler("Feucht"))
    bahn.an(P.MP_BASE_COLOR, bahn.hlsl(S.FAHRBAHN_FARBE, F3, **ein))
    bahn.an(P.MP_ROUGHNESS, bahn.hlsl(S.FAHRBAHN_RAU, F1, **ein))
    bahn.an(P.MP_EMISSIVE_COLOR, bahn.hlsl(S.FAHRBAHN_LICHT, F3, Nrm=bahn.node("VertexNormalWS"), Lampen=bahn.regler("Lampen"), **ein))
    bahn.fertig()

    ring = Mat("M_Ringbahn")
    ein = dict(Pos=ring.weltposition(), Cam=ring.kamera(), Uv=ring.uv(0), UvA=ring.uv(1), Feucht=ring.regler("Feucht"))
    ring.an(P.MP_BASE_COLOR, ring.hlsl(S.RINGBAHN_FARBE, F3, **ein))
    ring.an(P.MP_ROUGHNESS, ring.hlsl(S.RINGBAHN_RAU, F1, **ein))
    ring.an(P.MP_EMISSIVE_COLOR, ring.hlsl(S.RINGBAHN_LICHT, F3, Lampen=ring.regler("Lampen"), **ein))
    ring.fertig()
    einfach("M_Tafelblau", (.008, .045, .17), .38, .1)

    for name, code, rau in (("M_Beton", S.BETON_FARBE, .85), ("M_Bake", S.BAKE_FARBE, .4)):
        m = Mat(name)
        m.an(P.MP_BASE_COLOR, m.hlsl(code, F3, Pos=m.weltposition(), Cam=m.kamera(), Nrm=m.node("VertexNormalWS")))
        m.an(P.MP_ROUGHNESS, m.zahl(rau))
        m.fertig()
    einfach("M_Leiter", (.62, .36, .02), .45, .2)

    # Wahrzeichen aus Tools/werke_bauen.py: Farbe, Rostanteil, Rauheit, Metall
    for name, farbe, rost, rau, metall in (("M_Rost", (.150, .058, .030), .75, .78, .15), ("M_Kesselblech", (.085, .108, .120), .55, .5, .3), ("M_Zinkdach", (.20, .22, .23), .25, .42, .5), ("M_Schiffsrot", (.26, .035, .022), .35, .5, .1), ("M_Schiffsblau", (.018, .045, .085), .30, .4, .1), ("M_Hellstein", (.36, .325, .265), None, .82, 0)):
        m = Mat(name)
        ein = dict(Pos=m.weltposition(), Cam=m.kamera(), Nrm=m.node("VertexNormalWS"), Farbe=m.farbe(*farbe, param="Color"))
        m.an(P.MP_BASE_COLOR, m.hlsl(S.HAUSTEIN_FARBE, F3, **ein) if rost is None else m.hlsl(S.WERK_FARBE, F3, Rost=m.zahl(rost), **ein))
        m.an(P.MP_ROUGHNESS, m.zahl(rau))
        m.an(P.MP_METALLIC, m.zahl(metall))
        m.fertig()
    einfach("M_Zifferblatt", (.8, .74, .6), .5, 0, (2.3, 1.95, 1.35), True)


def materialien():
    boden("M_NasserAsphalt", (.018, .019, .023), .46, .04, .11, 0, .34)
    boden("M_Gehweg", (.07, .068, .066), .55, .09, .19, 1, .55)
    boden("M_Strasse", (.018, .019, .023), .46, .04, .11, 2, .34)
    fassade("M_FassadeA", (.075, .045, .034), 2.6, .56, .34)
    fassade("M_FassadeB", (.055, .058, .066), 1.9, .72, .42)
    fassade("M_FassadeC", (.10, .092, .08), 3.2, .5, .28)
    fassade("M_FassadeD", (.088, .040, .026), 2.3, .5, .32)
    fassade("M_FassadeE", (.150, .142, .125), 2.1, .58, .34)
    fassade("M_FassadeF", (.030, .032, .038), 1.7, .66, .40)
    for name, farbe, rau in (("M_Ziegel", (.115, .042, .026), .72), ("M_Schiefer", (.040, .046, .056), .42)):
        dach = Mat(name)
        pos, cam, nrm = lage(dach)
        dach.an(P.MP_BASE_COLOR, dach.hlsl(S.ZIEGELDACH, F3, Pos=pos, Cam=cam, Nrm=nrm, Farbe=dach.farbe(*farbe, param="Color")))
        dach.an(P.MP_ROUGHNESS, dach.zahl(rau))
        dach.fertig()
    einfach("M_Kupfer", (.070, .165, .130), .55, .25)
    einfach("M_Kronenlicht", (1, .7, .35), .5, 0, (6.5, 3.9, 1.6), True)
    warn = Mat("M_Warnlicht")
    warn.an(P.MP_BASE_COLOR, warn.farbe(.2, .01, .01))
    warn.an(P.MP_EMISSIVE_COLOR, warn.hlsl(S.WARNLICHT, F3, Pos=warn.weltposition(), T=warn.node("Time")))
    warn.fertig()
    ferne_und_bruecke()
    himmel = Mat("M_Himmel")
    setze(himmel.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    setze(himmel.m, "two_sided", True)
    himmel.an(P.MP_EMISSIVE_COLOR, himmel.hlsl(S.HIMMEL, F3, Pos=himmel.weltposition(), Cam=himmel.kamera(), T=himmel.node("Time"),
                                               Zenit=himmel.farbe(.006, .0085, .017, param="Zenit"), Horizont=himmel.farbe(.011, .021, .052, param="Horizont"), Sonne=himmel.farbe(0, 0, -1, param="Sonne"), SonneFa=himmel.farbe(0, 0, 0, param="SonneFa"),
                                               Mond=himmel.farbe(.6, -.6, .53, param="Mond"), **{k: himmel.regler(k, w) for k, w in (("Phase", .4), ("Wolken", .88), ("Sterne", .1), ("Tag", 0.0), ("Blitz", 0.0), ("Dunst", .15))}))
    himmel.fertig()
    einfach("M_Markierung", (.20, .19, .165), .4)
    einfach("M_Rahmen", (.012, .022, .018), .28)
    einfach("M_Messing", (.62, .40, .14), .24, 1.0)
    stein = Mat("M_Stein")
    pos, _, nrm = lage(stein)
    ein = dict(Pos=pos, Nrm=nrm)
    stein.an(P.MP_BASE_COLOR, stein.hlsl(S.DACH_FARBE, F3, **ein))
    stein.an(P.MP_ROUGHNESS, stein.hlsl(S.DACH_RAU, F1, **ein))
    stein.an(P.MP_EMISSIVE_COLOR, stein.hlsl(S.DACH_LICHT, F3, **ein))
    stein.fertig()
    einfach("M_Metall", (.05, .05, .055), .32, .9)
    einfach("M_Autolack", (.004, .004, .006), .09, .2)
    einfach("M_DunklesGlas", (.004, .005, .007), .04)
    einfach("M_LampeWarm", (1, .7, .4), .5, 0, (15, 9.2, 4.4), True)
    einfach("M_NeonRot", (.3, 0, .02), .4, 0, (13, .4, 1.1))
    einfach("M_NeonBlau", (0, .05, .3), .4, 0, (.6, 3, 15))
    einfach("M_Wagenlack", (.05, .05, .06), .14, .35)
    land = Mat("M_Gelaende")
    ein = dict(Pos=land.weltposition(), Cam=land.kamera(), Nrm=land.node("VertexNormalWS"), Feucht=land.regler("Feucht"))
    land.an(P.MP_BASE_COLOR, land.hlsl(S.GELAENDE_FARBE, F3, **ein))
    land.an(P.MP_ROUGHNESS, land.hlsl(S.GELAENDE_RAU, F1, **ein))
    land.an(P.MP_SPECULAR, land.zahl(.16))
    land.fertig()
    rasen = Mat("M_Rasen")
    setze(rasen.m, "tangent_space_normal", False)
    ein = dict(Pos=rasen.weltposition(), Cam=rasen.kamera(), Feucht=rasen.regler("Feucht"))
    rasen.an(P.MP_BASE_COLOR, rasen.hlsl(S.RASEN_FARBE, F3, **ein))
    rasen.an(P.MP_ROUGHNESS, rasen.hlsl(S.RASEN_RAU, F1, **ein))
    rasen.an(P.MP_SPECULAR, rasen.zahl(.16))
    rasen.an(P.MP_NORMAL, rasen.hlsl(S.RASEN_NORMALE, F3, Nrm=rasen.node("VertexNormalWS"), **ein))
    rasen.fertig()
    einfach("M_Laubkern", (.018, .042, .014), .95)  # nah am Laub, sonst sieht man dunkle Klumpen in der Krone
    einfach("M_Hecke", (.030, .070, .020), .95)
    einfach("M_Poolwasser", (.020, .17, .22), .06)
    laub = Mat("M_Laub")  # Blattbueschel mit Durchsicht (Tools/laub_malen.py)
    setze(laub.m, "blend_mode", unreal.BlendMode.BLEND_MASKED)
    setze(laub.m, "two_sided", True)
    setze(laub.m, "shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    blatt, uv0 = laub.bild("T_Laub"), laub.uv(0)
    laub.an(P.MP_BASE_COLOR, laub.hlsl(S.LAUB, F3, Pos=laub.weltposition(), Bild=blatt, Uv=uv0))
    laub.an(P.MP_SUBSURFACE_COLOR, laub.hlsl(S.LAUB_DURCH, F3, Pos=laub.weltposition(), Bild=blatt, Uv=uv0))
    laub.an(P.MP_OPACITY_MASK, laub.hlsl(S.LAUB_DECKT, F1, Bild=blatt, Uv=uv0))
    laub.an(P.MP_ROUGHNESS, laub.zahl(.88))
    laub.an(P.MP_SPECULAR, laub.zahl(.12))
    # Unreal dreht die Normale auf Rueckseiten um. Hier zurueck, sonst sind Blaetter von hinten schwarz.
    laub.an(P.MP_NORMAL, laub.hlsl("return float3(0.0,0.0,Seite);", F3, Seite=laub.node("TwoSidedSign")))
    laub.fertig()
    rinde = Mat("M_Rinde")
    rinde.an(P.MP_BASE_COLOR, rinde.hlsl(S.RINDE, F3, Pos=rinde.weltposition()))
    rinde.an(P.MP_ROUGHNESS, rinde.zahl(.85))
    rinde.fertig()
    einfach("M_Buchseite", (.7, .6, .4), .5, 0, (6, 4.4, 1.6))
    einfach("M_Navi", (.1, .3, .9), .4, 0, (.6, 5, 16))
    einfach("M_Kiste", (.2, .1, .03), .55, 0, (.5, .22, .05))

    stoff = Mat("M_Stoff")
    stoff.an(P.MP_BASE_COLOR, stoff.farbe(.02, .02, .025, "Color"))
    stoff.an(P.MP_ROUGHNESS, stoff.zahl(.82))
    stoff.fertig()

    # Ziel am Boden: niedriger Ring, unten golden, nach oben weich auslaufend, atmet langsam. Kein Flackern.
    ziel = Mat("M_Ziel")
    setze(ziel.m, "blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    setze(ziel.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    setze(ziel.m, "two_sided", True)
    ziel.an(P.MP_EMISSIVE_COLOR, ziel.hlsl(S.ZIEL, F3, Pos=ziel.weltposition(), Nrm=ziel.node("VertexNormalWS"), T=ziel.node("Time")))
    ziel.fertig()

    for name in ("M_Regen",):
        m = Mat(name)
        setze(m.m, "blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        setze(m.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        setze(m.m, "two_sided", True)
        m.an(P.MP_EMISSIVE_COLOR, m.farbe(.58, .70, .90))
        m.an(P.MP_OPACITY, m.hlsl(S.REGEN, F1, Pos=m.weltposition(), Cam=m.kamera(), T=m.node("Time"), Menge=m.regler("Menge", .75)))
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


FACH = {"Haut": "Haut", "Scheitel": "Haut", "Augen": "Augen", "Haarkarte": "Haarkarte", "Haarkarte2": "Haarkarte2", "Haar": "Haar", "Straehnen": "Haar", "Stoff": "Stoff", "Schuhe": "Schuhe",
        "Zaehne": "Zaehne", "Zunge": "Zunge"}


# Muster fuer Bahnhof und Friedhof, gerechnet wie die INNEN_-Muster in calloway_shader.py
BACKSTEIN = S.FLAECHE + "float r=floor(q.y/.078); float2 g=float2(q.x/.25+r*.5,q.y/.078); float2 i=floor(g), l=g-i; float fuge=smoothstep(.0,.10,min(min(l.x,1.0-l.x)*3.2,min(l.y,1.0-l.y))); float los=z.h(int2(i)); return lerp(float3(.10,.092,.082)*(.6+z.n(q*60.0)*.5),Farbe*(.60+los*.75)*(.8+z.n(q*45.0)*.4),fuge)*(.65+z.f(q*.7)*.7);"
SCHOTTER = S.FLAECHE + "float grob=z.n(q*19.0), fein=z.n(q*47.0); float spalt=smoothstep(.18,.55,grob*.6+fein*.5); return Farbe*(.45+z.h(int2(floor(q*21.0)))*.9)*lerp(.22,1.0,spalt);"
ERDE = S.FLAECHE + "float grob=z.f(p.xy*3.1+p.z*2.3), fein=z.n(p.xy*31.0+p.z*17.0), korn=z.n(p.xy*90.0+p.z*51.0); return Farbe*(.35+grob*.75)*(.62+fein*.45+korn*.32);"
_PLATTEN = S.FLAECHE + "float2 g=q/.60; float2 i=floor(g), l=min(g-i,1.0-(g-i)); float fuge=smoothstep(.0,.014,min(l.x,l.y)); float nass=smoothstep(.44,.60,z.f(q*.55+3.0)); "
PLATTEN = _PLATTEN + "return Farbe*(.80+z.h(int2(i))*.35)*(.82+z.n(q*70.0)*.36)*lerp(.35,1.0,fuge)*lerp(1.0,.55,nass);"
PLATTEN_RAU = _PLATTEN + "return lerp(lerp(.55,.30,fuge)+z.n(q*40.0)*.12,.05,nass);"


def hausmaterialien():
    """Stoffe der eigenen Haeuser (calloway_orte.py). Je Muster ein Grundmaterial M_Haus_<Muster>, jeder Stoff ist nur eine Fassung davon mit eigener Farbe.
    So muss Unreal rund zwanzig Shader bauen und nicht zweihundert. Das Muster rechnet im Rahmen des Modells, damit Fugen auch in schraegen Strassen gerade laufen."""
    grund = {}
    for muster in sorted({(m or "GLATT") + ("_LICHT" if l else "") for m, f, r, me, l in ORTE.STOFF.values()}):
        name, licht = muster.removesuffix("_LICHT"), muster.endswith("_LICHT")
        m = Mat("M_Haus_" + muster)
        setze(m.m, "two_sided", True)  # Markisen, Schriften und Waende sind zum Teil nur eine Flaeche dick
        ton = m.farbe(.5, .5, .5, param="Color")
        if name == "GLATT":
            m.an(P.MP_BASE_COLOR, ton)
            if licht:
                m.an(P.MP_EMISSIVE_COLOR, m.farbe(1, 1, 1, param="Licht"))
        else:
            ort = m.node("TransformPosition", transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
            MEL.connect_material_expressions(m.node("WorldPosition"), "", ort, "")
            ort = m.kurz(ort)
            richtung = m.node("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
            MEL.connect_material_expressions(m.node("VertexNormalWS"), "", richtung, "")
            m.an(P.MP_BASE_COLOR, m.hlsl(S.FLAECHE + ORTE.MUSTER[name], F3, Pos=ort, Nrm=richtung, Farbe=ton))
            if licht:
                m.an(P.MP_EMISSIVE_COLOR, m.hlsl(S.FLAECHE + ORTE.MUSTER[name], F3, Pos=ort, Nrm=richtung, Farbe=m.farbe(1, 1, 1, param="Licht")))
        m.an(P.MP_ROUGHNESS, m.node("ScalarParameter", parameter_name="Rau", default_value=.5))
        m.an(P.MP_METALLIC, m.node("ScalarParameter", parameter_name="Metall", default_value=0.0))
        m.fertig()
        grund[muster] = m.m
    for stoff, (muster, farbe, rau, metall, licht) in ORTE.STOFF.items():
        pfad = f"{ZIEL}/M_{stoff}"
        i = EAL.load_asset(pfad) if EAL.does_asset_exist(pfad) else TOOLS.create_asset("M_" + stoff, ZIEL, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(i, grund[(muster or "GLATT") + ("_LICHT" if licht else "")])
        MEL.set_material_instance_vector_parameter_value(i, "Color", unreal.LinearColor(*farbe, 1))
        MEL.set_material_instance_scalar_parameter_value(i, "Rau", rau)
        MEL.set_material_instance_scalar_parameter_value(i, "Metall", metall)
        if licht:
            MEL.set_material_instance_vector_parameter_value(i, "Licht", unreal.LinearColor(*licht, 1))
        MEL.update_material_instance(i)
        EAL.save_loaded_asset(i)


def modellmaterialien():
    """Stoffe der eigenen Modelle. Der Name nach M_ ist der Name des Faches im Modell (Tools/autos_bauen.py, requisiten_bauen.py, menschen_bauen.py)."""
    einfach("M_Lack", (.012, .012, .016), .13, .25, blech=True)
    einfach("M_Lack2", (.004, .004, .006), .13, .25, blech=True)
    einfach("M_Chrom", (.62, .62, .64), .12, 1.0, blech=True)
    # Wagen von 2015: schwarzer Glanz (Lampen, Fensterrahmen), Leichtmetall, Tagfahrlicht, Kennzeichen
    einfach("M_Glanz", (.004, .004, .005), .07, .1, blech=True)
    einfach("M_Felge", (.34, .34, .36), .26, 1.0)
    einfach("M_Led", (1, 1, 1), .2, 0, (8, 9, 10.5), True, blech=True)
    kennzeichen()
    einfach("M_Gummi", (.010, .010, .011), .75)
    einfach("M_Weisswand", (.50, .48, .43), .6)
    einfach("M_Leder", (.085, .028, .014), .45)
    einfach("M_Dunkel", (.010, .010, .012), .4, blech=True)
    einfach("M_Holz", (.13, .055, .020), .45)
    einfach("M_Innen", (.115, .092, .070), .92)
    einfach("M_Filz", (.016, .015, .015), .92)
    einfach("M_Band", (.006, .006, .007), .5)
    einfach("M_Packpapier", (.045, .060, .115), .55)
    einfach("M_Band_Rot", (.42, .02, .03), .35)
    einfach("M_Stahl", (.10, .10, .11), .30, 1.0)
    einfach("M_Rot", (.30, .012, .012), .38, .1)
    einfach("M_Gruen", (.012, .05, .03), .4, .1)
    einfach("M_Stroh", (.46, .33, .16), .8)
    einfach("M_Papier", (.50, .46, .38), .9)
    # Zum Einsammeln (Tools/beute_bauen.py)
    for name, farbe, rau in (("M_Geldschein", (.20, .27, .17), .75), ("M_Gelddruck", (.035, .085, .045), .75), ("M_Segeltuch", (.052, .056, .042), .9), ("M_Karton", (.30, .19, .10), .85), ("M_Signalrot", (.62, .02, .015), .35), ("M_Kreuzgruen", (.01, .22, .07), .4), ("M_Kistenholz", (.24, .135, .06), .7)):
        einfach(name, farbe, rau)
    # Waren in den Laeden (Tools/laeden_bauen.py)
    for name, farbe, rau in (("M_Schuhleder", (.085, .030, .012), .28), ("M_Porzellan", (.70, .69, .65), .14), ("M_Teig", (.42, .20, .065), .7), ("M_Violett", (.10, .03, .32), .6), ("M_Rosa", (.60, .13, .27), .55), ("M_Blatt", (.028, .10, .024), .55)):
        einfach(name, farbe, rau)
    einfach("M_Markise", (.22, .018, .022), .8)
    einfach("M_Geruest", (.020, .020, .022), .55, .6)
    einfach("M_Lampe", (1, .8, .55), .3, 0, (13, 10, 6.5), True, blech=True)
    einfach("M_Ruecklicht", (.25, .004, .004), .3, 0, (2.2, .03, .03), True, blech=True)
    for seite in "LR": einfach("M_Blinker" + seite, (.55, .17, .01), .25, 0, (6.5, 2.1, .08), True, blech=True)
    einfach("M_Blaulicht", (.01, .04, .25), .2, 0, (.5, 2.2, 12), True, blech=True)
    einfach("M_Taxischild", (.9, .6, .2), .4, 0, (4.5, 2.7, .8), blech=True)
    schirm = Mat("M_Schirm")
    schirm.an(P.MP_BASE_COLOR, schirm.farbe(.006, .007, .010))
    schirm.an(P.MP_ROUGHNESS, schirm.zahl(.09))
    schirm.an(P.MP_EMISSIVE_COLOR, schirm.hlsl(S.SPERRBILD, F3, Uv=schirm.uv(0)))
    schirm.fertig()

    # Innenraeume der Story-Szenen: Muster gerechnet, Farbe je Material
    for name, code, farbe, rau in (("M_Dielen", S.INNEN_DIELEN, (.075, .036, .016), .36), ("M_Taefelholz", S.INNEN_HOLZ, (.095, .042, .018), .38), ("M_Tapete", S.INNEN_TAPETE, (.025, .055, .035), .85), ("M_Wandblau", S.INNEN_TAPETE, (.018, .032, .055), .8),
                                   ("M_Wandrot", S.INNEN_TAPETE, (.10, .018, .016), .85), ("M_Kachel", S.INNEN_KACHEL, (.42, .40, .34), .2), ("M_Kachelwand", S.INNEN_KACHEL, (.40, .38, .32), .2), ("M_Kachelgruen", S.INNEN_KACHEL, (.02, .085, .055), .18),
                                   ("M_Marmor", S.INNEN_MARMOR, (.055, .052, .05), .14), ("M_Teppich", S.INNEN_STOFF, (.13, .012, .014), .95), ("M_Samt", S.INNEN_STOFF, (.20, .008, .012), .9),
                                   ("M_Wandocker", S.INNEN_TAPETE, (.15, .092, .042), .85), ("M_Edelholz", S.INNEN_HOLZ, (.045, .015, .007), .12), ("M_Planken", S.INNEN_DIELEN, (.085, .066, .048), .26),
                                   ("M_Backstein", BACKSTEIN, (.115, .046, .030), .74), ("M_Schotter", SCHOTTER, (.085, .078, .070), .8), ("M_Erde", ERDE, (.050, .031, .018), .9), ("M_Platten", PLATTEN, (.07, .068, .066), None)):
        m = Mat(name)
        m.an(P.MP_BASE_COLOR, m.hlsl(code, F3, Pos=m.weltposition(), Nrm=m.node("VertexNormalWS"), Farbe=m.farbe(*farbe, param="Color")))
        m.an(P.MP_ROUGHNESS, m.zahl(rau) if rau else m.hlsl(PLATTEN_RAU, F1, Pos=m.weltposition(), Nrm=m.node("VertexNormalWS")))
        m.fertig()
    # Friedhof, Bahnhof, Schiff und Lucians altes Zimmer (requisiten_bauen.py)
    for name, farbe, rau, metall in (("Leinen", (.42, .38, .31), .9, 0), ("Decke_Wolle", (.05, .075, .06), .95, 0), ("Putz", (.20, .175, .14), .9, 0), ("Schirmtuch", (.007, .007, .008), .42, 0), ("Erdschatten", (.016, .010, .006), .95, 0), ("Grube", (.0015, .0012, .001), 1.0, 0),
                                     ("Zuglack", (.012, .052, .040), .16, .1), ("Zierlack", (.52, .42, .22), .3, 0), ("Dachgrau", (.055, .058, .062), .5, .2), ("Zugboden", (.05, .05, .052), .45, 0), ("Kantstein", (.17, .165, .155), .45, 0), ("Rost", (.075, .030, .016), .75, .3),
                                     ("Schiffslack", (.030, .042, .048), .38, .1), ("Weisslack", (.50, .50, .47), .35, 0), ("Tauwerk", (.22, .165, .095), .9, 0), ("Rost_Container", (.16, .040, .020), .55, .1)):
        einfach("M_" + name, farbe, rau, metall)
    # Der Wagen leuchtet innen selbst ein wenig, sonst waeren die Fenster ohne eigene Lampen schwarz
    einfach("M_Zuginnen", (.42, .36, .27), .6, 0, (.48, .35, .20))
    einfach("M_Zugsitz", (.055, .012, .016), .85, 0, (.022, .006, .006))
    einfach("M_Zifferblatt", (.8, .76, .66), .5, 0, (1.5, 1.35, 1.05))
    einfach("M_Anzeige", (.2, .3, .4), .3, 0, (.7, 1.3, 2.0))
    einfach("M_Decke", (.16, .145, .12), .9)
    einfach("M_Kaistein", (.085, .085, .09), .62)
    einfach("M_Kantenstein", (.15, .148, .14), .7)
    einfach("M_Spiegel", (.50, .50, .52), .16, 1.0)
    einfach("M_Haeuserzeile", (.010, .012, .018), .85, 0, (.0045, .006, .012))
    einfach("M_Buchrot", (.10, .014, .014), .6)
    einfach("M_Buchgruen", (.014, .045, .028), .6)
    einfach("M_Buchhell", (.26, .20, .12), .7)
    einfach("M_Lampenschirm", (1, .62, .26), .7, 0, (2.6, 1.35, .48))
    einfach("M_Gluehbirne", (1, .74, .40), .4, 0, (11, 7.2, 3.4))
    einfach("M_Glut", (1, .22, .03), .8, 0, (8, 1.5, .16))
    # Landschaft vor dem Zugfenster (SM_Fahrt). Kein Licht reicht so weit, sie leuchtet darum selbst ganz schwach
    for name, ton in (("Nachtwald", (.0016, .0022, .0028)), ("Nachtferne", (.0055, .0072, .011)), ("Nachtberg", (.011, .014, .022)), ("Nachtfeld", (.0065, .0085, .010)), ("Nachtglanz", (.016, .018, .024)), ("Nachtschein", (.15, .10, .045))):
        einfach("M_" + name, tuple(k * .4 for k in ton), .95, 0, ton)
    himmel = Mat("M_Nachthimmel")
    setze(himmel.m, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    himmel.an(P.MP_EMISSIVE_COLOR, himmel.hlsl(S.NACHTHIMMEL, F3, Uv=himmel.uv(0)))
    himmel.fertig()
    einfach("M_Stadtnacht", (.004, .006, .012), .9, 0, (.010, .018, .042))
    einfach("M_Fensterlicht", (1, .66, .30), .5, 0, (2.4, 1.45, .62), True)
    # Glas: durchsichtig, am Rand dichter und heller, wie echtes. Fluessigkeit und Flaschen haben ihre eigene Farbe.
    for name, (r, g, b), mitte, rand, leucht in (("M_Glas", (.62, .68, .70), .07, .62, .05), ("M_Bernstein", (.46, .15, .018), .60, .92, .34), ("M_Flaschengruen", (.012, .085, .028), .62, .95, .10)):
        kristall = Mat(name)
        setze(kristall.m, "two_sided", name == "M_Glas")  # Schaufenster sieht man auch von innen
        setze(kristall.m, "blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        setze(kristall.m, "translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
        blick = dict(Pos=kristall.weltposition(), Cam=kristall.kamera(), Nrm=kristall.node("VertexNormalWS"))
        kristall.an(P.MP_BASE_COLOR, kristall.farbe(r, g, b))
        kristall.an(P.MP_ROUGHNESS, kristall.zahl(.05))
        kristall.an(P.MP_SPECULAR, kristall.zahl(.7))
        kristall.an(P.MP_OPACITY, kristall.hlsl(S.GLAS_DICHTE, F1, Mitte=kristall.zahl(mitte), Rand=kristall.zahl(rand), **blick))
        kristall.an(P.MP_EMISSIVE_COLOR, kristall.hlsl(S.GLAS_GLANZ, F3, Farbe=kristall.farbe(r, g, b), Leucht=kristall.zahl(leucht), **blick))
        kristall.fertig()

    for name in ("M_Scheibe", "M_ScheibeVorn", "M_ScheibeHinten", "M_ScheibeTuer", "M_ScheibeLinksHinten", "M_ScheibeRechts", "M_ScheibeRechtsHinten", "M_Beule_Scheibe"):
        glas = Mat(name)
        setze(glas.m, "blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        setze(glas.m, "translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
        glas.an(P.MP_BASE_COLOR, glas.farbe(.006, .008, .011))
        glas.an(P.MP_ROUGHNESS, glas.zahl(.05))
        glas.an(P.MP_OPACITY, glas.zahl(.42))
        if "Beule" in name:
            beulen(glas)
        glas.fertig()

    # Strassensachen von 2015
    einfach("M_Blut", (.045, .0018, .0015), .16)
    einfach("M_Alu", (.30, .31, .33), .38, .9)
    einfach("M_Blauschild", (.01, .05, .32), .35)
    einfach("M_Laternenlicht", (1, .85, .62), .3, 0, (13, 10.2, 7), True)
    for name, ton in (("M_Ampelrot", (14, .35, .12)), ("M_Ampelgelb", (13, 6.2, .3)), ("M_Ampelgruen", (.4, 11, 4.2))):
        einfach(name, tuple(.02 + .004 * k for k in ton), .25, 0, ton, True)
    plakat = Mat("M_Plakat")
    blatt, uv0, los = plakat.bild("T_Plakate"), plakat.uv(0), plakat.node("PerInstanceRandom")
    plakat.an(P.MP_BASE_COLOR, plakat.hlsl(S.PLAKAT, F3, Bild=blatt, Uv=uv0, Los=los, Stark=plakat.zahl(.25)))
    plakat.an(P.MP_EMISSIVE_COLOR, plakat.hlsl(S.PLAKAT, F3, Bild=blatt, Uv=uv0, Los=los, Stark=plakat.zahl(1.5)))
    plakat.an(P.MP_ROUGHNESS, plakat.zahl(.12))
    plakat.fertig()
    oel = Mat("M_Gemaelde")
    blatt, uv0, los = oel.bild("T_Gemaelde"), oel.uv(0), oel.node("PerInstanceRandom")
    oel.an(P.MP_BASE_COLOR, oel.hlsl(S.PLAKAT, F3, Bild=blatt, Uv=uv0, Los=los, Stark=oel.zahl(.85)))
    oel.an(P.MP_ROUGHNESS, oel.zahl(.42))
    oel.fertig()
    plan = Mat("M_Stadtplan")
    papier, uv0 = plan.bild("T_Stadtplan"), plan.uv(0)
    plan.an(P.MP_BASE_COLOR, plan.hlsl(S.STADTPLAN, F3, Bild=papier, Uv=uv0, Stark=plan.zahl(.72)))
    plan.an(P.MP_ROUGHNESS, plan.zahl(.62))
    plan.fertig()

    leer = Mat("M_Unsichtbar")
    setze(leer.m, "blend_mode", unreal.BlendMode.BLEND_MASKED)
    leer.an(P.MP_OPACITY_MASK, leer.zahl(0.0))
    leer.fertig()

    dampf = Mat("M_Dampf")
    for schalter, wert in (("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT), ("shading_model", unreal.MaterialShadingModel.MSM_UNLIT), ("two_sided", True)):
        setze(dampf.m, schalter, wert)
    dampf.an(P.MP_EMISSIVE_COLOR, dampf.farbe(.10, .105, .12))
    dampf.an(P.MP_OPACITY, dampf.hlsl(S.DAMPF, F1, Pos=dampf.weltposition(), Uv=dampf.uv(0), Nrm=dampf.node("VertexNormalWS"), Cam=dampf.kamera(), T=dampf.node("Time")))
    dampf.fertig()

    # Figuren: ein Material je Fach, das Bild kommt je Figur dazu
    for fach, rau in (("Haut", .52), ("Stoff", .90), ("Schuhe", .46), ("Augen", .05), ("Zaehne", .34), ("Zunge", .42), ("Haar", .62), ("Haarkarte", .7), ("Haarkarte2", .7)):
        m = Mat("M_Fig_" + fach)
        if fach.startswith(("Haar", "Augen")):
            setze(m.m, "blend_mode", unreal.BlendMode.BLEND_MASKED)
            setze(m.m, "opacity_mask_clip_value", .5 if fach == "Augen" else .3)
            setze(m.m, "two_sided", fach != "Augen")
            if fach != "Augen":  # Halbdeckendes wird gerastert und ueber die Zeit geglaettet: weicher Haaransatz statt harter Kante, Brauen und Wimpern ohne Klotz
                setze(m.m, "dither_opacity_mask", True)
        bild = m.node("TextureSampleParameter2D", parameter_name="Bild")
        muster = unreal.load_asset(f"/Game/Modelle/T_Lucian_{fach}")
        if muster:
            bild.set_editor_property("texture", muster)
        else:
            unreal.log_error(f"Calloway: Bild T_Lucian_{fach} fehlt")
        if fach == "Stoff":
            relief = m.node("TextureSampleParameter2D", parameter_name="Relief", sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            if muster := reliefbild("Lucian"):
                relief.set_editor_property("texture", muster)
        if fach in ("Stoff", "Schuhe"):
            dazu = dict(Pos=m.weltposition(), Cam=m.kamera(), Nrm=m.node("VertexNormalWS"), Uv=m.uv(0), Leib=m.kurz(m.node("ActorPositionWS")), Blut=m.node("ScalarParameter", parameter_name="Blut", default_value=0.0), Trauer=m.node("ScalarParameter", parameter_name="Trauer", default_value=0.0), Relief=relief) if fach == "Stoff" else {}
            m.an(P.MP_BASE_COLOR, m.hlsl(S.TUCH_WOLLE if fach == "Stoff" else S.SCHUH, F3, Bild=bild, Farbe=m.farbe(*((.03, .03, .035) if fach == "Stoff" else (.026, .013, .008)), "Farbe"), Stark=m.node("ScalarParameter", parameter_name="Stark", default_value=0.0 if fach == "Stoff" else .85), **dazu))
        elif fach == "Haut":
            m.an(P.MP_BASE_COLOR, m.hlsl(S.HAUT_FARBE, F3, Bild=bild, Pos=m.weltposition(), Cam=m.kamera(), Uv=m.uv(0)))
        elif fach in ("Zaehne", "Zunge"):
            m.an(P.MP_BASE_COLOR, m.hlsl(S.ZAEHNE_FARBE if fach == "Zaehne" else S.ZUNGE_FARBE, F3, Bild=bild, Nrm=m.node("VertexNormalWS"), Pos=m.weltposition(), Cam=m.kamera()))
        elif fach == "Haar":
            m.an(P.MP_BASE_COLOR, m.hlsl(S.HAAR_FARBE, F3, Bild=bild))
        else:
            m.an(P.MP_BASE_COLOR, bild, "RGB")
        if fach.startswith(("Haar", "Augen")):
            m.an(P.MP_OPACITY_MASK, bild, "A")
        if fach == "Haut":  # Licht dringt ein wenig ein, Poren und wechselnder Glanz statt glatter Puppe
            setze(m.m, "shading_model", getattr(unreal.MaterialShadingModel, "MSM_SUBSURFACE_PROFILE", unreal.MaterialShadingModel.MSM_DEFAULT_LIT))
            m.an(P.MP_OPACITY, m.zahl(.55))  # bei 1 verwischt das eindringende Licht jede Pore, dann sieht Haut wie Wachs aus
            m.an(P.MP_ROUGHNESS, m.hlsl(S.HAUT_RAU, F1, Bild=bild, Uv=m.uv(0)))
        else:
            m.an(P.MP_ROUGHNESS, m.zahl(rau))
        if fach in ("Haut", "Stoff"):
            m.an(P.MP_NORMAL, m.hlsl(S.HAUT_NORMALE if fach == "Haut" else S.TUCH_NORMALE, F3, Pos=m.weltposition(), Cam=m.kamera(), Uv=m.uv(0), **({"Relief": relief} if fach == "Stoff" else {})))
        if fach == "Zaehne":  # ein Hauch Eigenlicht, sonst verschwinden sie nachts im Mundschatten
            m.an(P.MP_EMISSIVE_COLOR, m.hlsl("return Bild*.010;", F3, Bild=bild))
        if fach == "Haar" and hasattr(P, "MP_ANISOTROPY"):  # Haar glaenzt als Band quer zu den Straehnen, nicht als runder Fleck
            m.an(P.MP_ANISOTROPY, m.zahl(.75))
        if fach == "Haar":  # Rueckseiten der Straehnen nicht umgekehrt beleuchten, sonst stehen schwarze Flecken im Haar
            m.an(P.MP_NORMAL, m.hlsl("return float3(0.0,0.0,Seite);", F3, Seite=m.node("TwoSidedSign")))
        voll = m.zahl(.5 if fach == "Augen" else .35 if fach in ("Zaehne", "Zunge") else .16 if fach.startswith("Haar") else .22 if fach == "Stoff" else .3)
        m.an(P.MP_SPECULAR, m.hlsl(S.RANDGLANZ, F1, Voll=voll, Nrm=m.node("VertexNormalWS"), Pos=m.weltposition(), Cam=m.kamera()) if fach == "Haut" or fach.startswith("Haar") else voll)
        m.fertig()


def modelle():
    """Holt die eigenen Modelle aus Rohdaten/Modelle nach /Game/Modelle und belegt ihre Faecher mit Materialien. Nur Geaendertes wird neu geholt."""
    ordner, ziel = os.path.join(ROOT, "Rohdaten", "Modelle"), "/Game/Modelle"
    merkzettel = os.path.join(ROOT, "Saved", "Modelle-geholt.json")
    try:
        with open(merkzettel, encoding="utf-8") as f:
            alt = json.load(f)
    except (OSError, ValueError):
        alt = {}
    summe = {}
    for f in sorted(os.listdir(ordner)):
        if f.endswith((".fbx", ".jpg", ".png")):
            with open(os.path.join(ordner, f), "rb") as d:
                summe[f] = hashlib.md5(d.read()).hexdigest()
    def fertig(f):
        name = os.path.splitext(f)[0]
        # Eine Figur ohne gespeichertes Skelett laesst das Spiel abstuerzen, deshalb zaehlt es mit
        return EAL.does_asset_exist(f"{ziel}/{name}") and (not name.startswith("SK_") or EAL.does_asset_exist(f"{ziel}/{name}_Skeleton"))

    faellig = [f for f, s in summe.items() if (alt.get(f) != s or not fertig(f)) and WAECHTER.frei(f, s)]
    faellig.sort(key=lambda f: f in WAECHTER.verdacht)  # Verdaechtige zuletzt und einzeln
    unreal.log(f"Calloway: {len(faellig)} von {len(summe)} Modelldateien sind neu")
    # Der alte FBX-Weg behaelt Fachnamen und Knochen genau so, wie sie in der Datei stehen
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    MERKER.neu |= set(faellig)
    if faellig:  # neu geholte Modelle haben die Einstellung noch nicht
        MERKER.fertig.discard("nanite")
    MERKER.fertig -= set(faellig)
    MERKER.schreibe()
    aufgaben = []
    for f in faellig:
        t = unreal.AssetImportTask()
        for k, v in dict(filename=os.path.join(ordner, f), destination_path=ziel, automated=True, replace_existing=True, save=True).items():
            t.set_editor_property(k, v)
        if f.endswith(".fbx"):
            o, knochen = unreal.FbxImportUI(), f.startswith("SK_")
            art = unreal.FBXImportType.FBXIT_SKELETAL_MESH if knochen else unreal.FBXImportType.FBXIT_STATIC_MESH
            for k, v in dict(automated_import_should_detect_type=False, mesh_type_to_import=art, original_import_type=art, import_mesh=True, import_as_skeletal=knochen, import_materials=False,
                             import_textures=False, import_animations=False, create_physics_asset=False).items():
                setze(o, k, v)
            daten = o.get_editor_property("skeletal_mesh_import_data" if knochen else "static_mesh_import_data")
            setze(daten, "convert_scene", True)
            setze(daten, "normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
            if not knochen:
                setze(daten, "combine_meshes", True)
                setze(daten, "auto_generate_collision", False)
                setze(daten, "generate_lightmap_u_vs", False)
            t.set_editor_property("options", o)
        aufgaben.append(t)
    ruhig, i = sum(f not in WAECHTER.verdacht for f in faellig), 0
    while i < len(aufgaben):  # in Haeppchen: Nach einem Abbruch fehlt hoechstens eins davon
        bis = min(i + 40, ruhig) if i < ruhig else i + 1
        WAECHTER.nimmt({f: summe[f] for f in faellig[i:bis]})
        for f in faellig[i:bis]:
            name = os.path.splitext(f)[0]
            if name.startswith("SK_") and f.endswith(".fbx"):
                # Neue Knochen passen nicht zum alten Skelett: Netz und Skelett zusammen neu holen
                for alt_teil in (f"{ziel}/{name}", f"{ziel}/{name}_Skeleton"):
                    if EAL.does_asset_exist(alt_teil):
                        EAL.delete_asset(alt_teil)
        versuche(f"Holen von {faellig[i]}", TOOLS.import_asset_tasks, aufgaben[i:bis])
        # Der Import speichert nur das Netz selbst, das neue Skelett daneben ginge sonst verloren
        for f in faellig[i:bis]:
            if f.startswith("SK_"):
                netz = unreal.load_asset(f"{ziel}/{os.path.splitext(f)[0]}")
                skelett = netz.get_editor_property("skeleton") if netz else None
                if skelett:
                    EAL.save_loaded_asset(skelett, only_if_is_dirty=False)
                else:
                    unreal.log_error(f"Calloway: {f} kam ohne Skelett an")
            if fertig(f):
                alt[f] = summe[f]
        sichere(merkzettel, alt)
        WAECHTER.nimmt({})
        i = bis
        stand(30 + 25 * i / len(aufgaben))
    MERKER.einmal("modellmaterialien", modellmaterialien)
    MERKER.einmal("hausmaterialien", hausmaterialien)
    gemerkt, fehlt = {}, []
    for f, s in summe.items():
        name = os.path.splitext(f)[0]
        if fertig(f):
            gemerkt[f] = s
        else:
            fehlt.append(f)
            if f.startswith("SK_") and f.endswith(".fbx") and EAL.does_asset_exist(f"{ziel}/{name}"):
                EAL.delete_asset(f"{ziel}/{name}")  # ohne Skelett stuerzt das Spiel ab, ganz ohne diese Figur nicht
    for f in gemerkt:
        if f.endswith(".fbx") and f not in MERKER.fertig:
            if not WAECHTER.frei("belegen " + f, s := summe[f]):
                continue
            WAECHTER.nimmt({"belegen " + f: s})
            versuche(f"Belegen von {f}", belege, f"{ziel}/{os.path.splitext(f)[0]}", f in MERKER.neu)
            WAECHTER.nimmt({})
            MERKER.neu.discard(f)
            MERKER.fertig.add(f)
            MERKER.schreibe()
    sichere(merkzettel, gemerkt)
    unreal.log(f"Calloway: {len(gemerkt)} von {len(summe)} Modelldateien im Projekt")
    if fehlt:
        MERKER.fertig -= {"modellmaterialien", "hausmaterialien"}  # die brauchten vielleicht genau so ein Bild
        MERKER.schreibe()
        unreal.log_error(f"Calloway: {len(fehlt)} Modelle sind nicht angekommen: {', '.join(fehlt[:8])}")


def reliefbild(figur):
    """Falten und Naehte des Stoffs. Das sind Zahlen, keine Farben: ohne sRGB und in guter Qualitaet, sonst stufen sich die Falten."""
    pfad = f"/Game/Modelle/T_{figur}_Relief"
    b = unreal.load_asset(pfad) if EAL.does_asset_exist(pfad) else None
    if not b:
        unreal.log_error(f"Calloway: Bild T_{figur}_Relief fehlt")
    elif b.get_editor_property("srgb") or b.get_editor_property("compression_settings") != unreal.TextureCompressionSettings.TC_BC7:
        setze(b, "compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        setze(b, "srgb", False)  # zuletzt: Die Kompression kann den Schalter wieder umlegen
        EAL.save_loaded_asset(b)
        if b.get_editor_property("srgb"):
            unreal.log_error(f"Calloway: T_{figur}_Relief wird noch als Farbe gelesen")
    return b


def hautkleid(figur, fach):
    """Materialinstanz einer Figur: M_Fig_<Fach> mit dem Bild der Figur"""
    ziel, name, bild = "/Game/Modelle", f"MI_{figur}_{fach}", f"/Game/Modelle/T_{figur}_{fach}"
    vater = unreal.load_asset(f"{ZIEL}/M_Fig_{fach}")
    if not vater or not EAL.does_asset_exist(bild):
        return None
    m = EAL.load_asset(f"{ziel}/{name}") if EAL.does_asset_exist(f"{ziel}/{name}") else TOOLS.create_asset(name, ziel, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(m, vater)
    MEL.set_material_instance_texture_parameter_value(m, "Bild", unreal.load_asset(bild))
    if fach == "Stoff" and (relief := reliefbild(figur)):
        MEL.set_material_instance_texture_parameter_value(m, "Relief", relief)
    EAL.save_loaded_asset(m)
    return m


def glatt_rasiert():
    """Der junge Lucian aus der Vorgeschichte: dieselbe Haut ohne Bart und Falten"""
    vater, bild = unreal.load_asset(f"{ZIEL}/M_Fig_Haut"), "/Game/Modelle/T_Lucian_HautGlatt"
    if not vater or not EAL.does_asset_exist(bild):
        unreal.log_error("Calloway: glatt rasierte Haut fehlt")
        return
    pfad = "/Game/Modelle/MI_Lucian_HautGlatt"
    m = EAL.load_asset(pfad) if EAL.does_asset_exist(pfad) else TOOLS.create_asset("MI_Lucian_HautGlatt", "/Game/Modelle", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(m, vater)
    MEL.set_material_instance_texture_parameter_value(m, "Bild", unreal.load_asset(bild))
    EAL.save_loaded_asset(m)


def ergraut():
    """Lucian nach zwoelf Jahren: graues Haar, grauer Bart, dunkelgraue Brauen (Tools/grau_malen.py). Je Fach am Kopf eine Instanz:
    Haut und Scheitel MI_Lucian_HautGrau, Haar MI_Lucian_HaarGrau, Straehnen MI_Lucian_StraehnenGrau, Haarkarte MI_Lucian_HaarkarteGrau."""
    for vater, name in (("Haut", "HautGrau"), ("Haar", "HaarGrau"), ("Haar", "StraehnenGrau"), ("Haarkarte", "HaarkarteGrau")):
        eltern, bild, pfad = unreal.load_asset(f"{ZIEL}/M_Fig_{vater}"), f"/Game/Modelle/T_Lucian_{name}", f"/Game/Modelle/MI_Lucian_{name}"
        if not eltern or not EAL.does_asset_exist(bild):
            unreal.log_error(f"Calloway: Bild oder Material fuer {name} fehlt")
            continue
        m = EAL.load_asset(pfad) if EAL.does_asset_exist(pfad) else TOOLS.create_asset(f"MI_Lucian_{name}", "/Game/Modelle", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(m, eltern)
        MEL.set_material_instance_texture_parameter_value(m, "Bild", unreal.load_asset(bild))
        EAL.save_loaded_asset(m)


def belege(pfad, neu):
    """Legt auf jedes Fach das Material mit demselben Namen. Unbekannte Faecher werden gemeldet."""
    netz, name = unreal.load_asset(pfad), pfad.split("/")[-1]
    knochen = isinstance(netz, unreal.SkeletalMesh)
    figur = name[3:] if knochen else name[len("SM_Fahrer_"):] if name.startswith("SM_Fahrer_") else None
    faecher, unbekannt = list(netz.get_editor_property("materials" if knochen else "static_materials")), []
    for i, f in enumerate(faecher):
        fach = str(f.get_editor_property("material_slot_name"))
        kurz = fach[2:] if fach.startswith("F_") else fach
        if fach.startswith("Scheibe"):  # jede Wagenscheibe hat ihr eigenes Fach (ScheibeVorn, ScheibeTuer ...), alle sehen gleich aus
            fach = "Scheibe"
        m = hautkleid(figur, FACH[kurz]) if figur and kurz in FACH else unreal.load_asset(f"{ZIEL}/M_{fach}") if EAL.does_asset_exist(f"{ZIEL}/M_{fach}") else None
        if not m:
            unbekannt.append(fach)
        elif knochen:
            f.set_editor_property("material_interface", m)
        else:
            netz.set_material(i, m)
    if knochen:
        netz.set_editor_property("materials", faecher)
    elif neu or str(netz.get_editor_property("lod_group")) == "None":
        stufen(netz)
    EAL.save_loaded_asset(netz)
    if unbekannt:
        unreal.log_error(f"Calloway: {name}: kein Material fuer {', '.join(unbekannt)}")


def stufen(netz):
    """Einfachere Fassungen fuer die Ferne, damit viele Autos und Strassenmoebel nichts kosten"""
    try:
        # Ohne sichtbaren Editor gibt es kein StaticMeshEditorSubsystem. Eine Stufengruppe geht immer, Unreal rechnet die Fassungen dann selbst aus.
        klein = netz.get_bounding_box().max.subtract(netz.get_bounding_box().min).length() < 160
        netz.set_editor_property("lod_group", "SmallProp" if klein else "LargeProp")
        if netz.get_num_lods() < 2:
            unreal.log_warning(f"Calloway: keine Fernstufen fuer {netz.get_name()}")
    except Exception as fehler:
        unreal.log_warning(f"Calloway: keine Fernstufen fuer {netz.get_name()} ({fehler})")


def nanite_taugt(netz):
    """Nur wo jedes Fach undurchsichtig ist und stehen bleibt. Glas, Laub und verbeulbares Blech zeichnet Unreal weiter wie bisher."""
    for f in netz.get_editor_property("static_materials"):
        m = f.get_editor_property("material_interface")
        grund = m.get_base_material() if m else None
        if not grund or grund.get_editor_property("blend_mode") != unreal.BlendMode.BLEND_OPAQUE or not grund.get_editor_property("used_with_nanite"):
            return False
        if MEL.get_material_property_input_node(grund, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
            return False
    return True


def nanite():
    """Haeuserteile, Fensterrahmen, Daecher und Strassenmoebel stehen tausendfach in der Stadt. Mit Nanite kosten sie samt Schatten viel weniger,
    ohne meldet Unreal "Non-Nanite Marking Job Queue overflow" und das Bild ruckelt. Der Ersatz fuer r.Nanite 0 behaelt alle Dreiecke."""
    wuerfel = "/Game/Modelle/SM_Wuerfel"  # die Haeuser sind aus dem Wuerfel von Unreal gebaut, der selbst laesst sich nicht aendern
    if not EAL.does_asset_exist(wuerfel):
        EAL.duplicate_asset("/Engine/BasicShapes/Cube", wuerfel)
    namen = sorted(f[:-4] for f in os.listdir(os.path.join(ROOT, "Rohdaten", "Modelle")) if f.startswith("SM_") and f.endswith(".fbx") and not f.startswith(("SM_Innen_", "SM_M_", "SM_Raum_")))
    an, gescheitert = 0, []
    for name in ["SM_Wuerfel"] + namen:
        netz = unreal.load_asset(f"/Game/Modelle/{name}") if EAL.does_asset_exist(f"/Game/Modelle/{name}") else None
        if not netz:
            continue
        try:
            taugt, werte = name == "SM_Wuerfel" or nanite_taugt(netz), netz.get_editor_property("nanite_settings")
            if bool(werte.get_editor_property("enabled")) != taugt and WAECHTER.frei("nanite " + name, name):
                WAECHTER.nimmt({"nanite " + name: name})
                werte.set_editor_property("enabled", taugt)
                setze(werte, "fallback_target", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
                setze(werte, "fallback_percent_triangles", 1.0)
                netz.set_editor_property("nanite_settings", werte)
                EAL.save_loaded_asset(netz)
                WAECHTER.nimmt({})
            an += taugt
        except Exception as fehler:
            gescheitert.append(f"{name} ({fehler})")
    unreal.log(f"Calloway: Nanite bei {an} von {len(namen) + 1} Modellen")
    if gescheitert:
        unreal.log_warning(f"Calloway: ohne Nanite geblieben: {'; '.join(gescheitert[:5])}")


def importiere(ordner, ziel, schleifen=(), nur_neue=False, von=0, bis=0):
    """Importiert .wav, .ogg, .jpg und .png. Gibt es .wav und .ogg, gewinnt .wav. nur_neue holt nur Neues und Geaendertes (Merkzettel Saved/<ordner>-geholt.json)."""
    quelle = os.path.join(ROOT, "Rohdaten", ordner)
    wahl = {}
    for f in sorted(os.listdir(quelle)) if os.path.isdir(quelle) else []:
        name, endung = os.path.splitext(f)
        if endung.lower() in (".wav", ".jpg", ".png") or (endung.lower() == ".ogg" and name not in wahl):
            wahl[name] = f
    merkzettel, alt, summe = os.path.join(ROOT, "Saved", f"{ordner}-geholt.json"), {}, {}
    if nur_neue:
        try:
            with open(merkzettel, encoding="utf-8") as z:
                alt = json.load(z)
        except (OSError, ValueError):
            pass  # erster Lauf: alles einmal holen
        for name, f in wahl.items():
            with open(os.path.join(quelle, f), "rb") as z:
                summe[name] = hashlib.md5(z.read()).hexdigest()
    dateien = [f for name, f in sorted(wahl.items()) if not (nur_neue and alt.get(name) == summe[name] and EAL.does_asset_exist(f"{ziel}/{name}")) and WAECHTER.frei(f"{ordner}/{f}", summe.get(name, ""))]
    dateien.sort(key=lambda f: f"{ordner}/{f}" in WAECHTER.verdacht)
    aufgaben = []
    for f in dateien:
        t = unreal.AssetImportTask()
        for k, v in dict(filename=os.path.join(quelle, f), destination_path=ziel, automated=True, replace_existing=True, save=True).items():
            t.set_editor_property(k, v)
        aufgaben.append(t)
    ruhig, i = sum(f"{ordner}/{f}" not in WAECHTER.verdacht for f in dateien), 0
    while i < len(aufgaben):  # in Haeppchen, damit der Launcher sieht, wie weit es ist
        ende = min(i + 100, ruhig) if i < ruhig else i + 1
        WAECHTER.nimmt({f"{ordner}/{f}": summe.get(os.path.splitext(f)[0], "") for f in dateien[i:ende]})
        versuche(f"Holen von {dateien[i]}", TOOLS.import_asset_tasks, aufgaben[i:ende])
        WAECHTER.nimmt({})
        if nur_neue:  # gleich merken, sonst faengt ein abgebrochener Bau wieder von vorn an
            for f in dateien[i:ende]:
                n = os.path.splitext(f)[0]
                if EAL.does_asset_exist(f"{ziel}/{n}"):
                    alt[n] = summe[n]
            sichere(merkzettel, alt)
        i = ende
        if bis:
            stand(von + (bis - von) * i / len(aufgaben))
    for name in schleifen:
        klang = unreal.load_asset(f"{ziel}/{name}")
        if klang:
            klang.set_editor_property("looping", True)
            EAL.save_loaded_asset(klang)
    fehlt = [n for n in wahl if not EAL.does_asset_exist(f"{ziel}/{n}")]
    if nur_neue:
        sichere(merkzettel, {n: v for n, v in summe.items() if n not in fehlt})
    unreal.log(f"Calloway: {len(aufgaben)} Dateien nach {ziel} importiert, {len(wahl) - len(fehlt)} von {len(wahl)} im Projekt")
    if fehlt:
        unreal.log_warning(f"Calloway: {len(fehlt)} Dateien aus Rohdaten/{ordner} sind nicht angekommen, z. B. {fehlt[0]}")


melde("laeuft")
versuche("Texturen", importiere, "Texturen", ZIEL, nur_neue=True, von=0, bis=10)  # zuerst, die Materialien brauchen die Bilder
versuche("materialien", MERKER.einmal, "materialien", materialien)
stand(30)
versuche("modelle", modelle)
versuche("nanite", MERKER.einmal, "nanite", nanite)
for bild in sorted(os.listdir(os.path.join(ROOT, "Rohdaten", "Modelle"))):  # auch wenn nur das Bild neu kam und nicht die Figur
    if bild.endswith("_Relief.jpg"):
        versuche(bild, reliefbild, bild[2:-len("_Relief.jpg")])
stand(70)
versuche("glatt", MERKER.einmal, "glatt", glatt_rasiert)
versuche("grau", MERKER.einmal, "grau", ergraut)
versuche("Bilder", importiere, "Bilder", "/Game/Bilder", nur_neue=True, von=70, bis=73)
for karte in ("Karte_Stadt", "Karte_Plan", "Karte_Rahmen_Navi", "Karte_Rahmen_Plan"):
    bild = unreal.load_asset(f"/Game/Bilder/{karte}")
    if bild:  # sofort scharf, nicht erst nach und nach geladen
        setze(bild, "never_stream", True)
        EAL.save_loaded_asset(bild)
versuche("Sounds", importiere, "Sounds", "/Game/Sounds", ("Regen", "Musik", "Klingeln", "Freizeichen", "Motor", "Rollen", "Felge", "Hupe_Ton", "Sirene", "Radio_Samt", "Radio_Asphalt", "Radio_Neon", "Radio_Tango", "Amb_Stadt", "Amb_Hafen", "Amb_Bahnhof", "Amb_Menge", "Amb_Club", "Amb_Traufe", "Amb_Industrie"), nur_neue=True, von=73, bis=77)
versuche("Stimmen", importiere, "Stimmen", "/Game/Stimmen", nur_neue=True, von=77, bis=99)
melde("fertig")
unreal.log("Calloway: EINRICHTEN FERTIG")
