package spiel

import (
	"os"
	"path/filepath"
	"testing"
	"time"
)

// Eine Datei, die gerade jemand festhält, darf das Update nicht abbrechen.
func TestTauscheWartet(t *testing.T) {
	d := t.TempDir()
	neu, ziel := filepath.Join(d, "neu"), filepath.Join(d, "ziel")
	if err := os.WriteFile(neu, []byte("neu"), 0o644); err != nil {
		t.Fatal(err)
	}
	// Ein voller Ordner lässt sich auf keinem System überschreiben, so wie auf Windows eine offene Datei.
	if err := os.MkdirAll(filepath.Join(ziel, "voll"), 0o755); err != nil {
		t.Fatal(err)
	}
	go func() { time.Sleep(150 * time.Millisecond); _ = os.RemoveAll(ziel) }()
	if err := tausche(neu, ziel); err != nil {
		t.Fatal(err)
	}
	if b, _ := os.ReadFile(ziel); string(b) != "neu" {
		t.Fatalf("%q", b)
	}
	von := time.Now()
	if tausche(filepath.Join(d, "fehlt"), ziel) == nil || time.Since(von) > time.Second {
		t.Fatal("eine fehlende Datei soll sofort ein Fehler sein")
	}
}
