// Befehl browser zeigt die Oberfläche im normalen Browser, mit der echten Steuerung und einem
// nachgebauten GitHub samt kleinem Testspiel. Nur zum Entwickeln und für Bildschirmfotos.
//
//	go run ./cmd/browser -hafen 8090 -tempo 3
package main

import (
	"context"
	"encoding/json"
	"flag"
	"fmt"
	"log"
	"math/rand"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"reflect"
	"strings"
	"sync"
	"sync/atomic"
	"time"

	"calloway-launcher/api"
	"calloway-launcher/spiel"
)

const bruecke = `
window.go = {api: {Api: new Proxy({}, {get: (_, name) => async (...args) => {
  const a = await fetch('/ruf/' + name, {method: 'POST', body: JSON.stringify(args)});
  const d = await a.json(); if (d.fehler) throw d.fehler; return d.wert; }})}};
const horcher = {};
window.runtime = {EventsOn: (n, f) => { (horcher[n] = horcher[n] || []).push(f); }, WindowMinimise() {}, Quit() {}, ClipboardSetText: async (t) => { window.kopiert = t; return true; }};
new EventSource('/ereignisse').onmessage = (e) => { const d = JSON.parse(e.data); (horcher[d.name] || []).forEach((f) => f(d.daten)); };
`

type fenster struct {
	mu     sync.Mutex
	hoerer map[chan []byte]bool
	ordner string
	spiel  string
}

func (f *fenster) Melde(n string, d any) {
	_ = os.Chmod(f.spiel, 0o755) // Windows braucht das nicht, das Testspiel unter Linux schon
	b, _ := json.Marshal(map[string]any{"name": n, "daten": d})
	f.mu.Lock()
	defer f.mu.Unlock()
	for c := range f.hoerer {
		select {
		case c <- b:
		default:
		}
	}
}
func (f *fenster) WaehleOrdner(string, string) (string, error) { return f.ordner, nil }
func (f *fenster) Oeffne(p string) error                       { log.Println("öffnet", p); return nil }
func (f *fenster) Verkleinern()                                {}
func (f *fenster) NachVorn()                                   {}
func (f *fenster) Schliessen()                                 {}
func (f *fenster) Verknuepfung() error                         { return nil }
func (f *fenster) StarteNeu(string) error                      { return nil }

func muss(err error) {
	if err != nil {
		log.Fatal(err)
	}
}

func main() {
	hafen := flag.Int("hafen", 8090, "Port")
	tempo := flag.Int("tempo", 0, "MB/s beim Laden, 0 = volles Tempo")
	projekt := flag.String("projekt", "", "Quellcode-Ordner für die Werkstatt")
	fassung := flag.String("spiel", "0.1.0", "Version des Spiels im Testserver")
	launcher := flag.String("launcher", "0.1.0", "Version des Launchers")
	leer := flag.Bool("leer", false, "noch kein Spiel veröffentlicht")
	flag.Parse()
	d, err := os.MkdirTemp("", "launcher")
	muss(err)
	lager := filepath.Join(d, "lager")
	var aus atomic.Bool
	haus := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if aus.Load() {
			c, _, _ := w.(http.Hijacker).Hijack()
			c.Close()
			return
		}
		if r.URL.Path == "/raw/main/"+spiel.NeuesPfad {
			http.ServeFile(w, r, filepath.Join("..", filepath.FromSlash(spiel.NeuesPfad)))
			return
		}
		n := strings.Replace(strings.TrimPrefix(r.URL.Path, "/releases/"), "latest/download/", "download/latest/", 1)
		http.ServeFile(w, r, filepath.Join(lager, filepath.FromSlash(strings.TrimPrefix(n, "download/"))))
	}))
	st := spiel.Stand{Format: spiel.Format}
	var alt *spiel.Manifest
	gibHeraus := func(version, titel string) {
		q, err := os.MkdirTemp(d, "bau")
		muss(err)
		pak := make([]byte, 40<<20)
		rand.New(rand.NewSource(1)).Read(pak)
		copy(pak[7<<20:], version) // kleine Änderung: kleines Update
		muss(os.WriteFile(filepath.Join(q, "TheCalloway.exe"), []byte("#!/bin/sh\nsleep 8\n"), 0o755))
		muss(os.WriteFile(filepath.Join(q, "spiel.pak"), pak, 0o644))
		g, err := spiel.Packe(context.Background(), q, filepath.Join(lager, "spiel-"+version), alt, version, "spiel-"+version, "2026-12-25", nil)
		muss(err)
		alt, st.Spiel = g.Manifest, &g.Stand
		st.Neuigkeiten = append([]spiel.Neuigkeit{{Datum: "2026-12-25", Titel: titel, Version: version, Text: []string{"Das ist ein Beispieltext für die Prüfung der Oberfläche.", "Er steht nur im Testserver."}}}, st.Neuigkeiten...)
	}
	lege := func() {
		b, _ := json.Marshal(st)
		muss(os.MkdirAll(filepath.Join(lager, "latest"), 0o755))
		muss(os.WriteFile(filepath.Join(lager, "latest", "stand.json"), b, 0o644))
	}
	if !*leer {
		gibHeraus(*fassung, "Die erste Fassung ist da")
	}
	lege()
	f := &fenster{hoerer: map[chan []byte]bool{}, ordner: filepath.Join(d, "Anderer Ordner"),
		spiel: filepath.Join(d, "The Calloway", "TheCalloway.exe")}
	muss(os.MkdirAll(f.ordner, 0o755))
	a, err := api.Neu(api.Aufbau{Version: *launcher, Daten: filepath.Join(d, "daten"), Spielstaende: filepath.Join(d, "staende"),
		SpielOrdner: filepath.Join(d, "The Calloway"), Projekt: *projekt, Quelle: haus.URL, Umgebung: f, NetzPause: 15 * time.Second})
	muss(err)
	muss(os.MkdirAll(filepath.Join(d, "staende"), 0o755))
	muss(os.WriteFile(filepath.Join(d, "staende", "eins.sav"), []byte("Stand"), 0o644))
	e := a.Einstellung()
	e.Tempo = *tempo
	a.Stelle(e)

	http.HandleFunc("/ruf/", func(w http.ResponseWriter, r *http.Request) {
		aus := map[string]any{"wert": nil}
		m := reflect.ValueOf(a).MethodByName(strings.TrimPrefix(r.URL.Path, "/ruf/"))
		var roh []json.RawMessage
		if !m.IsValid() || json.NewDecoder(r.Body).Decode(&roh) != nil || len(roh) != m.Type().NumIn() {
			aus["fehler"] = "falscher Aufruf " + r.URL.Path
		} else {
			var ein []reflect.Value
			for i, b := range roh {
				v := reflect.New(m.Type().In(i))
				if err := json.Unmarshal(b, v.Interface()); err != nil {
					aus["fehler"] = err.Error()
				}
				ein = append(ein, v.Elem())
			}
			for _, v := range m.Call(ein) {
				if err, ok := v.Interface().(error); ok {
					aus["fehler"] = err.Error()
				} else if v.Kind() != reflect.Interface {
					aus["wert"] = v.Interface()
				}
			}
		}
		_ = json.NewEncoder(w).Encode(aus)
	})
	http.HandleFunc("/ereignisse", func(w http.ResponseWriter, r *http.Request) {
		c := make(chan []byte, 1000)
		f.mu.Lock()
		f.hoerer[c] = true
		f.mu.Unlock()
		defer func() { f.mu.Lock(); delete(f.hoerer, c); f.mu.Unlock() }()
		w.Header().Set("Content-Type", "text/event-stream")
		w.(http.Flusher).Flush()
		for {
			select {
			case b := <-c:
				fmt.Fprintf(w, "data: %s\n\n", b)
				w.(http.Flusher).Flush()
			case <-r.Context().Done():
				return
			}
		}
	})
	// Schalter für die Prüfung: /pruef/netz-aus, /pruef/netz-an, /pruef/update
	http.HandleFunc("/pruef/", func(w http.ResponseWriter, r *http.Request) {
		switch strings.TrimPrefix(r.URL.Path, "/pruef/") {
		case "netz-aus":
			aus.Store(true)
		case "netz-an":
			aus.Store(false)
		case "update":
			gibHeraus("0.2.0", "Neue Ware in der Pfandleihe")
			lege()
		}
	})
	http.HandleFunc("/bruecke.js", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Type", "text/javascript; charset=utf-8")
		fmt.Fprint(w, bruecke)
	})
	http.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path != "/" {
			http.ServeFile(w, r, filepath.Join("oberflaeche", filepath.Clean("/"+r.URL.Path)))
			return
		}
		b, err := os.ReadFile("oberflaeche/index.html")
		muss(err)
		w.Header().Set("Content-Type", "text/html; charset=utf-8")
		fmt.Fprint(w, strings.Replace(string(b), `<script src="texte.js">`, `<script src="bruecke.js"></script><script src="texte.js">`, 1))
	})
	log.Printf("http://127.0.0.1:%d  Daten: %s", *hafen, d)
	log.Fatal(http.ListenAndServe(fmt.Sprintf("127.0.0.1:%d", *hafen), nil))
}
