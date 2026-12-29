// Paket github legt Releases an und lädt Dateien hoch. Nur die Werkstatt benutzt es,
// zum Spielen braucht niemand eine Anmeldung.
package github

import (
	"bytes"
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
	"os/exec"
	"path/filepath"
	"regexp"
	"strings"
	"time"
)

// ErrAnmeldung: kein Zugang oder kein Schreibrecht.
var ErrAnmeldung = errors.New("dieser PC ist bei GitHub nicht mit Schreibrecht angemeldet")

// Haus spricht mit der Programmschnittstelle von GitHub.
type Haus struct {
	Api    string // leer = https://api.github.com
	Repo   string // konto/name
	Token  string
	Client *http.Client
	Warten time.Duration // zwischen Versuchen, 0 = 3 s
}

var repoMuster = regexp.MustCompile(`^https://github\.com/([A-Za-z0-9-]+/[A-Za-z0-9._-]+?)(?:\.git)?/?$`)

// RepoAus macht aus https://github.com/konto/name.git den Teil konto/name.
func RepoAus(adresse string) (string, error) {
	t := repoMuster.FindStringSubmatch(strings.TrimSpace(adresse))
	if t == nil {
		return "", fmt.Errorf("keine GitHub-Adresse: %q", adresse)
	}
	return t[1], nil
}

// SucheToken nimmt die Anmeldung, die auf dem PC schon da ist: Umgebung, gh oder Git.
// Der Wert wird nie ausgegeben oder gespeichert. Auf einem PC können mehrere Konten angemeldet sein,
// deshalb zählt nur eine Anmeldung, die passt annimmt. konto ist das Konto, dem das Repo gehört.
// still: nur nehmen, was schon da ist, und nie ein Fenster zum Anmelden öffnen.
func SucheToken(ctx context.Context, konto string, still bool, versteckt func(*exec.Cmd), passt func(token string) error) (string, error) {
	fehler := ErrAnmeldung
	gut := func(t string) bool {
		if t = strings.TrimSpace(t); t == "" {
			return false
		}
		err := passt(t)
		if err != nil && !errors.Is(err, ErrAnmeldung) {
			fehler = err
		}
		return err == nil
	}
	for _, n := range []string{"GH_TOKEN", "GITHUB_TOKEN"} {
		if t := os.Getenv(n); gut(t) {
			return strings.TrimSpace(t), nil
		}
	}
	lauf := func(ein, name string, args ...string) string {
		c, stopp := context.WithTimeout(ctx, 3*time.Minute) // Git öffnet zur Anmeldung vielleicht den Browser
		defer stopp()
		cmd := exec.CommandContext(c, name, args...)
		cmd.Stdin = strings.NewReader(ein)
		if still {
			cmd.Env = append(os.Environ(), "GCM_INTERACTIVE=never", "GIT_TERMINAL_PROMPT=0", "GIT_ASKPASS=", "SSH_ASKPASS=")
		}
		if versteckt != nil {
			versteckt(cmd)
		}
		b, err := cmd.Output()
		if err != nil {
			return ""
		}
		return string(b)
	}
	for _, args := range [][]string{{"auth", "token", "--user", konto}, {"auth", "token"}} {
		if t := lauf("", "gh", args...); gut(t) {
			return strings.TrimSpace(t), nil
		}
	}
	for _, name := range []string{"", "username=" + konto + "\n"} { // erst was da ist, sonst fragt Git nach dem richtigen Konto
		aus := lauf("protocol=https\nhost=github.com\n"+name+"\n", "git", "credential", "fill")
		for _, z := range strings.Split(aus, "\n") {
			if t, ok := strings.CutPrefix(strings.TrimSpace(z), "password="); ok && gut(t) {
				if !still {
					lauf(strings.TrimSpace(aus)+"\n\n", "git", "credential", "approve") // Git merkt sich die Anmeldung, ab dann geht es ohne Fenster
				}
				return t, nil
			}
		}
	}
	return "", fehler
}

// Schreibrecht prüft, ob diese Anmeldung in das Repo hochladen darf.
func (h *Haus) Schreibrecht(ctx context.Context) error {
	var r struct {
		Permissions struct {
			Push bool `json:"push"`
		} `json:"permissions"`
	}
	if _, err := h.ruf(ctx, "GET", h.api(""), nil, 0, "", &r); err != nil {
		return err
	}
	if !r.Permissions.Push {
		return ErrAnmeldung
	}
	return nil
}

func (h *Haus) ruf(ctx context.Context, art, adresse string, rumpf io.Reader, laenge int64, typ string, ziel any) (int, error) {
	r, err := http.NewRequestWithContext(ctx, art, adresse, rumpf)
	if err != nil {
		return 0, err
	}
	if laenge >= 0 {
		r.ContentLength = laenge
	}
	r.Header.Set("Accept", "application/vnd.github+json")
	r.Header.Set("Authorization", "Bearer "+h.Token)
	r.Header.Set("User-Agent", "Spiel-Launcher")
	if typ != "" {
		r.Header.Set("Content-Type", typ)
	}
	c := h.Client
	if c == nil {
		c = http.DefaultClient
	}
	a, err := c.Do(r)
	if err != nil {
		return 0, err
	}
	defer a.Body.Close()
	b, _ := io.ReadAll(io.LimitReader(a.Body, 4<<20))
	switch {
	case a.StatusCode == 401 || a.StatusCode == 403:
		return a.StatusCode, ErrAnmeldung
	case a.StatusCode >= 300:
		var m struct{ Message string }
		_ = json.Unmarshal(b, &m)
		return a.StatusCode, fmt.Errorf("GitHub meldet %d: %s", a.StatusCode, m.Message)
	}
	if ziel != nil {
		return a.StatusCode, json.Unmarshal(b, ziel)
	}
	return a.StatusCode, nil
}

func (h *Haus) api(pfad string) string {
	basis := h.Api
	if basis == "" {
		basis = "https://api.github.com"
	}
	return basis + "/repos/" + h.Repo + pfad
}

type anhang struct {
	ID    int64  `json:"id"`
	Name  string `json:"name"`
	Size  int64  `json:"size"`
	State string `json:"state"`
	Summe string `json:"digest"` // "sha256:…", bei alten Dateien leer
}

type release struct {
	ID        int64    `json:"id"`
	TagName   string   `json:"tag_name"`
	Draft     bool     `json:"draft"`
	UploadURL string   `json:"upload_url"`
	HTMLURL   string   `json:"html_url"`
	Assets    []anhang `json:"assets"`
}

// Veroeffentliche legt ein Release als Entwurf an, lädt alle Dateien hoch und schaltet es erst frei,
// wenn alles vollständig da ist. Ein abgebrochener Entwurf mit demselben Tag wird fortgesetzt.
func (h *Haus) Veroeffentliche(ctx context.Context, tag, titel, text string, dateien []string, melde func(name string, nr, von int)) (string, error) {
	var liste []release
	if _, err := h.ruf(ctx, "GET", h.api("/releases?per_page=30"), nil, 0, "", &liste); err != nil {
		return "", err
	}
	var rel *release
	for i := range liste {
		if liste[i].TagName == tag {
			if !liste[i].Draft {
				return "", fmt.Errorf("diese Version gibt es schon: %s", tag)
			}
			rel = &liste[i]
		}
	}
	if rel == nil {
		b, _ := json.Marshal(map[string]any{"tag_name": tag, "target_commitish": "main", "name": titel, "body": text, "draft": true})
		rel = &release{}
		if _, err := h.ruf(ctx, "POST", h.api("/releases"), bytes.NewReader(b), int64(len(b)), "application/json", rel); err != nil {
			return "", err
		}
	}
	for i, d := range dateien {
		if melde != nil {
			melde(filepath.Base(d), i+1, len(dateien))
		}
		if err := h.ladeHoch(ctx, rel, d); err != nil {
			return "", fmt.Errorf("%s: %w", filepath.Base(d), err)
		}
	}
	b, _ := json.Marshal(map[string]any{"draft": false, "make_latest": "true", "name": titel, "body": text})
	fertig := &release{}
	if _, err := h.ruf(ctx, "PATCH", h.api(fmt.Sprintf("/releases/%d", rel.ID)), bytes.NewReader(b), int64(len(b)), "application/json", fertig); err != nil {
		return "", err
	}
	return fertig.HTMLURL, nil
}

func pruefsumme(pfad string) (string, error) {
	f, err := os.Open(pfad)
	if err != nil {
		return "", err
	}
	defer f.Close()
	h := sha256.New()
	if _, err := io.Copy(h, f); err != nil {
		return "", err
	}
	return "sha256:" + hex.EncodeToString(h.Sum(nil)), nil
}

func (h *Haus) ladeHoch(ctx context.Context, rel *release, pfad string) error {
	s, err := os.Stat(pfad)
	if err != nil {
		return err
	}
	name := filepath.Base(pfad)
	ziel, _, _ := strings.Cut(rel.UploadURL, "{")
	warten := h.Warten
	if warten == 0 {
		warten = 3 * time.Second
	}
	var letzter error
	for versuch := 0; versuch < 5; versuch++ {
		if versuch > 0 {
			select {
			case <-ctx.Done():
				return ctx.Err()
			case <-time.After(warten * time.Duration(1<<(versuch-1))):
			}
		}
		// Was liegt schon da? Halbe Dateien müssen erst weg. Kleine Dateien (Verzeichnis, Stand)
		// werden immer ersetzt, bei den großen Paketen genügt Name und Größe: Der Name enthält die Version.
		var da []anhang
		if _, err := h.ruf(ctx, "GET", h.api(fmt.Sprintf("/releases/%d/assets?per_page=100", rel.ID)), nil, 0, "", &da); err != nil {
			letzter = err
			if errors.Is(err, ErrAnmeldung) {
				return err
			}
			continue
		}
		vorhanden, summe := false, ""
		for _, a := range da {
			if a.Name != name {
				continue
			}
			if a.State == "uploaded" && a.Size == s.Size() && (versuch > 0 && letzter != nil) {
				vorhanden = true // der letzte Versuch kam an, nur die Antwort ging verloren
				break
			}
			if a.State == "uploaded" && a.Size == s.Size() && a.Summe != "" { // schon beim letzten Mal hochgeladen
				if summe == "" {
					if summe, err = pruefsumme(pfad); err != nil {
						return err
					}
				}
				if a.Summe == summe {
					vorhanden = true
					break
				}
			}
			if _, err := h.ruf(ctx, "DELETE", h.api(fmt.Sprintf("/releases/assets/%d", a.ID)), nil, 0, "", nil); err != nil {
				letzter = err
			}
		}
		if vorhanden {
			return nil
		}
		f, err := os.Open(pfad)
		if err != nil {
			return err
		}
		var a anhang
		_, err = h.ruf(ctx, "POST", ziel+"?name="+url.QueryEscape(name), f, s.Size(), "application/octet-stream", &a)
		f.Close()
		if err == nil && a.Size == s.Size() {
			return nil
		}
		if errors.Is(err, ErrAnmeldung) || ctx.Err() != nil {
			return errors.Join(err, ctx.Err())
		}
		if letzter = err; letzter == nil {
			letzter = errors.New("unvollständig hochgeladen")
		}
	}
	return letzter
}
