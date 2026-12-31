package spiel

import (
	"context"
	"encoding/json"
)

// NeuesPfad ist die Datei mit den Texten zu jeder Version, neueste zuerst. Zu jeder neuen Version gehört ein Eintrag.
const NeuesPfad = "Doku/neuigkeiten.json"

// LiesNeues liest die Texte zu allen Versionen und lässt unbrauchbare Einträge weg.
func LiesNeues(b []byte) ([]Neuigkeit, error) {
	var alle, gut []Neuigkeit
	if err := json.Unmarshal(b, &alle); err != nil {
		return nil, ErrKaputt
	}
	for _, n := range alle {
		if VersionOk(n.Version) && n.Titel != "" && (n.Art == "spiel" || n.Art == "launcher") {
			gut = append(gut, n)
		}
	}
	return gut, nil
}

// Neues holt die Texte zu allen Versionen vom neuesten Quellcode.
func (q *Quelle) Neues(ctx context.Context) ([]Neuigkeit, error) {
	b, err := q.einmal(ctx, q.Basis+"/raw/main/"+NeuesPfad, 0, -1, 1<<20, nil)
	if err != nil {
		return nil, err
	}
	return LiesNeues(b)
}

// Bis lässt weg, was es noch nicht gibt: Spiel und Launcher jeweils nur bis zur genannten Version.
func Bis(alle []Neuigkeit, spiel, launcher string) []Neuigkeit {
	var l []Neuigkeit
	for _, n := range alle {
		grenze := spiel
		if n.Art == "launcher" {
			grenze = launcher
		}
		if VersionOk(grenze) && !Neuer(n.Version, grenze) {
			l = append(l, n)
		}
	}
	return l
}

// Finde sucht den Text zu einer Version.
func Finde(alle []Neuigkeit, art, version string) *Neuigkeit {
	for i := range alle {
		if alle[i].Art == art && alle[i].Version == version {
			return &alle[i]
		}
	}
	return nil
}
