package api

import (
	"context"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"strings"

	"calloway-launcher/github"
	"calloway-launcher/prozess"
	"calloway-launcher/spiel"
)

// „Für alle hochladen“: das neueste Spiel holen, packen und hochladen. Wer es lädt, braucht weder Unreal noch Quellcode.

// haus sucht eine Anmeldung bei GitHub, die in dieses Repo hochladen darf. still: ohne ein Fenster zum Anmelden zu öffnen.
func (x *Api) haus(ctx context.Context, still bool) (*github.Haus, error) {
	if x.a.Haus != nil {
		return x.a.Haus, x.a.Haus.Schreibrecht(ctx)
	}
	repo, err := github.RepoAus(x.a.Quelle)
	if err != nil {
		return nil, err
	}
	konto, _, _ := strings.Cut(repo, "/")
	token, err := github.SucheToken(ctx, konto, still, func(c *exec.Cmd) { prozess.Verstecke(c) }, func(t string) error {
		return (&github.Haus{Repo: repo, Token: t}).Schreibrecht(ctx)
	})
	if errors.Is(err, github.ErrAnmeldung) {
		return nil, fmt.Errorf("Dieser PC ist bei GitHub nicht als %s angemeldet. Installiere Git von git-scm.com und versuch es nochmal, dann öffnet sich die Anmeldung im Browser.", konto)
	}
	if err != nil {
		return nil, err
	}
	return &github.Haus{Repo: repo, Token: token}, nil
}

// pruefeFreunde sagt vor dem langen Packen, ob das Hochladen überhaupt klappen kann.
// gepackt: Diese Version liegt schon fertig da, nur das Hochladen fehlt noch.
func (x *Api) pruefeFreunde(ctx context.Context, still bool) (gepackt bool, err error) {
	x.sage("=== Anmeldung bei GitHub prüfen ===")
	if _, err := x.haus(ctx, still); err != nil {
		return false, err
	}
	neu, err := x.q.Quellstand(ctx)
	if err != nil {
		return false, fmt.Errorf("Die neueste Version ließ sich nicht abfragen: %w", err)
	}
	st, err := x.q.Stand(ctx)
	if err != nil && !errors.Is(err, spiel.ErrNichtDa) {
		return false, fmt.Errorf("Der letzte Stand ließ sich nicht holen: %w", err)
	}
	if st != nil && st.Spiel != nil && !spiel.Neuer(neu, st.Spiel.Version) {
		return false, fmt.Errorf("Version %s ist schon für alle da.", st.Spiel.Version)
	}
	_, v := x.paketSpiel()
	return v == neu, nil
}

func (x *Api) fuerFreunde(ctx context.Context, still bool) error {
	_, v := x.paketSpiel()
	if v == "" {
		return errors.New("Es wurde kein fertiges Spiel gefunden.")
	}
	a := Ausgabe{Version: v, Titel: "Version " + v + " zum Herunterladen", Text: "Das Spiel kommt fertig auf deinen PC. Unreal Engine brauchst du nicht."}
	if alle, err := x.q.Neues(ctx); err != nil {
		x.protokoll("Neuigkeiten: %v", err)
	} else if n := spiel.Finde(alle, "spiel", v); n != nil {
		a.Titel, a.Text = n.Titel, strings.Join(n.Text, "\n")
	}
	return x.veroeffentliche(ctx, a, still)
}

// ohneNamen nimmt den Windows-Benutzernamen aus den Programmen. Der Compiler schreibt Pfade wie C:\Users\Name hinein,
// und das Spiel ist für alle zum Herunterladen. Die Länge bleibt gleich, sonst liefe das Programm nicht mehr.
func ohneNamen(ordner, name string) error {
	if name == "" {
		return nil
	}
	var schmal, breit strings.Builder
	for _, r := range name {
		schmal.WriteString(regexp.QuoteMeta(string(r)))
		if r < 256 {
			breit.WriteString(regexp.QuoteMeta(string(r)) + `\x00`)
		}
	}
	muster := []*regexp.Regexp{regexp.MustCompile(`(?i)[\\/]Users[\\/]+` + schmal.String() + `[\\/]`),
		regexp.MustCompile(`(?i)[\\/]\x00U\x00s\x00e\x00r\x00s\x00(?:[\\/]\x00)+` + breit.String() + `[\\/]\x00`)}
	return filepath.WalkDir(ordner, func(p string, d os.DirEntry, err error) error {
		if err != nil || d.IsDir() || !strings.EqualFold(filepath.Ext(p), ".exe") {
			return err
		}
		b, err := os.ReadFile(p)
		if err != nil {
			return err
		}
		n := 0
		for i, m := range muster {
			schritt := i + 1
			for _, t := range m.FindAllIndex(b, -1) {
				n++
				laenge := len(name)
				if i == 1 {
					laenge = len([]rune(name)) * 2
				}
				for k := t[1] - schritt - laenge; k < t[1]-schritt; k += schritt {
					b[k] = 'x'
				}
			}
		}
		if n == 0 {
			return nil
		}
		if err := os.WriteFile(p+".neu", b, 0o755); err != nil {
			return err
		}
		return os.Rename(p+".neu", p)
	})
}
