"""Legt die Hauptfiguren als MetaHumans an (Unreal 5.8+, Plugin "MetaHuman Character", Epic-Anmeldung im Editor).

Start: Menschen.bat oder im Editor: Tools > Execute Python Script. Beliebig oft wiederholbar.
Ablauf je Figur: anlegen (falls neu), Koerper einstellen, Rig und Texturen von Epic holen, bauen, nach
/Game/Personen/<Name>/BP_<Name> legen. Genau dort sucht das Spiel. Fehlt eine Figur, nimmt das Spiel die Standardfigur.
Das Gesicht waehlst du einmal selbst: Figur unter /Game/Personen/_Vorlagen doppelt anklicken, links ein Gesicht
aussuchen, speichern, dieses Skript nochmal starten. Ergebnis steht in Saved/Logs/Menschen.txt.

Hinweis: Die Befehle stammen aus Epics Anleitung "MetaHuman Creator Python Scripting". In dieser Fassung noch nicht
in Unreal gelaufen, deshalb faengt jeder Schritt Fehler ab und schreibt sie ins Protokoll.
"""
import os
import unreal

VORLAGEN = "/Game/Personen/_Vorlagen"
# Name im Spiel, Groesse, Muskeln, Fett (jeweils 0 bis 1)
FIGUREN = [
    ("Lucian Calloway", 0.62, 0.50, 0.55), ("Mara Voss", 0.45, 0.40, 0.35), ("Isaak Brandt", 0.85, 0.90, 0.55),
    ("Helene Falk", 0.50, 0.35, 0.30), ("Vivienne Morel", 0.48, 0.35, 0.35), ("Noor Adler", 0.52, 0.60, 0.25),
    ("Emil Kranich", 0.40, 0.25, 0.45), ("Cordula Weiss", 0.42, 0.30, 0.55), ("Balthasar Quast", 0.55, 0.35, 0.80),
    ("Adalbert von Rhoden", 0.60, 0.30, 0.50), ("Egon Trautmann", 0.58, 0.55, 0.65), ("Hanno Kessel", 0.66, 0.70, 0.50),
]
zeilen = []


def melde(text):
    zeilen.append(text)
    unreal.log("[Calloway] " + text)


def versuch(was, tun):
    try:
        return tun()
    except Exception as fehler:  # bewusst breit: ein fehlender Baustein soll den Rest nicht stoppen
        melde("   - %s ging nicht: %s" % (was, fehler))
        return None


def koerper(sub, figur, groesse, muskeln, fett):
    werte = {"height": groesse, "muscularity": muskeln, "fat": fett}
    grenzen = sub.get_body_constraints(figur)
    treffer = 0
    for i, g in enumerate(grenzen):
        name = str(g.get_editor_property("name")).lower()
        if name in werte:
            lo, hi = g.get_editor_property("min_measurement"), g.get_editor_property("max_measurement")
            g.set_editor_property("is_active", True)
            g.set_editor_property("target_measurement", lo + (hi - lo) * werte[name])
            grenzen[i] = g
            treffer += 1
    if treffer:
        sub.set_body_constraints(figur, grenzen)
        sub.commit_body_state(figur)
    return treffer


def baue(sub, name, groesse, muskeln, fett):
    kurz = name.replace(" ", "_")
    ziel = "/Game/Personen/" + kurz
    pfad = "%s/MH_%s" % (VORLAGEN, kurz)
    lib = unreal.EditorAssetLibrary
    if lib.does_asset_exist(pfad):
        figur = lib.load_asset(pfad)
    else:
        fabrik = getattr(unreal, "MetaHumanCharacterFactoryNew", None)
        figur = unreal.AssetToolsHelpers.get_asset_tools().create_asset("MH_" + kurz, VORLAGEN, unreal.MetaHumanCharacter, fabrik() if fabrik else None)
    if not figur:
        melde("%s: konnte nicht angelegt werden" % name)
        return False
    if not sub.try_add_object_to_edit(figur):
        melde("%s: laesst sich nicht bearbeiten (im Editor noch offen?)" % name)
        return False
    try:
        n = versuch("Koerper", lambda: koerper(sub, figur, groesse, muskeln, fett))
        rig = unreal.MetaHumanCharacterAutoRiggingRequestParams()
        rig.set_editor_property("blocking", True)
        rig.set_editor_property("report_progress", False)
        versuch("Rig-Art", lambda: rig.set_editor_property("rig_type", unreal.MetaHumanRigType.JOINTS_AND_BLENDSHAPES))
        versuch("Rig von Epic (Anmeldung noetig)", lambda: sub.request_auto_rigging(figur, rig))
        versuch("Texturen von Epic", lambda: sub.request_texture_sources(figur, unreal.MetaHumanCharacterTextureRequestParams()))
        bau = unreal.MetaHumanCharacterEditorBuildParameters()
        versuch("Bauart", lambda: bau.set_editor_property("pipeline_type", unreal.MetaHumanDefaultPipelineType.OPTIMIZED))
        versuch("Qualitaet", lambda: bau.set_editor_property("pipeline_quality", unreal.MetaHumanQualityLevel.HIGH))
        versuch("Zielordner", lambda: bau.set_editor_property("absolute_build_path", ziel))
        versuch("Gemeinsamer Ordner", lambda: bau.set_editor_property("common_folder_path", "/Game/MetaHumans/Common"))
        gebaut = versuch("Bauen", lambda: (sub.build_meta_human(figur, bau), True)[1])
    finally:
        versuch("Freigeben", lambda: sub.remove_object_to_edit(figur))
    versuch("Speichern", lambda: lib.save_directory("/Game/Personen", only_if_is_dirty=True, recursive=True))
    # Das Spiel sucht /Game/Personen/<Name>/BP_<Name>. Liegt der Blueprint anders, wird er umbenannt.
    soll = "%s/BP_%s" % (ziel, kurz)
    if not lib.does_asset_exist(soll):
        for fund in lib.list_assets(ziel, recursive=True, include_folder=False) or []:
            daten = lib.find_asset_data(fund)
            if str(daten.asset_class_path.asset_name) == "Blueprint":
                versuch("Umbenennen", lambda: lib.rename_asset(fund.split(".")[0], soll))
                break
    ok = lib.does_asset_exist(soll)
    melde("%s: %s (Koerperwerte gesetzt: %s)" % (name, "FERTIG, liegt in " + soll if ok and gebaut else "NICHT fertig", n))
    return ok


def main():
    klasse = getattr(unreal, "MetaHumanCharacterEditorSubsystem", None)
    if not klasse:
        melde("Das Plugin 'MetaHuman Character' fehlt. Unreal 5.8 oder neuer nehmen und im Launcher bei der Engine 'MetaHuman Creator Core Data' mitinstallieren.")
        return
    sub = unreal.get_editor_subsystem(klasse)
    fertig = sum(1 for f in FIGUREN if baue(sub, *f))    # der Reihe nach, nie gleichzeitig
    melde("%d von %d Figuren fertig." % (fertig, len(FIGUREN)))


try:
    main()
finally:
    ordner = os.path.join(unreal.Paths.project_saved_dir(), "Logs")
    os.makedirs(ordner, exist_ok=True)
    with open(os.path.join(ordner, "Menschen.txt"), "w", encoding="utf-8") as datei:
        datei.write("\n".join(zeilen) + "\n")
