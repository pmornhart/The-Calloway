package spiel

import (
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"sort"
	"strings"
	"sync"
	"sync/atomic"
	"time"

	"github.com/klauspost/compress/zstd"
)

// intern ist der Ordner im Spielordner, in dem der Launcher seine Angaben ablegt.
const intern = ".calloway"

var (
	ErrGesperrt = errors.New("eine Datei ist gesperrt")
	ErrOrdner   = errors.New("in den Ordner lässt sich nicht schreiben")
)

// ErrPlatz meldet fehlenden Speicherplatz.
type ErrPlatz struct{ Fehlt int64 }

func (e ErrPlatz) Error() string { return fmt.Sprintf("es fehlen %d Bytes Speicherplatz", e.Fehlt) }

// Fortschritt eines Einbaus.
type Fortschritt struct {
	Phase   string // "pruefen", "laden", "einrichten"
	Fertig  int64  // Bytes
	Gesamt  int64
	Dateien int // Zahl der Dateien, die ersetzt werden
}

// Einbau verwaltet das installierte Spiel in einem Ordner.
type Einbau struct {
	Ordner string
	Quelle *Quelle
	Bahnen int                         // gleichzeitige Verbindungen, 0 = 4
	Melde  func(Fortschritt)           // darf nil sein, wird aus mehreren Goroutinen gerufen
	Frei   func(string) (int64, error) // freier Platz, nil = nicht prüfen
}

func (e *Einbau) intern(teile ...string) string {
	return filepath.Join(append([]string{e.Ordner, intern}, teile...)...)
}
func (e *Einbau) echt(pfad string) string { return filepath.Join(e.Ordner, filepath.FromSlash(pfad)) }

// neuPfad ist der Platz einer neuen Datei bis zum Tausch. Der Name hängt am Inhalt: Nach einer
// Pause oder einem Absturz erkennt der Launcher so, was schon geladen ist.
func (e *Einbau) neuPfad(d Datei) string {
	h := sha256.Sum256([]byte(strings.ToLower(d.Pfad)))
	return e.intern("neu", d.SHA256+"-"+hex.EncodeToString(h[:4]))
}

// Installiert liefert das Manifest der installierten Fassung, nil wenn nichts installiert ist.
func (e *Einbau) Installiert() *Manifest {
	roh, err := os.ReadFile(e.intern("installiert.json"))
	if err != nil {
		return nil
	}
	m, err := LiesManifest(roh)
	if err != nil {
		return nil
	}
	return m
}

// TauschOffen meldet, ob ein Tausch unterbrochen wurde. Dann darf das Spiel nicht starten.
func (e *Einbau) TauschOffen() bool { _, err := os.Stat(e.intern("tausch.json")); return err == nil }

// Angefangen liefert die Bytes, die schon für ein Update bereitliegen (grobe Angabe).
func (e *Einbau) Angefangen() (n int64) {
	eintraege, _ := os.ReadDir(e.intern("neu"))
	for _, x := range eintraege {
		if i, err := x.Info(); err == nil {
			n += i.Size()
		}
	}
	return n
}

// Umfang schätzt, wie viel für m noch zu laden ist, ohne Dateien zu lesen.
func (e *Einbau) Umfang(m *Manifest) (laden int64) {
	alt := e.Installiert()
	da := map[string]bool{}
	if alt != nil {
		for _, s := range alt.Stuecke {
			da[s.Hash] = true
		}
	}
	for _, i := range e.noetigeStuecke(m, e.schnellVergleich(alt, m)) {
		if !da[m.Stuecke[i].Hash] {
			da[m.Stuecke[i].Hash] = true
			laden += m.Stuecke[i].Laenge
		}
	}
	return laden
}

func (e *Einbau) noetigeStuecke(m *Manifest, dateien []int) (aus []int) {
	gesehen := map[int]bool{}
	for _, d := range dateien {
		for _, s := range m.Dateien[d].Stuecke {
			if !gesehen[s] {
				gesehen[s] = true
				aus = append(aus, s)
			}
		}
	}
	return aus
}

// schnellVergleich liefert die Dateien, die laut Verzeichnis und Dateigröße nicht passen.
func (e *Einbau) schnellVergleich(alt, m *Manifest) (aus []int) {
	for i, d := range m.Dateien {
		if alt != nil {
			if a := alt.datei(d.Pfad); a != nil && a.SHA256 == d.SHA256 {
				if s, err := os.Stat(e.echt(d.Pfad)); err == nil && s.Mode().IsRegular() && s.Size() == d.Groesse {
					continue
				}
			}
		}
		aus = append(aus, i)
	}
	return aus
}

// melder fasst Fortschritt aus mehreren Goroutinen zusammen.
type melder struct {
	f       func(Fortschritt)
	phase   string
	fertig  atomic.Int64
	gesamt  int64
	dateien int
}

func (m *melder) plus(n int64) {
	v := m.fertig.Add(n)
	if m.f != nil {
		m.f(Fortschritt{Phase: m.phase, Fertig: v, Gesamt: m.gesamt, Dateien: m.dateien})
	}
}

// gruendlich liest jede Datei und liefert die, deren Inhalt nicht stimmt.
func (e *Einbau) gruendlich(ctx context.Context, m *Manifest) (aus []int, err error) {
	p := &melder{f: e.Melde, phase: "pruefen", gesamt: m.Groesse()}
	for i, d := range m.Dateien {
		ok, err := gleich(ctx, e.echt(d.Pfad), d, p.plus)
		if err != nil {
			return nil, err
		}
		if !ok {
			aus = append(aus, i)
		}
	}
	return aus, nil
}

func gleich(ctx context.Context, pfad string, d Datei, plus func(int64)) (bool, error) {
	s, err := os.Stat(pfad)
	if err != nil || !s.Mode().IsRegular() || s.Size() != d.Groesse {
		plus(d.Groesse)
		return false, ctx.Err()
	}
	f, err := os.Open(pfad)
	if err != nil {
		plus(d.Groesse)
		return false, ctx.Err()
	}
	defer f.Close()
	h, puffer := sha256.New(), make([]byte, 1<<20)
	for {
		if err := ctx.Err(); err != nil {
			return false, err
		}
		n, err := f.Read(puffer)
		h.Write(puffer[:n])
		plus(int64(n))
		if err == io.EOF {
			break
		}
		if err != nil {
			return false, nil // unlesbar: ersetzen
		}
	}
	return hex.EncodeToString(h.Sum(nil)) == d.SHA256, nil
}

// ziel ist eine Stelle in einer neuen Datei, an die ein Stück gehört.
type ziel struct {
	datei int // Stelle in neue
	ab    int64
}

// Bringe bringt den Ordner auf den Stand von m. Mit gruendlich wird jede Datei nachgelesen
// (Reparieren), sonst nur verglichen, was sich laut Verzeichnis geändert hat.
//
// Bis zum Tausch bleibt das alte Spiel unberührt. Abbruch über ctx ist jederzeit möglich,
// der nächste Aufruf macht dort weiter. Rückgabe: Zahl der ersetzten Dateien.
func (e *Einbau) Bringe(ctx context.Context, m *Manifest, gruendlich bool) (int, error) {
	if err := os.MkdirAll(e.intern("neu"), 0o755); err != nil {
		return 0, fmt.Errorf("%w: %v", ErrOrdner, err)
	}
	if e.TauschOffen() {
		if err := e.Vollende(); err != nil {
			return 0, err
		}
		if err := os.MkdirAll(e.intern("neu"), 0o755); err != nil {
			return 0, fmt.Errorf("%w: %v", ErrOrdner, err)
		}
	}
	alt := e.Installiert()
	var welche []int
	if gruendlich {
		var err error
		if welche, err = e.gruendlich(ctx, m); err != nil {
			return 0, err
		}
	} else {
		welche = e.schnellVergleich(alt, m)
	}
	if err := e.bereite(ctx, m, alt, welche); err != nil {
		return 0, err
	}
	if err := ctx.Err(); err != nil {
		return 0, err
	}
	if e.Melde != nil {
		e.Melde(Fortschritt{Phase: "einrichten", Dateien: len(welche)})
	}
	if err := e.probiere(m, welche); err != nil {
		return 0, err
	}
	if err := schreibeJSON(e.intern("tausch.json"), m); err != nil {
		return 0, fmt.Errorf("%w: %v", ErrOrdner, err)
	}
	return len(welche), e.Vollende()
}

// bereite legt alle neuen Dateien vollständig in .calloway/neu ab.
func (e *Einbau) bereite(ctx context.Context, m *Manifest, alt *Manifest, welche []int) error {
	behalten := map[string]bool{}
	var brauche int64
	for _, i := range welche {
		p := e.neuPfad(m.Dateien[i])
		behalten[filepath.Base(p)] = true
		if s, err := os.Stat(p); err != nil || s.Size() != m.Dateien[i].Groesse {
			brauche += m.Dateien[i].Groesse
		}
	}
	// Reste einer anderen Fassung wegräumen, bevor der Platz geprüft wird.
	if reste, err := os.ReadDir(e.intern("neu")); err == nil {
		for _, r := range reste {
			if !behalten[r.Name()] {
				_ = os.Remove(e.intern("neu", r.Name()))
			}
		}
	}
	if e.Frei != nil && brauche > 0 {
		if frei, err := e.Frei(e.Ordner); err == nil {
			if fehlt := brauche + 200<<20 - frei; fehlt > 0 {
				return ErrPlatz{Fehlt: fehlt}
			}
		}
	}

	neue := make([]*os.File, len(welche))
	defer func() {
		for _, f := range neue {
			if f != nil {
				f.Close()
			}
		}
	}()
	ziele := map[int][]ziel{} // Stück -> Stellen, die es noch brauchen
	var gesamt int64
	for _, i := range welche {
		gesamt += m.Dateien[i].Groesse
	}
	pruef := &melder{f: e.Melde, phase: "pruefen", gesamt: gesamt, dateien: len(welche)}
	for n, i := range welche {
		d := m.Dateien[i]
		p := e.neuPfad(d)
		s, err := os.Stat(p)
		angefangen := err == nil && s.Size() == d.Groesse
		f, err := os.OpenFile(p, os.O_RDWR|os.O_CREATE, 0o644)
		if err != nil {
			return fmt.Errorf("%w: %v", ErrOrdner, err)
		}
		neue[n] = f
		if !angefangen {
			if err := f.Truncate(d.Groesse); err != nil {
				return platzFehler(err, d.Groesse)
			}
		}
		var ab int64
		for _, k := range d.Stuecke {
			if err := ctx.Err(); err != nil {
				return err
			}
			st := m.Stuecke[k]
			if !angefangen || !stimmt(f, ab, st) {
				ziele[k] = append(ziele[k], ziel{n, ab})
			}
			ab += st.Groesse
			pruef.plus(st.Groesse)
		}
	}

	schreibe := func(k int, daten []byte) error {
		for _, z := range ziele[k] {
			if _, err := neue[z.datei].WriteAt(daten, z.ab); err != nil {
				return platzFehler(err, int64(len(daten)))
			}
		}
		return nil
	}

	// Was schon auf der Platte liegt, wird übernommen statt geladen.
	laden, err := e.ausAltem(ctx, m, alt, ziele, schreibe)
	if err != nil {
		return err
	}
	if err := e.lade(ctx, m, laden, len(welche), schreibe); err != nil {
		return err
	}
	for _, f := range neue {
		if err := f.Sync(); err != nil {
			return platzFehler(err, 0)
		}
	}
	return nil
}

func platzFehler(err error, n int64) error {
	if istVoll(err) {
		return ErrPlatz{Fehlt: max(n, 1)}
	}
	return fmt.Errorf("%w: %v", ErrOrdner, err)
}

func stimmt(f *os.File, ab int64, s Stueck) bool {
	b := make([]byte, s.Groesse)
	_, err := f.ReadAt(b, ab)
	return err == nil && stueckHash(b) == s.Hash
}

// ausAltem kopiert Stücke aus den installierten Dateien und liefert die Nummern der übrigen.
func (e *Einbau) ausAltem(ctx context.Context, m, alt *Manifest, ziele map[int][]ziel, schreibe func(int, []byte) error) ([]int, error) {
	type ort struct {
		datei string
		ab    int64
	}
	orte := map[string][]ort{}
	if alt != nil {
		for _, d := range alt.Dateien {
			var ab int64
			for _, k := range d.Stuecke {
				s := alt.Stuecke[k]
				if len(orte[s.Hash]) < 2 {
					orte[s.Hash] = append(orte[s.Hash], ort{d.Pfad, ab})
				}
				ab += s.Groesse
			}
		}
	}
	offen := map[string]*os.File{}
	defer func() {
		for _, f := range offen {
			if f != nil {
				f.Close()
			}
		}
	}()
	var laden []int
	for k := range m.Stuecke {
		if len(ziele[k]) == 0 {
			continue
		}
		if err := ctx.Err(); err != nil {
			return nil, err
		}
		st, gefunden := m.Stuecke[k], false
		for _, o := range orte[st.Hash] {
			f, schon := offen[o.datei]
			if !schon {
				f, _ = os.Open(e.echt(o.datei))
				offen[o.datei] = f
			}
			if f == nil {
				continue
			}
			b := make([]byte, st.Groesse)
			if _, err := f.ReadAt(b, o.ab); err != nil || stueckHash(b) != st.Hash {
				continue
			}
			if err := schreibe(k, b); err != nil {
				return nil, err
			}
			gefunden = true
			break
		}
		if !gefunden {
			laden = append(laden, k)
		}
	}
	return laden, nil
}

type abruf struct {
	paket  int
	ab, n  int64
	stueck []int
}

// Grenzen für das Zusammenfassen benachbarter Stücke zu einem Abruf.
const (
	maxAbruf  = 16 << 20
	maxLuecke = 64 << 10
)

func plane(m *Manifest, welche []int) (aus []abruf) {
	sort.Slice(welche, func(i, j int) bool {
		a, b := m.Stuecke[welche[i]], m.Stuecke[welche[j]]
		if a.Paket != b.Paket {
			return a.Paket < b.Paket
		}
		return a.Ab < b.Ab
	})
	for _, k := range welche {
		s := m.Stuecke[k]
		if n := len(aus); n > 0 {
			l := &aus[n-1]
			if l.paket == s.Paket && s.Ab >= l.ab+l.n && s.Ab-(l.ab+l.n) <= maxLuecke && s.Ab+s.Laenge-l.ab <= maxAbruf {
				l.n = s.Ab + s.Laenge - l.ab
				l.stueck = append(l.stueck, k)
				continue
			}
		}
		aus = append(aus, abruf{s.Paket, s.Ab, s.Laenge, []int{k}})
	}
	return aus
}

func (e *Einbau) lade(ctx context.Context, m *Manifest, welche []int, dateien int, schreibe func(int, []byte) error) error {
	abrufe := plane(m, welche)
	p := &melder{f: e.Melde, phase: "laden", dateien: dateien}
	for _, a := range abrufe {
		p.gesamt += a.n
	}
	if len(abrufe) == 0 {
		return nil
	}
	p.plus(0)
	entpacker, err := zstd.NewReader(nil, zstd.WithDecoderMaxMemory(2*MaxStueck))
	if err != nil {
		return err
	}
	defer entpacker.Close()
	bahnen := e.Bahnen
	if bahnen == 0 {
		bahnen = 4
	}
	ctx, abbrechen := context.WithCancelCause(ctx)
	defer abbrechen(nil)
	arbeit := make(chan abruf)
	var wg sync.WaitGroup
	for range min(bahnen, len(abrufe)) {
		wg.Add(1)
		go func() {
			defer wg.Done()
			for a := range arbeit {
				if err := e.holeAbruf(ctx, m, a, entpacker, p, schreibe); err != nil {
					abbrechen(err)
					return
				}
			}
		}()
	}
verteilen:
	for _, a := range abrufe {
		select {
		case arbeit <- a:
		case <-ctx.Done():
			break verteilen
		}
	}
	close(arbeit)
	wg.Wait()
	return context.Cause(ctx)
}

func (e *Einbau) holeAbruf(ctx context.Context, m *Manifest, a abruf, entpacker *zstd.Decoder, p *melder, schreibe func(int, []byte) error) error {
	for versuch := 1; ; versuch++ {
		b, err := e.Quelle.Bereich(ctx, m.Pakete[a.paket], a.ab, a.n, p.plus)
		if err != nil {
			return err
		}
		err = zerlege(m, a, b, entpacker, schreibe)
		if !errors.Is(err, ErrKaputt) {
			return err
		}
		if versuch == 3 {
			return err
		}
		p.plus(-a.n)
	}
}

func zerlege(m *Manifest, a abruf, b []byte, entpacker *zstd.Decoder, schreibe func(int, []byte) error) error {
	for _, k := range a.stueck {
		s := m.Stuecke[k]
		daten := b[s.Ab-a.ab : s.Ab-a.ab+s.Laenge]
		if s.Laenge != s.Groesse {
			var err error
			if daten, err = entpacker.DecodeAll(daten, make([]byte, 0, s.Groesse)); err != nil {
				return fmt.Errorf("%w: %v", ErrKaputt, err)
			}
		}
		if int64(len(daten)) != s.Groesse || stueckHash(daten) != s.Hash {
			return ErrKaputt
		}
		if err := schreibe(k, daten); err != nil {
			return err
		}
	}
	return nil
}

// probiere stellt vor dem Tausch fest, ob eine der alten Dateien gesperrt ist (Spiel läuft noch).
func (e *Einbau) probiere(m *Manifest, welche []int) error {
	for _, i := range welche {
		f, err := os.OpenFile(e.echt(m.Dateien[i].Pfad), os.O_RDWR, 0)
		if err == nil {
			f.Close()
		} else if !errors.Is(err, os.ErrNotExist) {
			return fmt.Errorf("%w: %s", ErrGesperrt, m.Dateien[i].Pfad)
		}
	}
	return nil
}

// Vollende tauscht die bereitliegenden Dateien ein. Die Funktion darf beliebig oft neu beginnen:
// tausch.json bleibt liegen, bis alles an seinem Platz ist.
func (e *Einbau) Vollende() error {
	roh, err := os.ReadFile(e.intern("tausch.json"))
	if errors.Is(err, os.ErrNotExist) {
		return nil
	}
	m, err2 := LiesManifest(roh)
	if err != nil || err2 != nil {
		// Unlesbar: Die alte Fassung gilt weiter, Reparieren bringt sie in Ordnung.
		return os.Remove(e.intern("tausch.json"))
	}
	for _, d := range m.Dateien {
		neu, ziel := e.neuPfad(d), e.echt(d.Pfad)
		if s, err := os.Stat(neu); err != nil || s.Size() != d.Groesse {
			continue
		}
		if err := os.MkdirAll(filepath.Dir(ziel), 0o755); err != nil {
			return fmt.Errorf("%w: %v", ErrOrdner, err)
		}
		if err := tausche(neu, ziel); err != nil {
			return fmt.Errorf("%w: %s", ErrGesperrt, d.Pfad)
		}
	}
	// Dateien der alten Fassung, die es nicht mehr gibt. Fremde Dateien bleiben liegen.
	if alt := e.Installiert(); alt != nil {
		for _, d := range alt.Dateien {
			if m.datei(d.Pfad) == nil {
				if err := os.Remove(e.echt(d.Pfad)); err != nil && !errors.Is(err, os.ErrNotExist) {
					return fmt.Errorf("%w: %s", ErrGesperrt, d.Pfad)
				}
				e.leereOrdner(d.Pfad)
			}
		}
	}
	if err := schreibeJSON(e.intern("installiert.json"), m); err != nil {
		return fmt.Errorf("%w: %v", ErrOrdner, err)
	}
	err = os.Remove(e.intern("tausch.json"))
	for i := 0; i < 40 && err != nil && !errors.Is(err, os.ErrNotExist); i++ {
		time.Sleep(50 * time.Millisecond)
		err = os.Remove(e.intern("tausch.json"))
	}
	if err != nil {
		return fmt.Errorf("%w: %v", ErrGesperrt, err)
	}
	return os.RemoveAll(e.intern("neu"))
}

// leereOrdner entfernt die leer gewordenen Ordner über einer gelöschten Datei.
func (e *Einbau) leereOrdner(pfad string) {
	for p := filepath.Dir(filepath.FromSlash(pfad)); p != "." && p != string(filepath.Separator); p = filepath.Dir(p) {
		if os.Remove(filepath.Join(e.Ordner, p)) != nil {
			return
		}
	}
}

// Verwirf löscht einen angefangenen Download.
func (e *Einbau) Verwirf() error {
	if e.TauschOffen() {
		return ErrGesperrt
	}
	err := os.RemoveAll(e.intern("neu"))
	_ = os.Remove(e.intern()) // nur wenn leer
	return err
}

// Entferne löscht genau die Dateien, die der Launcher angelegt hat.
func (e *Einbau) Entferne() error {
	m := e.Installiert()
	if m != nil {
		alle := make([]int, len(m.Dateien))
		for i := range alle {
			alle[i] = i
		}
		if err := e.probiere(m, alle); err != nil {
			return err
		}
		for _, d := range m.Dateien {
			if err := os.Remove(e.echt(d.Pfad)); err != nil && !errors.Is(err, os.ErrNotExist) {
				return fmt.Errorf("%w: %s", ErrGesperrt, d.Pfad)
			}
			e.leereOrdner(d.Pfad)
		}
	}
	if err := os.RemoveAll(e.intern()); err != nil {
		return fmt.Errorf("%w: %v", ErrGesperrt, err)
	}
	_ = os.Remove(e.Ordner) // nur wenn leer
	return nil
}

// Startprogramm liefert den Pfad der .exe, leer wenn nichts startbar ist.
func (e *Einbau) Startprogramm() string {
	if m := e.Installiert(); m != nil && !e.TauschOffen() {
		return e.echt(m.Start)
	}
	return ""
}

// schreibeJSON schreibt erst daneben und tauscht dann, damit nie eine halbe Datei liegen bleibt.
func schreibeJSON(pfad string, v any) error {
	b, err := json.Marshal(v)
	if err != nil {
		return err
	}
	f, err := os.Create(pfad + ".teil")
	if err != nil {
		return err
	}
	_, err = f.Write(b)
	err = errors.Join(err, f.Sync(), f.Close())
	if err != nil {
		return err
	}
	return tausche(pfad+".teil", pfad)
}

// tausche benennt um. Windows lehnt das ab, solange jemand die alte Datei liest, etwa der Virenscanner.
// Das dauert meist nur einen Augenblick, deshalb gibt es bis zu zwei Sekunden lang neue Versuche.
func tausche(von, nach string) error {
	err := os.Rename(von, nach)
	for i := 0; i < 40 && err != nil && !errors.Is(err, os.ErrNotExist); i++ {
		time.Sleep(50 * time.Millisecond)
		err = os.Rename(von, nach)
	}
	return err
}
