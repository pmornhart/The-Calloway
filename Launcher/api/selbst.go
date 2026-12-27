package api

import (
	"context"
	"os"
	"time"

	"calloway-launcher/spiel"
	"calloway-launcher/tempo"
)

// Selbst ist der Fortschritt, während der Launcher sich selbst erneuert.
type Selbst struct {
	Fertig int64 `json:"fertig"`
	Gesamt int64 `json:"gesamt"`
	Rest   int   `json:"rest"`
}

// Aktualisiere ist der Knopf „Update“: Er versucht auch, was schon einmal nicht geklappt hat. Läuft gerade ein Bau
// und ein neuer Launcher wartet, hält er den Bau an. Nach dem Neustart geht der Bau von selbst weiter.
func (x *Api) Aktualisiere() bool {
	x.mu.Lock()
	wartet := x.z.LauncherNeu != ""
	x.mu.Unlock()
	x.aendere(func(e *Einstellungen) { e.LauncherVersuch = "" })
	return x.starte(func(ctx context.Context) {
		if wartet && x.werkLaeuft() {
			x.merkeBau()
			if !x.halteBauAn() {
				x.hinweis("schrittLaeuft", nil)
				return
			}
			x.setze(func(z *Zustand) { z.LauncherNeu = "" })
		}
		x.suche(ctx)
		x.bauWeiter()
	})
}

// merkeBau hält fest, dass gerade gebaut wird, damit es nach einem Neustart weitergeht.
func (x *Api) merkeBau() {
	x.werk.mu.Lock()
	baut := x.werk.stop != nil && x.werk.schritt == "bauen"
	x.werk.mu.Unlock()
	if baut {
		x.aendere(func(e *Einstellungen) { e.BauWeiter = true })
	}
}

// bauWeiter setzt einen Bau fort, den das Schließen oder ein neuer Launcher unterbrochen hat.
func (x *Api) bauWeiter() {
	x.mu.Lock()
	soll := x.e.BauWeiter && !x.zu
	lage := x.z.Lage
	x.mu.Unlock()
	if !soll || lage == "suchen" || lage == "kein_netz" || lage == "kein_netz_spiel" { // suchen: gleich übernimmt der neue Launcher
		return
	}
	x.aendere(func(e *Einstellungen) { e.BauWeiter = false })
	if lage == "bauen" || lage == "neu_bauen" {
		if err := x.werkstattStart("bauen", Ausgabe{}, lage == "neu_bauen"); err != nil {
			x.protokoll("Bau fortsetzen: %v", err)
		}
	}
}

// neuerLauncher tauscht das eigene Programm aus und startet neu. true: Dieses Programm endet gleich.
func (x *Api) neuerLauncher(ctx context.Context, st *spiel.Stand) bool {
	l := st.Launcher
	if l == nil || x.a.Programm == "" || !spiel.Neuer(l.Version, x.a.Version) {
		return false
	}
	if x.werkLaeuft() { // nie ungefragt mitten im Bau neu starten, dafür gibt es Aktualisiere
		x.setze(func(z *Zustand) { z.LauncherNeu = l.Version })
		return false
	}
	if x.Einstellung().LauncherVersuch == l.Version { // hat schon einmal nicht geklappt: nicht im Kreis laufen
		x.hinweis("launcherAlt", nil)
		return false
	}
	x.setze(func(z *Zustand) { z.LauncherNeu = "" })
	x.a.Umgebung.Melde("selbstupdate", Selbst{})
	err := x.tausche(ctx, l)
	if err == nil {
		x.aendere(func(e *Einstellungen) { e.LauncherVersuch = l.Version })
		if err = x.a.Umgebung.StarteNeu(x.a.Programm); err == nil {
			x.a.Umgebung.Schliessen()
			return true
		}
		_ = os.Remove(x.a.Programm)
		_ = os.Rename(x.a.Programm+".alt", x.a.Programm)
	}
	x.protokoll("Launcher-Update: %v", err)
	x.a.Umgebung.Melde("selbstupdate", nil)
	x.hinweis("launcherAlt", nil)
	return false
}

func (x *Api) tausche(ctx context.Context, l *spiel.LauncherStand) error {
	p := x.a.Programm
	f, err := os.OpenFile(p+".neu", os.O_CREATE|os.O_TRUNC|os.O_WRONLY, 0o755)
	if err != nil {
		return err
	}
	s := Selbst{Gesamt: l.Datei.Groesse}
	var m tempo.Messer
	var zuletzt time.Time
	err = x.q.Hole(ctx, l.Datei, f, func(n int64) {
		s.Fertig += n
		jetzt := time.Now()
		_, s.Rest = m.Miss(jetzt, s.Fertig, s.Gesamt)
		if jetzt.Sub(zuletzt) >= 100*time.Millisecond || s.Fertig == s.Gesamt {
			zuletzt = jetzt
			x.a.Umgebung.Melde("selbstupdate", s)
		}
	})
	if e := f.Sync(); err == nil {
		err = e
	}
	if e := f.Close(); err == nil {
		err = e
	}
	if err != nil {
		_ = os.Remove(p + ".neu")
		return err
	}
	// Ein laufendes Programm lässt sich unter Windows nicht überschreiben, aber umbenennen.
	_ = os.Remove(p + ".alt")
	if err := os.Rename(p, p+".alt"); err != nil {
		return err
	}
	if err := os.Rename(p+".neu", p); err != nil {
		_ = os.Rename(p+".alt", p)
		return err
	}
	return nil
}
