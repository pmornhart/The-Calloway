package api

import (
	"encoding/json"
	"fmt"
	"io"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"runtime"
	"strings"
	"sync"
	"testing"
	"time"

	"calloway-launcher/github"
	"calloway-launcher/spiel"
)

// Der ganze Weg: Philips Launcher packt und lädt hoch, der Launcher eines Freundes ohne Unreal lädt fertig herunter und spielt.
func TestFuerFreunde(t *testing.T) {
	if runtime.GOOS == "windows" {
		t.Skip("braucht ein nachgebautes powershell.exe")
	}
	p, freund := neu(t), neu(t)
	freund.lager = p.lager
	pr := t.TempDir()
	p.schreibe(filepath.Join(pr, "TheCalloway.uproject"), nil)
	p.schreibe(filepath.Join(pr, "Skripte", "Calloway.ps1"), nil)
	p.f.ordner = pr
	if ok, err := p.WaehleProjekt(); !ok {
		t.Fatal(err)
	}
	quelle := func(v string) {
		p.schreibe(filepath.Join(p.lager, "raw", "main", "Config", "DefaultGame.ini"), []byte("[x]\nProjectVersion="+v+"\n"))
	}
	quelle("0.6.0")
	p.schreibe(filepath.Join(p.lager, "raw", "main", "Doku", "neuigkeiten.json"), []byte(`[{"art":"spiel","version":"0.7.0","datum":"2027-01-01","titel":"Noch nicht da"},
		{"art":"spiel","version":"0.6.0","datum":"2026-12-29","titel":"Autos knacken","text":["Eins","Zwei"]}, {"art":"launcher","version":"9.0.0","datum":"2027-01-01","titel":"Auch nicht"}]`))
	p.st.Launcher = nil
	p.legeStand()
	p.schreibe(filepath.Join(p.lager, "latest", spiel.SetupName), []byte("setup"))

	// Nachbau von GitHub: Was hochgeladen und freigegeben ist, liegt danach dort, wo die Launcher suchen.
	var mu sync.Mutex
	recht, kaputt, rel, hoch := false, false, map[string]any{}, map[string][]byte{}
	var srv *httptest.Server
	srv = httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		mu.Lock()
		defer mu.Unlock()
		pfad := strings.TrimPrefix(r.URL.Path, "/repos/a/b")
		switch {
		case r.Method == "GET" && pfad == "":
			fmt.Fprintf(w, `{"permissions":{"push":%v}}`, recht)
		case r.Method == "GET" && pfad == "/releases", r.Method == "GET":
			fmt.Fprint(w, "[]")
		case r.Method == "POST" && pfad == "/releases":
			rel, hoch = map[string]any{}, map[string][]byte{}
			_ = json.NewDecoder(r.Body).Decode(&rel)
			rel["id"], rel["upload_url"] = 1, srv.URL+"/hoch{?name}"
			_ = json.NewEncoder(w).Encode(rel)
		case r.URL.Path == "/hoch":
			b, _ := io.ReadAll(r.Body)
			if kaputt {
				w.WriteHeader(403)
				return
			}
			hoch[r.URL.Query().Get("name")] = b
			fmt.Fprintf(w, `{"id":1,"size":%d}`, len(b))
		case r.Method == "PATCH":
			for n, b := range hoch {
				p.schreibe(filepath.Join(p.lager, fmt.Sprint(rel["tag_name"]), n), b)
			}
			_ = os.RemoveAll(filepath.Join(p.lager, "latest"))
			for n, b := range hoch {
				p.schreibe(filepath.Join(p.lager, "latest", n), b)
			}
			fmt.Fprint(w, `{"html_url":"x"}`)
		}
	}))
	t.Cleanup(srv.Close)
	p.a.Haus = &github.Haus{Api: srv.URL, Repo: "a/b", Token: "t", Warten: time.Microsecond}

	bin := t.TempDir()
	t.Setenv("PATH", bin+string(os.PathListSeparator)+os.Getenv("PATH"))
	heim := "/home/Erika"
	t.Setenv("HOME", heim)
	ps := func(v string) {
		p.schreibe(filepath.Join(bin, "powershell.exe"), []byte(`#!/bin/sh
basename "$5" >> liste.txt
case "$5" in *Paket.ps1) Z="$CALLOWAY_PAKET"; mkdir -p "$Z/Windows"; printf '#!/bin/sh\n# C:\\Users\\Erika\\Bau `+v+`\nsleep 4\n' > $Z/Windows/TheCalloway.exe; echo `+v+` > $Z/version.txt;; esac
`))
	}
	ps("0.6.0")
	lauf := func() WerkstattEnde {
		t.Helper()
		if err := p.WerkstattStart("freunde", Ausgabe{}); err != nil {
			t.Fatal(err)
		}
		e := <-p.f.ende
		p.wartWerkstatt()
		p.warteAufEnde()
		return e
	}
	liste := func() string { b, _ := os.ReadFile(filepath.Join(pr, "liste.txt")); return string(b) }
	if e := lauf(); e.Ok || liste() != "" {
		t.Fatalf("ohne Schreibrecht lange gepackt: %+v %s", e, liste())
	}
	recht, kaputt = true, true
	if e := lauf(); e.Ok || liste() != "Update.ps1\nPaket.ps1\n" {
		t.Fatalf("%+v %s", e, liste())
	}
	kaputt = false
	if e := lauf(); !e.Ok || liste() != "Update.ps1\nPaket.ps1\n" { // nur noch hochladen, nicht noch einmal packen
		t.Fatalf("%+v %s", e, liste())
	}
	if b, _ := os.ReadFile(filepath.Join(p.lager, "latest", spiel.SetupName)); string(b) != "setup" {
		t.Fatal("der feste Link zum Setup läuft ins Leere")
	}
	if e := lauf(); e.Ok || !strings.Contains(e.Text, "schon") {
		t.Fatalf("dieselbe Version noch einmal: %+v", e)
	}

	hole := func(v string) {
		t.Helper()
		freund.Suche()
		freund.warteAufEnde()
		if err := freund.Installiere(freund.a.SpielOrdner, false); err != nil {
			t.Fatal(err)
		}
		freund.warteAufEnde()
		if m := freund.einbau().Installiert(); m == nil || m.Version != v {
			t.Fatalf("%+v %+v", m, freund.z)
		}
		b, _ := os.ReadFile(filepath.Join(freund.a.SpielOrdner, "TheCalloway.exe"))
		if strings.Contains(string(b), "Erika") || !strings.Contains(string(b), `Users\xxxxx\Bau `+v) {
			t.Fatalf("%q", b)
		}
	}
	if s := fmt.Sprint(rel["body"]); !strings.Contains(s, "Autos knacken") || !strings.Contains(s, "Zwei") {
		t.Fatalf("auf GitHub steht nicht, was neu ist: %q", s)
	}
	hole("0.6.0")
	if n := freund.z.Neuigkeiten; len(n) != 1 || n[0].Titel != "Autos knacken" || len(n[0].Text) != 2 {
		t.Fatalf("Neuigkeiten: %+v", n)
	}
	// Ältere Launcher lesen nur die stand.json
	if b, _ := os.ReadFile(filepath.Join(p.lager, "latest", "stand.json")); !strings.Contains(string(b), "Autos knacken") || strings.Contains(string(b), "Noch nicht da") || strings.Contains(string(b), "Auch nicht") {
		t.Fatalf("stand.json: %s", b)
	}

	// Die nächste Version geht von selbst hoch, sobald sie hier spielbar ist. Ohne Schreibrecht passiert nichts.
	quelle("0.6.1")
	ps("0.6.1")
	p.a.BauPause = 50 * time.Millisecond
	p.aendere(func(e *Einstellungen) { e.HochVersuch = "" })
	p.schreibe(filepath.Join(pr, "Paket", "version.txt"), []byte("0.6.1"))
	mu.Lock()
	recht = false
	mu.Unlock()
	p.Suche()
	select {
	case e := <-p.f.ende:
		t.Fatalf("ohne Schreibrecht gepackt: %+v", e)
	case <-time.After(400 * time.Millisecond):
	}
	mu.Lock()
	recht = true
	mu.Unlock()
	_ = os.WriteFile(filepath.Join(pr, "Paket", "Windows", "TheCalloway.exe"), []byte("#!/bin/sh\n# C:\\Users\\Erika\\Bau 0.6.1\n"), 0o755)
	p.Suche()
	if e := <-p.f.ende; !e.Ok || e.Schritt != "freunde" {
		t.Fatalf("%+v", e)
	}
	hole("0.6.1")
	// Unreal allein macht niemanden zum Bauer: Ohne Quellcode auf dem PC wird geladen.
	d := t.TempDir()
	b, _ := json.Marshal(Einstellungen{Projekt: filepath.Join(d, "Bau")})
	p.schreibe(filepath.Join(d, "daten", "einstellungen.json"), b)
	neuStart := func(soll string) *Api {
		t.Helper()
		n, err := Neu(Aufbau{Version: "1.0.0", Daten: filepath.Join(d, "daten"), Bauordner: filepath.Join(d, "Bau"), SpielOrdner: filepath.Join(d, "Spiel"), Quelle: p.a.Quelle, Umgebung: p.f})
		if err != nil || n.e.Projekt != soll {
			t.Fatal(err, n.e.Projekt)
		}
		t.Cleanup(n.beenden)
		return n
	}
	neuStart("")
	// Auch nach einem missglückten Bau: Der Quellcode liegt da, fertig wurde nie etwas.
	p.schreibe(filepath.Join(d, "Bau", "TheCalloway.uproject"), nil)
	p.schreibe(filepath.Join(d, "Bau", "Skripte", "Calloway.ps1"), nil)
	n := neuStart("")
	n.Suche()
	n.warteAufEnde()
	if n.z.Lage != "nicht_installiert" {
		t.Fatal(n.z.Lage)
	}
	p.schreibe(filepath.Join(d, "Bau", "Binaries", "Win64", "UnrealEditor-TheCalloway.dll"), nil)
	neuStart(filepath.Join(d, "Bau"))
}

func TestOhneNamen(t *testing.T) {
	d := t.TempDir()
	breit := func(s string) (b []byte) {
		for _, c := range []byte(s) {
			b = append(b, c, 0)
		}
		return b
	}
	f := filepath.Join(d, "a.exe")
	ein := append([]byte("\xff\x00c:\\users\\Max M\\x.pdb\x00Max M bleibt|/Users/max m/y|"), breit(`C:\Users\Max M\z`)...)
	aus := append([]byte("\xff\x00c:\\users\\xxxxx\\x.pdb\x00Max M bleibt|/Users/xxxxx/y|"), breit(`C:\Users\xxxxx\z`)...)
	_ = os.WriteFile(f, ein, 0o755)
	if err := ohneNamen(d, "Max M"); err != nil {
		t.Fatal(err)
	}
	if b, _ := os.ReadFile(f); string(b) != string(aus) {
		t.Fatalf("%q", b)
	}
}
