package api

import (
	"context"
	"errors"
	"os"
	"path/filepath"
	"time"

	"calloway-launcher/spiel"
)

// Updates von selbst bauen: Der Launcher wartet kurz, damit ein Klick auf „Spielen“ immer vorgeht, und baut dann
// mit voller Kraft. Wer spielt, hält den Bau an. Danach geht es weiter, Unreal behält das schon Gerechnete.

// planeBau stellt den Wecker für den nächsten Bau, wenn eine neue Version da ist und nichts dagegen spricht.
// Ist sie hier schon spielbar, aber noch nicht für alle da, packt und lädt er sie hoch.
func (x *Api) planeBau(neu string, bauen, hochladen bool) (geplant bool) {
	x.mu.Lock()
	defer x.mu.Unlock()
	if x.bauWecker != nil {
		x.bauWecker.Stop()
		x.bauWecker = nil
	}
	schritt, lage := "bauen", "neu_bauen"
	switch {
	case neu == "" || x.bauLass == neu || x.zu:
		return false
	case bauen && x.e.AutoUpdate && x.e.BauVersuch != neu:
	case hochladen && x.e.Hochladen && x.e.HochVersuch != neu:
		schritt, lage = "freunde", "bereit"
	default:
		return false
	}
	pause := x.a.BauPause
	if pause == 0 {
		pause = 2 * time.Minute
	}
	x.bauWecker = time.AfterFunc(pause, func() {
		x.mu.Lock()
		passt := x.z.Lage == lage && x.quellstand == neu && !x.zu && (schritt == "bauen" && x.e.AutoUpdate || schritt == "freunde" && x.e.Hochladen)
		x.mu.Unlock()
		if passt && schritt == "freunde" { // still: Ein PC ohne Anmeldung soll nicht plötzlich danach fragen
			if _, err := x.haus(context.Background(), true); err != nil {
				x.protokoll("Hochladen von selbst: %v", err)
				return
			}
		}
		if passt {
			x.protokoll("%s %s im Hintergrund", schritt, neu)
			if err := x.werkstattStart(schritt, Ausgabe{}, true); err != nil {
				x.protokoll("Hintergrundbau: %v", err)
			}
		}
	})
	return true
}

// wache fragt ab und zu nach, ob es etwas Neues zu bauen gibt, solange der Launcher offen ist.
func (x *Api) wache() {
	t := time.NewTicker(30 * time.Minute)
	defer t.Stop()
	for range t.C {
		x.mu.Lock()
		zu, ruhig, alt := x.zu, x.z.Lage == "bereit" && x.z.Eigen && x.e.AutoUpdate, x.quellstand
		x.mu.Unlock()
		if zu {
			return
		}
		ctx, ende := context.WithTimeout(context.Background(), time.Minute)
		if st, err := x.q.Stand(ctx); err == nil && st.Launcher != nil && spiel.Neuer(st.Launcher.Version, x.a.Version) {
			x.setze(func(z *Zustand) { z.LauncherNeu = st.Launcher.Version }) // nur der Punkt am Knopf, kein Neustart von selbst
		}
		if !ruhig {
			ende()
			continue
		}
		if neu, err := x.q.Quellstand(ctx); err == nil && spiel.Neuer(neu, alt) {
			x.Suche()
		}
		ende()
	}
}

// halteBauAn macht dem Spiel Platz und wartet, bis der Bau wirklich steht.
func (x *Api) halteBauAn() bool {
	x.werk.mu.Lock()
	if x.werk.stop == nil {
		x.werk.mu.Unlock()
		return true
	}
	if x.werk.hoch {
		x.werk.mu.Unlock()
		return true
	}
	if x.werk.schritt != "bauen" && x.werk.schritt != "freunde" {
		x.werk.mu.Unlock()
		return false
	}
	x.werk.weicht = true
	x.werk.stop()
	x.werk.mu.Unlock()
	for i := 0; i < 300; i++ {
		if !x.werkLaeuft() {
			return true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return false
}

// neuesPaket ist der Ordner, in den gebaut wird. Das alte Spiel bleibt daneben spielbar, bis das neue ganz fertig ist.
func neuesPaket(projekt string) string { return filepath.Join(projekt, "Paket.neu") }

// tauschePaket setzt das fertige Paket an die Stelle des alten. Läuft das Spiel noch, wartet es.
func (x *Api) tauschePaket(ctx context.Context, projekt string) error {
	neu, fest := neuesPaket(projekt), filepath.Join(projekt, "Paket")
	alt := fest + ".alt"
	if _, err := os.Stat(filepath.Join(neu, "Windows", spielExe)); err != nil {
		return nil // ein älteres Skript hat gleich an die richtige Stelle gebaut
	}
	if _, err := os.Stat(fest); errors.Is(err, os.ErrNotExist) { // letztes Mal mittendrin unterbrochen
		_ = os.Rename(alt, fest)
	}
	for gesagt := false; ; {
		_ = os.RemoveAll(alt)
		err := os.Rename(fest, alt)
		if err == nil || errors.Is(err, os.ErrNotExist) {
			if err = os.Rename(neu, fest); err == nil {
				_ = os.RemoveAll(alt)
				return nil
			}
			_ = os.Rename(alt, fest)
		}
		if !gesagt {
			gesagt = true
			x.protokoll("Paket tauschen: %v", err)
			x.sage("Das neue Spiel ist fertig. Es kommt an seinen Platz, sobald das alte zu ist.")
		}
		select {
		case <-ctx.Done():
			return ctx.Err()
		case <-time.After(3 * time.Second):
		}
	}
}

// rettePaket holt das alte Spiel zurück, falls der Launcher genau beim Tauschen ausging.
func rettePaket(projekt string) {
	fest := filepath.Join(projekt, "Paket")
	if _, err := os.Stat(fest); projekt != "" && errors.Is(err, os.ErrNotExist) {
		_ = os.Rename(fest+".alt", fest)
	}
}
