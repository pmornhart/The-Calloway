package api

import (
	"path/filepath"
	"testing"
	"time"
)

func TestBauuhr(t *testing.T) {
	d := filepath.Join(t.TempDir(), "bauzeiten.json")
	t0 := time.Unix(1000, 0)
	nach := func(s int) time.Time { return t0.Add(time.Duration(s) * time.Second) }
	const mb = 1 << 20
	u := neueBauuhr(d)
	if u.stand(t0) != nil {
		t.Fatal("Stand vor dem ersten Schritt")
	}
	u.zeile("=== Spiel holen ===", t0)
	var b *Bau
	for s := 0; s <= 20; s++ {
		u.laedt(int64(s)*5*mb, 340*mb)
		b = u.stand(nach(s))
	}
	if !b.Laedt || b.Rate != 5*mb || b.Rest != 48 || b.Nr != 1 || b.Von != len(abschnitte) || b.Alles < 3600 || !b.Grob {
		t.Fatalf("%+v", b)
	}
	u.laedt(400*mb, 340*mb) // Schätzung zu klein: Der Balken läuft nicht über
	if b = u.stand(nach(80)); b.Gesamt <= b.Fertig {
		t.Fatalf("%+v", b)
	}
	u.zeile("=== Spiel auspacken ===", nach(100))
	u.zeile("Unreal legt jetzt Materialien, Modelle und Klänge an.", nach(130)) // „Werkzeug bauen“ fiel aus
	if b = u.stand(nach(190)); b.Rest != 24*60 || b.Laedt {
		t.Fatalf("%+v", b)
	}
	if b = u.stand(nach(130 + 7000)); b.Rest != 1000 { // viel länger als gedacht
		t.Fatalf("%+v", b)
	}
	u.zeile("=== Inhalte umrechnen (dauert am längsten) ===", nach(8000))
	if !u.zeile("#stand 50 100", nach(8100)) || u.zeile("irgendwas", nach(8100)) {
		t.Fatal("Zählzeile")
	}
	vorher := u.hoechste
	if b = u.stand(nach(8100)); b.Rest < 100 || b.Rest > 35*60 || b.Fertig != 50 || b.Prozent < vorher {
		t.Fatalf("%+v", b)
	}
	u.zeile("#stand 99 100", nach(8198))
	if b = u.stand(nach(8198)); b.Rest > 30 {
		t.Fatalf("%+v", b)
	}
	u.zeile("=== Spiel holen ===", nach(8199)) // frühere Schritte kommen nicht wieder
	if b = u.stand(nach(8199)); b.Schritt != "Inhalte umrechnen" {
		t.Fatalf("%+v", b)
	}
	u.zeile("=== Paket schnüren ===", nach(8200))
	u.gelungen(nach(8260))
	// Beim nächsten Mal zählen die gemessenen Zeiten.
	u = neueBauuhr(d, "laden", "auspacken")
	u.zeile("=== Inhalte umrechnen (dauert am längsten) ===", t0)
	if b = u.stand(nach(50)); b.Rest != 150 || b.Alles != 210 || b.Von != len(abschnitte)-2 || b.Grob {
		t.Fatalf("%+v", b)
	}
}
