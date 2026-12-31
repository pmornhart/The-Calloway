package api

import (
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"time"

	"calloway-launcher/prozess"
	"calloway-launcher/spiel"
)

type werkstatt struct {
	mu      sync.Mutex
	stop    context.CancelFunc
	zeilen  []prozess.Zeile
	schritt string
	uhr     *bauuhr
	weicht  bool // angehalten, weil gespielt wird
	hoch    bool // lädt nur noch hoch, spielen stört dabei nicht
}

const spielExe = "TheCalloway.exe"

// eigenes liefert Programm, Angaben und Version des selbst gebauten Spiels, leer = keins. Das neuere von Bauordner und Paket gilt.
func (x *Api) eigenes() (exe string, args []string, version string) {
	p := x.Einstellung().Projekt
	if p == "" {
		return "", nil, ""
	}
	exe, version = x.paketSpiel()
	if e, a, v := direkt(p); e != "" && (exe == "" || !spiel.Neuer(version, v)) {
		return e, a, v
	}
	return exe, nil, version
}

func (x *Api) paketSpiel() (exe, version string) {
	exe = filepath.Join(x.paketOrdner(), spielExe)
	if _, err := os.Stat(exe); err != nil {
		return "", ""
	}
	b, _ := os.ReadFile(filepath.Join(filepath.Dir(x.paketOrdner()), "version.txt"))
	if version = strings.TrimSpace(strings.TrimPrefix(string(b), "\ufeff")); !spiel.VersionOk(version) {
		version = "0.0.0" // von Hand gebaut, bevor es die Datei gab
	}
	return exe, version
}

func (x *Api) werkLaeuft() bool {
	x.werk.mu.Lock()
	defer x.werk.mu.Unlock()
	return x.werk.stop != nil
}

func (x *Api) baut() bool {
	x.werk.mu.Lock()
	defer x.werk.mu.Unlock()
	return x.werk.stop != nil && x.werk.schritt == "bauen"
}

// Skripte je Schritt, der Reihe nach. „veroeffentlichen“ läuft im Launcher selbst.
// „bauen“ ist der Weg zum Spielen: Geändertes holen und den Bauordner spielbar machen. Ein Paket braucht nur, wer das Spiel weitergibt.
var skripte = map[string][]string{"einrichten": {"Einrichten.ps1"}, "update": {"Update.ps1"}, "starten": {"Starten.ps1"}, "paket": {"Paket.ps1"},
	"bauen": {"Update.ps1", "Direkt.ps1"}, "freunde": {"Update.ps1", "Paket.ps1"}}

// danach: was noch zu tun ist, wenn der neueste Stand schon geholt wurde.
var danach = map[string][]string{"update": {"Einrichten.ps1"}, "bauen": {"Direkt.ps1"}, "freunde": {"Paket.ps1"}}

// WerkstattStand sagt der Oberfläche, was in der Werkstatt schon da ist.
type WerkstattStand struct {
	Projekt  string `json:"projekt"`
	Gebaut   bool   `json:"gebaut"`
	Paket    int64  `json:"paket"` // Bytes, 0 = keins
	PaketVom string `json:"paketVom"`
	Neueste  string `json:"neueste"`
}

func (x *Api) paketOrdner() string { return filepath.Join(x.Einstellung().Projekt, "Paket", "Windows") }

// Werkstatt liefert den Stand der Werkstatt.
func (x *Api) Werkstatt() WerkstattStand {
	w := WerkstattStand{Projekt: x.Einstellung().Projekt}
	if w.Projekt == "" {
		return w
	}
	_, err := os.Stat(filepath.Join(w.Projekt, "Binaries", "Win64", "UnrealEditor-TheCalloway.dll"))
	w.Gebaut = err == nil
	if s, err := os.Stat(filepath.Join(x.paketOrdner(), spielExe)); err == nil {
		if v, err := os.Stat(filepath.Join(filepath.Dir(x.paketOrdner()), "version.txt")); err == nil {
			s = v // die .exe behält die Uhrzeit aus der Engine
		}
		w.PaketVom = s.ModTime().Format("2006-01-02T15:04:05")
		_ = filepath.Walk(x.paketOrdner(), func(_ string, i os.FileInfo, err error) error {
			if err == nil && !i.IsDir() {
				w.Paket += i.Size()
			}
			return nil
		})
	}
	x.mu.Lock()
	if x.st != nil && x.st.Spiel != nil {
		w.Neueste = x.st.Spiel.Version
	}
	x.mu.Unlock()
	return w
}

// WaehleProjekt öffnet die Ordnerauswahl für den Quellcode.
func (x *Api) WaehleProjekt() (bool, error) {
	o, err := x.a.Umgebung.WaehleOrdner("Wo liegt der Quellcode von The Calloway?", "")
	if err != nil || o == "" {
		return false, err
	}
	if !IstProjekt(o) {
		return false, errors.New("In diesem Ordner liegt kein Quellcode von The Calloway.")
	}
	x.aendere(func(e *Einstellungen) { e.Projekt, e.ProjektGewaehlt = o, true })
	x.setze(func(*Zustand) {})
	return true, nil
}

// WerkstattEnde meldet das Ende eines Schritts.
type WerkstattEnde struct {
	Schritt     string `json:"schritt"`
	Ok          bool   `json:"ok"`
	Abgebrochen bool   `json:"abgebrochen"`
	Text        string `json:"text"`
}

// Ausgabe sind die Angaben zu einer neuen Version.
type Ausgabe struct {
	Version string `json:"version"`
	Titel   string `json:"titel"`
	Text    string `json:"text"`
}

// WerkstattStart beginnt einen Schritt. Protokoll und Ende kommen als Ereignisse.
func (x *Api) WerkstattStart(schritt string, a Ausgabe) error {
	return x.werkstattStart(schritt, a, false)
}

func (x *Api) werkstattStart(schritt string, a Ausgabe, vonSelbst bool) error {
	p := x.Einstellung().Projekt
	if p == "" {
		return errors.New("Es ist kein Quellcode-Ordner gewählt.")
	}
	liste, istSkript := skripte[schritt]
	if !istSkript && schritt != "veroeffentlichen" {
		return errors.New("unbekannter Schritt")
	}
	x.werk.mu.Lock()
	if x.werk.stop != nil {
		x.werk.mu.Unlock()
		return errors.New("Es läuft schon ein Schritt.")
	}
	ctx, stop := context.WithCancel(context.Background())
	x.werk.stop, x.werk.zeilen, x.werk.schritt, x.werk.weicht, x.werk.hoch = stop, nil, schritt, false, false
	if x.werk.uhr = nil; schritt == "bauen" {
		x.werk.uhr = neueBauuhr(x.datei("bauzeiten.json"))
	}
	uhr := x.werk.uhr
	x.werk.mu.Unlock()
	x.a.Umgebung.Melde("werkstatt_beginn", schritt)
	if schritt == "bauen" {
		x.setze(func(z *Zustand) { z.Lage, z.Fehler, z.Bau = "baut", nil, nil })
	}

	schluss := make(chan struct{})
	go func() { // Zeilen gebündelt schicken, ein Build schreibt sehr viele
		t := time.NewTicker(80 * time.Millisecond)
		defer t.Stop()
		for n := 0; ; n++ {
			select {
			case <-t.C:
				x.schickeZeilen()
				if uhr != nil && n%12 == 0 { // rund einmal je Sekunde
					if b := uhr.stand(time.Now()); b != nil {
						x.setze(func(z *Zustand) { z.Bau = b })
					}
				}
			case <-schluss:
				return
			}
		}
	}()
	go func() {
		var err error
		code, stand := 0, ""
		umgebung := []string{"CALLOWAY_LAUNCHER=1"}
		holt, gepackt := schritt == "bauen" || schritt == "freunde", false
		if schritt == "freunde" {
			if gepackt, err = x.pruefeFreunde(ctx, vonSelbst); gepackt {
				x.sage("Das Spiel ist schon gepackt.")
				istSkript, liste = false, nil
			}
		}
		if err == nil && holt && !gepackt { // danach wird ohnehin gebaut
			umgebung = append(umgebung, "CALLOWAY_NUR_HOLEN=1", "CALLOWAY_PAKET="+neuesPaket(p))
			err = os.RemoveAll(neuesPaket(p)) // Rest eines abgebrochenen Baus
			x.mu.Lock()
			stand = x.quellstand
			x.mu.Unlock()
		}
		if err != nil || !istSkript {
			// unten geht es weiter
		} else if !IstProjekt(p) {
			if x.eigenerBau() {
				err = x.holeQuellcode(ctx, p)
			} else {
				err = errors.New("Der Quellcode-Ordner ist nicht mehr da.")
			}
			if n := danach[schritt]; n != nil { // frisch geholt ist schon der neueste Stand
				liste = n
			}
			if err == nil && holt {
				x.aendere(func(e *Einstellungen) { e.BauGeholt = stand })
			}
		} else if schritt == "bauen" && vonSelbst && stand != "" && x.Einstellung().BauGeholt == stand {
			x.sage("Das Spiel ist schon geladen, der Bau geht weiter.")
			liste = []string{"Direkt.ps1"}
		} else if (schritt == "update" || holt) && x.eigenerBau() && !hatGit(p) {
			// Der Launcher lädt selbst: nur Geändertes, oder alles, wenn das nicht geht. Dabei zeigt er Tempo und Restzeit.
			var zip string
			if holt {
				err = x.holeAenderungen(ctx, p)
			} else {
				err = errGanz
				x.sage("=== Spiel holen ===")
			}
			if err == nil {
				liste = danach[schritt]
				x.aendere(func(e *Einstellungen) { e.BauGeholt = stand })
			} else if !errors.Is(err, errGanz) {
				// nichts weiter, der Fehler steht unten
			} else if zip, err = x.ladeQuellcode(ctx); err == nil {
				defer os.Remove(zip)
				err = neueSkripte(zip, p)
				umgebung = append(umgebung, "CALLOWAY_ZIP="+zip)
			}
		}
		if err == nil && istSkript {
			for _, skript := range liste {
				code, err = prozess.Laufe(ctx, prozess.Befehl{Programm: "powershell.exe",
					Args:   []string{"-NoProfile", "-ExecutionPolicy", "Bypass", "-File", filepath.Join(p, "Skripte", skript)},
					Ordner: p, Umgebung: umgebung}, x.zeile)
				if err == nil && code == 0 && skript == "Update.ps1" && holt {
					x.aendere(func(e *Einstellungen) { e.BauGeholt = stand })
				}
				if err != nil || code != 0 {
					break
				}
			}
		} else if err == nil && !gepackt {
			err = x.veroeffentliche(ctx, a, vonSelbst)
		}
		if err == nil && code == 0 && holt && !gepackt {
			err = x.tauschePaket(ctx, p)
		}
		if err == nil && code == 0 && schritt == "freunde" {
			_, a.Version = x.paketSpiel()
			err = x.fuerFreunde(ctx, vonSelbst)
		}
		e := WerkstattEnde{Schritt: schritt, Ok: err == nil && code == 0, Abgebrochen: ctx.Err() != nil}
		if err != nil && !e.Abgebrochen {
			e.Text = err.Error()
			x.zeile(prozess.Zeile{Quelle: "fehler", Text: err.Error()})
		}
		close(schluss)
		x.schickeZeilen()
		if uhr != nil && e.Ok {
			uhr.gelungen(time.Now())
		}
		stop()
		x.werk.mu.Lock()
		x.werk.stop, x.werk.schritt = nil, ""
		weicht := x.werk.weicht
		x.werk.mu.Unlock()
		x.protokoll("Werkstatt %s: ok=%v abgebrochen=%v code=%d", schritt, e.Ok, e.Abgebrochen, code)
		x.a.Umgebung.Melde("werkstatt_ende", e)
		if weicht { // Spiele sucht am Ende selbst weiter
			return
		}
		if schritt == "bauen" && !e.Ok && !e.Abgebrochen && !errors.Is(err, spiel.ErrKeinNetz) {
			x.mu.Lock()
			neu := x.quellstand
			x.mu.Unlock()
			x.aendere(func(e *Einstellungen) { e.BauVersuch = neu })
		}
		if schritt == "freunde" && !e.Ok && !e.Abgebrochen && !errors.Is(err, spiel.ErrKeinNetz) {
			x.mu.Lock()
			neu := x.quellstand
			x.mu.Unlock()
			x.aendere(func(e *Einstellungen) { e.HochVersuch = neu })
			x.hinweis("hochladenFehler", nil)
		}
		if schritt == "bauen" || schritt == "paket" || schritt == "freunde" && !e.Ok {
			if schritt == "bauen" && !e.Ok && !e.Abgebrochen {
				x.setze(func(z *Zustand) { z.Lage, z.Fehler = "fehler", &Fehler{Art: "bau"} })
			} else {
				x.warteAufEnde()
				x.Suche()
			}
		}
		if e.Ok && (schritt == "veroeffentlichen" || schritt == "freunde") {
			x.hinweis("veroeffentlicht", map[string]string{"version": a.Version})
			x.warteAufEnde()
			x.Suche()
		}
	}()
	return nil
}

func (x *Api) zeile(z prozess.Zeile) {
	x.werk.mu.Lock()
	defer x.werk.mu.Unlock()
	if u := x.werk.uhr; u != nil && u.zeile(z.Text, time.Now()) || standZeile.MatchString(z.Text) {
		return
	}
	x.werk.zeilen = append(x.werk.zeilen, z)
}

func (x *Api) schickeZeilen() {
	x.werk.mu.Lock()
	z := x.werk.zeilen
	x.werk.zeilen = nil
	x.werk.mu.Unlock()
	if len(z) > 0 {
		x.a.Umgebung.Melde("werkstatt_zeilen", z)
	}
}

// WerkstattStopp bricht den laufenden Schritt ab.
func (x *Api) WerkstattStopp() {
	x.mu.Lock()
	x.bauLass = x.quellstand
	x.mu.Unlock()
	x.stoppeWerk()
}

func (x *Api) stoppeWerk() {
	x.werk.mu.Lock()
	defer x.werk.mu.Unlock()
	if x.werk.stop != nil {
		x.werk.stop()
	}
}

func (x *Api) sage(f string, a ...any) {
	x.zeile(prozess.Zeile{Quelle: "aus", Text: fmt.Sprintf(f, a...)})
}

func (x *Api) veroeffentliche(ctx context.Context, a Ausgabe, still bool) error {
	a.Titel, a.Text = strings.TrimSpace(a.Titel), strings.TrimSpace(a.Text)
	if !spiel.VersionOk(a.Version) {
		return errors.New("Die Versionsnummer braucht drei Zahlen, zum Beispiel 0.1.0.")
	}
	if a.Titel == "" {
		return errors.New("Die Überschrift fehlt.")
	}
	x.werk.mu.Lock()
	x.werk.hoch = true
	x.werk.mu.Unlock()
	h, err := x.haus(ctx, still) // vor dem Zerlegen: ohne Anmeldung wäre die Arbeit umsonst
	if err != nil {
		return err
	}
	st, err := x.q.Stand(ctx)
	if errors.Is(err, spiel.ErrNichtDa) {
		st, err = &spiel.Stand{Format: spiel.Format}, nil
	}
	if err != nil {
		return fmt.Errorf("Der letzte Stand ließ sich nicht holen: %w", err)
	}
	var alt *spiel.Manifest
	if st.Spiel != nil {
		if !spiel.Neuer(a.Version, st.Spiel.Version) {
			return fmt.Errorf("Version %s ist nicht neuer als %s.", a.Version, st.Spiel.Version)
		}
		if alt, err = x.q.Manifest(ctx, st.Spiel.Manifest); err != nil {
			return err
		}
	}
	if d, err := os.UserHomeDir(); err == nil {
		if err := ohneNamen(x.paketOrdner(), filepath.Base(d)); err != nil {
			return err
		}
	}
	x.sage("=== Paket zerlegen ===")
	ablage := x.datei("Hochladen")
	if err := os.RemoveAll(ablage); err != nil {
		return err
	}
	defer os.RemoveAll(ablage)
	tag, heute := "spiel-"+a.Version, x.a.Uhr().Format("2006-01-02")
	letzte := -1
	g, err := spiel.Packe(ctx, x.paketOrdner(), ablage, alt, a.Version, tag, heute, func(f, n int64) {
		if p := int(f * 10 / max(n, 1)); p != letzte {
			letzte = p
			x.sage("%d %%", p*10)
		}
	})
	if err != nil {
		return err
	}
	x.sage("%d Dateien, neu hochzuladen: %.1f MB", len(g.Manifest.Dateien), float64(g.Neu)/(1<<20))
	st.Spiel = &g.Stand
	var absaetze []string
	for _, z := range strings.Split(a.Text, "\n") {
		if z = strings.TrimSpace(z); z != "" {
			absaetze = append(absaetze, z)
		}
	}
	st.Neuigkeiten = append([]spiel.Neuigkeit{{Datum: heute, Titel: a.Titel, Text: absaetze, Version: a.Version, Art: "spiel"}}, st.Neuigkeiten...)
	if alle, err := x.q.Neues(ctx); err == nil && spiel.Finde(alle, "spiel", a.Version) != nil {
		launcher := x.a.Version
		if st.Launcher != nil {
			launcher = st.Launcher.Version
		}
		st.Neuigkeiten = spiel.Bis(alle, a.Version, launcher)
	}
	if len(st.Neuigkeiten) > 30 {
		st.Neuigkeiten = st.Neuigkeiten[:30]
	}
	standDatei := filepath.Join(ablage, "stand.json")
	schreibeStand := func() error {
		b, err := json.MarshalIndent(st, "", " ")
		if err != nil {
			return err
		}
		return os.WriteFile(standDatei, b, 0o644)
	}
	if err := schreibeStand(); err != nil {
		return err
	}
	// Der feste Link zum Setup zeigt immer auf das neueste Release. Ohne das Setup darin liefe er ins Leere.
	setup, err := x.q.Setup(ctx)
	if err == nil {
		s := filepath.Join(ablage, spiel.SetupName)
		if err = os.WriteFile(s, setup, 0o644); err != nil {
			return err
		}
		g.Dateien = append(g.Dateien, s)
	} else if !errors.Is(err, spiel.ErrNichtDa) {
		return fmt.Errorf("Das Setup ließ sich nicht holen: %w", err)
	}
	x.sage("=== Hochladen ===")
	link, err := h.Veroeffentliche(ctx, tag, "The Calloway "+a.Version, a.Titel+"\n\n"+a.Text+"\n\nVerfasst mit Claude 🤖", append(g.Dateien, standDatei), func(n string, i, von int) {
		x.sage("Datei %d von %d: %s", i, von, n)
		if n == "stand.json" { // Kam während des langen Hochladens ein neuer Launcher heraus, darf er nicht verschwinden
			if s, err := x.q.Stand(ctx); err == nil && s.Launcher != nil && (st.Launcher == nil || spiel.Neuer(s.Launcher.Version, st.Launcher.Version)) {
				st.Launcher = s.Launcher
				if err := schreibeStand(); err != nil {
					x.protokoll("stand.json: %v", err)
				}
			}
		}
	})
	if err != nil {
		return err
	}
	x.sage("Fertig: %s", link)
	return nil
}
