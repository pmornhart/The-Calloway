package tempo

import (
	"testing"
	"time"
)

func TestMesser(t *testing.T) {
	var m Messer
	t0 := time.Unix(1000, 0)
	const mb = 1 << 20
	if r, rest := m.Miss(t0, 50*mb, 200*mb); r != -1 || rest != -1 { // fortgesetzter Download: 50 MB lagen schon da
		t.Fatal(r, rest)
	}
	var r int64
	var rest int
	for s := 1; s <= 10; s++ {
		r, rest = m.Miss(t0.Add(time.Duration(s)*time.Second), int64(50+10*s)*mb, 200*mb)
	}
	if r != 10*mb || rest != 5 {
		t.Fatal(r, rest)
	}
	// Das Netz bricht ein: Nach dem Messfenster zählt nur noch das neue Tempo.
	for s := 11; s <= 30; s++ {
		r, rest = m.Miss(t0.Add(time.Duration(s)*time.Second), int64(150+s-10)*mb, 200*mb)
	}
	if r != mb || rest != 30 {
		t.Fatal(r, rest)
	}
	for s := 31; s <= 50; s++ {
		r, rest = m.Miss(t0.Add(time.Duration(s)*time.Second), 170*mb, 200*mb)
	}
	if r != 0 || rest != -1 {
		t.Fatal("Stillstand", r, rest)
	}
	m.Neu()
	if r, _ = m.Miss(t0.Add(time.Hour), 0, 1); r != -1 {
		t.Fatal(r)
	}
}
