package main

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"image"
	"net/http"
	"net/http/httptest"
	"os"
	"path"
	"path/filepath"
	"strings"
	"testing"
	"time"

	"calloway-launcher/spiel"
)

func aufbau(t *testing.T, aendere func(*spiel.Stand)) (*setup, *[]byte) {
	inhalt := []byte(strings.Repeat("Calloway ", 1<<20))
	h := sha256.Sum256(inhalt)
	st := spiel.Stand{Format: spiel.Format, Launcher: &spiel.LauncherStand{Version: "0.1.0", Datei: spiel.Verweis{
		Tag: "launcher-v0.1.0", Name: "The-Calloway-Launcher.exe", Groesse: int64(len(inhalt)), SHA256: hex.EncodeToString(h[:])}}}
	if aendere != nil {
		aendere(&st)
	}
	o := t.TempDir()
	b, _ := json.Marshal(st)
	os.WriteFile(filepath.Join(o, "stand.json"), b, 0o644)
	os.WriteFile(filepath.Join(o, "The-Calloway-Launcher.exe"), inhalt, 0o644)
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		http.ServeFile(w, r, filepath.Join(o, path.Base(r.URL.Path)))
	}))
	t.Cleanup(srv.Close)
	q, err := spiel.NeueQuelle(srv.URL)
	if err != nil {
		t.Fatal(err)
	}
	q.Versuche, q.Warten = 2, time.Millisecond
	gestartet := new([]byte)
	return &setup{q: q, starte: func(exe string) (err error) { *gestartet, err = os.ReadFile(exe); return err }}, gestartet
}

func warte(t *testing.T, s *setup, f func(Anzeige) bool) Anzeige {
	t.Helper()
	for ende := time.Now().Add(10 * time.Second); time.Now().Before(ende); time.Sleep(5 * time.Millisecond) {
		if a := s.stand(); f(a) {
			return a
		}
	}
	t.Fatalf("hängt: %+v", s.stand())
	return Anzeige{}
}

func TestLaedtUndStartet(t *testing.T) {
	s, gestartet := aufbau(t, nil)
	s.q.Tempo(3 << 20)
	s.los()
	s.los() // ein zweiter Klick stört nicht
	a := warte(t, s, func(a Anzeige) bool { return a.Rest >= 0 })
	if a.Rate < 1<<20 || a.Rate > 6<<20 || a.Rest > 9 || a.Version != "0.1.0" {
		t.Fatalf("%+v", a)
	}
	warte(t, s, func(a Anzeige) bool { return a.Ende })
	if len(*gestartet) != 9<<20 {
		t.Fatal(len(*gestartet))
	}
}

func TestFehler(t *testing.T) {
	for name, fall := range map[string]struct {
		f     func(*spiel.Stand)
		titel string
	}{
		"nicht freigegeben": {func(s *spiel.Stand) { s.Launcher = nil }, "noch nicht freigegeben"},
		"falsche Prüfsumme": {func(s *spiel.Stand) { s.Launcher.Datei.SHA256 = strings.Repeat("0", 64) }, "beschädigt"},
	} {
		s, gestartet := aufbau(t, fall.f)
		s.los()
		a := warte(t, s, func(a Anzeige) bool { return a.Knopf != "" })
		if !strings.Contains(a.Titel, fall.titel) || *gestartet != nil {
			t.Errorf("%s: %+v, gestartet %d", name, a, len(*gestartet))
		}
	}
}

func TestAbbrechen(t *testing.T) {
	s, gestartet := aufbau(t, nil)
	s.q.Tempo(1 << 20)
	s.los()
	warte(t, s, func(a Anzeige) bool { return a.Fertig > 0 })
	s.brichAb()
	if a := warte(t, s, func(a Anzeige) bool { return a.Ende || a.Knopf != "" }); !a.Ende || *gestartet != nil {
		t.Fatalf("%+v", a)
	}
}

func TestBild(t *testing.T) {
	m, err := neuerMaler(1.25)
	if err != nil {
		t.Fatal(err)
	}
	for _, a := range []Anzeige{{}, {Schritt: 1}, {Schritt: 2, Gesamt: 5, Fertig: 9}, {Knopf: "x"}} {
		if b := m.Male(a, image.Pt(5, 5), time.Now()); b.Rect.Dx() != 900 {
			t.Fatal(b.Rect)
		}
	}
	if rest(-1) == "" || rest(75) != "noch etwa 1 Minute" || rest(100) != "noch etwa 2 Minuten" || menge(3<<19) != "1,5 MB" {
		t.Fatal("Texte")
	}
}
