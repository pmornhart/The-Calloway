// Befehl launcherstand schreibt die stand.json für eine neue Launcher-Version.
// Das Spiel aus der bisherigen stand.json bleibt unverändert drin. Die Neuigkeiten kommen aus Doku/neuigkeiten.json.
//
//	launcherstand -version 0.1.0 -exe The-Calloway-Launcher.exe -alt alt.json -aus stand.json -neues ../Doku/neuigkeiten.json -text text.md
package main

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"flag"
	"log"
	"os"
	"path/filepath"
	"strings"

	"calloway-launcher/spiel"
)

func main() {
	version := flag.String("version", "", "Launcher-Version")
	exe := flag.String("exe", "", "fertiges Programm")
	alt := flag.String("alt", "", "bisherige stand.json, darf fehlen")
	aus := flag.String("aus", "stand.json", "Ausgabe")
	neues := flag.String("neues", "", "Texte zu allen Versionen")
	text := flag.String("text", "", "Ausgabe: Text für die Seite auf GitHub")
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
	if *neues != "" {
		b, err := os.ReadFile(*neues)
		if err != nil {
			log.Fatal(err)
		}
		alle, err := spiel.LiesNeues(b)
		if err != nil {
			log.Fatal("Die Neuigkeiten sind kaputt: ", err)
		}
		n := spiel.Finde(alle, "launcher", *version)
		if n == nil {
			log.Fatalf("In den Neuigkeiten fehlt der Launcher %s.", *version)
		}
		bis := ""
		if st.Spiel != nil {
			bis = st.Spiel.Version
		}
		st.Neuigkeiten = spiel.Bis(alle, bis, *version)
		st.Neuigkeiten = st.Neuigkeiten[:min(30, len(st.Neuigkeiten))]
		if *text != "" {
			s := "**" + n.Titel + "**\n\n- " + strings.Join(n.Text, "\n- ") + "\n\nThe-Calloway-Setup.exe herunterladen und doppelt anklicken, der Rest geht von selbst.\n\nVerfasst mit Claude 🤖\n"
			if err := os.WriteFile(*text, []byte(s), 0o644); err != nil {
				log.Fatal(err)
			}
		}
	}
	b, err = json.MarshalIndent(st, "", "  ")
	if err == nil {
		err = os.WriteFile(*aus, b, 0o644)
	}
	if err != nil {
		log.Fatal(err)
	}
}
