package api

import (
	"archive/zip"
	"context"
	"errors"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"strings"
	"time"
)

// Der eigene Bauordner: Der Launcher holt sich den Quellcode selbst, niemand muss einen Ordner dafür anlegen oder behalten.

const (
	maxQuellcode = 4 << 30 // mehr Bytes nimmt er aus dem Netz nicht an
	maxEntpackt  = 20 << 30
)

// eigenerBau sagt, ob im eigenen Ordner des Launchers gebaut wird.
func (x *Api) eigenerBau() bool {
	return x.a.Bauordner != "" && x.Einstellung().Projekt == x.a.Bauordner
}

// SelbstBauen stellt auf den eigenen Bauordner um, wenn noch keine fertige Version zum Laden da ist.
func (x *Api) SelbstBauen() error {
	if x.a.Bauordner == "" {
		return errors.New("Das geht hier nicht.")
	}
	x.aendere(func(e *Einstellungen) { e.Projekt, e.ProjektGewaehlt, e.Selbstbau = x.a.Bauordner, false, true })
	x.Suche()
	return nil
}

// neueSkripte legt die Skripte aus dem Archiv in den Bauordner, bevor Update.ps1 läuft. Ein altes Update.ps1 lüde sonst alles noch einmal.
func neueSkripte(archiv, ziel string) error {
	z, err := zip.OpenReader(archiv)
	if err != nil {
		return err
	}
	defer z.Close()
	n := 0
	for _, f := range z.File {
		_, rel, _ := strings.Cut(f.Name, "/")
		name, ok := strings.CutPrefix(rel, "Skripte/")
		if !ok || !strings.HasSuffix(name, ".ps1") || strings.ContainsAny(name, `/\:`) || !f.Mode().IsRegular() {
			continue
		}
		p := filepath.Join(ziel, "Skripte", name)
		if _, err := schreibeAus(f, p+".neu", 4<<20); err != nil {
			_ = os.Remove(p + ".neu")
			return err
		}
		if err := os.Rename(p+".neu", p); err != nil {
			return err
		}
		n++
	}
	if n == 0 {
		return errors.New("In der Datei liegt kein Spiel.")
	}
	return nil
}

// hatGit: Ein Ordner mit Git holt sich nur die Änderungen, das geht schneller als die ganze ZIP.
func hatGit(ordner string) bool {
	_, err := os.Stat(filepath.Join(ordner, ".git"))
	return err == nil
}

// ladeQuellcode lädt den neuesten Quellcode als ZIP und sagt der Bauuhr, wie weit es ist. Wer ruft, räumt die Datei weg.
func (x *Api) ladeQuellcode(ctx context.Context) (string, error) {
	if err := os.MkdirAll(x.a.Daten, 0o755); err != nil {
		return "", err
	}
	datei := x.datei("quellcode.zip")
	x.werk.mu.Lock()
	uhr := x.werk.uhr
	x.werk.mu.Unlock()
	gesamt := x.q.Umfang(ctx)
	var err error
	for i := 0; i < 4; i++ {
		if i > 0 {
			x.sage("Die Verbindung brach ab, neuer Versuch.")
			select {
			case <-ctx.Done():
				return "", ctx.Err()
			case <-time.After(time.Duration(i*i) * x.a.NetzPause / 15):
			}
		}
		letzte, menge := int64(-1), int64(0)
		if uhr != nil {
			uhr.laedt(0, gesamt)
			uhr.messer.Neu()
		}
		err = x.q.Archiv(ctx, datei, maxQuellcode, func(n int64) {
			menge += n
			if uhr != nil {
				uhr.laedt(menge, gesamt)
			}
			if s := menge / (25 << 20); s != letzte {
				letzte = s
				x.sage("%d MB geladen", menge>>20)
			}
		})
		if err == nil || ctx.Err() != nil {
			break
		}
	}
	if err != nil {
		_ = os.Remove(datei)
		return "", fmt.Errorf("Das Spiel ließ sich nicht holen: %w", err)
	}
	return datei, nil
}

// holeQuellcode lädt den neuesten Quellcode und legt ihn als Ganzes hin. Halbe Sachen bleiben nie liegen.
func (x *Api) holeQuellcode(ctx context.Context, ziel string) error {
	x.sage("=== Spiel holen ===")
	datei, err := x.ladeQuellcode(ctx)
	if err != nil {
		return err
	}
	defer os.Remove(datei)
	x.sage("=== Spiel auspacken ===")
	neu := ziel + ".neu"
	if err := os.RemoveAll(neu); err != nil {
		return err
	}
	liste, err := entpacke(ctx, datei, neu)
	if err == nil && !IstProjekt(neu) {
		err = errors.New("In der Datei liegt kein Spiel.")
	}
	if err == nil { // Update.ps1 sieht darin, was später wegfällt
		p := filepath.Join(neu, "Saved", "Update-Dateien.txt")
		if err = os.MkdirAll(filepath.Dir(p), 0o755); err == nil {
			err = os.WriteFile(p, []byte("\ufeff"+strings.Join(liste, "\r\n")+"\r\n"), 0o644)
		}
	}
	if err == nil {
		// Reste eines früheren Versuchs machen Platz. Ein fertiger Ordner kommt hier nie an, der wird nur aktualisiert.
		if err = os.RemoveAll(ziel); err == nil {
			err = os.Rename(neu, ziel)
		}
	}
	if err != nil {
		_ = os.RemoveAll(neu)
		return err
	}
	x.sage("%d Dateien liegen bereit.", len(liste))
	return nil
}

// entpacke packt das Archiv ohne seinen obersten Ordner nach ziel aus.
func entpacke(ctx context.Context, archiv, ziel string) ([]string, error) {
	z, err := zip.OpenReader(archiv)
	if err != nil {
		return nil, err
	}
	defer z.Close()
	var liste []string
	summe := int64(0)
	for _, f := range z.File {
		if ctx.Err() != nil {
			return nil, ctx.Err()
		}
		_, rel, _ := strings.Cut(f.Name, "/")
		if rel == "" || f.FileInfo().IsDir() {
			continue
		}
		if !filepath.IsLocal(filepath.FromSlash(rel)) || !f.Mode().IsRegular() {
			return nil, fmt.Errorf("unerlaubter Name im Archiv: %q", f.Name)
		}
		p := filepath.Join(ziel, filepath.FromSlash(rel))
		if err := os.MkdirAll(filepath.Dir(p), 0o755); err != nil {
			return nil, err
		}
		n, err := schreibeAus(f, p, maxEntpackt-summe)
		if err != nil {
			return nil, err
		}
		summe += n
		liste = append(liste, filepath.FromSlash(rel))
	}
	return liste, nil
}

func schreibeAus(f *zip.File, p string, grenze int64) (int64, error) {
	ein, err := f.Open()
	if err != nil {
		return 0, err
	}
	defer ein.Close()
	aus, err := os.Create(p)
	if err != nil {
		return 0, err
	}
	n, err := io.Copy(aus, io.LimitReader(ein, grenze+1))
	if n > grenze {
		err = errors.New("Das Archiv ist zu groß.")
	}
	return n, errors.Join(err, aus.Close())
}
