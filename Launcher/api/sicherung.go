package api

import (
	"errors"
	"io"
	"os"
	"path/filepath"
	"regexp"
	"sort"
	"strings"
)

// Sicherung ist eine Kopie der Spielstände.
type Sicherung struct {
	Name    string `json:"name"`
	Datum   string `json:"datum"` // JJJJ-MM-TTThh:mm:ss
	Version string `json:"version"`
}

var sicherungsName = regexp.MustCompile(`^(\d{4}-\d{2}-\d{2})_(\d{2})-(\d{2})-(\d{2})_vor-([0-9A-Za-z.]+)(?:_\d+)?$`)

const maxSicherungen = 10

// sichere kopiert die Spielstände. Leerer Name: Es gab nichts zu sichern.
func (x *Api) sichere(version string) (string, error) {
	inhalt, err := os.ReadDir(x.a.Spielstaende)
	if errors.Is(err, os.ErrNotExist) || err == nil && len(inhalt) == 0 {
		return "", nil
	}
	if err != nil {
		return "", err
	}
	basis := x.a.Uhr().Format("2006-01-02_15-04-05") + "_vor-" + version
	name := basis
	for i := 2; ; i++ {
		if _, err := os.Stat(x.datei(filepath.Join("Sicherungen", name))); errors.Is(err, os.ErrNotExist) {
			break
		}
		name = basis + "_" + string(rune('0'+i))
	}
	ziel := x.datei(filepath.Join("Sicherungen", name))
	if err := kopiere(x.a.Spielstaende, ziel+".teil"); err != nil {
		return "", err
	}
	if err := os.Rename(ziel+".teil", ziel); err != nil {
		return "", err
	}
	for i, s := range x.Sicherungen() {
		if i >= maxSicherungen {
			_ = os.RemoveAll(x.datei(filepath.Join("Sicherungen", s.Name)))
		}
	}
	return name, nil
}

func kopiere(von, nach string) error {
	_ = os.RemoveAll(nach)
	return filepath.WalkDir(von, func(p string, d os.DirEntry, err error) error {
		if err != nil {
			return err
		}
		rel, err := filepath.Rel(von, p)
		if err != nil {
			return err
		}
		z := filepath.Join(nach, rel)
		if d.IsDir() {
			return os.MkdirAll(z, 0o755)
		}
		if !d.Type().IsRegular() {
			return nil
		}
		ein, err := os.Open(p)
		if err != nil {
			return err
		}
		defer ein.Close()
		aus, err := os.Create(z)
		if err != nil {
			return err
		}
		_, err = io.Copy(aus, ein)
		return errors.Join(err, aus.Close())
	})
}

// Sicherungen listet die Kopien, neueste zuerst.
func (x *Api) Sicherungen() []Sicherung {
	aus := []Sicherung{}
	eintraege, _ := os.ReadDir(x.datei("Sicherungen"))
	for _, e := range eintraege {
		if t := sicherungsName.FindStringSubmatch(e.Name()); t != nil && e.IsDir() {
			aus = append(aus, Sicherung{e.Name(), t[1] + "T" + strings.Join(t[2:5], ":"), t[5]})
		}
	}
	sort.Slice(aus, func(i, j int) bool { return aus[i].Name > aus[j].Name })
	return aus
}

// HoleZurueck spielt eine Sicherung ein. Der jetzige Stand wird vorher selbst gesichert.
func (x *Api) HoleZurueck(name string) error {
	if !sicherungsName.MatchString(name) {
		return errors.New("unbekannte Sicherung")
	}
	x.mu.Lock()
	lage := x.z.Lage
	x.mu.Unlock()
	if lage == "laeuft" || lage == "startet" {
		return errors.New("Das Spiel läuft noch.")
	}
	quelle := x.datei(filepath.Join("Sicherungen", name))
	if _, err := os.Stat(quelle); err != nil {
		return err
	}
	// erst vollständig danebenlegen, dann tauschen
	neu, alt := x.a.Spielstaende+".neu", x.a.Spielstaende+".alt"
	if err := kopiere(quelle, neu); err != nil {
		return err
	}
	if _, err := x.sichere("Zurueckholen"); err != nil {
		return err
	}
	_ = os.RemoveAll(alt)
	if err := os.Rename(x.a.Spielstaende, alt); err != nil && !errors.Is(err, os.ErrNotExist) {
		return err
	}
	if err := os.Rename(neu, x.a.Spielstaende); err != nil {
		_ = os.Rename(alt, x.a.Spielstaende)
		return err
	}
	return os.RemoveAll(alt)
}
