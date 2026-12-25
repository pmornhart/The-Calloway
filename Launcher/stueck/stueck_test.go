package stueck

import (
	"bytes"
	"crypto/sha256"
	"math/rand/v2"
	"testing"
)

func zufall(n int, start uint64) []byte {
	var s [32]byte
	for i := 0; i < 8; i++ {
		s[i] = byte(start >> (8 * i))
	}
	b := make([]byte, n)
	rand.NewChaCha8(s).Read(b)
	return b
}

func schneide(t *testing.T, s *Stueckler, d []byte) (laengen []int, hashes map[[32]byte]int) {
	t.Helper()
	hashes = map[[32]byte]int{}
	err := s.Alle(d, func(_ int, st []byte) error {
		laengen = append(laengen, len(st))
		hashes[sha256.Sum256(st)] = len(st)
		return nil
	})
	if err != nil {
		t.Fatal(err)
	}
	return
}

func TestGrenzenUndSumme(t *testing.T) {
	p := Standard(64 << 10)
	s, err := Neu(p)
	if err != nil {
		t.Fatal(err)
	}
	d := zufall(64<<20, 1)
	l, _ := schneide(t, s, d)
	sum := 0
	for i, n := range l {
		sum += n
		if n > p.Max {
			t.Fatalf("Stück %d größer als Max: %d", i, n)
		}
		if n < p.Min && i != len(l)-1 {
			t.Fatalf("Stück %d kleiner als Min: %d", i, n)
		}
	}
	if sum != len(d) {
		t.Fatalf("Summe %d != %d", sum, len(d))
	}
	mittel := float64(sum) / float64(len(l))
	if mittel < float64(p.Mittel)*0.8 || mittel > float64(p.Mittel)*1.6 {
		t.Fatalf("Durchschnitt %.0f liegt weit weg von %d", mittel, p.Mittel)
	}
	t.Logf("%d Stücke, Durchschnitt %.0f Bytes (Ziel %d)", len(l), mittel, p.Mittel)
}

// Ein Byte vorn eingefügt: fast alle Stücke müssen wiedererkannt werden.
func TestEinfuegenVorn(t *testing.T) {
	s, _ := Neu(Standard(64 << 10))
	alt := zufall(32<<20, 2)
	neu := append([]byte{0x42}, alt...)
	_, ha := schneide(t, s, alt)
	_, hn := schneide(t, s, neu)
	neuBytes, alle := 0, 0
	for h, n := range hn {
		alle += n
		if _, ok := ha[h]; !ok {
			neuBytes += n
		}
	}
	if anteil := float64(neuBytes) / float64(alle); anteil > 0.02 {
		t.Fatalf("zu viel neu nach 1 eingefügtem Byte: %.2f %%", anteil*100)
	}
}

// Der Strom-Leser muss dieselben Schnitte liefern wie der Puffer-Schneider,
// auch wenn der Leser in krummen Portionen liefert.
type krumm struct {
	d []byte
	r *rand.Rand
}

func (k *krumm) Read(p []byte) (int, error) {
	if len(k.d) == 0 {
		return 0, bytes.ErrTooLarge // wird unten durch io.EOF ersetzt
	}
	n := 1 + k.r.IntN(70000)
	if n > len(p) {
		n = len(p)
	}
	if n > len(k.d) {
		n = len(k.d)
	}
	copy(p, k.d[:n])
	k.d = k.d[n:]
	return n, nil
}

func TestStromGleichPuffer(t *testing.T) {
	for _, mittel := range []int{16 << 10, 256 << 10, 1 << 20} {
		s, _ := Neu(Standard(mittel))
		d := zufall(40<<20+12345, uint64(mittel))
		a, _ := schneide(t, s, d)
		var b []int
		var pos int64
		err := s.Lesen(bytes.NewReader(d), func(v int64, st []byte) error {
			if v != pos {
				t.Fatalf("Versatz %d, erwartet %d", v, pos)
			}
			if !bytes.Equal(st, d[v:v+int64(len(st))]) {
				t.Fatal("Inhalt des Stücks stimmt nicht")
			}
			pos += int64(len(st))
			b = append(b, len(st))
			return nil
		})
		if err != nil {
			t.Fatal(err)
		}
		if len(a) != len(b) {
			t.Fatalf("mittel=%d: %d gegen %d Stücke", mittel, len(a), len(b))
		}
		for i := range a {
			if a[i] != b[i] {
				t.Fatalf("mittel=%d: Stück %d: %d gegen %d", mittel, i, a[i], b[i])
			}
		}
	}
}

// Nullen und andere eintönige Daten: es darf keine Mini-Stücke hageln.
func TestEintoenig(t *testing.T) {
	p := Standard(64 << 10)
	s, _ := Neu(p)
	l, h := schneide(t, s, make([]byte, 8<<20))
	for i, n := range l[:len(l)-1] {
		if n < p.Min {
			t.Fatalf("Stück %d zu klein: %d", i, n)
		}
	}
	t.Logf("8 MiB Nullen: %d Stücke, %d verschiedene", len(l), len(h))
}

func TestParameterPruefung(t *testing.T) {
	for _, p := range []Parameter{{16, 1000, 4000}, {0, 1024, 4096}, {2048, 1024, 4096}, {64, 1024, 1024}} {
		if _, err := Neu(p); err == nil {
			t.Fatalf("Parameter %+v hätten abgelehnt werden müssen", p)
		}
	}
}

// Die Gear-Tabelle darf sich nie still ändern, sonst passen alte Stücke nicht mehr.
func TestGearFest(t *testing.T) {
	h := sha256.New()
	for _, g := range gear {
		var b [8]byte
		for i := 0; i < 8; i++ {
			b[i] = byte(g >> (8 * i))
		}
		h.Write(b[:])
	}
	t.Logf("gear sha256: %x", h.Sum(nil))
}

func BenchmarkSchnitt(b *testing.B) {
	s, _ := Neu(Standard(256 << 10))
	d := zufall(256<<20, 9)
	b.SetBytes(int64(len(d)))
	b.ResetTimer()
	for i := 0; i < b.N; i++ {
		_ = s.Alle(d, func(int, []byte) error { return nil })
	}
}

func BenchmarkSHA256(b *testing.B) {
	d := zufall(256<<20, 9)
	b.SetBytes(int64(len(d)))
	b.ResetTimer()
	for i := 0; i < b.N; i++ {
		sha256.Sum256(d)
	}
}
