// Paket stueck: inhaltsbasierte Stückelung nach FastCDC
// (Xia u. a., "FastCDC: a Fast and Efficient Content-Defined Chunking Approach
// for Data Deduplication", USENIX ATC 2016), mit "normalized chunking" Stufe 2.
//
// Die Schnittstellen hängen nur vom Inhalt ab (Gear-Hash über die letzten
// höchstens 64 Bytes). Wird vorn etwas eingefügt oder gelöscht, finden sich die
// alten Schnittstellen dahinter wieder.
//
// Bewusst ohne fremde Bibliothek: Die Gear-Tabelle entsteht aus splitmix64 mit
// festem Startwert und ist damit in jeder Sprache nachbaubar.
package stueck

import (
	"errors"
	"io"
	"math/bits"
)

// Parameter der Stückelung in Bytes. Mittel muss eine Zweierpotenz sein.
type Parameter struct {
	Min    int // darunter wird nie geschnitten (außer am Dateiende)
	Mittel int // Zielgröße; die echte Durchschnittsgröße liegt etwas darüber
	Max    int // spätestens hier wird geschnitten
}

// Standard liefert Min = Mittel/4 und Max = Mittel*4.
func Standard(mittel int) Parameter {
	return Parameter{Min: mittel / 4, Mittel: mittel, Max: mittel * 4}
}

// GearStart ist der Startwert der Gear-Tabelle. Ändern heißt: alle Schnittstellen
// ändern sich, alte Stücke werden nicht mehr wiedererkannt.
const GearStart = 0x43414c4c4f574159 // "CALLOWAY"

var gear [256]uint64

func init() {
	x := uint64(GearStart)
	for i := range gear {
		// splitmix64
		x += 0x9e3779b97f4a7c15
		z := x
		z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9
		z = (z ^ (z >> 27)) * 0x94d049bb133111eb
		gear[i] = z ^ (z >> 31)
	}
}

// Stueckler schneidet Daten in Stücke.
type Stueckler struct {
	p            Parameter
	maskS, maskL uint64
}

// Neu prüft die Parameter und baut die Masken.
func Neu(p Parameter) (*Stueckler, error) {
	if p.Mittel < 256 || bits.OnesCount(uint(p.Mittel)) != 1 {
		return nil, errors.New("stueck: Mittel muss eine Zweierpotenz ab 256 sein")
	}
	if p.Min < 64 || p.Min >= p.Mittel || p.Max <= p.Mittel {
		return nil, errors.New("stueck: es muss 64 <= Min < Mittel < Max gelten")
	}
	k := bits.TrailingZeros(uint(p.Mittel))
	// Die obersten Bits des Hashs hängen von den meisten Bytes ab (bis 64).
	oben := func(n int) uint64 { return ^uint64(0) << (64 - n) }
	return &Stueckler{p: p, maskS: oben(k + 2), maskL: oben(k - 2)}, nil
}

// Parameter gibt die benutzten Parameter zurück.
func (s *Stueckler) Parameter() Parameter { return s.p }

// Schnitt liefert die Länge des ersten Stücks von daten. Der Aufrufer muss
// mindestens Max Bytes übergeben, außer am Dateiende.
func (s *Stueckler) Schnitt(daten []byte) int {
	n := len(daten)
	if n <= s.p.Min {
		return n
	}
	if n > s.p.Max {
		n = s.p.Max
	}
	mitte := s.p.Mittel
	if n < mitte {
		mitte = n
	}
	var fp uint64
	i := s.p.Min
	for ; i < mitte; i++ {
		fp = (fp << 1) + gear[daten[i]]
		if fp&s.maskS == 0 {
			return i + 1
		}
	}
	for ; i < n; i++ {
		fp = (fp << 1) + gear[daten[i]]
		if fp&s.maskL == 0 {
			return i + 1
		}
	}
	return n
}

// Alle schneidet einen ganzen Puffer und ruft fn für jedes Stück auf.
func (s *Stueckler) Alle(daten []byte, fn func(versatz int, stueck []byte) error) error {
	pos := 0
	for pos < len(daten) {
		n := s.Schnitt(daten[pos:])
		if err := fn(pos, daten[pos:pos+n]); err != nil {
			return err
		}
		pos += n
	}
	return nil
}

// Lesen schneidet einen Datenstrom. Speicherbedarf: ein Puffer von
// max(8 MiB, 2*Max). Das an fn übergebene Stück gilt nur bis zur Rückkehr.
func (s *Stueckler) Lesen(r io.Reader, fn func(versatz int64, stueck []byte) error) error {
	gr := 8 << 20
	if 2*s.p.Max > gr {
		gr = 2 * s.p.Max
	}
	puffer := make([]byte, gr)
	var anfang, ende int // gültige Daten: puffer[anfang:ende]
	var versatz int64
	schluss := false
	for {
		// Nachfüllen, solange weniger als Max bereitliegt.
		if !schluss && ende-anfang < s.p.Max {
			copy(puffer, puffer[anfang:ende])
			ende -= anfang
			anfang = 0
			for ende < len(puffer) && !schluss {
				n, err := r.Read(puffer[ende:])
				ende += n
				if err == io.EOF {
					schluss = true
				} else if err != nil {
					return err
				}
			}
		}
		if ende == anfang {
			return nil
		}
		n := s.Schnitt(puffer[anfang:ende])
		if err := fn(versatz, puffer[anfang:anfang+n]); err != nil {
			return err
		}
		anfang += n
		versatz += int64(n)
	}
}

// Fest schneidet in gleich große Blöcke (Vergleichsverfahren).
func Fest(daten []byte, block int, fn func(versatz int, stueck []byte) error) error {
	for pos := 0; pos < len(daten); pos += block {
		e := pos + block
		if e > len(daten) {
			e = len(daten)
		}
		if err := fn(pos, daten[pos:e]); err != nil {
			return err
		}
	}
	return nil
}
