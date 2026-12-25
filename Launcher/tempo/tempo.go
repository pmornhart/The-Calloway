// Paket tempo misst, wie schnell geladen wird und wie lange es noch dauert. Launcher und Setup benutzen es.
package tempo

import (
	"sync"
	"time"
)

// Gemessen wird über die letzten Sekunden: So springt die Restzeit nicht und merkt trotzdem, wenn das Netz langsamer wird.
const (
	fenster = 12 * time.Second
	anlauf  = 1500 * time.Millisecond // vorher wäre jede Zahl geraten
	abstand = 200 * time.Millisecond
)

type punkt struct {
	zeit  time.Time
	bytes int64
}

// Messer merkt sich den Verlauf. Der Nullwert ist benutzbar.
type Messer struct {
	mu     sync.Mutex
	punkte []punkt
}

// Neu beginnt von vorn.
func (m *Messer) Neu() { m.mu.Lock(); m.punkte = nil; m.mu.Unlock() }

// Miss nimmt den Stand auf und liefert Bytes je Sekunde und Sekunden bis zum Ende. -1 heißt: noch unbekannt.
func (m *Messer) Miss(jetzt time.Time, fertig, gesamt int64) (rate int64, rest int) {
	m.mu.Lock()
	defer m.mu.Unlock()
	if n := len(m.punkte); n == 0 || jetzt.Sub(m.punkte[n-1].zeit) >= abstand {
		m.punkte = append(m.punkte, punkt{jetzt, fertig})
	}
	for len(m.punkte) > 2 && jetzt.Sub(m.punkte[1].zeit) >= fenster {
		m.punkte = m.punkte[1:]
	}
	a := m.punkte[0]
	d := jetzt.Sub(a.zeit)
	if d < anlauf {
		return -1, -1
	}
	rate = int64(float64(fertig-a.bytes) / d.Seconds())
	if rate <= 0 {
		return 0, -1
	}
	return rate, int((max(gesamt-fertig, 0) + rate - 1) / rate)
}
