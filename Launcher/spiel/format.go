// Paket spiel lädt, aktualisiert und repariert The Calloway und baut die Pakete dafür.
//
// Ablauf in Kürze: Das Spiel wird beim Veröffentlichen in Stücke von rund 256 KB geschnitten.
// Die Stücke liegen gesammelt in Paketdateien auf GitHub. Ein Verzeichnis (Manifest) sagt, welche
// Datei aus welchen Stücken besteht. Der Launcher lädt nur Stücke, die auf dem PC noch fehlen.
package spiel

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"path"
	"strconv"
	"strings"
)

// Format ist die Fassung von stand.json und Manifest. Bei unverträglichen Änderungen hochzählen.
const Format = 1

// Verweis zeigt auf eine Datei in einem GitHub-Release.
type Verweis struct {
	Tag     string `json:"tag"`
	Name    string `json:"name"`
	Groesse int64  `json:"groesse"`
	SHA256  string `json:"sha256,omitempty"`
}

// Neuigkeit ist eine Karte im Launcher.
type Neuigkeit struct {
	Datum   string   `json:"datum"` // JJJJ-MM-TT
	Titel   string   `json:"titel"`
	Text    []string `json:"text"`
	Version string   `json:"version,omitempty"`
	Art     string   `json:"art,omitempty"`  // "spiel" oder "launcher", leer = spiel
	Bild    string   `json:"bild,omitempty"` // Name eines mitgelieferten Bildes
}

// SpielStand beschreibt die neueste Fassung des Spiels.
type SpielStand struct {
	Version  string  `json:"version"`
	Datum    string  `json:"datum"`
	Groesse  int64   `json:"groesse"` // Platz auf der Festplatte
	Manifest Verweis `json:"manifest"`
}

// LauncherStand beschreibt die neueste Fassung des Launchers.
type LauncherStand struct {
	Version string  `json:"version"`
	Datei   Verweis `json:"datei"`
}

// Stand ist der Inhalt von stand.json im neuesten Release.
type Stand struct {
	Format      int            `json:"format"`
	Spiel       *SpielStand    `json:"spiel,omitempty"`
	Launcher    *LauncherStand `json:"launcher,omitempty"`
	Neuigkeiten []Neuigkeit    `json:"neuigkeiten,omitempty"`
}

// Stueck ist ein Teil einer Datei: Prüfsumme und Größe entpackt, dazu der Ort im Paket.
type Stueck struct {
	Hash    string `json:"h"` // erste 16 Bytes von SHA-256, hexadezimal
	Groesse int64  `json:"g"`
	Paket   int    `json:"p"`
	Ab      int64  `json:"a"`
	Laenge  int64  `json:"l"` // im Paket; gleich Groesse heißt: nicht gepackt
}

// Datei ist eine Datei des Spiels.
type Datei struct {
	Pfad    string `json:"pfad"` // mit /
	Groesse int64  `json:"groesse"`
	SHA256  string `json:"sha256"`
	Stuecke []int  `json:"stuecke"`
}

// Manifest beschreibt eine vollständige Fassung des Spiels.
type Manifest struct {
	Format  int       `json:"format"`
	Version string    `json:"version"`
	Start   string    `json:"start"` // Programm, das den Start übernimmt
	Pakete  []Verweis `json:"pakete"`
	Stuecke []Stueck  `json:"stuecke"`
	Dateien []Datei   `json:"dateien"`
}

// Groesse liefert den Platzbedarf auf der Festplatte.
func (m *Manifest) Groesse() (n int64) {
	for _, d := range m.Dateien {
		n += d.Groesse
	}
	return n
}

func (m *Manifest) datei(pfad string) *Datei {
	for i := range m.Dateien {
		if strings.EqualFold(m.Dateien[i].Pfad, pfad) {
			return &m.Dateien[i]
		}
	}
	return nil
}

// MaxStueck ist die größte erlaubte Stückgröße. Schützt vor unsinnigen Angaben.
const MaxStueck = 8 << 20

// ErrUnecht: Angaben vom Server sind unvollständig oder unsinnig.
var ErrUnecht = errors.New("Angaben vom Server sind nicht in Ordnung")

// LiesManifest liest und prüft ein Manifest. Was hier durchkommt, kann keine Datei
// außerhalb des Spielordners treffen.
func LiesManifest(roh []byte) (*Manifest, error) {
	m := &Manifest{}
	if err := json.Unmarshal(roh, m); err != nil {
		return nil, fmt.Errorf("%w: %v", ErrUnecht, err)
	}
	return m, m.pruefe()
}

func (m *Manifest) pruefe() error {
	schlecht := func(f string, a ...any) error { return fmt.Errorf("%w: "+f, append([]any{ErrUnecht}, a...)...) }
	if m.Format != Format {
		return schlecht("Format %d", m.Format)
	}
	if !VersionOk(m.Version) || len(m.Dateien) == 0 {
		return schlecht("Version oder Dateien fehlen")
	}
	for _, p := range m.Pakete {
		if err := p.pruefe(); err != nil {
			return err
		}
	}
	for i, s := range m.Stuecke {
		if len(s.Hash) != 32 || s.Groesse <= 0 || s.Groesse > MaxStueck || s.Laenge <= 0 || s.Laenge > s.Groesse ||
			s.Paket < 0 || s.Paket >= len(m.Pakete) || s.Ab < 0 || s.Ab > m.Pakete[s.Paket].Groesse-s.Laenge {
			return schlecht("Stück %d", i)
		}
	}
	gesehen := map[string]bool{}
	for _, d := range m.Dateien {
		k := strings.ToLower(d.Pfad)
		if !PfadOk(d.Pfad) || gesehen[k] || len(d.SHA256) != 64 {
			return schlecht("Datei %q", d.Pfad)
		}
		gesehen[k] = true
		var n int64
		for _, i := range d.Stuecke {
			if i < 0 || i >= len(m.Stuecke) {
				return schlecht("Datei %q", d.Pfad)
			}
			n += m.Stuecke[i].Groesse
		}
		if n != d.Groesse {
			return schlecht("Größe von %q", d.Pfad)
		}
	}
	if m.datei(m.Start) == nil || !strings.HasSuffix(strings.ToLower(m.Start), ".exe") {
		return schlecht("Startprogramm %q", m.Start)
	}
	return nil
}

func (v Verweis) pruefe() error {
	if !nameOk(v.Tag) || !nameOk(v.Name) || v.Groesse <= 0 {
		return fmt.Errorf("%w: Verweis %q/%q", ErrUnecht, v.Tag, v.Name)
	}
	return nil
}

func nameOk(s string) bool {
	if s == "" || len(s) > 120 || s[0] == '.' {
		return false
	}
	for _, r := range s {
		if !(r >= 'a' && r <= 'z' || r >= 'A' && r <= 'Z' || r >= '0' && r <= '9' || r == '.' || r == '-' || r == '_') {
			return false
		}
	}
	return true
}

// PfadOk lässt nur einfache Pfade unterhalb des Spielordners zu, die auch Windows versteht.
func PfadOk(p string) bool {
	if p == "" || len(p) > 200 || path.Clean(p) != p || strings.HasPrefix(p, "/") || strings.ContainsAny(p, "\\:*?\"<>|") {
		return false
	}
	for i, teil := range strings.Split(p, "/") {
		if teil == ".." || teil == "." || strings.HasSuffix(teil, ".") || strings.HasSuffix(teil, " ") {
			return false
		}
		if i == 0 && strings.EqualFold(teil, intern) {
			return false
		}
		stamm := strings.ToUpper(strings.SplitN(teil, ".", 2)[0])
		switch stamm {
		case "CON", "PRN", "AUX", "NUL":
			return false
		}
		if len(stamm) == 4 && (strings.HasPrefix(stamm, "COM") || strings.HasPrefix(stamm, "LPT")) && stamm[3] >= '0' && stamm[3] <= '9' {
			return false
		}
		for _, r := range teil {
			if r < 32 {
				return false
			}
		}
	}
	return true
}

// LiesStand liest und prüft stand.json.
func LiesStand(roh []byte) (*Stand, error) {
	s := &Stand{}
	if err := json.Unmarshal(roh, s); err != nil {
		return nil, fmt.Errorf("%w: %v", ErrUnecht, err)
	}
	if s.Format != Format {
		return nil, fmt.Errorf("%w: Format %d", ErrUnecht, s.Format)
	}
	if s.Spiel != nil {
		if err := s.Spiel.Manifest.pruefe(); err != nil || !VersionOk(s.Spiel.Version) || len(s.Spiel.Manifest.SHA256) != 64 {
			return nil, fmt.Errorf("%w: Spiel", ErrUnecht)
		}
	}
	if s.Launcher != nil {
		if err := s.Launcher.Datei.pruefe(); err != nil || !VersionOk(s.Launcher.Version) || len(s.Launcher.Datei.SHA256) != 64 {
			return nil, fmt.Errorf("%w: Launcher", ErrUnecht)
		}
	}
	return s, nil
}

func versionsTeile(v string) ([3]int, bool) {
	var t [3]int
	teile := strings.Split(v, ".")
	if len(teile) != 3 {
		return t, false
	}
	for i, s := range teile {
		n, err := strconv.Atoi(s)
		if err != nil || n < 0 || n > 99999 || strconv.Itoa(n) != s {
			return t, false
		}
		t[i] = n
	}
	return t, true
}

// VersionOk: drei Zahlen mit Punkten, zum Beispiel 0.3.1.
func VersionOk(v string) bool { _, ok := versionsTeile(v); return ok }

// Neuer meldet, ob Version a neuer ist als b. Unlesbares gilt nie als neuer.
func Neuer(a, b string) bool {
	x, ok := versionsTeile(a)
	if !ok {
		return false
	}
	y, _ := versionsTeile(b)
	for i := range x {
		if x[i] != y[i] {
			return x[i] > y[i]
		}
	}
	return false
}

func stueckHash(b []byte) string {
	h := sha256.Sum256(b)
	return hex.EncodeToString(h[:16])
}
