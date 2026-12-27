package api

import (
	"encoding/json"
	"os"
	"regexp"
	"strconv"
	"strings"
	"sync"
	"time"

	"calloway-launcher/tempo"
)

// Bau sagt der Oberfläche, wie weit das Bauen ist und wie lange es noch dauert. Zeiten in Sekunden, -1 = unbekannt.
type Bau struct {
	Schritt string `json:"schritt"`
	Nr      int    `json:"nr"`
	Von     int    `json:"von"`
	Laedt   bool   `json:"laedt"` // Fertig und Gesamt sind Bytes
	Fertig  int64  `json:"fertig"`
	Gesamt  int64  `json:"gesamt"` // beim Laden geschätzt, 0 = unbekannt
	Rate    int64  `json:"rate"`
	Rest    int    `json:"rest"`  // dieser Schritt
	Alles   int    `json:"alles"` // alles zusammen
	Prozent int    `json:"prozent"`
	Grob    bool   `json:"grob"` // auf diesem PC noch nie gemessen
}

// Die Abschnitte in der Reihenfolge, in der sie laufen. Dauer ist die Annahme, bis dieser PC einmal gebaut hat.
// Erkannt werden sie an den Zeilen, die Launcher und Skripte ohnehin schreiben.
type abschnitt struct {
	id, name string
	dauer    time.Duration
	zeilen   []string
}

var abschnitte = []abschnitt{
	{"laden", "Spiel herunterladen", 5 * time.Minute, []string{"=== Spiel holen", "Git ist nicht installiert"}},
	{"auspacken", "Spiel auspacken", time.Minute, []string{"=== Spiel auspacken", "Packe die neue Version aus"}},
	{"editor", "Werkzeug bauen", 5 * time.Minute, []string{"Baue das Spiel (beim"}},
	{"inhalte", "Modelle und Stimmen", 25 * time.Minute, []string{"Unreal legt jetzt Materialien"}},
	{"programm", "Programm bauen", 10 * time.Minute, []string{"=== Programm bauen"}},
	{"umrechnen", "Inhalte umrechnen", 35 * time.Minute, []string{"=== Inhalte umrechnen"}},
	{"paket", "Paket schnüren", 5 * time.Minute, []string{"=== Paket schnüren", "=== Paket ablegen"}},
}

var standZeile = regexp.MustCompile(`^#stand (\d+) (\d+)$`)

// bauuhr verfolgt einen Lauf von „Spiel bauen“.
type bauuhr struct {
	mu       sync.Mutex
	datei    string // gemessene Zeiten dieses PCs
	gemessen map[string]int
	plan     []bool // welche Abschnitte vorkommen
	jetzt    int    // -1 = noch keiner
	seit     time.Time
	vorbei   time.Duration
	fertig   int64
	gesamt   int64
	messer   tempo.Messer
	hoechste int
}

func neueBauuhr(datei string, ohne ...string) *bauuhr {
	u := &bauuhr{datei: datei, gemessen: map[string]int{}, plan: make([]bool, len(abschnitte)), jetzt: -1}
	if b, err := os.ReadFile(datei); err == nil {
		_ = json.Unmarshal(b, &u.gemessen)
	}
	for i, a := range abschnitte {
		u.plan[i] = true
		for _, o := range ohne {
			if a.id == o {
				u.plan[i] = false
			}
		}
	}
	return u
}

func (u *bauuhr) erwartet(i int) time.Duration {
	if s := u.gemessen[abschnitte[i].id]; s > 0 {
		return time.Duration(s) * time.Second
	}
	return abschnitte[i].dauer
}

// zeile liest eine Zeile des Protokolls. true: Sie war nur für die Uhr gedacht und gehört nicht ins Protokoll.
func (u *bauuhr) zeile(t string, jetzt time.Time) bool {
	u.mu.Lock()
	defer u.mu.Unlock()
	if m := standZeile.FindStringSubmatch(t); m != nil {
		n, _ := strconv.ParseInt(m[1], 10, 64)
		g, _ := strconv.ParseInt(m[2], 10, 64)
		if u.jetzt >= 0 && abschnitte[u.jetzt].id != "laden" && n <= g {
			u.fertig, u.gesamt = n, g
		}
		return true
	}
	for i := u.jetzt + 1; i < len(abschnitte); i++ {
		for _, z := range abschnitte[i].zeilen {
			if strings.HasPrefix(t, z) {
				u.beende(jetzt)
				u.plan[i] = true
				u.jetzt, u.seit, u.fertig, u.gesamt = i, jetzt, 0, 0
				u.messer.Neu()
				return false
			}
		}
	}
	return false
}

func (u *bauuhr) beende(jetzt time.Time) {
	if u.jetzt < 0 {
		return
	}
	d := jetzt.Sub(u.seit)
	u.vorbei += d
	u.gemessen[abschnitte[u.jetzt].id] = max(1, int(d.Seconds()))
	u.merke() // auch wenn der Bau später abbricht: Dieser Schritt ist gemessen
}

func (u *bauuhr) merke() {
	if b, err := json.Marshal(u.gemessen); err == nil {
		_ = os.WriteFile(u.datei, b, 0o644)
	}
}

// gelungen schließt den letzten Schritt ab.
func (u *bauuhr) gelungen(jetzt time.Time) {
	u.mu.Lock()
	defer u.mu.Unlock()
	u.beende(jetzt)
	u.jetzt = -1
}

// laedt meldet den Stand des Downloads. gesamt ist geschätzt und wächst mit, falls doch mehr kommt.
func (u *bauuhr) laedt(fertig, gesamt int64) {
	u.mu.Lock()
	defer u.mu.Unlock()
	if gesamt > 0 && fertig > gesamt {
		gesamt = fertig + fertig/50
	}
	u.fertig, u.gesamt = fertig, gesamt
}

func (u *bauuhr) stand(jetzt time.Time) *Bau {
	u.mu.Lock()
	defer u.mu.Unlock()
	if u.jetzt < 0 {
		return nil
	}
	a := abschnitte[u.jetzt]
	b := &Bau{Schritt: a.name, Laedt: a.id == "laden", Fertig: u.fertig, Gesamt: u.gesamt, Rate: -1, Rest: -1, Grob: u.gemessen[a.id] == 0}
	lief := jetzt.Sub(u.seit)
	// Ohne Zählung hilft nur die Erfahrung. Dauert es länger als gedacht, bleibt immer ein Rest stehen, statt „gleich fertig“ zu lügen.
	rest := max(u.erwartet(u.jetzt)-lief, lief/7, 5*time.Second)
	if b.Laedt {
		b.Rate, b.Rest = u.messer.Miss(jetzt, u.fertig, u.gesamt)
		if u.gesamt == 0 {
			b.Rest = -1
		}
		if b.Rest >= 0 {
			rest = time.Duration(b.Rest) * time.Second
		}
	} else {
		if u.gesamt > 0 && u.fertig > 0 && lief > 10*time.Second { // Zählung und Erfahrung mischen: am Anfang täuscht die Zählung
			f := float64(u.fertig) / float64(u.gesamt)
			gerade := float64(lief) * (1 - f) / f
			rest = time.Duration(f*gerade + (1-f)*float64(rest))
		}
		b.Rest = int(rest.Seconds())
	}
	alles := rest
	for i := range abschnitte {
		if !u.plan[i] {
			continue
		}
		b.Von++
		if i <= u.jetzt {
			b.Nr++
		} else {
			alles += u.erwartet(i)
			b.Grob = b.Grob || u.gemessen[abschnitte[i].id] == 0
		}
	}
	b.Alles = int(alles.Seconds())
	weg := u.vorbei + lief
	u.hoechste = max(u.hoechste, min(99, int(100*weg/(weg+alles)))) // der Balken läuft nie zurück
	b.Prozent = u.hoechste
	return b
}
