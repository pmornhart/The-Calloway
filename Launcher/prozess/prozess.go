// Paket prozess startet ein fremdes Programm (z. B. ein PowerShell-Skript) und liefert dessen
// Ausgabe zeilenweise. Abbruch über context: das Programm wird samt Kindprozessen beendet.
//
// Der plattformabhängige Teil (Fenster verstecken, Prozessbaum beenden) steckt hinter
// vorbereite() in prozess_windows.go und prozess_unix.go.
package prozess

import (
	"bytes"
	"context"
	"errors"
	"os/exec"
	"sync"
	"time"
	"unicode/utf8"
)

// Zeile ist eine Ausgabezeile des gestarteten Programms.
type Zeile struct {
	Quelle string `json:"quelle"` // "aus" (stdout) oder "fehler" (stderr)
	Text   string `json:"text"`
}

// Befehl beschreibt, was gestartet wird.
type Befehl struct {
	Programm string
	Args     []string
	Ordner   string   // Arbeitsordner, leer = aktueller
	Leise    bool     // niedriger Vorrang, alles andere auf dem PC geht vor
	Umgebung []string // zusätzliche KEY=WERT-Einträge, nil = Umgebung erben
	// Dekoder wandelt rohe Bytes einer Zeile in Text. nil = Dekodiere (UTF-8, sonst CP850).
	Dekoder func([]byte) string
	// Nachfrist: wie lange nach Programmende noch auf offene Ausgabekanäle gewartet wird
	// (Enkelprozesse können sie offen halten). 0 = 2 Sekunden.
	Nachfrist time.Duration
}

// MaxZeile begrenzt die Länge einer einzelnen Zeile. Längere Zeilen werden geteilt.
const MaxZeile = 16 * 1024

// Laufe startet den Befehl, ruft zeile() für jede Ausgabezeile auf und wartet auf das Ende.
// Rückgabe: Exit-Code des Programms (-1, wenn es nicht regulär endete) und ein Fehler,
// falls der Start scheiterte oder ctx abgebrochen wurde (dann ctx.Err()).
// zeile() wird nie gleichzeitig aus zwei Goroutinen aufgerufen.
func Laufe(ctx context.Context, b Befehl, zeile func(Zeile)) (int, error) {
	cmd := exec.CommandContext(ctx, b.Programm, b.Args...)
	cmd.Dir = b.Ordner
	if b.Umgebung != nil {
		cmd.Env = append(cmd.Environ(), b.Umgebung...)
	}
	dekoder := b.Dekoder
	if dekoder == nil {
		dekoder = Dekodiere
	}
	var mu sync.Mutex
	melde := func(quelle string) func([]byte) {
		return func(roh []byte) {
			mu.Lock()
			defer mu.Unlock()
			zeile(Zeile{Quelle: quelle, Text: dekoder(roh)})
		}
	}
	aus := &zeilenSchreiber{melde: melde("aus")}
	fehler := &zeilenSchreiber{melde: melde("fehler")}
	// Schreiber statt StdoutPipe: so kopiert os/exec selbst, und WaitDelay begrenzt das Warten,
	// wenn ein Enkelprozess die Ausgabe offen hält.
	cmd.Stdout = aus
	cmd.Stderr = fehler
	cmd.WaitDelay = b.Nachfrist
	if cmd.WaitDelay == 0 {
		cmd.WaitDelay = 2 * time.Second
	}
	aufraeumen, err := vorbereite(cmd)
	if err != nil {
		return -1, err
	}
	defer aufraeumen()
	if b.Leise {
		leise(cmd)
	}

	if err := cmd.Start(); err != nil {
		return -1, err
	}
	if err := nachStart(cmd); err != nil {
		_ = cmd.Cancel()
		_ = cmd.Wait()
		return -1, err
	}
	err = cmd.Wait()
	aus.Schluss()
	fehler.Schluss()

	if ctx.Err() != nil {
		return -1, ctx.Err()
	}
	var ende *exec.ExitError
	if errors.As(err, &ende) {
		return ende.ExitCode(), nil
	}
	if errors.Is(err, exec.ErrWaitDelay) {
		// Programm ist fertig, nur ein Enkelprozess hielt die Ausgabe offen.
		return cmd.ProcessState.ExitCode(), nil
	}
	if err != nil {
		return -1, err
	}
	return 0, nil
}

// zeilenSchreiber sammelt Bytes und gibt vollständige Zeilen weiter.
// Zeilenende ist \n, \r\n oder ein einzelnes \r (Fortschrittsanzeigen, die sich überschreiben).
// Eine Zeile wird gemeldet, sobald ihr Ende da ist, auch wenn es ein \r am Ende eines Stücks ist.
type zeilenSchreiber struct {
	melde     func([]byte)
	rest      []byte
	offenesCR bool // letztes Stück endete auf \r: ein \n am Anfang des nächsten gehört dazu
	crWarLeer bool // vor diesem \r stand nichts (mögliche Leerzeile \r\n über zwei Stücke)
}

func (z *zeilenSchreiber) Write(p []byte) (int, error) {
	n := len(p)
	if z.offenesCR && len(p) > 0 {
		z.offenesCR = false
		if p[0] == '\n' {
			p = p[1:]
			if z.crWarLeer {
				z.gib(nil)
			}
		}
	}
	z.rest = append(z.rest, p...)
	for {
		i := bytes.IndexAny(z.rest, "\r\n")
		if i < 0 {
			break
		}
		zeile := z.rest[:i]
		weiter := i + 1
		switch {
		case z.rest[i] == '\n':
			z.gib(zeile)
		case weiter < len(z.rest) && z.rest[weiter] == '\n': // \r\n
			weiter++
			z.gib(zeile)
		case weiter == len(z.rest): // \r am Stückende: kann der Anfang von \r\n sein
			z.offenesCR = true
			z.crWarLeer = len(zeile) == 0
			if len(zeile) > 0 {
				z.gib(zeile)
			}
		default: // einzelnes \r mitten im Text: Fortschrittszeile
			if len(zeile) > 0 {
				z.gib(zeile)
			}
		}
		z.rest = z.rest[weiter:]
	}
	for len(z.rest) > MaxZeile {
		z.gib(z.rest[:MaxZeile])
		z.rest = z.rest[MaxZeile:]
	}
	return n, nil
}

// Schluss gibt eine letzte Zeile ohne Zeilenende aus.
func (z *zeilenSchreiber) Schluss() {
	if len(z.rest) > 0 {
		z.gib(z.rest)
	}
	z.rest = nil
}

func (z *zeilenSchreiber) gib(roh []byte) {
	for len(roh) > MaxZeile {
		z.melde(roh[:MaxZeile])
		roh = roh[MaxZeile:]
	}
	z.melde(roh)
}

// Dekodiere liefert Text aus den Bytes einer Zeile: gültiges UTF-8 bleibt, alles andere wird als
// Codepage 850 gelesen (deutsche Windows-Konsole, z. B. Ausgabe von Windows PowerShell 5.1,
// robocopy, cmd). Ein UTF-8-BOM am Anfang wird entfernt.
func Dekodiere(roh []byte) string {
	roh = bytes.TrimPrefix(roh, []byte{0xEF, 0xBB, 0xBF})
	if utf8.Valid(roh) {
		return string(roh)
	}
	runen := make([]rune, 0, len(roh))
	for _, b := range roh {
		if b < 0x80 {
			runen = append(runen, rune(b))
		} else {
			runen = append(runen, cp850[b-0x80])
		}
	}
	return string(runen)
}

// Obere Hälfte der Codepage 850 (0x80 bis 0xFF).
var cp850 = [128]rune{
	'Ç', 'ü', 'é', 'â', 'ä', 'à', 'å', 'ç', 'ê', 'ë', 'è', 'ï', 'î', 'ì', 'Ä', 'Å',
	'É', 'æ', 'Æ', 'ô', 'ö', 'ò', 'û', 'ù', 'ÿ', 'Ö', 'Ü', 'ø', '£', 'Ø', '×', 'ƒ',
	'á', 'í', 'ó', 'ú', 'ñ', 'Ñ', 'ª', 'º', '¿', '®', '¬', '½', '¼', '¡', '«', '»',
	'░', '▒', '▓', '│', '┤', 'Á', 'Â', 'À', '©', '╣', '║', '╗', '╝', '¢', '¥', '┐',
	'└', '┴', '┬', '├', '─', '┼', 'ã', 'Ã', '╚', '╔', '╩', '╦', '╠', '═', '╬', '¤',
	'ð', 'Ð', 'Ê', 'Ë', 'È', 'ı', 'Í', 'Î', 'Ï', '┘', '┌', '█', '▄', '¦', 'Ì', '▀',
	'Ó', 'ß', 'Ô', 'Ò', 'õ', 'Õ', 'µ', 'þ', 'Þ', 'Ú', 'Û', 'Ù', 'ý', 'Ý', '¯', '´',
	'\u00AD', '±', '‗', '¾', '¶', '§', '÷', '¸', '°', '¨', '·', '¹', '³', '²', '■', '\u00A0',
}
