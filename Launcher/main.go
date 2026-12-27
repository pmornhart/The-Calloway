// The Calloway Launcher: lädt das Spiel, hält es aktuell und startet es.
//
// Nur diese Datei und fenster_*.go kennen Wails und Windows. Die Logik steckt in api, spiel,
// stueck, prozess und github und wird ohne Fenster getestet.
package main

import (
	"context"
	"embed"
	"io/fs"
	"os"
	"os/exec"
	"path/filepath"
	"strconv"
	"strings"
	"sync/atomic"
	"time"

	"github.com/wailsapp/wails/v2"
	"github.com/wailsapp/wails/v2/pkg/logger"
	"github.com/wailsapp/wails/v2/pkg/options"
	"github.com/wailsapp/wails/v2/pkg/options/assetserver"
	"github.com/wailsapp/wails/v2/pkg/options/windows"
	"github.com/wailsapp/wails/v2/pkg/runtime"

	"calloway-launcher/api"
	"calloway-launcher/spiel"
)

//go:embed all:oberflaeche
var eingebettet embed.FS

// Version wird beim Bauen gesetzt: -ldflags "-X main.Version=0.1.0"
var Version = "0.0.0"

const (
	quelle  = "https://github.com/pmornhart/the-calloway"
	exeName = "The Calloway Launcher.exe"
)

type fenster struct {
	ctx atomic.Pointer[context.Context]
}

func (f *fenster) mit(tue func(context.Context)) {
	if c := f.ctx.Load(); c != nil {
		tue(*c)
	}
}
func (f *fenster) Melde(name string, daten any) {
	f.mit(func(c context.Context) { runtime.EventsEmit(c, name, daten) })
}
func (f *fenster) WaehleOrdner(titel, start string) (o string, err error) {
	f.mit(func(c context.Context) {
		o, err = runtime.OpenDirectoryDialog(c, runtime.OpenDialogOptions{Title: titel, DefaultDirectory: start, CanCreateDirectories: true})
	})
	return o, err
}
func (f *fenster) Verkleinern() { f.mit(runtime.WindowMinimise) }
func (f *fenster) Schliessen()  { f.mit(runtime.Quit) }
func (f *fenster) NachVorn() {
	f.mit(func(c context.Context) {
		runtime.WindowUnminimise(c)
		runtime.WindowShow(c)
		// Falls Windows das Nach-vorn-Holen verweigert (Fokus-Sperre), hilft kurz „immer oben“.
		runtime.WindowSetAlwaysOnTop(c, true)
		runtime.WindowSetAlwaysOnTop(c, false)
	})
}
func (f *fenster) Oeffne(ordner string) error { return exec.Command("explorer.exe", ordner).Start() }
func (f *fenster) Verknuepfung() error        { return verknuepfungen(eigenesProgramm(), true) }
func (f *fenster) StarteNeu(exe string) error {
	return exec.Command(exe, "--nach", strconv.Itoa(os.Getpid())).Start()
}

func eigenesProgramm() string {
	p, err := os.Executable()
	if err != nil {
		return ""
	}
	return p
}

func lokal(teile ...string) string {
	b, err := os.UserCacheDir() // %LOCALAPPDATA%
	if err != nil {
		b = os.TempDir()
	}
	return filepath.Join(append([]string{b}, teile...)...)
}

func main() {
	args := map[string]string{}
	for i := 1; i+1 < len(os.Args); i += 2 {
		args[os.Args[i]] = os.Args[i+1]
	}
	if pid, err := strconv.Atoi(args["--nach"]); err == nil {
		warteAuf(pid, 60*time.Second) // ein Bau braucht zum Anhalten manchmal etwas
	}
	exe := eigenesProgramm()
	_ = os.Remove(exe + ".alt") // vom letzten Selbst-Update

	fest := lokal("Programs", "TheCalloway", exeName)
	if Version != "0.0.0" && args["--hier"] == "" {
		if neu := zieheEin(exe, fest); neu != "" {
			a := []string{"--nach", strconv.Itoa(os.Getpid())}
			if p := args["--projekt"]; p != "" {
				a = append(a, "--projekt", p)
			}
			if exec.Command(neu, a...).Start() == nil {
				return
			}
		}
	} else {
		exe = "" // Entwicklung: nie selbst austauschen
	}

	projekt := args["--projekt"]
	f := &fenster{}
	steuerung, err := api.Neu(api.Aufbau{Version: Version, Programm: exe, Daten: lokal("TheCallowayLauncher"),
		Spielstaende: lokal("TheCalloway", "Saved", "SaveGames"), SpielOrdner: lokal("Programs", "TheCalloway", "Spiel"),
		Projekt: projekt, Bauordner: bauordner(), Unreal: unrealDa(), Quelle: quelle, Umgebung: f})
	if err != nil {
		stirb(err)
	}
	oberflaeche, err := fs.Sub(eingebettet, "oberflaeche")
	if err != nil {
		stirb(err)
	}
	err = wails.Run(&options.App{
		Title: "The Calloway", Width: 1120, Height: 630, DisableResize: true, Frameless: true,
		BackgroundColour:   options.NewRGB(14, 11, 13), // kein weißes Aufblitzen beim Start
		AssetServer:        &assetserver.Options{Assets: oberflaeche},
		LogLevelProduction: logger.ERROR,
		Bind:               []interface{}{steuerung},
		OnStartup:          func(ctx context.Context) { f.ctx.Store(&ctx) },
		OnShutdown:         func(context.Context) { api.Beender(steuerung)() },
		SingleInstanceLock: &options.SingleInstanceLock{
			UniqueId:               "7d1f0c5e-2b64-4c1a-9f0e-calloway-launcher",
			OnSecondInstanceLaunch: func(options.SecondInstanceData) { f.NachVorn() },
		},
		Windows: &windows.Options{
			Theme: windows.Dark, DisablePinchZoom: true, IsZoomControlEnabled: false,
			WebviewUserDataPath: lokal("TheCallowayLauncher", "WebView2"), Messages: meldungen(),
		},
	})
	if err != nil {
		stirb(err)
	}
}

// bauordner ist der Platz, an dem der Launcher das Spiel selbst baut. Unreal verträgt keine langen Pfade
// und keine Sonderzeichen, dann weicht er auf einen kurzen Ordner auf demselben Laufwerk aus.
func bauordner() string {
	o := lokal("CallowayBau")
	glatt := len(o) <= 60
	for _, r := range o {
		glatt = glatt && r > ' ' && r < 127
	}
	if l := filepath.VolumeName(o); !glatt && l != "" {
		return l + `\CallowayBau`
	}
	return o
}

// unrealDa sucht eine Unreal Engine an denselben Stellen wie Skripte/Calloway.ps1.
func unrealDa() bool {
	if b, err := os.ReadFile(filepath.Join(os.Getenv("ProgramData"), "Epic", "UnrealEngineLauncher", "LauncherInstalled.dat")); err == nil && strings.Contains(string(b), `"UE_5.`) {
		return true
	}
	var orte []string
	if h, err := os.UserHomeDir(); err == nil {
		orte = append(orte, filepath.Join(h, "Epic Games"))
	}
	for l := 'C'; l <= 'Z'; l++ {
		for _, o := range []string{`Epic Games`, `Program Files\Epic Games`, `Unreal Engine`} {
			orte = append(orte, string(l)+`:\`+o)
		}
	}
	for _, o := range orte {
		if t, _ := filepath.Glob(filepath.Join(o, "UE_5*", "Engine", "Build", "Build.version")); len(t) > 0 {
			return true
		}
	}
	return false
}

// zieheEin kopiert den Launcher aus dem Download-Ordner an seinen festen Platz und legt Verknüpfungen an.
// Rückgabe: Programm, das stattdessen starten soll, oder leer.
func zieheEin(exe, fest string) string {
	if a, err := os.Stat(exe); err == nil {
		if b, err := os.Stat(fest); err == nil && os.SameFile(a, b) {
			return ""
		}
	}
	if zuletzt := api.ZuletztBenutzt(lokal("TheCallowayLauncher")); zuletzt != "" && spiel.Neuer(zuletzt, Version) {
		if _, err := os.Stat(fest); err == nil {
			return fest // dort liegt schon eine neuere Fassung
		}
	}
	b, err := os.ReadFile(exe)
	if err != nil || os.MkdirAll(filepath.Dir(fest), 0o755) != nil || os.WriteFile(fest+".neu", b, 0o755) != nil {
		return ""
	}
	_ = os.Remove(fest + ".alt")
	_ = os.Rename(fest, fest+".alt") // geht auch, während er läuft
	if os.Rename(fest+".neu", fest) != nil {
		_ = os.Rename(fest+".alt", fest)
		return ""
	}
	_ = verknuepfungen(fest, false)
	return fest
}

// stirb schreibt den Grund in eine Datei, denn ein Fensterprogramm hat keine Konsole.
func stirb(err error) {
	_ = os.MkdirAll(lokal("TheCallowayLauncher"), 0o755)
	_ = os.WriteFile(lokal("TheCallowayLauncher", "Startfehler.txt"), []byte(err.Error()), 0o644)
	os.Exit(1)
}

func meldungen() *windows.Messages {
	return &windows.Messages{
		InstallationRequired: "Für die Anzeige fehlt ein Baustein von Windows (WebView2). Klick auf OK, dann wird er geholt und installiert. Das dauert einen Moment, bitte warten.",
		UpdateRequired:       "Ein Baustein von Windows (WebView2) ist zu alt. Klick auf OK, dann wird er aktualisiert. Das dauert einen Moment, bitte warten.",
		MissingRequirements:  "Es fehlt noch etwas",
		Webview2NotInstalled: "WebView2 ist nicht installiert",
		Error:                "Fehler",
		FailedToInstall:      "Die Installation hat nicht geklappt. Bitte versuch es nochmal.",
		DownloadPage:         "Für die Anzeige fehlt ein Baustein von Windows (WebView2). Klick auf OK, dann öffnet sich die Seite von Microsoft zum Herunterladen. Nötig ist mindestens Version: ",
		PressOKToInstall:     "Klick auf OK zum Installieren.",
		ContactAdmin:         "Für die Anzeige fehlt ein Baustein von Windows (WebView2). Auf diesem PC darfst du ihn nicht selbst installieren. Frag die Person, die den PC verwaltet.",
		InvalidFixedWebview2: "Der Baustein WebView2 passt nicht. Lade den Launcher bitte neu herunter.",
		WebView2ProcessCrash: "Die Anzeige ist abgestürzt. Der Launcher muss neu gestartet werden.",
	}
}
