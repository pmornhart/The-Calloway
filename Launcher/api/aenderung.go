package api

import (
	"context"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"time"

	"calloway-launcher/spiel"
)

// errGanz: Es hat sich so viel geändert (oder GitHub nennt keine Liste), dass die ganze ZIP schneller ist.
var errGanz = errors.New("alles laden")

// holeAenderungen lädt nur, was sich im Quellcode geändert hat, und legt es an seinen Platz. Erst wenn alles da ist, wird etwas ersetzt.
func (x *Api) holeAenderungen(ctx context.Context, ziel string) error {
	x.sage("=== Spiel holen ===")
	stand, alle, err := x.q.Baum(ctx)
	if ctx.Err() != nil {
		return ctx.Err()
	}
	if err != nil {
		x.protokoll("Dateiliste: %v", err)
		return errGanz
	}
	var neu []spiel.Blatt
	summe, gesamt := int64(0), int64(0)
	bleibt := make(map[string]bool, len(alle))
	for _, b := range alle {
		if ctx.Err() != nil {
			return ctx.Err()
		}
		rel := filepath.FromSlash(b.Pfad)
		bleibt[rel] = true
		gesamt += b.Groesse
		if !b.Gleich(filepath.Join(ziel, rel)) {
			neu = append(neu, b)
			summe += b.Groesse
		}
	}
	if !bleibt["TheCalloway.uproject"] || summe > gesamt/2 || len(neu) > 1500 {
		return errGanz
	}
	x.sage("%d von %d Dateien sind neu, zusammen %.1f MB.", len(neu), len(alle), float64(summe)/(1<<20))
	lager := x.datei("Aenderungen")
	if len(neu) > 0 {
		x.werk.mu.Lock()
		uhr := x.werk.uhr
		x.werk.mu.Unlock()
		var mu sync.Mutex
		menge := int64(0)
		if uhr != nil {
			uhr.laedt(0, max(summe, 1))
			uhr.messer.Neu()
		}
		if err := x.q.HoleBlaetter(ctx, stand, neu, lager, func(n int64) {
			mu.Lock()
			defer mu.Unlock()
			if menge += n; uhr != nil {
				uhr.laedt(menge, max(summe, 1))
			}
		}); err != nil {
			if ctx.Err() != nil {
				return ctx.Err()
			}
			return fmt.Errorf("Das Spiel ließ sich nicht holen: %w", err)
		}
	}
	x.nichtSpielbar(ziel)
	for _, b := range neu {
		rel := filepath.FromSlash(b.Pfad)
		nach := filepath.Join(ziel, rel)
		if err := os.MkdirAll(filepath.Dir(nach), 0o755); err != nil {
			return err
		}
		if err := ersetze(filepath.Join(lager, rel), nach); err != nil {
			return fmt.Errorf("Eine Datei ließ sich nicht ersetzen. Läuft das Spiel noch? %w", err)
		}
	}
	// Was früher von GitHub kam und dort nicht mehr liegt, geht weg. Alles andere im Ordner steht nicht in der Liste und bleibt.
	merker := filepath.Join(ziel, "Saved", "Update-Dateien.txt")
	if b, err := os.ReadFile(merker); err == nil {
		for _, z := range strings.Split(strings.TrimPrefix(string(b), "\ufeff"), "\n") {
			z = filepath.FromSlash(strings.ReplaceAll(strings.TrimSpace(z), `\`, "/"))
			if z != "" && filepath.IsLocal(z) && !bleibt[z] {
				_ = os.Remove(filepath.Join(ziel, z))
			}
		}
	}
	var liste strings.Builder
	liste.WriteString("\ufeff")
	for _, b := range alle {
		liste.WriteString(filepath.FromSlash(b.Pfad) + "\r\n")
	}
	if err := os.MkdirAll(filepath.Dir(merker), 0o755); err != nil {
		return err
	}
	if err := os.WriteFile(merker, []byte(liste.String()), 0o644); err != nil {
		return err
	}
	_ = os.RemoveAll(lager)
	return nil
}

// ersetze schiebt eine Datei an ihren Platz, notfalls über Laufwerke hinweg.
// Die Uhrzeit wird frisch gesetzt: Unreal baut nur neu, was jünger ist als der letzte Bau.
func ersetze(von, nach string) error {
	jetzt := time.Now()
	if os.Rename(von, nach) == nil {
		return os.Chtimes(nach, jetzt, jetzt)
	}
	b, err := os.ReadFile(von)
	if err == nil {
		err = os.WriteFile(nach, b, 0o644)
	}
	return err
}

// Spielen direkt aus dem Bauordner: Skripte/Direkt.ps1 schreibt am Ende Version und Unreal-Programm in diese Datei.
func direktDatei(projekt string) string { return filepath.Join(projekt, "Saved", "Spielbar.txt") }

// direkt liefert Programm, Angaben und Version, leer = noch nicht spielbar.
func direkt(projekt string) (exe string, args []string, version string) {
	b, err := os.ReadFile(direktDatei(projekt))
	if err != nil {
		return "", nil, ""
	}
	z := strings.Split(strings.ReplaceAll(strings.TrimPrefix(string(b), "\ufeff"), "\r", ""), "\n")
	if len(z) < 2 || !spiel.VersionOk(strings.TrimSpace(z[0])) {
		return "", nil, ""
	}
	exe = strings.TrimSpace(z[1])
	if s, err := os.Stat(exe); err != nil || s.IsDir() {
		return "", nil, ""
	}
	// SaveToUserDir: Spielstände liegen wie beim fertigen Paket unter AppData, dort sichert sie der Launcher.
	return exe, []string{filepath.Join(projekt, "TheCalloway.uproject"), "-game", "-fullscreen", "-nosplash", "-SaveToUserDir"}, strings.TrimSpace(z[0])
}

// nichtSpielbar: Ab jetzt wird umgebaut. Bis zum Ende gilt höchstens ein altes, fertiges Paket.
func (x *Api) nichtSpielbar(projekt string) {
	_ = os.Remove(direktDatei(projekt))
	_, _, v := x.eigenes()
	x.setze(func(z *Zustand) { z.Installiert = v })
}
