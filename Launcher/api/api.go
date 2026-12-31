// Paket api ist die Steuerung hinter der Oberfläche. Es kennt weder Wails noch Windows und läuft
// deshalb auch in Tests und im Browser (cmd/browser).
//
// Jede exportierte Methode von *Api ist aus JavaScript erreichbar.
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

	"calloway-launcher/github"
	"calloway-launcher/prozess"
	"calloway-launcher/spiel"
	"calloway-launcher/tempo"
)

// Umgebung sind die Dinge, die nur das echte Fenster kann.
type Umgebung interface {
	Melde(name string, daten any)
	WaehleOrdner(titel, start string) (string, error)
	Oeffne(pfad string) error
	Verkleinern()
	NachVorn()
	Schliessen()
	Verknuepfung() error
	StarteNeu(exe string) error
}

// Aufbau sind die Vorgaben beim Start.
type Aufbau struct {
	Version      string
	Programm     string       // Pfad der eigenen .exe, leer = kein Selbst-Update
	Daten        string       // Ordner für Einstellungen, Sicherungen und Protokolle
	Spielstaende string       // Ordner, in den das Spiel speichert
	SpielOrdner  string       // Vorschlag für die Installation
	Projekt      string       // Ordner mit dem Quellcode, leer = nur Spielen
	Bauordner    string       // eigener Ordner zum Selbstbauen, der Launcher füllt ihn selbst
	Quelle       string       // Adresse des GitHub-Repos
	Haus         *github.Haus // nur für Tests: dorthin lädt „Für Freunde hochladen“, nil = GitHub
	Umgebung     Umgebung
	Uhr          func() time.Time
	NetzPause    time.Duration // Abstand der Versuche ohne Internet, 0 = 15 s
	BauPause     time.Duration // so lange wartet ein Update, bevor es von selbst gebaut wird, 0 = 2 min
}

// Einstellungen bleiben auf dem PC gespeichert.
type Einstellungen struct {
	Ordner          string `json:"ordner"`
	AutoUpdate      bool   `json:"autoUpdate"`
	Tempo           int    `json:"tempo"`     // MB/s, 0 = unbegrenzt
	BeimStart       string `json:"beimStart"` // verkleinern, offen, schliessen
	Bewegung        bool   `json:"bewegung"`
	Projekt         string `json:"projekt"`
	ProjektGewaehlt bool   `json:"projektGewaehlt"` // von Hand gewählt, sonst gilt der eigene Bauordner
	LauncherVersuch string `json:"launcherVersuch"`
	LauncherZuletzt string `json:"launcherZuletzt"`
	Selbstbau       bool   `json:"selbstbau"`   // ausdrücklich „Selbst bauen“ gewählt
	BauWeiter       bool   `json:"bauWeiter"`   // beim Schließen lief ein Bau: nach dem Start weitermachen
	BauGeholt       string `json:"bauGeholt"`   // diese Version liegt schon vollständig im Bauordner: beim Weiterbauen nicht noch einmal laden
	BauVersuch      string `json:"bauVersuch"`  // diese Version ließ sich nicht bauen: nicht von selbst wiederholen
	Hochladen       bool   `json:"hochladen"`   // neue Versionen von selbst für alle hochladen, wenn dieser PC das darf
	HochVersuch     string `json:"hochVersuch"` // diese Version ließ sich nicht hochladen: nicht von selbst wiederholen
}

// Fehler ist ein Fehler, zu dem die Oberfläche den passenden Text kennt.
type Fehler struct {
	Art   string            `json:"art"`
	Werte map[string]string `json:"werte,omitempty"`
}

// Zustand ist alles, was die Seite „Spielen“ anzeigt.
type Zustand struct {
	Lage          string            `json:"lage"`
	Launcher      string            `json:"launcher"`
	Installiert   string            `json:"installiert"`
	Neueste       string            `json:"neueste"`
	Groesse       int64             `json:"groesse"`
	UpdateGroesse int64             `json:"updateGroesse"`
	Frei          int64             `json:"frei"`
	Ordner        string            `json:"ordner"`
	Fertig        int64             `json:"fertig"`
	Gesamt        int64             `json:"gesamt"`
	Rest          int               `json:"rest"` // Sekunden, -1 = unbekannt
	Rate          int64             `json:"rate"` // Bytes je Sekunde, -1 = unbekannt
	Dateien       int               `json:"dateien"`
	Angefangen    int64             `json:"angefangen"`
	Sekunden      int               `json:"sekunden"`
	Fehler        *Fehler           `json:"fehler,omitempty"`
	Werkstatt     bool              `json:"werkstatt"`
	Neuigkeiten   []spiel.Neuigkeit `json:"neuigkeiten"`
	OhneNetz      bool              `json:"ohneNetz"`
	Bau           *Bau              `json:"bau,omitempty"`
	VonSelbst     bool              `json:"vonSelbst"`   // das Update wird gleich von selbst gebaut
	LauncherNeu   string            `json:"launcherNeu"` // neuerer Launcher, der noch auf den Bau wartet
	Eigen         bool              `json:"eigen"`       // gespielt wird das selbst gebaute Spiel aus dem Quellcode-Ordner
}

// Api ist die Steuerung.
type Api struct {
	a             Aufbau
	q             *spiel.Quelle
	mu            sync.Mutex
	z             Zustand
	e             Einstellungen
	st            *spiel.Stand
	man           *spiel.Manifest   // neueste Fassung
	neues         []spiel.Neuigkeit // Texte zu allen Versionen, leer = nur die aus stand.json
	quellstand    string            // neueste Version des Quellcodes, leer = unbekannt
	stop          context.CancelFunc
	fertig        chan struct{}
	netz          *time.Timer
	letzteMeldung time.Time
	messer        tempo.Messer
	messPhase     string
	werk          werkstatt
	bauWecker     *time.Timer
	bauLass       string // vom Benutzer abgebrochen: diese Version erst wieder auf Knopfdruck
	zu            bool   // der Launcher geht gerade aus
	wacht         sync.Once
}

// Neu liest die Einstellungen und liefert die Steuerung. Beenden gehört ans Programmende.
func Neu(a Aufbau) (*Api, error) {
	if a.Uhr == nil {
		a.Uhr = time.Now
	}
	if a.NetzPause == 0 {
		a.NetzPause = 15 * time.Second
	}
	q, err := spiel.NeueQuelle(a.Quelle)
	if err != nil {
		return nil, err
	}
	x := &Api{a: a, q: q}
	x.e = Einstellungen{AutoUpdate: true, Hochladen: true, BeimStart: "verkleinern", Bewegung: true, Ordner: a.SpielOrdner}
	if b, err := os.ReadFile(x.datei("einstellungen.json")); err == nil {
		_ = json.Unmarshal(b, &x.e)
	}
	if x.e.Ordner == "" {
		x.e.Ordner = a.SpielOrdner
	}
	if a.Projekt != "" {
		x.e.Projekt = a.Projekt
	}
	// Bis 0.2.0 baute der Launcher in einem Ordner, den jemand von Hand angelegt hatte. Jetzt nimmt er seinen eigenen, der alte darf weg.
	// Gebaut wird nur, wo es schon einmal geklappt hat oder jemand es ausdrücklich will. Alle anderen laden das fertige Spiel,
	// auch wenn eine Unreal Engine oder der Quellcode von einem missglückten Versuch da ist.
	if a.Projekt == "" && a.Bauordner != "" && !(x.e.ProjektGewaehlt && IstProjekt(x.e.Projekt)) {
		if IstProjekt(a.Bauordner) && (x.e.Selbstbau || schonGebaut(a.Bauordner)) || x.e.Projekt != "" && x.e.Projekt != a.Bauordner {
			x.e.Projekt = a.Bauordner
		} else {
			x.e.Projekt = ""
		}
		x.e.ProjektGewaehlt = false
	}
	if x.e.Projekt != "" && x.e.Projekt != a.Bauordner && !IstProjekt(x.e.Projekt) {
		x.e.Projekt = ""
	}
	rettePaket(x.e.Projekt)
	q.Tempo(int64(x.e.Tempo) << 20)
	x.z = Zustand{Lage: "suchen", Launcher: a.Version, Rest: -1, Rate: -1}
	if b, err := os.ReadFile(x.datei("stand.json")); err == nil { // zuletzt gesehener Stand, falls kein Internet
		if s, err := spiel.LiesStand(b); err == nil {
			x.st = s
		}
	}
	if b, err := os.ReadFile(x.datei("neuigkeiten.json")); err == nil {
		x.neues, _ = spiel.LiesNeues(b)
	}
	return x, nil
}

// IstProjekt erkennt den Ordner mit dem Quellcode.
func IstProjekt(o string) bool {
	_, err := os.Stat(filepath.Join(o, "TheCalloway.uproject"))
	_, err2 := os.Stat(filepath.Join(o, "Skripte", "Calloway.ps1"))
	return err == nil && err2 == nil
}

// schonGebaut sagt, ob das Spiel in diesem Ordner schon einmal fertig wurde.
func schonGebaut(o string) bool {
	for _, t := range []string{"Binaries/Win64/UnrealEditor-TheCalloway.dll", "Saved/Spielbar.txt", "Paket/version.txt", "Paket.alt/version.txt"} {
		if _, err := os.Stat(filepath.Join(o, filepath.FromSlash(t))); err == nil {
			return true
		}
	}
	return false
}

func (x *Api) datei(n string) string { return filepath.Join(x.a.Daten, n) }

func (x *Api) einbau() *spiel.Einbau {
	return &spiel.Einbau{Ordner: x.Einstellung().Ordner, Quelle: x.q, Frei: spiel.Frei, Melde: x.fortschritt}
}

func (x *Api) protokoll(f string, a ...any) {
	_ = os.MkdirAll(x.a.Daten, 0o755)
	p := x.datei("launcher.log")
	if s, err := os.Stat(p); err == nil && s.Size() > 1<<20 {
		_ = os.Rename(p, p+".alt")
	}
	d, err := os.OpenFile(p, os.O_APPEND|os.O_CREATE|os.O_WRONLY, 0o644)
	if err != nil {
		return
	}
	defer d.Close()
	fmt.Fprintf(d, "%s %s\n", x.a.Uhr().Format("2006-01-02 15:04:05"), fmt.Sprintf(f, a...))
}

// neuigkeiten: Texte bis zu der Version, die es für diesen PC schon gibt. Wer ruft, hält das Schloss.
func (x *Api) neuigkeiten() []spiel.Neuigkeit {
	bis, launcher := x.z.Installiert, x.a.Version
	hoch := func(a *string, b string) {
		if spiel.VersionOk(b) && (!spiel.VersionOk(*a) || spiel.Neuer(b, *a)) {
			*a = b
		}
	}
	hoch(&bis, x.z.Neueste)
	if x.st != nil {
		if x.st.Spiel != nil {
			hoch(&bis, x.st.Spiel.Version)
		}
		if x.st.Launcher != nil {
			hoch(&launcher, x.st.Launcher.Version)
		}
	}
	if l := spiel.Bis(x.neues, bis, launcher); len(l) > 0 {
		return l
	}
	if x.st != nil {
		return x.st.Neuigkeiten
	}
	return nil
}

// setze ändert den Zustand und schickt ihn an die Oberfläche.
func (x *Api) setze(f func(*Zustand)) {
	x.mu.Lock()
	alt := x.z.Lage
	f(&x.z)
	x.z.Ordner, x.z.Werkstatt, x.z.Launcher = x.e.Ordner, x.e.Projekt != "", x.a.Version
	x.z.Neuigkeiten = x.neuigkeiten()
	z := x.z
	x.mu.Unlock()
	if alt != z.Lage {
		x.protokoll("Lage: %s", z.Lage)
	}
	x.a.Umgebung.Melde("zustand", z)
}

func (x *Api) hinweis(name string, werte map[string]string) {
	x.a.Umgebung.Melde("hinweis", map[string]any{"name": name, "werte": werte})
}

func (x *Api) fortschritt(f spiel.Fortschritt) {
	x.mu.Lock()
	jetzt := time.Now()
	if x.messPhase != f.Phase { // Prüfen und Laden sind verschieden schnell
		x.messPhase = f.Phase
		x.messer.Neu()
	}
	if jetzt.Sub(x.letzteMeldung) < 120*time.Millisecond && f.Fertig < f.Gesamt && f.Phase != "einrichten" {
		x.mu.Unlock()
		return
	}
	x.letzteMeldung = jetzt
	rate, rest := x.messer.Miss(jetzt, f.Fertig, f.Gesamt)
	x.mu.Unlock()
	x.setze(func(z *Zustand) {
		switch f.Phase {
		case "pruefen", "einrichten":
			z.Lage = f.Phase
		case "laden":
			z.Lage = z.ladeArt()
		}
		z.Fertig, z.Gesamt, z.Dateien, z.Rest, z.Rate = f.Fertig, f.Gesamt, f.Dateien, rest, rate
	})
}

func (z *Zustand) ladeArt() string {
	switch {
	case z.Installiert == "":
		return "laden_neu"
	case z.Installiert == z.Neueste:
		return "laden_reparatur"
	}
	return "laden_update"
}

// starte führt f als einzige laufende Arbeit aus. Liefert false, wenn schon etwas läuft.
func (x *Api) starte(f func(context.Context)) bool {
	x.mu.Lock()
	if x.stop != nil {
		x.mu.Unlock()
		return false
	}
	ctx, stop := context.WithCancel(context.Background())
	fertig := make(chan struct{})
	x.stop, x.fertig = stop, fertig
	if x.netz != nil {
		x.netz.Stop()
		x.netz = nil
	}
	x.letzteMeldung, x.messPhase = time.Time{}, ""
	x.mu.Unlock()
	go func() {
		defer close(fertig)
		f(ctx)
		stop()
		x.mu.Lock()
		x.stop, x.fertig = nil, nil
		x.mu.Unlock()
	}()
	return true
}

func (x *Api) warteAufEnde() {
	x.mu.Lock()
	f := x.fertig
	x.mu.Unlock()
	if f != nil {
		<-f
	}
}

// Bereit ruft die Oberfläche auf, sobald sie da ist.
func (x *Api) Bereit() Zustand {
	x.mu.Lock()
	z, zuletzt := x.z, x.e.LauncherZuletzt
	x.mu.Unlock()
	if zuletzt != x.a.Version {
		x.aendere(func(e *Einstellungen) { e.LauncherZuletzt = x.a.Version })
		if zuletzt != "" && spiel.Neuer(x.a.Version, zuletzt) {
			x.hinweis("launcherNeu", map[string]string{"version": x.a.Version})
		}
	}
	x.starte(func(ctx context.Context) {
		x.suche(ctx)
		x.bauWeiter()
	})
	x.wacht.Do(func() { go x.wache() })
	return z
}

// Suche fragt nach neuen Fassungen.
func (x *Api) Suche() bool { return x.starte(func(ctx context.Context) { x.suche(ctx) }) }

func (x *Api) suche(ctx context.Context) {
	x.setze(func(z *Zustand) { z.Lage, z.Fehler = "suchen", nil })
	e := x.einbau()
	if e.TauschOffen() { // letztes Mal mittendrin beendet
		if err := e.Vollende(); err != nil {
			x.fehler(err)
			return
		}
	}
	st, err := x.q.Stand(ctx)
	if errors.Is(err, spiel.ErrNichtDa) {
		st, err = &spiel.Stand{Format: spiel.Format}, nil
	}
	if err == nil && x.neuerLauncher(ctx, st) {
		return
	}
	var m *spiel.Manifest
	if err == nil && st.Spiel != nil {
		m, err = x.q.Manifest(ctx, st.Spiel.Manifest)
	}
	quellstand := ""
	if err == nil && x.Einstellung().Projekt != "" {
		if quellstand, err = x.q.Quellstand(ctx); err != nil {
			x.protokoll("Quellstand: %v", err)
			err = nil // ohne diese Auskunft geht alles andere trotzdem
		}
	}
	var neues []spiel.Neuigkeit
	if err == nil {
		var e error
		if neues, e = x.q.Neues(ctx); e != nil {
			x.protokoll("Neuigkeiten: %v", e) // dann bleiben die zuletzt gesehenen
		}
	}
	x.mu.Lock()
	if len(neues) > 0 {
		x.neues = neues
		if b, e := json.Marshal(neues); e == nil {
			_ = os.MkdirAll(x.a.Daten, 0o755)
			_ = os.WriteFile(x.datei("neuigkeiten.json"), b, 0o644)
		}
	}
	if err == nil {
		x.st, x.man, x.quellstand = st, m, quellstand
		if b, e := json.Marshal(st); e == nil {
			_ = os.MkdirAll(x.a.Daten, 0o755)
			_ = os.WriteFile(x.datei("stand.json"), b, 0o644)
		}
	}
	x.mu.Unlock()
	if err != nil {
		x.protokoll("Suche: %v", err)
	}
	x.beurteile(err)
}

// beurteile leitet aus Installation, neuester Fassung und letztem Fehler die Lage ab.
func (x *Api) beurteile(netzFehler error) { x.beurteileNur(netzFehler, true) }

func (x *Api) beurteileNur(netzFehler error, darfLaden bool) {
	e := x.einbau()
	alt := e.Installiert()
	x.mu.Lock()
	m, auto, quellstand := x.man, x.e.AutoUpdate && darfLaden, x.quellstand
	x.mu.Unlock()
	laden, baut := false, x.baut()
	exe, _, eigen := x.eigenes()
	// Wer den Quellcode hat, spielt sein selbst gebautes Spiel, solange kein neueres veröffentlicht ist.
	selbst := alt == nil && x.Einstellung().Projekt != "" && (m == nil || exe != "" && !spiel.Neuer(m.Version, eigen))
	bauNeu := selbst && !baut && netzFehler == nil && exe != "" && quellstand != "" && spiel.Neuer(quellstand, eigen)
	oben := "0.0.0"
	if m != nil {
		oben = m.Version
	}
	fehltOben := selbst && !x.werkLaeuft() && netzFehler == nil && exe != "" && quellstand != "" && !bauNeu && spiel.Neuer(quellstand, oben)
	geplant := x.planeBau(quellstand, bauNeu, fehltOben) && bauNeu
	x.setze(func(z *Zustand) {
		z.VonSelbst = geplant
		z.Fehler, z.Installiert, z.Rest, z.Rate, z.Fertig, z.Gesamt = nil, "", -1, -1, 0, 0
		z.OhneNetz = netzFehler != nil
		z.Frei, _ = spiel.Frei(x.e.Ordner)
		z.Angefangen = e.Angefangen()
		z.Eigen = selbst
		if selbst {
			z.Installiert, z.Neueste, z.Groesse = eigen, quellstand, 0
			switch {
			case baut:
				z.Lage = "baut"
			case exe != "" && netzFehler != nil:
				z.Lage = "kein_netz_spiel"
			case bauNeu:
				z.Lage = "neu_bauen"
			case exe != "":
				z.Lage = "bereit"
			case errors.Is(netzFehler, spiel.ErrKeinNetz):
				z.Lage, z.Sekunden = "kein_netz", int(x.a.NetzPause/time.Second)
			default:
				z.Lage = "bauen"
			}
			return
		}
		if alt != nil {
			z.Installiert, z.Groesse = alt.Version, alt.Groesse()
		}
		if m != nil {
			z.Neueste, z.Groesse = m.Version, m.Groesse()
		}
		switch {
		case netzFehler != nil && alt != nil:
			z.Lage = "kein_netz_spiel"
		case errors.Is(netzFehler, spiel.ErrKeinNetz):
			z.Lage, z.Sekunden = "kein_netz", int(x.a.NetzPause/time.Second)
		case netzFehler != nil:
			z.Lage, z.Fehler = "fehler", x.deute(netzFehler)
		case m == nil && alt == nil:
			z.Lage = "nichts_da"
		case alt == nil && z.Angefangen > 0:
			z.Lage, z.UpdateGroesse = "pausiert", e.Umfang(m)
		case alt == nil:
			z.Lage, z.UpdateGroesse = "nicht_installiert", e.Umfang(m)
		case m == nil || m.Version == alt.Version:
			z.Lage = "bereit"
		default:
			z.Lage, z.UpdateGroesse = "update_da", e.Umfang(m)
			laden = auto
		}
	})
	if laden {
		go func() { x.warteAufEnde(); x.Lade() }()
	}
	if netzFehler != nil {
		x.mu.Lock()
		x.netz = time.AfterFunc(x.a.NetzPause, func() { x.Suche() })
		x.mu.Unlock()
	}
}

func (x *Api) deute(err error) *Fehler {
	var platz spiel.ErrPlatz
	switch {
	case errors.As(err, &platz):
		l := filepath.VolumeName(x.e.Ordner)
		if l == "" {
			l = "dem Laufwerk"
		}
		return &Fehler{"platz", map[string]string{"laufwerk": l, "fehlt": fmt.Sprint(platz.Fehlt)}}
	case errors.Is(err, spiel.ErrKeinNetz):
		return &Fehler{Art: "abbruch"}
	case errors.Is(err, spiel.ErrAndrang):
		return &Fehler{"andrang", map[string]string{"uhrzeit": x.a.Uhr().Add(15 * time.Minute).Format("15:04")}}
	case errors.Is(err, spiel.ErrServer), errors.Is(err, spiel.ErrNichtDa):
		return &Fehler{Art: "server"}
	case errors.Is(err, spiel.ErrGesperrt):
		return &Fehler{Art: "gesperrt"}
	case errors.Is(err, spiel.ErrOrdner):
		return &Fehler{Art: "ordner"}
	case errors.Is(err, spiel.ErrKaputt):
		return &Fehler{Art: "kaputt"}
	case errors.Is(err, spiel.ErrUnecht):
		return &Fehler{Art: "unecht"}
	}
	return &Fehler{Art: "unbekannt"}
}

func (x *Api) fehler(err error) {
	x.protokoll("Fehler: %v", err)
	x.setze(func(z *Zustand) { z.Lage, z.Fehler = "fehler", x.deute(err) })
}

// Installiere legt den Ordner fest und beginnt zu laden.
func (x *Api) Installiere(ordner string, verknuepfung bool) error {
	if !filepath.IsAbs(ordner) {
		return errors.New("ordner")
	}
	x.aendere(func(e *Einstellungen) { e.Ordner = filepath.Clean(ordner) })
	if verknuepfung {
		if err := x.a.Umgebung.Verknuepfung(); err != nil {
			x.protokoll("Verknüpfung: %v", err)
		}
	}
	x.Lade()
	return nil
}

// Lade installiert, aktualisiert oder setzt einen angehaltenen Download fort.
func (x *Api) Lade() bool { return x.starte(func(ctx context.Context) { x.bringe(ctx, false) }) }

// Repariere liest alle Dateien nach und ersetzt, was nicht stimmt.
func (x *Api) Repariere() bool { return x.starte(func(ctx context.Context) { x.bringe(ctx, true) }) }

func (x *Api) bringe(ctx context.Context, gruendlich bool) {
	e := x.einbau()
	alt := e.Installiert()
	x.mu.Lock()
	m := x.man
	x.mu.Unlock()
	if m == nil && gruendlich {
		m = alt // ohne Internet wenigstens prüfen
	}
	if m == nil {
		x.suche(ctx)
		return
	}
	x.setze(func(z *Zustand) { z.Lage, z.Fehler, z.Fertig, z.Gesamt, z.Rest, z.Rate = "pruefen", nil, 0, 0, -1, -1 })
	if alt != nil && alt.Version != m.Version {
		if name, err := x.sichere(alt.Version); err != nil {
			x.fehler(err)
			return
		} else if name != "" {
			x.hinweis("gesichert", nil)
		}
	}
	n, err := e.Bringe(ctx, m, gruendlich)
	switch {
	case ctx.Err() != nil:
		x.setze(func(z *Zustand) { z.Lage, z.Angefangen = "pausiert", e.Angefangen() })
		return
	case err != nil:
		x.fehler(err)
		return
	case gruendlich && n == 0:
		x.hinweis("heil", nil)
	case gruendlich && alt != nil && alt.Version == m.Version:
		x.hinweis("repariert", map[string]string{"anzahl": fmt.Sprint(n)})
	default:
		x.hinweis("installiert", map[string]string{"version": m.Version})
	}
	x.beurteile(nil)
}

// Pause hält den Download an. Schon Geladenes bleibt.
func (x *Api) Pause() {
	x.mu.Lock()
	defer x.mu.Unlock()
	switch x.z.Lage {
	case "laden_neu", "laden_update", "laden_reparatur", "pruefen":
		if x.stop != nil {
			x.stop()
		}
	}
}

// Verwirf löscht einen angehaltenen Download.
func (x *Api) Verwirf() bool {
	return x.starte(func(ctx context.Context) {
		if err := x.einbau().Verwirf(); err != nil {
			x.fehler(err)
			return
		}
		x.beurteileNur(nil, false) // sonst finge das Laden sofort wieder an
	})
}

// Entferne löscht das Spiel. Spielstände bleiben.
func (x *Api) Entferne() bool {
	return x.starte(func(ctx context.Context) {
		x.setze(func(z *Zustand) { z.Lage = "entfernen" })
		if err := x.einbau().Entferne(); err != nil {
			x.fehler(err)
			return
		}
		x.hinweis("entfernt", nil)
		x.beurteile(nil)
	})
}

// Spiele startet das Spiel und wartet auf sein Ende.
func (x *Api) Spiele() bool {
	if !x.halteBauAn() {
		return false
	}
	return x.starte(func(ctx context.Context) {
		exe, eigen := x.einbau().Startprogramm(), false
		var args []string
		if exe == "" {
			exe, args, _ = x.eigenes()
			eigen = exe != ""
		}
		if exe == "" {
			x.beurteile(nil)
			return
		}
		x.setze(func(z *Zustand) { z.Lage, z.Fehler = "startet", nil })
		p, err := prozess.Frei(exe, args...)
		if err != nil {
			x.protokoll("Start: %v", err)
			x.setze(func(z *Zustand) {
				z.Lage, z.Fehler = "fehler", &Fehler{Art: map[bool]string{false: "start", true: "bau"}[eigen]}
			})
			return
		}
		beginn := time.Now()
		ende := make(chan error, 1)
		go func() { ende <- p.Wait() }()
		select {
		case err = <-ende: // sofort wieder zu
		case <-time.After(3 * time.Second):
			x.setze(func(z *Zustand) { z.Lage = "laeuft" })
			switch x.Einstellung().BeimStart {
			case "schliessen":
				x.a.Umgebung.Schliessen()
				return
			case "verkleinern":
				x.a.Umgebung.Verkleinern()
			}
			select {
			case err = <-ende:
			case <-ctx.Done(): // Launcher wird geschlossen, das Spiel läuft weiter
				return
			}
			x.a.Umgebung.NachVorn()
		}
		if err != nil && time.Since(beginn) < 20*time.Second {
			x.protokoll("Spiel beendet: %v", err)
			x.setze(func(z *Zustand) {
				z.Lage, z.Fehler = "fehler", &Fehler{Art: map[bool]string{false: "absturz", true: "absturz_eigen"}[eigen]}
			})
			return
		}
		x.suche(ctx)
	})
}

// Einstellung liefert die gespeicherten Einstellungen.
func (x *Api) Einstellung() Einstellungen { x.mu.Lock(); defer x.mu.Unlock(); return x.e }

// Stelle speichert Einstellungen aus der Oberfläche. Ordner und Projekt gehen eigene Wege.
func (x *Api) Stelle(n Einstellungen) {
	x.aendere(func(e *Einstellungen) {
		e.AutoUpdate, e.Bewegung, e.Hochladen = n.AutoUpdate, n.Bewegung, n.Hochladen
		if n.Tempo >= 0 && n.Tempo <= 1000 {
			e.Tempo = n.Tempo
		}
		switch n.BeimStart {
		case "verkleinern", "offen", "schliessen":
			e.BeimStart = n.BeimStart
		}
	})
	x.q.Tempo(int64(x.Einstellung().Tempo) << 20)
}

func (x *Api) aendere(f func(*Einstellungen)) {
	x.mu.Lock()
	f(&x.e)
	b, _ := json.MarshalIndent(x.e, "", " ")
	x.mu.Unlock()
	_ = os.MkdirAll(x.a.Daten, 0o755)
	t := x.datei("einstellungen.json")
	if os.WriteFile(t+".teil", b, 0o644) == nil {
		_ = os.Rename(t+".teil", t)
	}
}

// Platz sagt zu einem Ordner, wie viel frei ist.
type Platz struct {
	Ordner string `json:"ordner"`
	Frei   int64  `json:"frei"`
}

// WaehleOrdner öffnet die Ordnerauswahl für das Spiel. Leer = abgebrochen.
func (x *Api) WaehleOrdner() (Platz, error) {
	o, err := x.a.Umgebung.WaehleOrdner("Wohin mit dem Spiel?", vorhandenerOrdner(x.Einstellung().Ordner))
	if err != nil || o == "" {
		return Platz{}, err
	}
	// Nie direkt in einen fremden Ordner schreiben: eigener Unterordner, außer er ist leer oder schon unserer.
	inhalt, err := os.ReadDir(o)
	_, unser := os.Stat(filepath.Join(o, ".calloway"))
	if err != nil || (len(inhalt) > 0 && unser != nil) || filepath.Dir(o) == o {
		o = filepath.Join(o, "The Calloway")
	}
	return x.Platz(o), nil
}

// Platz liefert den freien Platz für einen Ordner, leer = der eingestellte.
func (x *Api) Platz(o string) Platz {
	if o == "" {
		o = x.Einstellung().Ordner
	}
	n, _ := spiel.Frei(o)
	return Platz{o, n}
}

func vorhandenerOrdner(o string) string {
	for o != filepath.Dir(o) {
		if s, err := os.Stat(o); err == nil && s.IsDir() {
			return o
		}
		o = filepath.Dir(o)
	}
	return o
}

// Oeffne zeigt einen der bekannten Ordner im Explorer.
func (x *Api) Oeffne(was string) error {
	e := x.Einstellung()
	o := map[string]string{"spiel": e.Ordner, "staende": x.a.Spielstaende, "daten": x.a.Daten, "projekt": e.Projekt, "paket": x.paketOrdner(),
		"logs": filepath.Join(e.Projekt, "Saved", "Logs")}[was]
	if o == "" {
		return errors.New("unbekannt")
	}
	if was == "daten" || was == "staende" {
		_ = os.MkdirAll(o, 0o755)
	}
	return x.a.Umgebung.Oeffne(vorhandenerOrdner(o))
}

// Bericht stellt zusammen, was bei einer Rückfrage hilft. Der Benutzername wird entfernt.
func (x *Api) Bericht() string {
	x.mu.Lock()
	z := x.z
	x.mu.Unlock()
	b, _ := os.ReadFile(x.datei("launcher.log"))
	zeilen := strings.Split(strings.TrimSpace(string(b)), "\n")
	if len(zeilen) > 40 {
		zeilen = zeilen[len(zeilen)-40:]
	}
	art := ""
	if z.Fehler != nil {
		art = z.Fehler.Art
	}
	t := fmt.Sprintf("The Calloway Launcher %s\nSpiel: %s, neueste: %s\nLage: %s %s\n\n%s\n", x.a.Version, z.Installiert, z.Neueste, z.Lage, art, strings.Join(zeilen, "\n"))
	if h, err := os.UserHomeDir(); err == nil && len(h) > 3 {
		t = strings.ReplaceAll(t, h, "~")
		t = strings.ReplaceAll(t, filepath.Base(h), "~")
	}
	return t
}

// Beenden hält laufende Arbeit an. Nichts geht verloren, beim nächsten Start geht es weiter.
func (x *Api) beenden() {
	x.mu.Lock()
	stop := x.stop
	x.zu = true
	if x.netz != nil {
		x.netz.Stop()
	}
	if x.bauWecker != nil {
		x.bauWecker.Stop()
	}
	x.mu.Unlock()
	if stop != nil {
		stop()
	}
	x.merkeBau()
	x.stoppeWerk()
	fertig := make(chan struct{})
	go func() { x.warteAufEnde(); close(fertig) }()
	select {
	case <-fertig:
	case <-time.After(5 * time.Second):
	}
}

// Beender liefert die Funktion fürs Programmende (nicht aus JavaScript erreichbar machen).
func Beender(x *Api) func() { return x.beenden }

// ZuletztBenutzt liefert die Launcher-Version, die in diesem Datenordner zuletzt lief.
func ZuletztBenutzt(daten string) string {
	var e Einstellungen
	b, err := os.ReadFile(filepath.Join(daten, "einstellungen.json"))
	if err != nil || json.Unmarshal(b, &e) != nil {
		return ""
	}
	return e.LauncherZuletzt
}
