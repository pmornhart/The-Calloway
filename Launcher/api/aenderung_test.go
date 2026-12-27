package api

import (
	"context"
	"crypto/sha1"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"

	"calloway-launcher/spiel"
)

func TestNurAenderungen(t *testing.T) {
	p := neu(t)
	p.q.Warten, p.q.Versuche = time.Millisecond, 2
	ziel := t.TempDir()
	lies := func(n string) string {
		b, _ := os.ReadFile(filepath.Join(ziel, filepath.FromSlash(n)))
		return string(b)
	}
	ctx := context.Background()
	if err := p.holeAenderungen(ctx, ziel); !errors.Is(err, errGanz) {
		t.Fatalf("ohne Liste: %v", err)
	}
	const stand = "0123456789012345678901234567890123456789"
	fest := strings.Repeat("a", 4000)
	lege := func(dateien map[string]string, luege string) {
		t.Helper()
		var blaetter []spiel.Blatt
		for n, inhalt := range dateien {
			h := sha1.Sum([]byte(fmt.Sprintf("blob %d\x00%s", len(inhalt), inhalt)))
			blaetter = append(blaetter, spiel.Blatt{Pfad: n, Art: "blob", Groesse: int64(len(inhalt)), Summe: hex.EncodeToString(h[:])})
			if n == luege {
				inhalt = strings.Repeat("?", len(inhalt))
			}
			p.schreibe(filepath.Join(p.lager, "raw", stand, filepath.FromSlash(n)), []byte(inhalt))
		}
		b, _ := json.Marshal(map[string]any{"tree": blaetter})
		p.schreibe(filepath.Join(p.lager, "api", "git", "trees"), b)
		p.schreibe(filepath.Join(p.lager, "api", "commits"), []byte(`{"sha":"`+stand+`"}`))
	}
	neuer := map[string]string{"TheCalloway.uproject": "{}", "Rohdaten/fest.bin": fest, "Rohdaten/Häuser neu.txt": "neu", "Source/a.cpp": "zwei"}
	for n, inhalt := range map[string]string{"TheCalloway.uproject": "{}", "Rohdaten/fest.bin": fest, "Source/a.cpp": "eins", "Source/weg.cpp": "alt",
		"eigenes.txt": "meins", "Saved/Spielbar.txt": "0.3.4\nx", "Saved/Update-Dateien.txt": "\ufeffTheCalloway.uproject\r\nSource\\weg.cpp\r\nSource/weg.cpp\r\n../boese.txt\r\n"} {
		p.schreibe(filepath.Join(ziel, filepath.FromSlash(n)), []byte(inhalt))
	}
	alt := time.Now().Add(-time.Hour)
	_ = os.Chtimes(filepath.Join(ziel, "Rohdaten", "fest.bin"), alt, alt)
	// Kommt eine Datei falsch an, bleibt im Ordner alles beim Alten.
	lege(neuer, "Source/a.cpp")
	if err := p.holeAenderungen(ctx, ziel); err == nil || errors.Is(err, errGanz) || lies("Source/a.cpp") != "eins" || lies("Source/weg.cpp") != "alt" || lies("Saved/Spielbar.txt") == "" {
		t.Fatalf("beschädigte Datei: %v", err)
	}
	lege(neuer, "")
	if err := p.holeAenderungen(ctx, ziel); err != nil {
		t.Fatal(err)
	}
	for n, soll := range neuer {
		if lies(n) != soll {
			t.Fatalf("%s: %q", n, lies(n))
		}
	}
	if lies("Source/weg.cpp") != "" || lies("eigenes.txt") != "meins" || lies("Saved/Spielbar.txt") != "" {
		t.Fatal("falsch aufgeräumt")
	}
	if s, _ := os.Stat(filepath.Join(ziel, "Rohdaten", "fest.bin")); s.ModTime().After(alt.Add(time.Minute)) {
		t.Fatal("unveränderte Datei angefasst")
	}
	// Fast alles anders: Dann ist die ganze ZIP schneller.
	neuer["Rohdaten/fest.bin"] = strings.Repeat("b", 4000)
	lege(neuer, "")
	if err := p.holeAenderungen(ctx, ziel); !errors.Is(err, errGanz) {
		t.Fatal(err)
	}
	// Unerlaubte Namen in der Liste werden nie geschrieben.
	lege(map[string]string{"TheCalloway.uproject": "{}", "../boese.txt": "x"}, "")
	if err := p.holeAenderungen(ctx, ziel); !errors.Is(err, errGanz) {
		t.Fatal(err)
	}
}

func TestDirektSpielbar(t *testing.T) {
	p := neu(t)
	d := t.TempDir()
	p.aendere(func(e *Einstellungen) { e.Projekt = d })
	unreal := filepath.Join(d, "UnrealEditor.exe")
	p.schreibe(unreal, nil)
	marke := func(v string) { p.schreibe(direktDatei(d), []byte("\ufeff"+v+"\r\n"+unreal+"\r\n")) }
	pruefe := func(exe, version string, args int) {
		t.Helper()
		if e, a, v := p.eigenes(); e != exe || v != version || len(a) != args {
			t.Fatalf("%q %q %v", e, v, a)
		}
	}
	pruefe("", "", 0)
	marke("0.3.5")
	pruefe(unreal, "0.3.5", 5)
	paket := filepath.Join(d, "Paket", "Windows", spielExe)
	p.schreibe(paket, nil)
	p.schreibe(filepath.Join(d, "Paket", "version.txt"), []byte("0.3.4"))
	pruefe(unreal, "0.3.5", 5)
	p.schreibe(filepath.Join(d, "Paket", "version.txt"), []byte("0.3.6"))
	pruefe(paket, "0.3.6", 0)
	_ = os.RemoveAll(filepath.Join(d, "Paket"))
	marke("quatsch")
	pruefe("", "", 0)
	marke("0.3.5")
	_ = os.Remove(unreal)
	pruefe("", "", 0)
}
