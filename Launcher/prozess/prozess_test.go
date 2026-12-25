//go:build !windows

package prozess

import (
	"context"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"strings"
	"sync"
	"syscall"
	"testing"
	"time"
)

func sh(skript string) Befehl {
	return Befehl{Programm: "sh", Args: []string{"-c", skript}}
}

// Zeilen kommen einzeln und sofort an, nicht erst am Ende.
func TestZeilenKommenSofort(t *testing.T) {
	var mu sync.Mutex
	var zeiten []time.Duration
	var texte []string
	start := time.Now()
	code, err := Laufe(context.Background(), sh(`for i in 1 2 3 4; do echo "Zeile $i"; sleep 0.25; done`), func(z Zeile) {
		mu.Lock()
		defer mu.Unlock()
		zeiten = append(zeiten, time.Since(start))
		texte = append(texte, z.Text)
	})
	if err != nil || code != 0 {
		t.Fatalf("code=%d err=%v", code, err)
	}
	if strings.Join(texte, "|") != "Zeile 1|Zeile 2|Zeile 3|Zeile 4" {
		t.Fatalf("Zeilen: %q", texte)
	}
	// Die erste Zeile muss lange vor dem Programmende (rund 1 s) da sein.
	if zeiten[0] > 200*time.Millisecond {
		t.Fatalf("erste Zeile kam erst nach %v", zeiten[0])
	}
	if abstand := zeiten[3] - zeiten[0]; abstand < 600*time.Millisecond {
		t.Fatalf("Zeilen kamen gebündelt statt einzeln, Abstand erste/letzte nur %v", abstand)
	}
}

// stdout und stderr werden getrennt gemeldet, der Exit-Code kommt an.
func TestQuelleUndExitCode(t *testing.T) {
	var zeilen []Zeile
	code, err := Laufe(context.Background(), sh(`echo gut; echo schlecht 1>&2; exit 7`), func(z Zeile) { zeilen = append(zeilen, z) })
	if err != nil {
		t.Fatal(err)
	}
	if code != 7 {
		t.Fatalf("Exit-Code %d, erwartet 7", code)
	}
	quellen := map[string]string{}
	for _, z := range zeilen {
		quellen[z.Quelle] = z.Text
	}
	if quellen["aus"] != "gut" || quellen["fehler"] != "schlecht" {
		t.Fatalf("%+v", zeilen)
	}
}

// Abbruch beendet das Programm schnell, auch dessen Kindprozess.
func TestAbbruchBeendetProzessbaum(t *testing.T) {
	ctx, abbrechen := context.WithCancel(context.Background())
	pidDatei := t.TempDir() + "/kind.pid"
	// Das Kind schreibt seine PID und schläft lange; der Elternprozess wartet darauf.
	skript := fmt.Sprintf(`sleep 300 & echo $! > %s; echo gestartet; wait`, pidDatei)
	gestartet := make(chan struct{})
	var einmal sync.Once
	fertig := make(chan error, 1)
	start := time.Now()
	go func() {
		_, err := Laufe(ctx, sh(skript), func(z Zeile) {
			if z.Text == "gestartet" {
				einmal.Do(func() { close(gestartet) })
			}
		})
		fertig <- err
	}()
	select {
	case <-gestartet:
	case <-time.After(5 * time.Second):
		t.Fatal("Programm meldet sich nicht")
	}
	abbrechen()
	select {
	case err := <-fertig:
		if !errors.Is(err, context.Canceled) {
			t.Fatalf("erwartet context.Canceled, bekam %v", err)
		}
	case <-time.After(5 * time.Second):
		t.Fatal("Laufe kehrt nach Abbruch nicht zurück")
	}
	t.Logf("Abbruch nach %v zurück", time.Since(start))
	roh, err := os.ReadFile(pidDatei)
	if err != nil {
		t.Fatal(err)
	}
	var pid int
	fmt.Sscan(strings.TrimSpace(string(roh)), &pid)
	// Kurz warten, bis der Kernel aufgeräumt hat, dann darf es das Kind nicht mehr geben.
	// Ein beendeter, aber noch nicht abgeholter Prozess (Zustand Z) zählt als beendet.
	for i := 0; i < 50; i++ {
		if !lebt(pid) {
			return
		}
		time.Sleep(20 * time.Millisecond)
	}
	t.Fatalf("Kindprozess %d lebt nach dem Abbruch noch", pid)
}

func lebt(pid int) bool {
	if err := syscall.Kill(pid, 0); errors.Is(err, syscall.ESRCH) {
		return false
	}
	roh, err := os.ReadFile(fmt.Sprintf("/proc/%d/stat", pid))
	if err != nil {
		return false
	}
	// Format: pid (name) Zustand ...
	rest := string(roh[strings.LastIndexByte(string(roh), ')')+1:])
	return !strings.HasPrefix(strings.TrimSpace(rest), "Z")
}

// Ein Enkelprozess in eigener Sitzung hält die Ausgabe offen: Laufe darf trotzdem nicht hängen.
func TestHaengtNichtAnOffenerAusgabe(t *testing.T) {
	if _, err := exec.LookPath("setsid"); err != nil {
		t.Skip("setsid fehlt")
	}
	start := time.Now()
	b := sh(`setsid sleep 20 & echo fertig`)
	b.Nachfrist = 300 * time.Millisecond
	var texte []string
	code, err := Laufe(context.Background(), b, func(z Zeile) { texte = append(texte, z.Text) })
	if err != nil || code != 0 {
		t.Fatalf("code=%d err=%v", code, err)
	}
	if d := time.Since(start); d > 3*time.Second {
		t.Fatalf("hing %v an der offenen Ausgabe", d)
	}
	if len(texte) != 1 || texte[0] != "fertig" {
		t.Fatalf("%q", texte)
	}
	exec.Command("pkill", "-f", "sleep 20").Run()
}

// Zeilenenden: \n, \r\n und einzelnes \r (Fortschrittszeilen), Rest ohne Zeilenende, leere Zeilen.
func TestZeilenenden(t *testing.T) {
	var texte []string
	_, err := Laufe(context.Background(), sh(`printf 'a\r\nb\n\n10%%\r20%%\rfertig\nohne Ende'`), func(z Zeile) { texte = append(texte, z.Text) })
	if err != nil {
		t.Fatal(err)
	}
	got := strings.Join(texte, "|")
	if got != "a|b||10%|20%|fertig|ohne Ende" {
		t.Fatalf("%q", got)
	}
}

// Stückweise ankommende Bytes: \r am Stückende gefolgt von \n im nächsten Stück ist EIN Zeilenende.
func TestGeteiltesZeilenende(t *testing.T) {
	var texte []string
	z := &zeilenSchreiber{melde: func(b []byte) { texte = append(texte, string(b)) }}
	for _, stueck := range []string{"eins\r", "\nzwei", "\r", "\ndr", "ei\n"} {
		z.Write([]byte(stueck))
	}
	z.Schluss()
	if got := strings.Join(texte, "|"); got != "eins|zwei|drei" {
		t.Fatalf("%q", got)
	}
	// Leerzeile, deren \r\n über zwei Stücke verteilt ist, bleibt eine Leerzeile.
	texte = nil
	z = &zeilenSchreiber{melde: func(b []byte) { texte = append(texte, string(b)) }}
	for _, stueck := range []string{"a\n", "\r", "\nb\n"} {
		z.Write([]byte(stueck))
	}
	z.Schluss()
	if got := strings.Join(texte, "|"); got != "a||b" {
		t.Fatalf("%q", got)
	}
	// Fortschrittszeile mit \r am Stückende kommt sofort, nicht erst mit dem nächsten Stück.
	texte = nil
	z = &zeilenSchreiber{melde: func(b []byte) { texte = append(texte, string(b)) }}
	z.Write([]byte("10%\r"))
	if got := strings.Join(texte, "|"); got != "10%" {
		t.Fatalf("Fortschrittszeile nicht sofort gemeldet: %q", got)
	}
}

// Sehr lange Zeilen (länger als bufio.Scanner erlaubt) brechen nichts ab, sondern werden geteilt.
func TestSehrLangeZeile(t *testing.T) {
	var laengen []int
	_, err := Laufe(context.Background(), sh(`head -c 200000 /dev/zero | tr '\0' 'x'; echo; echo danach`), func(z Zeile) { laengen = append(laengen, len(z.Text)) })
	if err != nil {
		t.Fatal(err)
	}
	summe := 0
	for _, l := range laengen[:len(laengen)-1] {
		if l > MaxZeile {
			t.Fatalf("Zeile mit %d Zeichen", l)
		}
		summe += l
	}
	if summe != 200000 || laengen[len(laengen)-1] != len("danach") {
		t.Fatalf("Summe %d, Stücke %d, letzte %d", summe, len(laengen), laengen[len(laengen)-1])
	}
}

// Viele Zeilen: nichts geht verloren, Reihenfolge stimmt.
func TestVieleZeilen(t *testing.T) {
	n := 0
	letzte := ""
	start := time.Now()
	_, err := Laufe(context.Background(), sh(`seq 1 50000`), func(z Zeile) { n++; letzte = z.Text })
	if err != nil {
		t.Fatal(err)
	}
	if n != 50000 || letzte != "50000" {
		t.Fatalf("n=%d letzte=%q", n, letzte)
	}
	t.Logf("50000 Zeilen in %v", time.Since(start))
}

func TestStartfehler(t *testing.T) {
	_, err := Laufe(context.Background(), Befehl{Programm: "/gibt/es/nicht"}, func(Zeile) {})
	if err == nil {
		t.Fatal("kein Fehler bei fehlendem Programm")
	}
}

func TestDekodiere(t *testing.T) {
	faelle := []struct {
		roh  []byte
		want string
	}{
		{[]byte("Schließen"), "Schließen"},                                  // UTF-8 bleibt
		{[]byte{0xEF, 0xBB, 0xBF, 'a'}, "a"},                                // BOM weg
		{[]byte{'S', 'c', 'h', 'l', 'i', 'e', 0xE1, 'e', 'n'}, "Schließen"}, // CP850: ß = 0xE1
		{[]byte{0x81, 0x84, 0x94, 0x9A, 0x8E, 0x99}, "üäöÜÄÖ"},              // CP850-Umlaute
		{[]byte{}, ""},
	}
	for _, f := range faelle {
		if got := Dekodiere(f.roh); got != f.want {
			t.Errorf("Dekodiere(% x) = %q, erwartet %q", f.roh, got, f.want)
		}
	}
}
