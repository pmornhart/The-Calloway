//go:build !windows

package main

import (
	"flag"
	"image"
	"image/png"
	"log"
	"os"
	"time"
)

// Außerhalb von Windows gibt es kein Fenster, nur ein Bild davon: go run ./cmd/setup -aus bild.png -lage laden
func main() {
	aus := flag.String("aus", "setup.png", "Bilddatei")
	lage := flag.String("lage", "laden", "suchen, laden, starten oder fehler")
	k := flag.Float64("k", 2, "Vergrößerung")
	flag.Parse()
	a := map[string]Anzeige{
		"suchen":  {Schritt: 1, Titel: "Sucht den neuesten Launcher", Text: "Einen Moment."},
		"laden":   {Schritt: 2, Titel: "Der Launcher wird geladen", Version: "0.1.0", Fertig: 66 << 17, Gesamt: 13 << 20, Rate: 11 << 18, Rest: 2},
		"starten": {Schritt: 3, Titel: "Der Launcher startet", Text: "Ab jetzt übernimmt er und holt dir das Spiel.", Version: "0.1.0"},
	}[*lage]
	if *lage == "fehler" {
		a.Titel, a.Text = erklaere(errNochNichtDa)
		a.Knopf = "Nochmal versuchen"
	}
	m, err := neuerMaler(*k)
	if err != nil {
		log.Fatal(err)
	}
	f, err := os.Create(*aus)
	if err != nil {
		log.Fatal(err)
	}
	if err := png.Encode(f, m.Male(a, image.Pt(-1, -1), time.Unix(0, 0))); err != nil {
		log.Fatal(err)
	}
	if err := f.Close(); err != nil {
		log.Fatal(err)
	}
}
