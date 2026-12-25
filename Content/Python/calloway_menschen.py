"""Legt die Hauptfiguren als MetaHumans an (Unreal 5.8+, Plugin "MetaHuman Character", Epic-Anmeldung).

Start: Menschen.bat. Beliebig oft wiederholbar, fertige Figuren werden uebersprungen.
Je Figur: ein Gesicht von Epic als Grundlage kopieren, Koerpergroesse, Frisur, Bart, Haarfarbe und Kleidung setzen,
Gelenke und Hauttexturen von Epic holen, bauen. Ergebnis: /Game/Personen/<Name>/BP_<Name>, genau dort sucht das Spiel.
Fehlt eine Figur, nimmt das Spiel die Standardfigur.

Gesicht aendern: /Game/Personen/_Vorlagen/MH_<Name> doppelt anklicken, bearbeiten, speichern, den Ordner
/Game/Personen/<Name> loeschen und das Skript nochmal starten. Ganz neu anfangen: auch die Vorlage loeschen.
Kleidung: Alles, was unter /Game als Kleidungsstueck (WI_...) liegt, wird nach Stichwort gesucht. Fehlt etwas, bleibt
Epics Standardkleidung in dunkler Farbe. Das Protokoll steht in Saved/Logs/Menschen.txt und waechst Figur fuer Figur.
"""
import os
import time
import traceback
import unreal

VORLAGEN = "/Game/Personen/_Vorlagen"
EPIC = "/MetaHumanCharacter/Optional"
# Haarfarbe: Melanin (0 hell, 1 schwarz), Weiss (0 bis 1)
SCHWARZ, BRAUN, DUNKEL = (0.85, 0.0), (0.45, 0.0), (0.65, 0.0)
MELIERT, GRAU, WEISS = (0.55, 0.45), (0.45, 0.70), (0.30, 0.95)
# Name im Spiel: Gesicht von Epic, Groesse in cm, Frisur, Bart, Schnurrbart, Haarfarbe, Kleiderfarbe (oben, unten)
KOHLE, NACHT, TINTE, WEIN, OLIV = (.018, .018, .022), (.010, .012, .022), (.014, .020, .034), (.060, .010, .014), (.030, .032, .020)
FIGUREN = [
    ("Lucian Calloway", "Bruce", 185, "Hair_S_SlickBack", "Beard_S_Full", "Mustache_S_Full", MELIERT, KOHLE, KOHLE),
    ("Mara Voss", "Vivian", 172, "Hair_S_Updo", None, None, BRAUN, NACHT, NACHT),
    ("Isaak Brandt", "Victor", 194, "Hair_S_BuzzCut", "Beard_S_Stubble", None, DUNKEL, KOHLE, KOHLE),
    ("Helene Falk", "Celeste", 174, "Hair_S_LowPonytail", None, None, BRAUN, TINTE, NACHT),
    ("Vivienne Morel", "Jelena", 171, "Hair_M_BobSlick", None, None, SCHWARZ, WEIN, NACHT),
    ("Noor Adler", "Sunita", 173, "Hair_S_PulledBack", None, None, SCHWARZ, OLIV, KOHLE),
    ("Emil Kranich", "Walter", 172, "Hair_S_HairLoss", None, "Mustache_S_Full", WEISS, OLIV, KOHLE),
    ("Cordula Weiss", "Grace", 165, "Hair_S_Updo", None, None, GRAU, TINTE, TINTE),
    ("Balthasar Quast", "Jorge", 176, "Hair_S_HairLoss", None, "Mustache_S_PencilThin", GRAU, WEIN, KOHLE),
    ("Adalbert von Rhoden", "Lorenzo", 182, "Hair_S_SlickBack", None, "Mustache_L_Handlebar", WEISS, NACHT, NACHT),
    ("Egon Trautmann", "Dominic", 179, "Hair_S_Clean", None, "Mustache_S_Full", MELIERT, OLIV, OLIV),
    ("Hanno Kessel", "Orlando", 184, "Hair_S_SweptUp", "Beard_S_Stubble", None, MELIERT, TINTE, KOHLE),
]
# Stichworte fuer eigene oder geladene Kleidung, der erste Treffer je Zeile gewinnt
KLEIDER = [("suit", "anzug"), ("oxford", "loafer")]
zeilen = []


def schreibe():
    ordner = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Logs")
    os.makedirs(ordner, exist_ok=True)
    with open(os.path.join(ordner, "Menschen.txt"), "w", encoding="utf-8") as datei:
        datei.write("\n".join(zeilen) + "\n")


def melde(text):
    zeilen.append(text)
    unreal.log("[Calloway] " + text)
    schreibe()    # sofort, damit bei einem Absturz sichtbar bleibt, wie weit es ging


def versuch(was, tun):
    try:
        return tun()
    except Exception as fehler:  # bewusst breit: ein fehlender Baustein soll den Rest nicht stoppen
        melde("   - %s ging nicht: %s" % (was, fehler))
        return None


def lade(ordner, name):
    return unreal.load_asset("%s/%s/WI_%s.WI_%s" % (EPIC, ordner, name, name))


def waehle(figur, platz, stuecke):
    """Setzt einen Platz (Hair, Beard, Outfits ...) neu. Leere Liste heisst: nichts anziehen."""
    lager = figur.internal_collection
    schluessel = []
    for stueck in stuecke:
        if not stueck:
            raise RuntimeError("Teil fuer %s fehlt in dieser Unreal-Fassung" % platz)
        # Liegt das Teil schon im Lager der Figur (von Epics Vorlage oder einem frueheren Lauf), genau dieses nehmen.
        da = [k for k in unreal.MetaHumanCollectionBlueprintLibrary.get_item_keys_for_wardrobe_item(lager, stueck)]
        neu = da[0] if da else lager.try_add_item_from_wardrobe_item(platz, stueck)
        if not neu:
            raise RuntimeError("%s passt nicht auf den Platz %s" % (stueck.get_name(), platz))
        schluessel.append(neu)
    lager.default_instance.set_single_slot_selection(platz, schluessel[0] if schluessel else unreal.MetaHumanPaletteItemKey())
    for s in schluessel[1:]:
        if not lager.default_instance.try_add_slot_selection(unreal.MetaHumanPipelineSlotSelection(slot_name=platz, selected_item=s)):
            melde("   - %s: ein Teil wurde nicht angenommen" % platz)
    return schluessel


def werte(figur, schluessel):
    return figur.internal_collection.default_instance.get_instance_parameters(item_path=unreal.MetaHumanPaletteItemPath(item_key=schluessel))


def faerbe_haar(figur, schluessel, farbe):
    for p in werte(figur, schluessel):
        name = str(p.name).lower()
        if name == "melanin":
            p.set_float(value=farbe[0])
        elif name in ("whiteness", "whiteamount"):
            p.set_float(value=farbe[1])


def faerbe_stoff(figur, schluessel, oben, unten):
    treffer = 0
    for p in werte(figur, schluessel):
        name = str(p.name).lower()
        if name.startswith("primarycolor"):
            f = unten if "short" in name or "pant" in name else oben
            p.set_color(value=unreal.LinearColor(f[0], f[1], f[2], 1.0))
            treffer += 1
    return treffer


def garderobe():
    """Kleidungsstuecke unter /Game, nach Stichwort."""
    filter_ = unreal.ARFilter(class_paths=[unreal.MetaHumanWardrobeItem.static_class().get_class_path_name()], package_paths=["/Game"], recursive_paths=True)
    alle = unreal.AssetRegistryHelpers.get_asset_registry().get_assets(filter_) or []
    funde = []
    for worte in KLEIDER:
        passend = [a for a in alle if any(w in str(a.asset_name).lower() for w in worte)]
        if passend:
            funde.append(passend[0].get_asset())
    return funde, [str(a.asset_name) for a in alle]


def groesse_setzen(sub, figur, cm):
    grenzen = list(sub.get_body_constraints(figur))
    for g in grenzen:
        if str(g.name).lower().replace(" ", "_") == "height":
            g.is_active = True
            g.target_measurement = float(cm)
            sub.set_body_constraints(figur, grenzen)
            sub.commit_body_state(figur)
            return
    raise RuntimeError("Koerperwert 'height' fehlt, vorhanden: " + ", ".join(str(g.name) for g in grenzen))


def baue(sub, daten):
    name, gesicht, cm, haar, bart, schnurrbart, haarfarbe, oben, unten = daten
    kurz = name.replace(" ", "_")
    soll = "/Game/Personen/%s/BP_%s" % (kurz, kurz)
    pfad = "%s/MH_%s" % (VORLAGEN, kurz)
    lib = unreal.EditorAssetLibrary
    if lib.does_asset_exist(soll):
        melde("%s: schon fertig" % name)
        return True
    beginn = time.time()
    if lib.does_asset_exist(pfad):
        figur = lib.load_asset(pfad)
    else:
        figur = lib.duplicate_asset("%s/Presets/%s" % (EPIC, gesicht), pfad)
    if not figur:
        melde("%s: konnte nicht angelegt werden (Gesicht %s)" % (name, gesicht))
        return False
    if not sub.try_add_object_to_edit(figur):
        melde("%s: laesst sich nicht bearbeiten (im Editor noch offen?)" % name)
        return False
    try:
        if not sub.can_build_meta_human(figur, False):    # sonst liegt alles von Epic schon da
            versuch("Groesse", lambda: groesse_setzen(sub, figur, cm))
            k_haar = versuch("Frisur", lambda: waehle(figur, "Hair", [lade("Grooms/Bindings/Hair", haar)])) or []
            k_bart = versuch("Bart", lambda: waehle(figur, "Beard", [lade("Grooms/Bindings/Beards", bart)] if bart else [])) or []
            k_schn = versuch("Schnurrbart", lambda: waehle(figur, "Mustache", [lade("Grooms/Bindings/Mustaches", schnurrbart)] if schnurrbart else [])) or []
            eigene = (versuch("Kleidung suchen", garderobe) or ([], []))[0]
            anzug = [k for k in eigene if any(w in k.get_name().lower() for w in KLEIDER[0])]
            k_stoff = versuch("Kleidung", lambda: waehle(figur, "Outfits", eigene if anzug else [lade("Clothing", "DefaultGarment")] + eigene)) or []
            versuch("Vorschau", lambda: sub.assemble_for_preview(character=figur))
            for k in k_haar + k_bart + k_schn:
                versuch("Haarfarbe", lambda: faerbe_haar(figur, k, haarfarbe))
            for k in k_stoff:
                versuch("Stofffarbe", lambda: faerbe_stoff(figur, k, oben, unten))
            rig = unreal.MetaHumanCharacterAutoRiggingRequestParams(blocking=True, report_progress=False, rig_type=unreal.MetaHumanRigType.JOINTS_ONLY)
            versuch("Gelenke von Epic (Anmeldung noetig)", lambda: sub.request_auto_rigging(figur, rig))
            haut = unreal.MetaHumanCharacterTextureRequestParams(blocking=True, report_progress=False)
            versuch("Hauttexturen von Epic", lambda: sub.request_texture_sources(figur, haut))
            versuch("Vorlage speichern", lambda: lib.save_loaded_asset(figur, only_if_is_dirty=False))
        if not sub.can_build_meta_human(figur, True):
            melde("%s: NICHT fertig. Epic hat Gelenke oder Hauttexturen nicht geliefert, meist fehlt die Anmeldung." % name)
            return None
        bau = unreal.MetaHumanCharacterEditorBuildParameters()
        bau.pipeline_type = unreal.MetaHumanDefaultPipelineType.OPTIMIZED
        bau.pipeline_quality = unreal.MetaHumanQualityLevel.HIGH
        bau.absolute_build_path = "/Game/Personen"    # Unreal haengt den Namen selbst an
        bau.name_override = kurz
        bau.common_folder_path = "/Game/MetaHumans/Common"
        bau.enable_wardrobe_item_validation = False
        versuch("Bauen", lambda: sub.build_meta_human(character=figur, params=bau))
    finally:
        if sub.is_object_added_for_editing(figur):
            sub.remove_object_to_edit(figur)
    for ordner in ("/Game/Personen", "/Game/MetaHumans"):
        versuch("Speichern", lambda: lib.save_directory(ordner, only_if_is_dirty=True, recursive=True))
    ok = lib.does_asset_exist(soll)
    melde("%s: %s (Gesicht %s, %d Sekunden)" % (name, "FERTIG" if ok else "NICHT fertig, der Blueprint fehlt unter " + soll, gesicht, time.time() - beginn))
    return ok


class Ablauf:
    """Eine Figur je Bild, damit Unreal dazwischen zeichnen kann. Wartet, bis Unreal alle Dateien kennt."""

    def __init__(self):
        self.offen, self.fertig, self.start = list(FIGUREN), 0, time.time()
        self.sub = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
        self.griff = unreal.register_slate_post_tick_callback(self.bild)
        self.arbeitet = False

    def ende(self, text):
        unreal.unregister_slate_post_tick_callback(self.griff)
        melde(text)
        melde("ENDE")

    def bild(self, _):
        if self.arbeitet or time.time() - self.start < 8 or unreal.AssetRegistryHelpers.get_asset_registry().is_loading_assets():
            return
        self.arbeitet = True    # waehrend Epic antwortet, zeichnet Unreal weiter: nie zweimal gleichzeitig
        try:
            if not self.offen:
                self.ende("%d von %d Figuren fertig." % (self.fertig, len(FIGUREN)))
                return
            if len(self.offen) == len(FIGUREN):
                melde("Eigene Kleidung gefunden: " + (", ".join((versuch("Kleidung suchen", garderobe) or ([], []))[1]) or "keine, es bleibt Epics Standardkleidung"))
            ergebnis = baue(self.sub, self.offen.pop(0))
            self.fertig += bool(ergebnis)
            if ergebnis is None:    # ohne Anmeldung scheitern alle anderen genauso
                self.ende("Angehalten. Bei Epic anmelden und Menschen.bat nochmal starten, Fertiges bleibt erhalten. %d fertig." % self.fertig)
        except Exception:
            melde("Unerwarteter Fehler:\n" + traceback.format_exc())
        finally:
            self.arbeitet = False


if getattr(unreal, "MetaHumanCharacterEditorSubsystem", None):
    melde("Start: %d Figuren" % len(FIGUREN))
    calloway_ablauf = Ablauf()
else:
    melde("Das Plugin 'MetaHuman Character' fehlt. Unreal 5.8 oder neuer nehmen und bei der Engine 'MetaHuman Creator Core Data' mitinstallieren.")
