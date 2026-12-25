// Befehl launcherstand schreibt die stand.json für eine neue Launcher-Version.
// Spiel und Neuigkeiten aus der bisherigen stand.json bleiben unverändert drin.
//
//	launcherstand -version 0.1.0 -exe The-Calloway-Launcher.exe -alt alt.json -aus stand.json
package main

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"flag"
	"log"
	"os"
	"path/filepath"

	"calloway-launcher/spiel"
)

func main() {
	version := flag.String("version", "", "Launcher-Version")
	exe := flag.String("exe", "", "fertiges Programm")
	alt := flag.String("alt", "", "bisherige stand.json, darf fehlen")
	aus := flag.String("aus", "stand.json", "Ausgabe")
	flag.Parse()
	st := spiel.Stand{Format: spiel.Format}
	if b, err := os.ReadFile(*alt); err == nil {
		if err := json.Unmarshal(b, &st); err != nil {
			log.Fatal("Die bisherige stand.json ist kaputt: ", err) // lieber abbrechen als das Spiel austragen
		}
		if st.Launcher != nil && !spiel.Neuer(*version, st.Launcher.Version) {
			log.Fatalf("Version %s ist nicht neuer als %s.", *version, st.Launcher.Version)
		}
	}
	b, err := os.ReadFile(*exe)
	if err != nil || *version == "" {
		log.Fatal("Es fehlt -version oder -exe: ", err)
	}
	h := sha256.Sum256(b)
	st.Launcher = &spiel.LauncherStand{Version: *version, Datei: spiel.Verweis{
		Tag: "launcher-v" + *version, Name: filepath.Base(*exe), Groesse: int64(len(b)), SHA256: hex.EncodeToString(h[:])}}
	b, err = json.MarshalIndent(st, "", "  ")
	if err == nil {
		err = os.WriteFile(*aus, b, 0o644)
	}
	if err != nil {
		log.Fatal(err)
	}
}
