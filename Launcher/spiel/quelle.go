package spiel

import (
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"strings"
	"sync"
	"time"
)

// Fehlerarten, aus denen die Oberfläche verständliche Sätze macht.
var (
	ErrKeinNetz = errors.New("keine Verbindung")
	ErrServer   = errors.New("der Server antwortet nicht richtig")
	ErrAndrang  = errors.New("zu viele Anfragen")
	ErrNichtDa  = errors.New("nicht vorhanden")
	ErrKaputt   = errors.New("beschädigt angekommen")
)

// Quelle holt Dateien aus den Releases eines GitHub-Repos (oder in Tests von einem kleinen Server).
type Quelle struct {
	Basis    string // https://github.com/<konto>/<repo>
	Client   *http.Client
	Versuche int           // je Abruf, 0 = 5
	Warten   time.Duration // Grundwartezeit zwischen Versuchen, 0 = 1 s
	Stille   time.Duration // so lange darf eine Verbindung stumm bleiben, 0 = 30 s
	bremse   bremse
}

// NeueQuelle prüft die Adresse. Erlaubt ist nur https, für Tests auch der eigene Rechner.
func NeueQuelle(basis string) (*Quelle, error) {
	basis = strings.TrimSuffix(strings.TrimSuffix(strings.TrimSpace(basis), "/"), ".git")
	u, err := url.Parse(basis)
	if err != nil || u.Host == "" || u.User != nil || u.RawQuery != "" {
		return nil, fmt.Errorf("unbrauchbare Adresse %q", basis)
	}
	lokal := u.Hostname() == "127.0.0.1" || u.Hostname() == "localhost"
	if u.Scheme != "https" && !(u.Scheme == "http" && lokal) {
		return nil, fmt.Errorf("nur https ist erlaubt: %q", basis)
	}
	tr := http.DefaultTransport.(*http.Transport).Clone()
	tr.ResponseHeaderTimeout = 30 * time.Second
	tr.MaxIdleConnsPerHost = 8
	c := &http.Client{Transport: tr, CheckRedirect: func(r *http.Request, bisher []*http.Request) error {
		if len(bisher) > 8 {
			return errors.New("zu viele Umleitungen")
		}
		if !lokal && r.URL.Scheme != "https" {
			return errors.New("Umleitung ohne https")
		}
		return nil
	}}
	return &Quelle{Basis: basis, Client: c}, nil
}

// Tempo begrenzt das Laden auf n Bytes je Sekunde, 0 = unbegrenzt.
func (q *Quelle) Tempo(n int64) { q.bremse.setze(n) }

func (q *Quelle) adresse(v Verweis) string {
	return q.Basis + "/releases/download/" + v.Tag + "/" + v.Name
}

// Stand holt stand.json aus dem neuesten Release.
func (q *Quelle) Stand(ctx context.Context) (*Stand, error) {
	// Nur zwei Versuche: Wer offline ist, soll gleich spielen können. Der Launcher sucht später von selbst weiter.
	adresse := q.Basis + "/releases/latest/download/stand.json"
	roh, err := q.mitVersuchen(ctx, 2, func() ([]byte, error) { return q.einmal(ctx, adresse, 0, -1, 2<<20, nil) })
	if err != nil {
		return nil, err
	}
	return LiesStand(roh)
}

// Quellstand liest die Versionsnummer des Quellcodes auf main, so wie sie in der Projektdatei steht.
func (q *Quelle) Quellstand(ctx context.Context) (string, error) {
	b, err := q.klein(ctx, q.Basis+"/raw/main/Config/DefaultGame.ini", 1<<20)
	if err != nil {
		return "", err
	}
	for _, z := range strings.Split(string(b), "\n") {
		if v, ok := strings.CutPrefix(strings.TrimSpace(z), "ProjectVersion="); ok && VersionOk(v) {
			return v, nil
		}
	}
	return "", ErrKaputt
}

// Manifest holt das Verzeichnis einer Fassung und vergleicht seine Prüfsumme.
func (q *Quelle) Manifest(ctx context.Context, v Verweis) (*Manifest, error) {
	roh, err := q.klein(ctx, q.adresse(v), 256<<20)
	if err != nil {
		return nil, err
	}
	h := sha256.Sum256(roh)
	if hex.EncodeToString(h[:]) != v.SHA256 {
		return nil, ErrKaputt
	}
	return LiesManifest(roh)
}

// Hole schreibt eine ganze Datei nach w und prüft sie. fortschritt darf nil sein.
func (q *Quelle) Hole(ctx context.Context, v Verweis, w io.Writer, fortschritt func(int64)) error {
	if err := v.pruefe(); err != nil {
		return err
	}
	h := sha256.New()
	// Ein Versuch genügt nicht immer, der Schreiber kann aber nicht zurück: deshalb in Bereichen holen.
	const teil = 4 << 20
	for ab := int64(0); ab < v.Groesse; ab += teil {
		n := min(teil, v.Groesse-ab)
		b, err := q.Bereich(ctx, v, ab, n, fortschritt)
		if err != nil {
			return err
		}
		h.Write(b)
		if _, err := w.Write(b); err != nil {
			return err
		}
	}
	if hex.EncodeToString(h.Sum(nil)) != v.SHA256 {
		return ErrKaputt
	}
	return nil
}

func (q *Quelle) klein(ctx context.Context, adresse string, grenze int64) ([]byte, error) {
	return q.mitVersuchen(ctx, 0, func() ([]byte, error) { return q.einmal(ctx, adresse, 0, -1, grenze, nil) })
}

// Bereich holt n Bytes ab Stelle ab.
func (q *Quelle) Bereich(ctx context.Context, v Verweis, ab, n int64, fortschritt func(int64)) ([]byte, error) {
	return q.mitVersuchen(ctx, 0, func() ([]byte, error) {
		var schon int64
		b, err := q.einmal(ctx, q.adresse(v), ab, n, n, func(k int64) {
			schon += k
			if fortschritt != nil {
				fortschritt(k)
			}
		})
		if err != nil && fortschritt != nil {
			fortschritt(-schon) // verworfene Bytes wieder abziehen, sonst läuft der Balken über
		}
		return b, err
	})
}

const (
	archivAnteil  = 0.89      // so viel vom Umfang der Dateien bleibt in der ZIP übrig (nachgemessen an 0.3.4)
	archivAnnahme = 320 << 20 // wenn GitHub keine Auskunft gibt
)

// Umfang schätzt, wie groß das Archiv von main wird: Die Liste aller Dateien nennt jede Größe.
// Fast alles darin ist schon gepackt (Klänge, Bilder), der Rest wiegt wenig. Deshalb reicht ein fester Anteil.
func (q *Quelle) Umfang(ctx context.Context) int64 {
	u, err := url.Parse(q.Basis)
	if err != nil {
		return archivAnnahme
	}
	adresse := q.Basis + "/api/baum"
	if u.Host == "github.com" {
		adresse = "https://api.github.com/repos" + u.Path + "/git/trees/main?recursive=1"
	}
	ctx, ende := context.WithTimeout(ctx, 15*time.Second)
	defer ende()
	b, err := q.einmal(ctx, adresse, 0, -1, 64<<20, nil)
	if err != nil {
		return archivAnnahme
	}
	var baum struct {
		Tree []struct {
			Size int64 `json:"size"`
		} `json:"tree"`
	}
	if json.Unmarshal(b, &baum) != nil || len(baum.Tree) == 0 {
		return archivAnnahme
	}
	summe := int64(0)
	for _, d := range baum.Tree {
		summe += max(d.Size, 0)
	}
	return int64(float64(summe) * archivAnteil)
}

// Archiv lädt den Quellcode von main als ZIP in eine Datei. Die Größe nennt GitHub nicht, ein Bereich geht auch nicht.
func (q *Quelle) Archiv(ctx context.Context, datei string, grenze int64, fortschritt func(int64)) error {
	d, err := os.Create(datei)
	if err != nil {
		return err
	}
	_, err = q.abruf(ctx, q.Basis+"/archive/refs/heads/main.zip", 0, -1, grenze, d, fortschritt)
	return errors.Join(err, d.Close())
}

// SetupName ist die Datei hinter dem festen Link in README und Anleitung.
const SetupName = "The-Calloway-Setup.exe"

// Setup holt das Setup aus dem neuesten Release.
func (q *Quelle) Setup(ctx context.Context) ([]byte, error) {
	return q.klein(ctx, q.Basis+"/releases/latest/download/"+SetupName, 64<<20)
}

// mitVersuchen wiederholt bei Aussetzern. hoechstens 0 heißt: so oft wie eingestellt.
func (q *Quelle) mitVersuchen(ctx context.Context, hoechstens int, f func() ([]byte, error)) ([]byte, error) {
	versuche, warten := q.Versuche, q.Warten
	if versuche == 0 {
		versuche = 5
	}
	if hoechstens > 0 {
		versuche = min(versuche, hoechstens)
	}
	if warten == 0 {
		warten = time.Second
	}
	for i := 1; ; i++ {
		b, err := f()
		if err == nil || ctx.Err() != nil {
			return b, errors.Join(err, ctx.Err())
		}
		if i >= versuche || errors.Is(err, ErrNichtDa) || errors.Is(err, ErrUnecht) || errors.Is(err, ErrAndrang) {
			return nil, err
		}
		select {
		case <-ctx.Done():
			return nil, ctx.Err()
		case <-time.After(warten * time.Duration(1<<(i-1))):
		}
	}
}

func (q *Quelle) einmal(ctx context.Context, adresse string, ab, n, grenze int64, fortschritt func(int64)) ([]byte, error) {
	return q.abruf(ctx, adresse, ab, n, grenze, nil, fortschritt)
}

// abruf holt eine Adresse: nach w, oder ohne w als Rückgabe.
func (q *Quelle) abruf(ctx context.Context, adresse string, ab, n, grenze int64, w io.Writer, fortschritt func(int64)) ([]byte, error) {
	ctx, abbrechen := context.WithCancel(ctx)
	defer abbrechen()
	stille := q.Stille
	if stille == 0 {
		stille = 30 * time.Second
	}
	uhr := time.AfterFunc(stille+30*time.Second, abbrechen)
	defer uhr.Stop()
	r, err := http.NewRequestWithContext(ctx, http.MethodGet, adresse, nil)
	if err != nil {
		return nil, err
	}
	r.Header.Set("User-Agent", "Spiel-Launcher")
	erwartet := http.StatusOK
	if n >= 0 {
		r.Header.Set("Range", fmt.Sprintf("bytes=%d-%d", ab, ab+n-1))
		r.Header.Set("Accept-Encoding", "identity")
		erwartet = http.StatusPartialContent
	}
	antwort, err := q.Client.Do(r)
	if err != nil {
		return nil, fmt.Errorf("%w: %v", ErrKeinNetz, err)
	}
	defer antwort.Body.Close()
	switch c := antwort.StatusCode; {
	case c == erwartet:
	case c == http.StatusNotFound || c == http.StatusGone:
		return nil, ErrNichtDa
	case c == http.StatusTooManyRequests || c == http.StatusForbidden:
		return nil, ErrAndrang
	default:
		return nil, fmt.Errorf("%w (%d)", ErrServer, c)
	}
	if n >= 0 && !strings.HasPrefix(antwort.Header.Get("Content-Range"), fmt.Sprintf("bytes %d-%d/", ab, ab+n-1)) {
		return nil, fmt.Errorf("%w: falscher Bereich", ErrServer)
	}
	var aus []byte
	if n >= 0 {
		aus = make([]byte, 0, n)
	}
	menge := int64(0)
	puffer := make([]byte, 64<<10)
	for {
		uhr.Reset(stille)
		k, err := antwort.Body.Read(puffer)
		if k > 0 {
			if menge += int64(k); menge > grenze {
				return nil, fmt.Errorf("%w: Antwort zu groß", ErrServer)
			}
			if w == nil {
				aus = append(aus, puffer[:k]...)
			} else if _, err := w.Write(puffer[:k]); err != nil {
				return nil, err
			}
			if fortschritt != nil {
				fortschritt(int64(k))
			}
			uhr.Stop() // Warten auf die Bremse zählt nicht als Stille
			if err := q.bremse.warte(ctx, k); err != nil {
				return nil, err
			}
		}
		if err == io.EOF {
			break
		}
		if err != nil {
			return nil, fmt.Errorf("%w: %v", ErrKeinNetz, err)
		}
	}
	if n >= 0 && int64(len(aus)) != n {
		return nil, fmt.Errorf("%w: %d statt %d Bytes", ErrKeinNetz, len(aus), n)
	}
	return aus, nil
}

// bremse verteilt das erlaubte Tempo auf alle Verbindungen.
type bremse struct {
	mu   sync.Mutex
	rate int64
	frei time.Time
}

func (b *bremse) setze(n int64) {
	b.mu.Lock()
	b.rate, b.frei = n, time.Time{}
	b.mu.Unlock()
}

func (b *bremse) warte(ctx context.Context, n int) error {
	b.mu.Lock()
	if b.rate <= 0 {
		b.mu.Unlock()
		return nil
	}
	jetzt := time.Now()
	if b.frei.Before(jetzt) {
		b.frei = jetzt
	}
	b.frei = b.frei.Add(time.Duration(float64(n) / float64(b.rate) * float64(time.Second)))
	d := b.frei.Sub(jetzt)
	b.mu.Unlock()
	select {
	case <-ctx.Done():
		return ctx.Err()
	case <-time.After(d):
		return nil
	}
}
