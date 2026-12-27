"""Bindet jede .cpp-Datei die Kopfdateien der Unreal-Klassen ein, die sie benutzt?

Die Attrappe in Tests/ue_attrappe kennt alle Klassen auf einmal, ein fehlendes #include faellt dort nicht auf. Der echte Build bricht mit C2027 ab.
Aufruf: python3 Tests/kopfdateien_pruefen.py [ergaenzen]
"""
import glob
import os
import re
import sys

Q = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "TheCalloway")
MUSTER = re.compile(r'#include "([^"]+)"')
# Klassen, deren Kopfdatei anders heisst, und Aufrufe, die eine Klasse zurueckgeben, ohne sie zu nennen
ANDERS = {
    "TActorIterator": "EngineUtils.h", "FHitResult": "Engine/HitResult.h", "FOverlapResult": "Engine/OverlapResult.h", "FCollisionQueryParams": "CollisionQueryParams.h", "FCollisionShape": "CollisionShape.h",
    "FPostProcessSettings": "Engine/Scene.h", "FFileHelper": "Misc/FileHelper.h", "FPaths": "Misc/Paths.h", "FPackageName": "Misc/PackageName.h", "FParse": "Misc/Parse.h", "FCommandLine": "Misc/CommandLine.h",
    "IFileManager": "HAL/FileManager.h", "IConsoleManager": "HAL/IConsoleManager.h", "FPlatformProcess": "HAL/PlatformProcess.h", "FSlateApplication": "Framework/Application/SlateApplication.h",
    "GEngine": "Engine/Engine.h", "UGameInstance": "Engine/GameInstance.h", "FScreenshotRequest": "UnrealClient.h", "FProcMeshTangent": "ProceduralMeshComponent.h", "FTimerHandle": "TimerManager.h", "GetTimerManager": "TimerManager.h",
    "GetStaticMeshComponent": "Components/StaticMeshComponent.h", "GetCapsuleComponent": "Components/CapsuleComponent.h", "GetCharacterMovement": "GameFramework/CharacterMovementComponent.h",
    "GetWorld": "Engine/World.h", "GetPlayerCameraManager": "Camera/PlayerCameraManager.h", "GetPlayerController": "GameFramework/PlayerController.h", "GetMesh": "Components/SkeletalMeshComponent.h",
    "GetCameraComponent": "Camera/CameraComponent.h", "SpawnSound2D": "Components/AudioComponent.h", "SpawnSoundAtLocation": "Components/AudioComponent.h", "SpawnSoundAttached": "Components/AudioComponent.h",
}


def lies(p):
    return open(p, encoding="utf-8-sig", newline="").read()


def nackt(t):
    return re.sub(r'"(?:[^"\\\n]|\\.)*"|//[^\n]*|/\*.*?\*/', '""', t, flags=re.S)


dateien = {os.path.relpath(p, Q): lies(p) for m in ("*.h", "*.cpp", "Core/*.h") for p in glob.glob(os.path.join(Q, m))}
klassen = dict(ANDERS)
for t in dateien.values():
    for h in MUSTER.findall(t):
        n = os.path.splitext(os.path.basename(h))[0]
        if h not in dateien and "/" in h and not h.startswith("Core/"):
            for v in "AUFS":
                klassen.setdefault(v + n, h)
# Felder aus den eigenen Kopfdateien: Wer Backdrop->... schreibt, nennt die Klasse nicht
felder = {}
for name, t in dateien.items():
    if name.endswith(".h"):
        for typ, wer in re.findall(r"(?:TObjectPtr|TWeakObjectPtr)<(\w+)>\s*>?\s*([\w, =]+?);", nackt(t)):
            for f in re.findall(r"\w+", re.sub(r"=\s*\w+", "", wer)):
                if typ in klassen and len(f) > 2:
                    felder.setdefault(f, set()).add((typ, name))


def alles(name, da):
    for h in MUSTER.findall(dateien.get(name, "")):
        if h not in da:
            da.add(h)
            alles(h, da)
    return da


fehlt = 0
for name in sorted(dateien):
    if not name.endswith(".cpp"):
        continue
    t, da = nackt(dateien[name]), alles(name, set())
    worte, braucht = set(re.findall(r"\w+", t)), {}
    for w in worte & set(klassen):
        braucht.setdefault(klassen[w], w)
    for f in worte & set(felder):
        for typ, kopf in felder[f]:
            if kopf in da and re.search(r"\b%s\b(?:\[[^\]]*\])?(?:->|\[)" % f, t):
                braucht.setdefault(klassen[typ], f)
    neu = sorted(h for h in braucht if h not in da)
    if neu and "ergaenzen" in sys.argv:
        p = os.path.join(Q, name)
        roh = open(p, "rb").read()
        text = roh.decode("utf-8-sig")
        ende = "\r\n" if "\r\n" in text else "\n"
        letzte = [m for m in re.finditer(r'^#include "[^"]+"\r?\n', text, re.M)][-1]
        text = text[:letzte.end()] + "".join('#include "%s"%s' % (h, ende) for h in neu) + text[letzte.end():]
        open(p, "wb").write((b"\xef\xbb\xbf" if roh.startswith(b"\xef\xbb\xbf") else b"") + text.encode())
        print("ergaenzt:", name, ", ".join(neu))
    else:
        for h in neu:
            fehlt += 1
            print(f"FEHLER: {name} benutzt {braucht[h]}, bindet aber {h} nicht ein")
# Kopfdateien: Wer hier eine Klasse nur vorwaerts nennt, darf nicht in sie hineingreifen
for name in sorted(dateien):
    if not name.endswith(".h") or name.startswith("Core"):
        continue
    t, da = nackt(dateien[name]), alles(name, set()) | {"Camera/PlayerCameraManager.h"}
    for f in set(felder):
        for typ, kopf in felder[f]:
            if (kopf == name or kopf in da) and klassen[typ] not in da and re.search(r"\b%s\b(?:\[[^\]]*\])?->" % f, t):
                fehlt += 1
                print(f"FEHLER: {name} greift in {f} ({typ}), bindet aber {klassen[typ]} nicht ein. Rumpf in die .cpp verlegen")
# Umlaute ohne Kennzeichnung liest der Windows-Compiler je nach Rechner falsch
for p in sorted(glob.glob(os.path.join(Q, "**", "*"), recursive=True)):
    if p.endswith((".cpp", ".h", ".inl")):
        roh = open(p, "rb").read()
        if not roh.startswith(b"\xef\xbb\xbf") and any(b > 127 for b in roh):
            fehlt += 1
            print(f"FEHLER: {os.path.relpath(p, Q)} hat Umlaute, aber keine UTF-8-Kennzeichnung (BOM)")
print("kopfdateien:", "OK" if not fehlt else f"{fehlt} fehlen")
sys.exit(fehlt > 0)
