// Befehl setup ist „The Calloway Setup.exe“: eine kleine Datei zum Doppelklicken. Sie holt den neuesten
// Launcher, prüft ihn und startet ihn. Das Spiel selbst lädt danach der Launcher.
//
// ablauf.go ist die Arbeit, zeichnen.go das Bild, fenster_windows.go das Fenster.
package main

import (
	"context"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"strconv"
	"strings"
	"sync"
	"time"

	"calloway-launcher/spiel"
	"calloway-launcher/tempo"
)

const (
	quelle  = "https://github.com/pmornhart/the-calloway"
	exeName = "The Calloway Launcher.exe"
)

var errNochNichtDa = errors.New("es ist noch kein Launcher freigegeben")

// Anzeige ist alles, was das Fenster zeigt.
type Anzeige struct {
	Schritt        int // 1 bis 3, 0 = Fehler
	Titel, Text    string
	Version        string
	Fertig, Gesamt int64 // Gesamt 0 = Balken pendelt
	Rate           int64 // Bytes je Sekunde, -1 = noch unbekannt
	Rest           int   // Sekunden, -1 = noch unbekannt
	Knopf          string
	Ende           bool // Fenster schließen
}

type setup struct {
	q      *spiel.Quelle
	starte func(exe string) error
	mu     sync.Mutex
	a      Anzeige
	stop   context.CancelFunc
	messer tempo.Messer
}

func (s *setup) zeige(f func(*Anzeige)) { s.mu.Lock(); f(&s.a); s.mu.Unlock() }
func (s *setup) stand() Anzeige         { s.mu.Lock(); defer s.mu.Unlock(); return s.a }

// los beginnt von vorn. Läuft schon etwas, passiert nichts.
func (s *setup) los() {
	s.mu.Lock()
	defer s.mu.Unlock()
	if s.stop != nil {
		return
	}
	ctx, stop := context.WithCancel(context.Background())
	s.stop = stop
	s.a = Anzeige{Schritt: 1, Titel: "Sucht den neuesten Launcher", Text: "Einen Moment.", Rate: -1, Rest: -1}
	go func() {
		err := s.arbeite(ctx)
		stop()
		s.mu.Lock()
		defer s.mu.Unlock()
		s.stop = nil
		switch {
		case err == nil, ctx.Err() != nil && errors.Is(err, context.Canceled):
			s.a.Ende = true
		default:
			titel, text := erklaere(err)
			s.a = Anzeige{Titel: titel, Text: text, Knopf: "Nochmal versuchen", Rate: -1, Rest: -1}
		}
	}()
}

func (s *setup) brichAb() {
	s.mu.Lock()
	defer s.mu.Unlock()
	if s.stop != nil {
		s.stop()
	} else {
		s.a.Ende = true
	}
}

func (s *setup) arbeite(ctx context.Context) error {
	st, err := s.q.Stand(ctx)
	if errors.Is(err, spiel.ErrNichtDa) || err == nil && st.Launcher == nil {
		return errNochNichtDa
	}
	if err != nil {
		return err
	}
	l := st.Launcher
	s.messer.Neu()
	s.zeige(func(a *Anzeige) {
		a.Schritt, a.Titel, a.Text, a.Version, a.Gesamt = 2, "Der Launcher wird geladen", "", l.Version, l.Datei.Groesse
	})
	ordner, err := os.MkdirTemp("", "CallowaySetup")
	if err != nil {
		return err
	}
	defer os.RemoveAll(ordner)
	exe := filepath.Join(ordner, exeName)
	f, err := os.OpenFile(exe, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0o755)
	if err != nil {
		return err
	}
	// Hole vergleicht Größe und Prüfsumme mit stand.json. Passt etwas nicht, wird nichts gestartet.
	err = s.q.Hole(ctx, l.Datei, f, func(n int64) {
		s.zeige(func(a *Anzeige) {
			a.Fertig += n
			a.Rate, a.Rest = s.messer.Miss(time.Now(), a.Fertig, a.Gesamt)
		})
	})
	if e := f.Close(); err == nil {
		err = e
	}
	if err != nil {
		return err
	}
	s.zeige(func(a *Anzeige) {
		a.Schritt, a.Titel, a.Text = 3, "Der Launcher startet", "Ab jetzt übernimmt er und holt dir das Spiel."
		a.Fertig, a.Gesamt, a.Rate, a.Rest = 0, 0, -1, -1
	})
	return s.starte(exe)
}

// starteLauncher startet das geladene Programm. Es zieht von selbst an seinen festen Platz um, legt die
// Verknüpfung an und beendet sich dann. So lange bleibt die geladene Datei liegen.
func starteLauncher(exe string) error {
	c := exec.Command(exe)
	if err := c.Start(); err != nil {
		return fmt.Errorf("%w: %v", errStart, err)
	}
	ende := make(chan error, 1)
	go func() { ende <- c.Wait() }()
	select {
	case err := <-ende:
		if err != nil {
			return fmt.Errorf("%w: %v", errStart, err)
		}
	case <-time.After(20 * time.Second): // läuft von hier aus weiter, auch gut
	}
	return nil
}

var errStart = errors.New("der Launcher startet nicht")

func erklaere(err error) (titel, text string) {
	switch {
	case errors.Is(err, errNochNichtDa):
		return "Der Launcher ist noch nicht freigegeben.", "Es liegt noch keine Version bereit. Versuch es später nochmal."
	case errors.Is(err, errStart):
		return "Der Launcher startet nicht.", "Vielleicht blockiert ihn dein Virenschutz. Versuch es nochmal."
	case errors.Is(err, spiel.ErrKeinNetz):
		return "Keine Verbindung.", "Prüf dein Internet und versuch es nochmal."
	case errors.Is(err, spiel.ErrAndrang):
		return "Gerade ist zu viel los.", "GitHub lässt im Moment keine weiteren Anfragen zu. Versuch es in 15 Minuten nochmal."
	case errors.Is(err, spiel.ErrKaputt), errors.Is(err, spiel.ErrUnecht):
		return "Die Datei kam beschädigt an.", "Sie wurde verworfen. Versuch es einfach nochmal."
	case errors.Is(err, spiel.ErrServer), errors.Is(err, spiel.ErrNichtDa):
		return "Der Download-Server antwortet nicht.", "Das liegt nicht an dir. Versuch es in ein paar Minuten nochmal."
	}
	return "Etwas ist schiefgegangen.", "Ist auf dem PC noch Platz frei? Versuch es dann nochmal."
}

/* Zahlen als Text */

func komma(f float64, stellen int) string {
	return strings.Replace(strconv.FormatFloat(f, 'f', stellen, 64), ".", ",", 1)
}
func menge(b int64) string {
	if b < 1<<20 {
		return strconv.FormatInt((b+1023)/1024, 10) + " KB"
	}
	return komma(float64(b)/(1<<20), 1) + " MB"
}
func rest(sek int) string {
	switch {
	case sek < 0:
		return "Restzeit wird berechnet …"
	case sek <= 1:
		return "gleich fertig"
	case sek < 60:
		return fmt.Sprintf("noch etwa %d Sekunden", sek)
	case sek < 90:
		return "noch etwa 1 Minute"
	}
	return fmt.Sprintf("noch etwa %d Minuten", (sek+30)/60)
}
func (a Anzeige) prozent() int {
	if a.Gesamt <= 0 {
		return 0
	}
	return int(min(max(a.Fertig, 0)*100/a.Gesamt, 100))
}
