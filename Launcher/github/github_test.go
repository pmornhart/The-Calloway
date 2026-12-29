package github

import (
	"context"
	"crypto/sha256"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"
)

type nachbau struct {
	*httptest.Server
	rel     map[string]any
	dateien map[string]string
	stoere  int // so viele Uploads schlagen fehl
	frei    bool
	recht   bool
	summen  bool
	hoch    int
}

func neu(t *testing.T) *nachbau {
	n := &nachbau{dateien: map[string]string{}, recht: true}
	ids := map[string]int64{}
	n.Server = httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Header.Get("Authorization") != "Bearer geheim" || !n.recht {
			w.WriteHeader(403)
			return
		}
		p := strings.TrimPrefix(r.URL.Path, "/repos/a/b")
		switch {
		case r.Method == "GET" && p == "":
			fmt.Fprint(w, `{"permissions":{"push":true}}`)
		case r.Method == "GET" && p == "/releases":
			if n.rel == nil {
				fmt.Fprint(w, "[]")
				return
			}
			json.NewEncoder(w).Encode([]any{n.rel})
		case r.Method == "POST" && p == "/releases":
			json.NewDecoder(r.Body).Decode(&n.rel)
			n.rel["id"], n.rel["upload_url"] = 7, n.URL+"/hoch{?name,label}"
			json.NewEncoder(w).Encode(n.rel)
		case r.Method == "GET" && p == "/releases/7/assets":
			l := []anhang{}
			for k, v := range n.dateien {
				a := anhang{ID: ids[k], Name: k, Size: int64(len(v)), State: "uploaded"}
				if n.summen {
					a.Summe = fmt.Sprintf("sha256:%x", sha256.Sum256([]byte(v)))
				}
				l = append(l, a)
			}
			json.NewEncoder(w).Encode(l)
		case r.Method == "DELETE":
			for k, i := range ids {
				if p == fmt.Sprintf("/releases/assets/%d", i) {
					delete(n.dateien, k)
				}
			}
			w.WriteHeader(204)
		case r.Method == "POST" && r.URL.Path == "/hoch":
			b, _ := io.ReadAll(r.Body)
			n.hoch++
			k := r.URL.Query().Get("name")
			if _, da := n.dateien[k]; da {
				w.WriteHeader(422)
				return
			}
			ids[k] = int64(len(ids) + 100)
			if n.stoere > 0 {
				n.stoere--
				n.dateien[k] = string(b[:len(b)/2])
				w.WriteHeader(502)
				return
			}
			n.dateien[k] = string(b)
			json.NewEncoder(w).Encode(anhang{ID: ids[k], Name: k, Size: int64(len(b)), State: "uploaded"})
		case r.Method == "PATCH":
			json.NewDecoder(r.Body).Decode(&n.rel)
			n.frei = n.rel["draft"] == false
			n.rel["html_url"] = "https://example.invalid/r"
			json.NewEncoder(w).Encode(n.rel)
		default:
			w.WriteHeader(404)
		}
	}))
	t.Cleanup(n.Close)
	return n
}

func TestVeroeffentliche(t *testing.T) {
	n := neu(t)
	n.stoere = 2
	d := t.TempDir()
	var pfade []string
	for i, s := range []string{"paket eins", "stand"} {
		p := filepath.Join(d, fmt.Sprintf("d%d.bin", i))
		os.WriteFile(p, []byte(s), 0o644)
		pfade = append(pfade, p)
	}
	h := &Haus{Api: n.URL, Repo: "a/b", Token: "geheim", Warten: time.Millisecond}
	link, err := h.Veroeffentliche(context.Background(), "spiel-0.1.0", "T", "x", pfade, nil)
	if err != nil || link == "" || !n.frei {
		t.Fatal(link, err, n.frei)
	}
	if n.dateien["d0.bin"] != "paket eins" || n.dateien["d1.bin"] != "stand" {
		t.Fatal(n.dateien)
	}
	if _, err := h.Veroeffentliche(context.Background(), "spiel-0.1.0", "T", "x", pfade, nil); err == nil {
		t.Fatal("dieselbe Version ging zweimal")
	}
}

func TestAbbruchBleibtEntwurf(t *testing.T) {
	n := neu(t)
	n.stoere = 99
	p := filepath.Join(t.TempDir(), "x.bin")
	os.WriteFile(p, []byte("12345678"), 0o644)
	h := &Haus{Api: n.URL, Repo: "a/b", Token: "geheim", Warten: time.Microsecond}
	if _, err := h.Veroeffentliche(context.Background(), "v", "T", "x", []string{p}, nil); err == nil || n.frei {
		t.Fatal("halbes Release wurde freigeschaltet", err)
	}
	n.stoere = 0
	if _, err := h.Veroeffentliche(context.Background(), "v", "T", "x", []string{p}, nil); err != nil || !n.frei || n.dateien["x.bin"] != "12345678" {
		t.Fatal("Fortsetzen ging nicht:", err)
	}
	n.recht = false
	if _, err := h.Veroeffentliche(context.Background(), "w", "T", "x", nil, nil); !errors.Is(err, ErrAnmeldung) {
		t.Fatal(err)
	}
}

func TestRepoAus(t *testing.T) {
	for a, soll := range map[string]string{"https://github.com/a/The-B.git": "a/The-B", "https://github.com/a/b/": "a/b", "http://github.com/a/b": "", "https://github.com.boese.de/a/b": "", "https://github.com/a/b/c": ""} {
		if r, err := RepoAus(a); r != soll || (err != nil) != (soll == "") {
			t.Errorf("%q: %q %v", a, r, err)
		}
	}
}

func TestSchonHochgeladenBleibt(t *testing.T) {
	n := neu(t)
	n.summen = true
	d := t.TempDir()
	a, b := filepath.Join(d, "a.paket"), filepath.Join(d, "b.paket")
	os.WriteFile(a, []byte("eins"), 0o644)
	os.WriteFile(b, []byte("zwei"), 0o644)
	h := &Haus{Api: n.URL, Repo: "a/b", Token: "geheim", Warten: time.Microsecond}
	os.WriteFile(b, []byte("alt!"), 0o644)
	if _, err := h.Veroeffentliche(context.Background(), "v", "T", "x", []string{a, b}, nil); err != nil {
		t.Fatal(err)
	}
	n.rel["draft"], n.hoch = true, 0 // als wäre es kurz vor dem Freigeben abgebrochen
	os.WriteFile(b, []byte("zwei"), 0o644)
	if _, err := h.Veroeffentliche(context.Background(), "v", "T", "x", []string{a, b}, nil); err != nil || n.hoch != 1 || n.dateien["b.paket"] != "zwei" {
		t.Fatal(err, n.hoch, n.dateien)
	}
}

func TestSucheToken(t *testing.T) {
	t.Setenv("GH_TOKEN", "falsches Konto")
	t.Setenv("GITHUB_TOKEN", "richtig")
	passt := func(s string) error {
		if s != "richtig" {
			return ErrAnmeldung
		}
		return nil
	}
	if s, err := SucheToken(context.Background(), "a", true, nil, passt); s != "richtig" || err != nil {
		t.Fatal(err)
	}
}
