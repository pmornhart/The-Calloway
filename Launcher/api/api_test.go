package api

import (
	"archive/zip"
	"bytes"
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"math/rand"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"sync"
	"sync/atomic"
	"testing"
	"time"

	"calloway-launcher/spiel"
)

type fenster struct {
	mu       sync.Mutex
	hinweise []string
	ende     chan WerkstattEnde
	zeilen   strings.Builder
	ordner   string
	neu      atomic.Bool
	zu       atomic.Bool
}

func (f *fenster) Melde(n string, d any) {
	f.mu.Lock()
	defer f.mu.Unlock()
	b, _ := json.Marshal(d)
	switch n {
	case "hinweis":
		f.hinweise = append(f.hinweise, string(b))
	case "werkstatt_zeilen":
		f.zeilen.Write(b)
	case "werkstatt_ende":
		f.ende <- d.(WerkstattEnde)
	}
}
func (f *fenster) hat(s string) bool {
	f.mu.Lock()
	defer f.mu.Unlock()
	return strings.Contains(strings.Join(f.hinweise, "\n"), s)
}
func (f *fenster) WaehleOrdner(string, string) (string, error) { return f.ordner, nil }
func (f *fenster) Oeffne(string) error                         { return nil }
func (f *fenster) Verkleinern()                                {}
func (f *fenster) NachVorn()                                   {}
func (f *fenster) Schliessen()                                 { f.zu.Store(true) }
func (f *fenster) Verknuepfung() error                         { return nil }
func (f *fenster) StarteNeu(string) error                      { f.neu.Store(true); return nil }

type probe struct {
	*Api
	f       *fenster
	lager   string
	aus     atomic.Bool
	langsam atomic.Bool
	st      spiel.Stand
	alt     *spiel.Manifest
	start   []byte
	t       *testing.T
}

func neu(t *testing.T) *probe {
	p := &probe{f: &fenster{ende: make(chan WerkstattEnde, 1)}, lager: t.TempDir(), t: t, st: spiel.Stand{Format: spiel.Format}}
	p.start = []byte("#!/bin/sh\nsleep 4\n")
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if p.aus.Load() { // Verbindung kappen wie bei gezogenem Stecker
			c, _, _ := w.(http.Hijacker).Hijack()
			c.Close()
			return
		}
		if p.langsam.Load() && strings.HasSuffix(r.URL.Path, ".bin") {
			time.Sleep(150 * time.Millisecond)
		}
		n := strings.TrimPrefix(r.URL.Path, "/releases/")
		n = strings.Replace(n, "latest/download/", "download/latest/", 1)
		http.ServeFile(w, r, filepath.Join(p.lager, filepath.FromSlash(strings.TrimPrefix(n, "download/"))))
	}))
	t.Cleanup(srv.Close)
	d := t.TempDir()
	a, err := Neu(Aufbau{Version: "1.0.0", Daten: filepath.Join(d, "daten"), Spielstaende: filepath.Join(d, "staende"),
		SpielOrdner: filepath.Join(d, "Spiel"), Quelle: srv.URL, Umgebung: p.f, NetzPause: 300 * time.Millisecond})
	if err != nil {
		t.Fatal(err)
	}
	a.q.Warten, a.q.Versuche = time.Millisecond, 2
	p.Api = a
	t.Cleanup(a.beenden)
	return p
}

func (p *probe) schreibe(pfad string, b []byte) {
	p.t.Helper()
	if err := os.MkdirAll(filepath.Dir(pfad), 0o755); err != nil {
		p.t.Fatal(err)
	}
	if err := os.WriteFile(pfad, b, 0o755); err != nil {
		p.t.Fatal(err)
	}
}

func (p *probe) legeStand() {
	b, _ := json.Marshal(p.st)
	p.schreibe(filepath.Join(p.lager, "latest", "stand.json"), b)
}

func (p *probe) gibHeraus(version string, seed int64) {
	p.t.Helper()
	d := p.t.TempDir()
	b := make([]byte, 3<<20)
	rand.New(rand.NewSource(seed)).Read(b)
	p.schreibe(filepath.Join(d, "TheCalloway.exe"), p.start)
	p.schreibe(filepath.Join(d, "daten.pak"), b)
	g, err := spiel.Packe(context.Background(), d, p.t.TempDir(), p.alt, version, "spiel-"+version, "2026-12-25", nil)
	if err != nil {
		p.t.Fatal(err)
	}
	for _, f := range g.Dateien {
		b, _ := os.ReadFile(f)
		p.schreibe(filepath.Join(p.lager, "spiel-"+version, filepath.Base(f)), b)
	}
	p.alt, p.st.Spiel = g.Manifest, &g.Stand
	p.st.Neuigkeiten = append([]spiel.Neuigkeit{{Datum: "2026-12-25", Titel: "Fassung " + version, Text: []string{"x"}}}, p.st.Neuigkeiten...)
	p.legeStand()
}

func (p *probe) warte(lage string) Zustand {
	p.t.Helper()
	for ende := time.Now().Add(20 * time.Second); time.Now().Before(ende); time.Sleep(5 * time.Millisecond) {
		p.mu.Lock()
		z, frei := p.z, p.stop == nil
		p.mu.Unlock()
		if z.Lage == lage && (frei || lage == "laeuft" || strings.HasPrefix(lage, "laden")) {
			return z
		}
	}
	p.mu.Lock()
	defer p.mu.Unlock()
	p.t.Fatalf("Lage ist %q (%+v), erwartet %q", p.z.Lage, p.z.Fehler, lage)
	return Zustand{}
}

func TestVonLeerBisUpdate(t *testing.T) {
	p := neu(t)
	p.Bereit()
	p.warte("nichts_da")
	p.gibHeraus("0.1.0", 1)
	p.Suche()
	z := p.warte("nicht_installiert")
	if z.UpdateGroesse < 3<<20 || z.Neueste != "0.1.0" || len(z.Neuigkeiten) != 1 {
		t.Fatalf("%+v", z)
	}
	p.Lade()
	if z = p.warte("bereit"); z.Installiert != "0.1.0" || !p.f.hat("installiert") {
		t.Fatalf("%+v", z)
	}
	p.schreibe(filepath.Join(p.a.Spielstaende, "eins.sav"), []byte("mein Stand"))
	p.gibHeraus("0.2.0", 2)
	p.Suche() // lädt von selbst
	for i := 0; i < 2000 && p.einbau().Installiert().Version != "0.2.0"; i++ {
		time.Sleep(5 * time.Millisecond)
	}
	if z = p.warte("bereit"); z.Installiert != "0.2.0" || !p.f.hat("gesichert") {
		t.Fatalf("%+v", z)
	}
	s := p.Sicherungen()
	if len(s) != 1 || s[0].Version != "0.1.0" {
		t.Fatalf("%+v", s)
	}
	p.schreibe(filepath.Join(p.a.Spielstaende, "eins.sav"), []byte("neuer"))
	if err := p.HoleZurueck(s[0].Name); err != nil {
		t.Fatal(err)
	}
	if b, _ := os.ReadFile(filepath.Join(p.a.Spielstaende, "eins.sav")); string(b) != "mein Stand" {
		t.Fatalf("%q", b)
	}
	if len(p.Sicherungen()) != 2 { // der Stand von eben ist auch noch da
		t.Fatal(p.Sicherungen())
	}
	if p.HoleZurueck("../../etc") == nil {
		t.Fatal("fremder Name erlaubt")
	}
	p.Entferne()
	p.warte("nicht_installiert")
	if _, err := os.Stat(filepath.Join(p.a.Spielstaende, "eins.sav")); err != nil {
		t.Fatal("Spielstand ist weg")
	}
}

func TestAutoUpdateAus(t *testing.T) {
	p := neu(t)
	p.gibHeraus("0.1.0", 1)
	p.Bereit()
	p.warte("nicht_installiert")
	p.Lade()
	p.warte("bereit")
	e := p.Einstellung()
	e.AutoUpdate = false
	p.Stelle(e)
	p.gibHeraus("0.2.0", 2)
	p.Suche()
	if z := p.warte("update_da"); z.Installiert != "0.1.0" || z.UpdateGroesse == 0 {
		t.Fatalf("%+v", z)
	}
}

func TestPauseWeiterVerwerfen(t *testing.T) {
	p := neu(t)
	p.gibHeraus("0.1.0", 1)
	p.Bereit()
	p.warte("nicht_installiert")
	p.q.Tempo(1 << 20)
	p.Lade()
	for {
		if z := p.warte("laden_neu"); z.Fertig > 0 {
			break
		}
		time.Sleep(time.Millisecond)
	}
	p.Pause()
	if z := p.warte("pausiert"); z.Angefangen == 0 {
		t.Fatalf("%+v", z)
	}
	p.Suche() // auch nach einem Neustart: weitermachen anbieten
	p.warte("pausiert")
	p.Verwirf()
	p.warte("nicht_installiert")
	p.q.Tempo(0)
	p.Lade()
	p.warte("bereit")
}

func TestOhneNetz(t *testing.T) {
	p := neu(t)
	p.gibHeraus("0.1.0", 1)
	p.aus.Store(true)
	p.Bereit()
	p.warte("kein_netz")
	p.aus.Store(false) // kommt von selbst wieder
	p.warte("nicht_installiert")
	p.Lade()
	p.warte("bereit")
	p.aus.Store(true)
	p.Suche()
	if z := p.warte("kein_netz_spiel"); z.Installiert != "0.1.0" || len(z.Neuigkeiten) != 1 {
		t.Fatalf("%+v", z)
	}
	p.aus.Store(false)
	p.warte("bereit")
}

func TestSpielen(t *testing.T) {
	if runtime.GOOS == "windows" {
		t.Skip("braucht ein echtes Programm")
	}
	p := neu(t)
	p.gibHeraus("0.1.0", 1)
	p.Bereit()
	p.warte("nicht_installiert")
	p.Lade()
	p.warte("bereit")
	exe := p.einbau().Startprogramm()
	if exe == "" {
		t.Fatal("kein Startprogramm")
	}
	_ = os.Chmod(exe, 0o755)
	p.Spiele()
	p.warte("laeuft")
	if p.Repariere() || p.HoleZurueck("2026-12-25_10-00-00_vor-0.1.0") == nil {
		t.Fatal("während das Spiel läuft, darf nichts geändert werden")
	}
	p.warte("bereit")
	_ = os.WriteFile(exe, []byte("#!/bin/sh\nexit 3\n"), 0o755)
	p.Spiele()
	if z := p.warte("fehler"); z.Fehler.Art != "absturz" {
		t.Fatal(z.Fehler)
	}
	p.Repariere()
	p.warte("bereit")
	if !p.f.hat("repariert") {
		t.Fatal(p.f.hinweise)
	}
}

func TestSelbstUpdate(t *testing.T) {
	p := neu(t)
	exe := filepath.Join(t.TempDir(), "launcher.exe")
	p.schreibe(exe, []byte("alt"))
	p.a.Programm = exe
	neu := bytes.Repeat([]byte("neu"), 1000)
	h := sha256.Sum256(neu)
	p.schreibe(filepath.Join(p.lager, "launcher-v1.1.0", "Launcher.exe"), neu)
	ver := spiel.Verweis{Tag: "launcher-v1.1.0", Name: "Launcher.exe", Groesse: int64(len(neu)), SHA256: strings.Repeat("0", 64)}
	p.st.Launcher = &spiel.LauncherStand{Version: "1.1.0", Datei: ver}
	p.legeStand()
	p.Bereit() // falsche Prüfsumme: ablehnen
	p.warte("nichts_da")
	if b, _ := os.ReadFile(exe); string(b) != "alt" || p.f.neu.Load() || !p.f.hat("launcherAlt") {
		t.Fatal("falsche Datei übernommen")
	}
	p.st.Launcher.Datei.SHA256 = hex.EncodeToString(h[:])
	p.legeStand()
	p.Suche()
	for i := 0; i < 1000 && !p.f.zu.Load(); i++ {
		time.Sleep(5 * time.Millisecond)
	}
	if b, _ := os.ReadFile(exe); !bytes.Equal(b, neu) || !p.f.neu.Load() {
		t.Fatal("nicht getauscht")
	}
	p.warteAufEnde()
	p.f.neu.Store(false)
	p.Suche() // läuft immer noch die alte Fassung, nicht im Kreis drehen
	p.warte("nichts_da")
	if p.f.neu.Load() {
		t.Fatal("dreht sich im Kreis")
	}
	p.f.zu.Store(false)
	p.Aktualisiere() // auf Knopfdruck darf er es noch einmal versuchen
	for i := 0; i < 1000 && !p.f.zu.Load(); i++ {
		time.Sleep(5 * time.Millisecond)
	}
	if !p.f.neu.Load() {
		t.Fatal("der Knopf tut nichts")
	}
}

func TestOrdnerwahl(t *testing.T) {
	p := neu(t)
	voll := t.TempDir()
	p.schreibe(filepath.Join(voll, "Urlaub.jpg"), []byte("x"))
	p.f.ordner = voll
	if o, _ := p.WaehleOrdner(); o.Ordner != filepath.Join(voll, "The Calloway") {
		t.Fatal(o)
	}
	p.f.ordner = t.TempDir()
	if o, _ := p.WaehleOrdner(); o.Ordner != p.f.ordner || o.Frei == 0 {
		t.Fatal(o)
	}
	if p.Installiere("relativ", false) == nil {
		t.Fatal("relativer Ordner erlaubt")
	}
}

func TestWerkstatt(t *testing.T) {
	p := neu(t)
	if p.WerkstattStart("paket", Ausgabe{}) == nil {
		t.Fatal("ohne Projekt gestartet")
	}
	pr := t.TempDir()
	p.f.ordner = pr
	if ok, _ := p.WaehleProjekt(); ok {
		t.Fatal("leerer Ordner als Projekt erkannt")
	}
	p.schreibe(filepath.Join(pr, "TheCalloway.uproject"), nil)
	p.schreibe(filepath.Join(pr, "Skripte", "Calloway.ps1"), nil)
	if ok, err := p.WaehleProjekt(); !ok {
		t.Fatal(err)
	}
	for _, a := range []Ausgabe{{Version: "1", Titel: "x"}, {Version: "0.1.0"}, {Version: "0.1.0", Titel: "x"}} { // Quelle ist hier nicht GitHub
		if err := p.WerkstattStart("veroeffentlichen", a); err != nil {
			t.Fatal(err)
		}
		if e := <-p.f.ende; e.Ok || e.Text == "" {
			t.Fatalf("%+v", e)
		}
		p.wartWerkstatt()
	}
	if p.WerkstattStart("format C:", Ausgabe{}) == nil {
		t.Fatal("unbekannter Schritt gestartet")
	}
}

func (p *probe) wartWerkstatt() {
	for i := 0; i < 1000; i++ {
		p.werk.mu.Lock()
		frei := p.werk.stop == nil
		p.werk.mu.Unlock()
		if frei {
			return
		}
		time.Sleep(time.Millisecond)
	}
}

func TestBerichtOhneNamen(t *testing.T) {
	p := neu(t)
	h, _ := os.UserHomeDir()
	p.protokoll("Ordner %s/Spiele", h)
	if b := p.Bericht(); strings.Contains(b, h) || !strings.Contains(b, "1.0.0") {
		t.Fatal(b)
	}
}

// Der Weg ohne Veröffentlichung: Quellcode da, bauen, spielen, neue Fassung bauen.
func TestEigenesSpiel(t *testing.T) {
	if runtime.GOOS == "windows" {
		t.Skip("braucht ein nachgebautes powershell.exe")
	}
	pr := filepath.Join(t.TempDir(), "Bau")
	alt := t.TempDir()
	p := neu(t)
	p.schreibe(filepath.Join(alt, "TheCalloway.uproject"), nil)
	p.schreibe(filepath.Join(alt, "Skripte", "Calloway.ps1"), nil)
	quelle := func(v string) {
		p.schreibe(filepath.Join(p.lager, "raw", "main", "Config", "DefaultGame.ini"), []byte("[x]\r\nProjectVersion="+v+"\r\n"))
	}
	quelle("0.2.0")
	d := t.TempDir()
	q := p.a.Quelle
	// Einstellungen von 0.2.0: Der alte Ordner darf ruhig noch da sein, benutzt wird er nicht mehr.
	b0, _ := json.Marshal(Einstellungen{Projekt: alt})
	p.schreibe(filepath.Join(d, "daten", "einstellungen.json"), b0)
	a, err := Neu(Aufbau{Version: "1.0.0", Daten: filepath.Join(d, "daten"), SpielOrdner: filepath.Join(d, "Spiel"),
		Bauordner: pr, Quelle: q, Umgebung: p.f, NetzPause: time.Millisecond, BauPause: 300 * time.Millisecond})
	if err != nil {
		t.Fatal(err)
	}
	a.Stelle(Einstellungen{BeimStart: "offen"}) // zuerst alles von Hand
	a.q.Warten, a.q.Versuche = time.Millisecond, 2
	t.Cleanup(a.beenden)
	p.Api = a
	lage := func(soll string) {
		t.Helper()
		for i := 0; i < 1000; i++ {
			a.mu.Lock()
			l := a.z.Lage
			a.mu.Unlock()
			if l == soll {
				a.warteAufEnde()
				return
			}
			time.Sleep(5 * time.Millisecond)
		}
		t.Fatalf("Lage %q statt %q", a.z.Lage, soll)
	}
	if a.Einstellung().Projekt != pr {
		t.Fatalf("baut noch in %q", a.Einstellung().Projekt)
	}
	a.Suche()
	lage("bauen")
	archiv := func(namen ...string) {
		var b bytes.Buffer
		z := zip.NewWriter(&b)
		for _, n := range namen {
			w, _ := z.Create(n)
			_, _ = w.Write([]byte("x"))
		}
		_ = z.Close()
		p.schreibe(filepath.Join(p.lager, "archive", "refs", "heads", "main.zip"), b.Bytes())
	}
	for _, namen := range [][]string{{"spiel-main/liesmich.txt"}, {"spiel-main/TheCalloway.uproject", "spiel-main/Skripte/Calloway.ps1", "spiel-main/../../boese.txt"}} {
		archiv(namen...)
		if err := a.WerkstattStart("bauen", Ausgabe{}); err != nil {
			t.Fatal(err)
		}
		if e := <-p.f.ende; e.Ok || e.Text == "" {
			t.Fatalf("schlechtes Archiv angenommen: %+v", e)
		}
		p.wartWerkstatt()
		if _, err := os.Stat(pr); err == nil {
			t.Fatal("halber Ordner blieb liegen")
		}
	}
	archiv("spiel-main/", "spiel-main/TheCalloway.uproject", "spiel-main/Skripte/Calloway.ps1", "spiel-main/Rohdaten/a.txt")

	// powershell.exe nachbauen: merkt sich die Skripte und legt mit Direkt.ps1 ein Spiel ab
	bin := t.TempDir()
	t.Setenv("PATH", bin+string(os.PathListSeparator)+os.Getenv("PATH"))
	ps := func(v, code string) {
		p.schreibe(filepath.Join(bin, "powershell.exe"), []byte(`#!/bin/sh
basename "$5" >> liste.txt; echo "=== $(basename "$5") ==="; [ `+code+` = 0 ] || exit `+code+`
Z="${CALLOWAY_PAKET:-Paket}"; case "$5" in *Direkt.ps1) mkdir -p "$Z/Windows"; printf '#!/bin/sh\ntouch "`+pr+`/gespielt"\nsleep 4\n' > $Z/Windows/TheCalloway.exe; chmod +x $Z/Windows/TheCalloway.exe; echo `+v+` > $Z/version.txt;; esac
`))
	}
	ps("0.2.0", "3")
	if err := a.WerkstattStart("bauen", Ausgabe{}); err != nil {
		t.Fatal(err)
	}
	if e := <-p.f.ende; e.Ok {
		t.Fatal("Fehler im Skript nicht bemerkt")
	}
	lage("fehler")
	if a.z.Fehler.Art != "bau" {
		t.Fatal(a.z.Fehler.Art)
	}
	if b, _ := os.ReadFile(filepath.Join(pr, "liste.txt")); string(b) != "Direkt.ps1\n" {
		t.Fatalf("nach dem Fehler weitergemacht: %s", b)
	}
	ps("0.2.0", "0")
	p.wartWerkstatt()
	if err := a.WerkstattStart("bauen", Ausgabe{}); err != nil {
		t.Fatal(err)
	}
	lage("baut")
	if e := <-p.f.ende; !e.Ok {
		t.Fatalf("%+v", e)
	}
	lage("bereit")
	if !a.z.Eigen || a.z.Installiert != "0.2.0" {
		t.Fatalf("%+v", a.z)
	}
	a.Spiele()
	lage("laeuft")
	lage("bereit")
	if _, err := os.Stat(filepath.Join(pr, "gespielt")); err != nil {
		t.Fatal(err)
	}
	quelle("0.3.0")
	a.Suche()
	lage("neu_bauen")
	if a.z.Neueste != "0.3.0" {
		t.Fatal(a.z.Neueste)
	}
	// Update: Der Launcher lädt selbst, gibt die Datei weiter und bringt zuerst die neuen Skripte mit.
	archiv("spiel-main/TheCalloway.uproject", "spiel-main/Skripte/Calloway.ps1", "spiel-main/Skripte/Update.ps1", "spiel-main/Skripte/unter/fremd.ps1")
	p.schreibe(filepath.Join(p.lager, "api", "baum"), []byte(`{"tree":[{"size":1000},{"size":3000},{}]}`))
	if n := a.q.Umfang(context.Background()); n != 3560 {
		t.Fatal(n)
	}
	_ = os.Remove(filepath.Join(pr, "liste.txt"))
	ps("0.3.0", `$(test -s "$CALLOWAY_ZIP" && test -f Skripte/Update.ps1; echo $?)`)
	p.wartWerkstatt()
	if err := a.WerkstattStart("bauen", Ausgabe{}); err != nil {
		t.Fatal(err)
	}
	if e := <-p.f.ende; !e.Ok {
		t.Fatalf("%+v", e)
	}
	lage("bereit")
	if b, _ := os.ReadFile(filepath.Join(pr, "liste.txt")); string(b) != "Update.ps1\nDirekt.ps1\n" || a.z.Installiert != "0.3.0" {
		t.Fatalf("%s %+v", b, a.z)
	}
	if _, err := os.Stat(filepath.Join(d, "daten", "quellcode.zip")); err == nil {
		t.Fatal("ZIP blieb liegen")
	}
	if _, err := os.Stat(filepath.Join(d, "daten", "bauzeiten.json")); err != nil {
		t.Fatal("Bauzeiten nicht gemerkt")
	}
	// Von selbst bauen: Wer spielt, hält den Bau an, danach geht er weiter. Das alte Spiel bleibt bis zuletzt da.
	quelle("0.3.1")
	a.Stelle(Einstellungen{BeimStart: "offen", AutoUpdate: true})
	langsam := "$(sleep 2; test ! -e Paket.neu/Windows; echo $?)"
	ps("0.3.1", langsam)
	a.Suche()
	lage("neu_bauen")
	if !a.z.VonSelbst {
		t.Fatal("nicht geplant")
	}
	lage("baut")
	if a.z.Installiert != "0.3.0" {
		t.Fatal(a.z.Installiert)
	}
	if !a.Spiele() {
		t.Fatal("Spielen ging beim Bauen nicht")
	}
	if e := <-p.f.ende; !e.Abgebrochen {
		t.Fatalf("%+v", e)
	}
	lage("laeuft")
	lage("neu_bauen")
	lage("baut")
	if e := <-p.f.ende; !e.Ok {
		t.Fatalf("%+v", e)
	}
	lage("bereit")
	if a.z.Installiert != "0.3.1" {
		t.Fatal(a.z.Installiert)
	}
	for _, o := range []string{"Paket.neu", "Paket.alt"} {
		if _, err := os.Stat(filepath.Join(pr, o)); err == nil {
			t.Fatal(o + " blieb liegen")
		}
	}
	// Schlägt es fehl, versucht er dieselbe Version nicht von selbst noch einmal. Das alte Spiel bleibt.
	quelle("0.3.2")
	ps("0.3.2", "3")
	a.Suche()
	lage("neu_bauen")
	if e := <-p.f.ende; e.Ok || e.Abgebrochen {
		t.Fatalf("%+v", e)
	}
	lage("fehler")
	a.Suche()
	lage("neu_bauen")
	if a.z.VonSelbst || a.z.Installiert != "0.3.1" {
		t.Fatalf("%+v", a.z)
	}
	// Der Knopf „Update“ mitten im Bau: Der neue Launcher wartet erst, dann hält der Bau an und geht nach dem Neustart weiter.
	exeL := filepath.Join(t.TempDir(), "launcher.exe")
	p.schreibe(exeL, []byte("alt"))
	inhalt := []byte("neuer Launcher")
	summe := sha256.Sum256(inhalt)
	p.schreibe(filepath.Join(p.lager, "launcher-v9.0.0", "Launcher.exe"), inhalt)
	p.st.Launcher = &spiel.LauncherStand{Version: "9.0.0", Datei: spiel.Verweis{Tag: "launcher-v9.0.0", Name: "Launcher.exe", Groesse: int64(len(inhalt)), SHA256: hex.EncodeToString(summe[:])}}
	ps("0.3.2", langsam)
	if err := a.WerkstattStart("bauen", Ausgabe{}); err != nil {
		t.Fatal(err)
	}
	lage("baut")
	p.legeStand()
	a.a.Programm = exeL
	wartet := func() string { a.mu.Lock(); defer a.mu.Unlock(); return a.z.LauncherNeu }
	a.Suche()
	for i := 0; i < 400 && wartet() == ""; i++ {
		time.Sleep(5 * time.Millisecond)
	}
	if wartet() != "9.0.0" || p.f.neu.Load() {
		t.Fatal("mitten im Bau neu gestartet oder nichts gesagt")
	}
	a.warteAufEnde()
	a.Aktualisiere()
	if e := <-p.f.ende; !e.Abgebrochen {
		t.Fatalf("%+v", e)
	}
	a.warteAufEnde()
	if !p.f.neu.Load() || !a.Einstellung().BauWeiter {
		t.Fatal("kein neuer Launcher oder Bau vergessen")
	}
	a.a.Programm, p.st.Launcher = "", nil
	p.legeStand()
	a.aendere(func(e *Einstellungen) { e.BauGeholt = "0.3.2" })
	_ = os.Remove(filepath.Join(pr, "liste.txt"))
	a.Bereit()
	if e := <-p.f.ende; !e.Ok {
		t.Fatalf("Bau ging nicht weiter: %+v", e)
	}
	if b, _ := os.ReadFile(filepath.Join(pr, "liste.txt")); string(b) != "Direkt.ps1\n" {
		t.Fatal("beim Weiterbauen noch einmal geladen")
	}
	lage("bereit")
	// Von Hand abgebrochen heißt: in Ruhe lassen.
	quelle("0.3.3")
	ps("0.3.3", langsam)
	a.Suche()
	lage("baut")
	a.WerkstattStopp()
	if e := <-p.f.ende; !e.Abgebrochen {
		t.Fatalf("%+v", e)
	}
	lage("neu_bauen")
	if a.z.VonSelbst {
		t.Fatal("fängt trotz Abbruch wieder an")
	}
	p.aus.Store(true)
	a.Suche()
	lage("kein_netz_spiel")
	p.aus.Store(false)
	// Wird eine neuere Fassung veröffentlicht, gilt der normale Weg.
	p.gibHeraus("0.4.0", 4)
	a.Suche()
	lage("nicht_installiert")
}
