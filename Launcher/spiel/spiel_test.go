package spiel

import (
	"bytes"
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"math/rand"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"sync/atomic"
	"testing"
	"time"
)

// lager ist ein kleiner Nachbau der GitHub-Releases mit einstellbaren Störungen.
type lager struct {
	*httptest.Server
	ordner  string
	geladen atomic.Int64
	mu      sync.Mutex
	stoere  func(w http.ResponseWriter, r *http.Request) bool // true = Antwort ist schon erledigt
}

func neuesLager(t *testing.T) *lager {
	l := &lager{ordner: t.TempDir()}
	l.Server = httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		l.mu.Lock()
		s := l.stoere
		l.mu.Unlock()
		if s != nil && s(w, r) {
			return
		}
		p := strings.TrimPrefix(r.URL.Path, "/releases/")
		p = strings.Replace(p, "latest/download/", "download/latest/", 1)
		z := &zaehler{ResponseWriter: w, n: &l.geladen}
		http.ServeFile(z, r, filepath.Join(l.ordner, filepath.FromSlash(strings.TrimPrefix(p, "download/"))))
	}))
	t.Cleanup(l.Close)
	return l
}

type zaehler struct {
	http.ResponseWriter
	n *atomic.Int64
}

func (z *zaehler) Write(b []byte) (int, error) {
	z.n.Add(int64(len(b)))
	return z.ResponseWriter.Write(b)
}

func (l *lager) setze(f func(http.ResponseWriter, *http.Request) bool) {
	l.mu.Lock()
	l.stoere = f
	l.mu.Unlock()
}

func (l *lager) quelle(t *testing.T) *Quelle {
	q, err := NeueQuelle(l.URL)
	if err != nil {
		t.Fatal(err)
	}
	q.Warten, q.Versuche = time.Millisecond, 3
	return q
}

func (l *lager) lege(t *testing.T, tag string, dateien []string, stand *Stand) {
	for _, d := range dateien {
		b, err := os.ReadFile(d)
		muss(t, err)
		schreibe(t, filepath.Join(l.ordner, tag, filepath.Base(d)), b)
	}
	b, err := json.Marshal(stand)
	muss(t, err)
	schreibe(t, filepath.Join(l.ordner, "latest", "stand.json"), b)
}

func muss(t *testing.T, err error) {
	t.Helper()
	if err != nil {
		t.Fatal(err)
	}
}

func schreibe(t *testing.T, p string, b []byte) {
	t.Helper()
	muss(t, os.MkdirAll(filepath.Dir(p), 0o755))
	muss(t, os.WriteFile(p, b, 0o644))
}

func zufall(seed int64, n int) []byte {
	b := make([]byte, n)
	rand.New(rand.NewSource(seed)).Read(b)
	return b
}

func inhalt(t *testing.T, ordner string) map[string]string {
	aus := map[string]string{}
	muss(t, filepath.Walk(ordner, func(p string, i os.FileInfo, err error) error {
		if err != nil {
			return err
		}
		rel, _ := filepath.Rel(ordner, p)
		if i.IsDir() {
			if rel == intern {
				return filepath.SkipDir
			}
			return nil
		}
		b, err := os.ReadFile(p)
		h := sha256.Sum256(b)
		aus[filepath.ToSlash(rel)] = hex.EncodeToString(h[:])
		return err
	}))
	return aus
}

func gleichheit(t *testing.T, soll, ist string) {
	t.Helper()
	a, b := inhalt(t, soll), inhalt(t, ist)
	if fmt.Sprint(a) != fmt.Sprint(b) {
		t.Fatalf("Ordner unterscheiden sich:\nsoll %v\nist  %v", a, b)
	}
}

// welt baut zwei Fassungen des Spiels und legt sie ins Lager.
type welt struct {
	l      *lager
	v1, v2 string
	p1, p2 *Gepackt
}

func neueWelt(t *testing.T) *welt {
	w := &welt{l: neuesLager(t), v1: t.TempDir(), v2: t.TempDir()}
	pak := zufall(1, 12<<20)
	leise := bytes.Repeat([]byte("Port Halden schläft nie. "), 60000)
	schreibe(t, filepath.Join(w.v1, "TheCalloway.exe"), zufall(2, 200000))
	schreibe(t, filepath.Join(w.v1, "TheCalloway/Content/Paks/spiel.pak"), pak)
	schreibe(t, filepath.Join(w.v1, "TheCalloway/Content/Texte.dat"), leise)
	schreibe(t, filepath.Join(w.v1, "TheCalloway/Alt/weg.dat"), zufall(3, 5000))
	schreibe(t, filepath.Join(w.v1, "Engine/leer.txt"), nil)
	schreibe(t, filepath.Join(w.v1, "TheCalloway/Binaries/Win64/x.pdb"), zufall(4, 1000)) // wird ausgelassen

	pak2 := append(append(append([]byte{}, pak[:5<<20]...), []byte("ein kleiner Einschub")...), pak[5<<20:]...)
	schreibe(t, filepath.Join(w.v2, "TheCalloway.exe"), zufall(5, 210000))
	schreibe(t, filepath.Join(w.v2, "TheCalloway/Content/Paks/spiel.pak"), pak2)
	schreibe(t, filepath.Join(w.v2, "TheCalloway/Content/Texte.dat"), leise)
	schreibe(t, filepath.Join(w.v2, "TheCalloway/Neu/kopie.dat"), leise)
	schreibe(t, filepath.Join(w.v2, "Engine/leer.txt"), nil)

	alt := maxPaket
	maxPaket = 4 << 20 // mehrere Pakete erzwingen
	t.Cleanup(func() { maxPaket = alt })
	var err error
	w.p1, err = Packe(context.Background(), w.v1, t.TempDir(), nil, "0.1.0", "spiel-0.1.0", "2026-12-25", nil)
	muss(t, err)
	w.p2, err = Packe(context.Background(), w.v2, t.TempDir(), w.p1.Manifest, "0.2.0", "spiel-0.2.0", "2026-12-26", nil)
	muss(t, err)
	w.l.lege(t, "spiel-0.1.0", w.p1.Dateien, &Stand{Format: Format, Spiel: &w.p1.Stand})
	muss(t, os.Remove(filepath.Join(w.v1, "TheCalloway/Binaries/Win64/x.pdb")))
	return w
}

func (w *welt) veroeffentliche2(t *testing.T) {
	w.l.lege(t, "spiel-0.2.0", w.p2.Dateien, &Stand{Format: Format, Spiel: &w.p2.Stand})
}

func hole(t *testing.T, q *Quelle) *Manifest {
	s, err := q.Stand(context.Background())
	muss(t, err)
	m, err := q.Manifest(context.Background(), s.Spiel.Manifest)
	muss(t, err)
	return m
}

func (w *welt) installiert(t *testing.T) *Einbau {
	e := &Einbau{Ordner: filepath.Join(t.TempDir(), "The Calloway"), Quelle: w.l.quelle(t), Frei: Frei}
	_, err := e.Bringe(context.Background(), hole(t, e.Quelle), false)
	muss(t, err)
	gleichheit(t, w.v1, e.Ordner)
	return e
}

func TestInstallierenUndKleinesUpdate(t *testing.T) {
	w := neueWelt(t)
	e := w.installiert(t)
	if e.Startprogramm() != filepath.Join(e.Ordner, "TheCalloway.exe") {
		t.Fatal("Startprogramm:", e.Startprogramm())
	}
	schreibe(t, filepath.Join(e.Ordner, "TheCalloway/Eigenes/notiz.txt"), []byte("gehört dem Spieler"))
	schreibe(t, filepath.Join(w.v2, "TheCalloway/Eigenes/notiz.txt"), []byte("gehört dem Spieler"))
	w.veroeffentliche2(t)
	vorher := w.l.geladen.Load()
	m := hole(t, e.Quelle)
	verzeichnis := w.l.geladen.Load() - vorher
	umfang := e.Umfang(m)
	n, err := e.Bringe(context.Background(), m, false)
	muss(t, err)
	gleichheit(t, w.v2, e.Ordner)
	geladen := w.l.geladen.Load() - vorher - verzeichnis
	if n != 3 {
		t.Errorf("ersetzt: %d Dateien, erwartet 3", n)
	}
	if geladen > 2<<20 || geladen != umfang {
		t.Errorf("Update lud %d Bytes, angekündigt waren %d", geladen, umfang)
	}
	if n, err := e.Bringe(context.Background(), m, false); err != nil || n != 0 {
		t.Errorf("zweiter Lauf: %d, %v", n, err)
	}
	if _, err := os.Stat(filepath.Join(e.Ordner, "TheCalloway/Alt")); !os.IsNotExist(err) {
		t.Error("alter Ordner ist noch da")
	}
}

func TestPauseUndWeiter(t *testing.T) {
	w := neueWelt(t)
	e := &Einbau{Ordner: t.TempDir(), Quelle: w.l.quelle(t), Bahnen: 1}
	m := hole(t, e.Quelle)
	ctx, stopp := context.WithCancel(context.Background())
	e.Melde = func(f Fortschritt) {
		if f.Phase == "laden" && f.Fertig > 5<<20 {
			stopp()
		}
	}
	if _, err := e.Bringe(ctx, m, false); !errors.Is(err, context.Canceled) {
		t.Fatal("erwartet Abbruch, war:", err)
	}
	if e.Startprogramm() != "" || e.Installiert() != nil || e.Angefangen() == 0 {
		t.Fatal("halbes Spiel gilt als fertig")
	}
	e.Melde = nil
	vorher := w.l.geladen.Load()
	_, err := e.Bringe(context.Background(), m, false)
	muss(t, err)
	gleichheit(t, w.v1, e.Ordner)
	if g := w.l.geladen.Load() - vorher; g > 11<<20 {
		t.Errorf("nach der Pause wurde fast alles neu geladen: %d", g)
	}
}

func TestReparieren(t *testing.T) {
	w := neueWelt(t)
	e := w.installiert(t)
	pak := filepath.Join(e.Ordner, "TheCalloway/Content/Paks/spiel.pak")
	b, err := os.ReadFile(pak)
	muss(t, err)
	b[7<<20] ^= 0xff // gleiche Größe, ein Byte falsch
	schreibe(t, pak, b)
	muss(t, os.Remove(filepath.Join(e.Ordner, "TheCalloway.exe")))
	vorher := w.l.geladen.Load()
	n, err := e.Bringe(context.Background(), e.Installiert(), true)
	muss(t, err)
	gleichheit(t, w.v1, e.Ordner)
	if g := w.l.geladen.Load() - vorher; n != 2 || g > 3<<20 {
		t.Errorf("ersetzt %d, geladen %d", n, g)
	}
}

func TestStoerungen(t *testing.T) {
	w := neueWelt(t)
	paket := func(r *http.Request) bool { return strings.HasSuffix(r.URL.Path, ".paket") }
	var zahl atomic.Int64
	faelle := []struct {
		name   string
		stoere func(http.ResponseWriter, *http.Request) bool
		will   error // nil = muss trotzdem gelingen
	}{
		{"jeder dritte Abruf reißt ab", func(rw http.ResponseWriter, r *http.Request) bool {
			if paket(r) && zahl.Add(1)%3 == 0 {
				c, _, _ := rw.(http.Hijacker).Hijack()
				c.Close()
				return true
			}
			return false
		}, nil},
		{"jeder dritte Abruf 503", func(rw http.ResponseWriter, r *http.Request) bool {
			if paket(r) && zahl.Add(1)%3 == 0 {
				rw.WriteHeader(503)
				return true
			}
			return false
		}, nil},
		{"immer 503", func(rw http.ResponseWriter, r *http.Request) bool { rw.WriteHeader(503); return true }, ErrServer},
		{"zu viel los", func(rw http.ResponseWriter, r *http.Request) bool { rw.WriteHeader(429); return true }, ErrAndrang},
		{"Paket fehlt", func(rw http.ResponseWriter, r *http.Request) bool {
			if paket(r) {
				rw.WriteHeader(404)
				return true
			}
			return false
		}, ErrNichtDa},
		{"verfälschter Inhalt", func(rw http.ResponseWriter, r *http.Request) bool {
			if !paket(r) {
				return false
			}
			var ab, bis int
			fmt.Sscanf(r.Header.Get("Range"), "bytes=%d-%d", &ab, &bis)
			rw.Header().Set("Content-Range", fmt.Sprintf("bytes %d-%d/99999999", ab, bis))
			rw.WriteHeader(206)
			rw.Write(make([]byte, bis-ab+1))
			return true
		}, ErrKaputt},
		{"Server kennt keine Bereiche", func(rw http.ResponseWriter, r *http.Request) bool {
			if paket(r) {
				rw.Write([]byte("alles"))
				return true
			}
			return false
		}, ErrServer},
	}
	for _, f := range faelle {
		t.Run(f.name, func(t *testing.T) {
			w.l.setze(nil)
			e := &Einbau{Ordner: t.TempDir(), Quelle: w.l.quelle(t)}
			m := hole(t, e.Quelle)
			w.l.setze(f.stoere)
			_, err := e.Bringe(context.Background(), m, false)
			if f.will == nil {
				muss(t, err)
				gleichheit(t, w.v1, e.Ordner)
				return
			}
			if !errors.Is(err, f.will) {
				t.Fatalf("Fehler %v, erwartet %v", err, f.will)
			}
			if e.Startprogramm() != "" {
				t.Error("Spiel gilt trotz Fehler als fertig")
			}
			w.l.setze(nil) // danach muss es an derselben Stelle weitergehen
			_, err = e.Bringe(context.Background(), m, false)
			muss(t, err)
			gleichheit(t, w.v1, e.Ordner)
		})
	}
}

func TestKeinNetz(t *testing.T) {
	w := neueWelt(t)
	q := w.l.quelle(t)
	w.l.Close()
	if _, err := q.Stand(context.Background()); !errors.Is(err, ErrKeinNetz) {
		t.Fatal(err)
	}
}

// Ein Absturz mitten im Tausch: Das Spiel darf erst wieder starten, wenn der Tausch fertig ist.
func TestAbsturzBeimTausch(t *testing.T) {
	w := neueWelt(t)
	for schnitt := 0; schnitt <= 3; schnitt++ {
		w.l.lege(t, "spiel-0.1.0", w.p1.Dateien, &Stand{Format: Format, Spiel: &w.p1.Stand})
		e := w.installiert(t)
		w.veroeffentliche2(t)
		m := hole(t, e.Quelle)
		alt := e.Installiert()
		welche := e.schnellVergleich(alt, m)
		muss(t, os.MkdirAll(e.intern("neu"), 0o755))
		muss(t, e.bereite(context.Background(), m, alt, welche))
		muss(t, schreibeJSON(e.intern("tausch.json"), m))
		for _, i := range welche[:schnitt] { // so weit kam der Launcher vor dem Absturz
			d := m.Dateien[i]
			muss(t, os.MkdirAll(filepath.Dir(e.echt(d.Pfad)), 0o755))
			muss(t, os.Rename(e.neuPfad(d), e.echt(d.Pfad)))
		}
		if e.Startprogramm() != "" {
			t.Fatal("halb getauschtes Spiel ist startbar")
		}
		vorher := w.l.geladen.Load()
		muss(t, e.Vollende())
		gleichheit(t, w.v2, e.Ordner)
		if e.Installiert().Version != "0.2.0" || w.l.geladen.Load() != vorher {
			t.Fatal("Tausch nicht sauber beendet")
		}
	}
}

func TestZuWenigPlatz(t *testing.T) {
	w := neueWelt(t)
	e := &Einbau{Ordner: t.TempDir(), Quelle: w.l.quelle(t), Frei: func(string) (int64, error) { return 1 << 20, nil }}
	_, err := e.Bringe(context.Background(), hole(t, e.Quelle), false)
	var p ErrPlatz
	if !errors.As(err, &p) || p.Fehlt < 200<<20 {
		t.Fatal(err)
	}
}

func TestEntfernenLaesstFremdesLiegen(t *testing.T) {
	w := neueWelt(t)
	e := w.installiert(t)
	fremd := filepath.Join(e.Ordner, "TheCalloway/meins.txt")
	schreibe(t, fremd, []byte("bleibt"))
	muss(t, e.Entferne())
	if i := inhalt(t, e.Ordner); len(i) != 1 {
		t.Fatal(i)
	}
	muss(t, os.Remove(fremd))
	if e.Installiert() != nil {
		t.Fatal("gilt noch als installiert")
	}
}

func TestBoeseManifeste(t *testing.T) {
	w := neueWelt(t)
	for _, p := range []string{"../weg.exe", "/etc/x", "C:/x", "a/../../b", "a\\b", "", "a//b", "CON", "a/nul.txt", "a/b.", "a ", "com1.txt",
		".calloway/installiert.json", ".CALLOWAY/x", "a:strom", "x\x01y"} {
		if PfadOk(p) {
			t.Errorf("Pfad %q gilt als erlaubt", p)
		}
		roh, _ := json.Marshal(w.p1.Manifest)
		m := &Manifest{}
		muss(t, json.Unmarshal(roh, m))
		m.Dateien[0].Pfad = p
		roh, _ = json.Marshal(m)
		if _, err := LiesManifest(roh); !errors.Is(err, ErrUnecht) {
			t.Errorf("Manifest mit Pfad %q angenommen", p)
		}
	}
	for name, aendere := range map[string]func(*Manifest){
		"Stück außerhalb": func(m *Manifest) { m.Stuecke[0].Ab = 1 << 40 },
		"riesiges Stück":  func(m *Manifest) { m.Stuecke[0].Groesse = 1 << 40 },
		"falsche Nummer":  func(m *Manifest) { m.Dateien[1].Stuecke = []int{99999} },
		"falsche Größe":   func(m *Manifest) { m.Dateien[0].Groesse++ },
		"Tag mit Pfad":    func(m *Manifest) { m.Pakete[0].Tag = "../../x" },
		"doppelte Datei":  func(m *Manifest) { m.Dateien[1].Pfad = strings.ToUpper(m.Dateien[0].Pfad) },
		"Start fehlt":     func(m *Manifest) { m.Start = "cmd.exe" },
	} {
		roh, _ := json.Marshal(w.p1.Manifest)
		m := &Manifest{}
		muss(t, json.Unmarshal(roh, m))
		aendere(m)
		roh, _ = json.Marshal(m)
		if _, err := LiesManifest(roh); !errors.Is(err, ErrUnecht) {
			t.Errorf("%s: angenommen", name)
		}
	}
}

func TestAdressen(t *testing.T) {
	for a, ok := range map[string]bool{"https://github.com/a/b": true, "https://github.com/a/b.git": true, "http://127.0.0.1:80": true,
		"http://github.com/a/b": false, "file:///etc": false, "https://x@github.com/a": false, "": false} {
		if _, err := NeueQuelle(a); (err == nil) != ok {
			t.Errorf("%q: %v", a, err)
		}
	}
}

func TestVersionen(t *testing.T) {
	for _, f := range []struct {
		a, b string
		neu  bool
	}{{"0.10.0", "0.9.9", true}, {"0.1.0", "0.1.0", false}, {"0.1.0", "0.2.0", false}, {"1.0.0", "0.0.0-dev", true}, {"quatsch", "0.1.0", false}, {"1.0", "0.1.0", false}} {
		if Neuer(f.a, f.b) != f.neu {
			t.Errorf("Neuer(%s, %s)", f.a, f.b)
		}
	}
}

func TestTempo(t *testing.T) {
	w := neueWelt(t)
	q := w.l.quelle(t)
	q.Tempo(4 << 20)
	start := time.Now()
	_, err := q.Bereich(context.Background(), w.p1.Manifest.Pakete[0], 0, 2<<20, nil)
	muss(t, err)
	if d := time.Since(start); d < 400*time.Millisecond || d > 3*time.Second {
		t.Errorf("2 MB bei 4 MB/s dauerten %v", d)
	}
}
