package spiel

import (
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"io/fs"
	"os"
	"path/filepath"
	"sort"
	"strings"

	"github.com/klauspost/compress/zstd"

	"calloway-launcher/stueck"
)

// maxPaket begrenzt eine Paketdatei. GitHub erlaubt knapp 2 GiB je Datei, kleiner ist besser:
// Reißt beim Hochladen die Verbindung ab, beginnt nur diese eine Datei neu.
var maxPaket int64 = 256 << 20

const mittlereStueckgroesse = 256 << 10

// Gepackt ist das Ergebnis von Packe: Dateien, die hochgeladen werden müssen.
type Gepackt struct {
	Manifest *Manifest
	Stand    SpielStand
	Dateien  []string // volle Pfade: neue Pakete und das Manifest
	Neu      int64    // Bytes in neuen Paketen
}

// auslassen: Dateien, die ein fertiges Spiel nicht braucht.
func auslassen(pfad string) bool {
	k := strings.ToLower(pfad)
	return strings.HasSuffix(k, ".pdb") || strings.HasPrefix(k, "manifest_") && strings.HasSuffix(k, ".txt") ||
		strings.Contains("/"+k, "/saved/") || strings.HasPrefix(k, intern+"/")
}

// Packe zerlegt den fertigen Spielordner. Stücke, die schon in alt (der letzten Fassung) liegen,
// werden wiederverwendet und nicht noch einmal hochgeladen.
func Packe(ctx context.Context, ordner, ausgabe string, alt *Manifest, version, tag, datum string, melde func(fertig, gesamt int64)) (*Gepackt, error) {
	if !VersionOk(version) {
		return nil, fmt.Errorf("die Versionsnummer braucht drei Zahlen, zum Beispiel 0.1.0")
	}
	type eintrag struct {
		pfad    string
		groesse int64
	}
	var liste []eintrag
	var gesamt, fertig int64
	err := filepath.WalkDir(ordner, func(p string, d fs.DirEntry, err error) error {
		if err != nil || d.IsDir() {
			return err
		}
		rel, err := filepath.Rel(ordner, p)
		if err != nil {
			return err
		}
		rel = filepath.ToSlash(rel)
		if auslassen(rel) {
			return nil
		}
		if !PfadOk(rel) {
			return fmt.Errorf("dieser Dateiname geht nicht: %s", rel)
		}
		i, err := d.Info()
		if err != nil {
			return err
		}
		if !i.Mode().IsRegular() {
			return fmt.Errorf("keine normale Datei: %s", rel)
		}
		liste = append(liste, eintrag{rel, i.Size()})
		gesamt += i.Size()
		return nil
	})
	if err != nil {
		return nil, err
	}
	sort.Slice(liste, func(i, j int) bool { return liste[i].pfad < liste[j].pfad })
	m := &Manifest{Format: Format, Version: version}
	for _, l := range liste { // die Start-.exe liegt ganz oben im Ordner
		if !strings.Contains(l.pfad, "/") && strings.HasSuffix(strings.ToLower(l.pfad), ".exe") {
			if m.Start != "" {
				return nil, fmt.Errorf("zwei Programme ganz oben im Spielordner: %s und %s", m.Start, l.pfad)
			}
			m.Start = l.pfad
		}
	}
	if m.Start == "" {
		return nil, fmt.Errorf("im Ordner %s liegt kein Spiel (keine .exe)", ordner)
	}
	if err := os.MkdirAll(ausgabe, 0o755); err != nil {
		return nil, err
	}

	bekannt := map[string]int{} // Hash -> Nummer in m.Stuecke
	altStueck := map[string]Stueck{}
	altPaket := map[int]int{} // Nummer in alt.Pakete -> Nummer in m.Pakete
	if alt != nil {
		for _, s := range alt.Stuecke {
			altStueck[s.Hash] = s
		}
	}
	e := &Gepackt{Manifest: m}
	packer, err := zstd.NewWriter(nil, zstd.WithEncoderLevel(zstd.SpeedDefault), zstd.WithEncoderConcurrency(1))
	if err != nil {
		return nil, err
	}
	defer packer.Close()
	var paket *os.File
	aktuell := -1
	schliesse := func() error {
		if paket == nil {
			return nil
		}
		err := paket.Close()
		paket = nil
		return err
	}
	defer schliesse()
	lege := func(b []byte) (int, error) {
		h := stueckHash(b)
		if n, ok := bekannt[h]; ok {
			return n, nil
		}
		s := Stueck{Hash: h, Groesse: int64(len(b))}
		if a, ok := altStueck[h]; ok && a.Groesse == s.Groesse {
			n, ok := altPaket[a.Paket]
			if !ok {
				n = len(m.Pakete)
				altPaket[a.Paket] = n
				m.Pakete = append(m.Pakete, alt.Pakete[a.Paket])
			}
			a.Paket = n
			s = a
		} else {
			daten := b
			if g := packer.EncodeAll(b, nil); len(g) < len(b)*97/100 {
				daten = g
			}
			if paket != nil && m.Pakete[aktuell].Groesse+int64(len(daten)) > maxPaket {
				if err := schliesse(); err != nil {
					return 0, err
				}
			}
			if paket == nil {
				name := fmt.Sprintf("spiel-%s-%03d.paket", version, len(e.Dateien)+1)
				f, err := os.Create(filepath.Join(ausgabe, name))
				if err != nil {
					return 0, err
				}
				paket, aktuell = f, len(m.Pakete)
				m.Pakete = append(m.Pakete, Verweis{Tag: tag, Name: name})
				e.Dateien = append(e.Dateien, f.Name())
			}
			if _, err := paket.Write(daten); err != nil {
				return 0, err
			}
			s.Paket, s.Ab, s.Laenge = aktuell, m.Pakete[aktuell].Groesse, int64(len(daten))
			m.Pakete[aktuell].Groesse += s.Laenge
			e.Neu += s.Laenge
		}
		bekannt[h] = len(m.Stuecke)
		m.Stuecke = append(m.Stuecke, s)
		return bekannt[h], nil
	}

	schneider, err := stueck.Neu(stueck.Standard(mittlereStueckgroesse))
	if err != nil {
		return nil, err
	}
	for _, l := range liste {
		f, err := os.Open(filepath.Join(ordner, filepath.FromSlash(l.pfad)))
		if err != nil {
			return nil, err
		}
		h := sha256.New()
		d := Datei{Pfad: l.pfad, Stuecke: []int{}}
		err = schneider.Lesen(io.TeeReader(f, h), func(_ int64, b []byte) error {
			if err := ctx.Err(); err != nil {
				return err
			}
			n, err := lege(b)
			d.Stuecke = append(d.Stuecke, n)
			d.Groesse += int64(len(b))
			fertig += int64(len(b))
			if melde != nil {
				melde(fertig, gesamt)
			}
			return err
		})
		f.Close()
		if err != nil {
			return nil, fmt.Errorf("%s: %w", l.pfad, err)
		}
		d.SHA256 = hex.EncodeToString(h.Sum(nil))
		m.Dateien = append(m.Dateien, d)
	}
	if err := schliesse(); err != nil {
		return nil, err
	}
	if err := m.pruefe(); err != nil {
		return nil, err
	}
	roh, err := json.Marshal(m)
	if err != nil {
		return nil, err
	}
	name := "spiel-" + version + ".json"
	if err := os.WriteFile(filepath.Join(ausgabe, name), roh, 0o644); err != nil {
		return nil, err
	}
	e.Dateien = append(e.Dateien, filepath.Join(ausgabe, name))
	summe := sha256.Sum256(roh)
	e.Stand = SpielStand{Version: version, Datum: datum, Groesse: m.Groesse(),
		Manifest: Verweis{Tag: tag, Name: name, Groesse: int64(len(roh)), SHA256: hex.EncodeToString(summe[:])}}
	return e, nil
}
