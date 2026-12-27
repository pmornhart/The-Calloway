package spiel

import (
	"context"
	"crypto/sha1"
	"encoding/hex"
	"encoding/json"
	"errors"
	"io"
	"net/url"
	"os"
	"path/filepath"
	"regexp"
	"strconv"
	"sync"
	"time"
)

// Nur Geändertes laden: GitHub nennt zu jeder Datei Größe und Prüfsumme. Was auf der Platte schon so aussieht, bleibt liegen.

// Blatt ist eine Datei im Quellcode.
type Blatt struct {
	Pfad    string `json:"path"`
	Art     string `json:"type"`
	Groesse int64  `json:"size"`
	Summe   string `json:"sha"`
}

var summenForm = regexp.MustCompile(`^[0-9a-f]{40}$`)

// Baum nennt den neuesten Stand von main und alle Dateien darin.
func (q *Quelle) Baum(ctx context.Context) (stand string, dateien []Blatt, err error) {
	u, err := url.Parse(q.Basis)
	if err != nil {
		return "", nil, err
	}
	ort := func(was, name string) string {
		if u.Host == "github.com" {
			return "https://api.github.com/repos" + u.Path + "/" + was + "/" + name
		}
		return q.Basis + "/api/" + was
	}
	ctx, ende := context.WithTimeout(ctx, 40*time.Second)
	defer ende()
	b, err := q.mitVersuchen(ctx, 2, func() ([]byte, error) { return q.einmal(ctx, ort("commits", "main"), 0, -1, 32<<20, nil) })
	if err != nil {
		return "", nil, err
	}
	var c struct {
		Sha string `json:"sha"`
	}
	if json.Unmarshal(b, &c) != nil || !summenForm.MatchString(c.Sha) {
		return "", nil, ErrKaputt
	}
	b, err = q.mitVersuchen(ctx, 2, func() ([]byte, error) {
		return q.einmal(ctx, ort("git/trees", c.Sha+"?recursive=1"), 0, -1, 64<<20, nil)
	})
	if err != nil {
		return "", nil, err
	}
	var baum struct {
		Tree      []Blatt `json:"tree"`
		Truncated bool    `json:"truncated"`
	}
	if json.Unmarshal(b, &baum) != nil || baum.Truncated {
		return "", nil, ErrKaputt
	}
	for _, d := range baum.Tree {
		if d.Art != "blob" {
			continue
		}
		if !filepath.IsLocal(filepath.FromSlash(d.Pfad)) || !summenForm.MatchString(d.Summe) || d.Groesse < 0 || d.Groesse > 200<<20 {
			return "", nil, ErrKaputt
		}
		dateien = append(dateien, d)
	}
	if len(dateien) == 0 {
		return "", nil, ErrNichtDa
	}
	return c.Sha, dateien, nil
}

// Gleich sagt, ob eine Datei schon genau so auf der Platte liegt. Gerechnet wird wie bei Git.
func (b Blatt) Gleich(datei string) bool {
	s, err := os.Stat(datei)
	if err != nil || s.Size() != b.Groesse {
		return false
	}
	f, err := os.Open(datei)
	if err != nil {
		return false
	}
	defer f.Close()
	h := sha1.New()
	_, _ = io.WriteString(h, "blob "+strconv.FormatInt(b.Groesse, 10)+"\x00")
	_, err = io.Copy(h, f)
	return err == nil && hex.EncodeToString(h.Sum(nil)) == b.Summe
}

// HoleBlaetter lädt Dateien eines Stands nach ziel, mehrere zugleich, und prüft jede.
func (q *Quelle) HoleBlaetter(ctx context.Context, stand string, dateien []Blatt, ziel string, fortschritt func(int64)) error {
	ctx, abbrechen := context.WithCancel(ctx)
	defer abbrechen()
	arbeit := make(chan Blatt)
	var wg sync.WaitGroup
	var mu sync.Mutex
	var erster error
	for i := 0; i < 8; i++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			for b := range arbeit {
				if err := q.holeBlatt(ctx, stand, b, filepath.Join(ziel, filepath.FromSlash(b.Pfad)), fortschritt); err != nil {
					mu.Lock()
					if erster == nil {
						erster = err
					}
					mu.Unlock()
					abbrechen()
				}
			}
		}()
	}
	for _, b := range dateien {
		select {
		case arbeit <- b:
			continue
		case <-ctx.Done():
		}
		break
	}
	close(arbeit)
	wg.Wait()
	return errors.Join(erster, ctx.Err())
}

func (q *Quelle) holeBlatt(ctx context.Context, stand string, b Blatt, datei string, fortschritt func(int64)) error {
	if b.Gleich(datei) { // vom letzten, abgebrochenen Versuch
		fortschritt(b.Groesse)
		return nil
	}
	if err := os.MkdirAll(filepath.Dir(datei), 0o755); err != nil {
		return err
	}
	adresse := q.Basis + "/raw/" + stand + "/" + (&url.URL{Path: b.Pfad}).EscapedPath()
	inhalt, err := q.mitVersuchen(ctx, 0, func() ([]byte, error) { return q.einmal(ctx, adresse, 0, -1, b.Groesse, nil) })
	if err != nil {
		return err
	}
	if err := os.WriteFile(datei, inhalt, 0o644); err != nil {
		return err
	}
	if !b.Gleich(datei) {
		_ = os.Remove(datei)
		return ErrKaputt
	}
	fortschritt(b.Groesse)
	return nil
}
