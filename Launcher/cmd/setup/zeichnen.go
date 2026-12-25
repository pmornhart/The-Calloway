package main

import (
	"bytes"
	_ "embed"
	"fmt"
	"image"
	"image/color"
	"image/draw"
	_ "image/jpeg"
	"math"
	"time"

	xdraw "golang.org/x/image/draw"
	"golang.org/x/image/font"
	"golang.org/x/image/font/opentype"
	"golang.org/x/image/math/fixed"
	"golang.org/x/image/vector"
)

// Entwurfsmaß des Fensters in Punkten. Bei 150 % Anzeigegröße wird alles 1,5-mal so groß gezeichnet.
const breite, hoehe = 720, 450

var (
	//go:embed held.jpg
	heldRoh []byte
	//go:embed schriften/normal.ttf
	normalRoh []byte
	//go:embed schriften/fett.ttf
	fettRoh []byte
	//go:embed schriften/zier.ttf
	zierRoh []byte

	tinte  = color.NRGBA{240, 231, 218, 255}
	leise  = color.NRGBA{201, 188, 174, 255}
	rot    = color.NRGBA{179, 32, 47, 255}
	rotAn  = color.NRGBA{203, 42, 60, 255}
	warn   = color.NRGBA{255, 179, 167, 255}
	messin = color.NRGBA{201, 162, 75, 255}

	knopfZu    = image.Rect(breite-46, 0, breite, 36)
	knopfKlein = image.Rect(breite-92, 0, breite-46, 36)
	knopfLos   = image.Rect(breite-32-190, hoehe-32-44, breite-32, hoehe-32)
)

// Maler zeichnet das ganze Fenster in ein Bild.
type Maler struct {
	k                                        float64 // Vergrößerung
	grund, bild                              *image.RGBA
	normal, klein, fett, gross, zier, zierKl font.Face
}

func neuerMaler(k float64) (*Maler, error) {
	m := &Maler{k: k}
	for _, s := range []struct {
		ziel **font.Face
		roh  []byte
		gr   float64
	}{{p(&m.normal), normalRoh, 14.5}, {p(&m.klein), normalRoh, 13}, {p(&m.fett), fettRoh, 20}, {p(&m.gross), fettRoh, 15}, {p(&m.zier), zierRoh, 50}, {p(&m.zierKl), zierRoh, 20}} {
		f, err := opentype.Parse(s.roh)
		if err != nil {
			return nil, err
		}
		g, err := opentype.NewFace(f, &opentype.FaceOptions{Size: s.gr * k, DPI: 72, Hinting: font.HintingNone})
		if err != nil {
			return nil, err
		}
		**s.ziel = g
	}
	held, _, err := image.Decode(bytes.NewReader(heldRoh))
	if err != nil {
		return nil, err
	}
	r := image.Rect(0, 0, m.p(breite), m.p(hoehe))
	m.grund, m.bild = image.NewRGBA(r), image.NewRGBA(r)
	b := held.Bounds()
	// Ausschnitt in voller Höhe: Gesicht links, Hafen rechts mit Platz für den Schriftzug
	links := b.Dx() / 10
	aus := image.Rect(links, 0, links+b.Dy()*breite/hoehe, b.Dy()).Intersect(b)
	xdraw.CatmullRom.Scale(m.grund, r, held, aus, draw.Src, nil)
	for y := range r.Dy() { // nach unten ins Dunkle, oben rechts etwas ruhiger
		v := float64(y) / float64(r.Dy())
		for x := range r.Dx() {
			u := float64(x) / float64(r.Dx())
			d := 0.96 * glatt((v-0.42)/0.30)
			d = max(d, 0.45*glatt((u-0.45)/0.35), 0.5*glatt((0.12-v)/0.12))
			i := m.grund.PixOffset(x, y)
			for c, z := range [3]float64{14, 11, 13} {
				m.grund.Pix[i+c] = uint8(float64(m.grund.Pix[i+c])*(1-d) + z*d)
			}
		}
	}
	m.text(m.grund, m.zierKl, breite-32, 92, "The", messin, 1)
	m.text(m.grund, m.zier, breite-32, 138, "Calloway", tinte, 1)
	m.kasten(m.grund, breite-32-232, 154, 232, 1, 0, messin)
	return m, nil
}

func p(f *font.Face) **font.Face { return &f }
func glatt(x float64) float64    { x = min(max(x, 0), 1); return x * x * (3 - 2*x) }
func (m *Maler) p(x float64) int { return int(math.Round(x * m.k)) }

// text schreibt eine Zeile. seite 0: x ist links, 1: x ist rechts, 0.5: Mitte.
func (m *Maler) text(z draw.Image, f font.Face, x, y float64, s string, c color.Color, seite float64) {
	d := font.Drawer{Dst: z, Src: image.NewUniform(c), Face: f}
	w := float64(d.MeasureString(s)) / 64
	d.Dot = fixed.Point26_6{X: fixed.Int26_6((x*m.k - w*seite) * 64), Y: fixed.Int26_6(y * m.k * 64)}
	d.DrawString(s)
}

func (m *Maler) kasten(z draw.Image, x, y, b, h, r float64, c color.Color) {
	if b <= 0 {
		return
	}
	x, y, b, h, r = x*m.k, y*m.k, b*m.k, h*m.k, min(r, b/2, h/2)*m.k
	g := z.Bounds()
	v := vector.NewRasterizer(g.Dx(), g.Dy())
	P := func(f func(float32, float32), a, b float64) { f(float32(a), float32(b)) }
	Q := func(a, b, c, d float64) { v.QuadTo(float32(a), float32(b), float32(c), float32(d)) }
	P(v.MoveTo, x+r, y)
	P(v.LineTo, x+b-r, y)
	Q(x+b, y, x+b, y+r)
	P(v.LineTo, x+b, y+h-r)
	Q(x+b, y+h, x+b-r, y+h)
	P(v.LineTo, x+r, y+h)
	Q(x, y+h, x, y+h-r)
	P(v.LineTo, x, y+r)
	Q(x, y, x+r, y)
	v.ClosePath()
	v.Draw(z, g, image.NewUniform(c), image.Point{})
}

func (m *Maler) linie(z draw.Image, x1, y1, x2, y2, dick float64, c color.Color) {
	dx, dy := x2-x1, y2-y1
	l := math.Hypot(dx, dy)
	nx, ny := -dy/l*dick/2, dx/l*dick/2
	v := vector.NewRasterizer(z.Bounds().Dx(), z.Bounds().Dy())
	for i, e := range [][2]float64{{x1 + nx, y1 + ny}, {x2 + nx, y2 + ny}, {x2 - nx, y2 - ny}, {x1 - nx, y1 - ny}} {
		if i == 0 {
			v.MoveTo(float32(e[0]*m.k), float32(e[1]*m.k))
		} else {
			v.LineTo(float32(e[0]*m.k), float32(e[1]*m.k))
		}
	}
	v.ClosePath()
	v.Draw(z, z.Bounds(), image.NewUniform(c), image.Point{})
}

// Male zeichnet den Stand. maus ist die Mausstelle im Entwurfsmaß. Das Ergebnis gilt bis zum nächsten Aufruf.
func (m *Maler) Male(a Anzeige, maus image.Point, jetzt time.Time) *image.RGBA {
	b := m.bild
	copy(b.Pix, m.grund.Pix)

	if maus.In(knopfZu) {
		m.kasten(b, float64(knopfZu.Min.X), 0, 46, 36, 0, rot)
	}
	if maus.In(knopfKlein) {
		m.kasten(b, float64(knopfKlein.Min.X), 0, 46, 36, 0, color.NRGBA{240, 231, 218, 40})
	}
	zx, zy := float64(breite-23), 18.0
	m.linie(b, zx-5, zy-5, zx+5, zy+5, 1.5, tinte)
	m.linie(b, zx-5, zy+5, zx+5, zy-5, 1.5, tinte)
	m.linie(b, zx-46-6, zy, zx-46+6, zy, 1.5, tinte)

	const l, r, y = 32.0, breite - 32.0, 328.0
	if a.Schritt == 0 {
		m.text(b, m.fett, l, y, a.Titel, warn, 0)
		m.text(b, m.normal, l, y+26, a.Text, leise, 0)
		if a.Knopf != "" {
			c := rot
			if maus.In(knopfLos) {
				c = rotAn
			}
			k := knopfLos
			m.kasten(b, float64(k.Min.X), float64(k.Min.Y), float64(k.Dx()), float64(k.Dy()), 3, c)
			m.text(b, m.gross, float64(k.Min.X+k.Max.X)/2, float64(k.Min.Y)+28, a.Knopf, color.White, 0.5)
		}
		return b
	}
	m.text(b, m.klein, r, y, fmt.Sprintf("Schritt %d von 3", a.Schritt), leise, 1)
	m.text(b, m.fett, l, y, a.Titel, tinte, 0)
	m.kasten(b, l, y+16, r-l, 8, 4, color.NRGBA{240, 231, 218, 48})
	if a.Gesamt > 0 {
		m.kasten(b, l, y+16, (r-l)*float64(min(max(a.Fertig, 0), a.Gesamt))/float64(a.Gesamt), 8, 4, rotAn)
		m.text(b, m.gross, l, y+50, fmt.Sprintf("%d %%", a.prozent()), tinte, 0)
		m.text(b, m.normal, r, y+50, menge(a.Fertig)+" von "+menge(a.Gesamt), leise, 1)
		if a.Rate >= 0 {
			m.text(b, m.normal, l, y+72, komma(float64(a.Rate)/(1<<20), 1)+" MB/s", leise, 0)
		}
		m.text(b, m.normal, r, y+72, rest(a.Rest), leise, 1)
	} else {
		w := (r - l) * 0.3
		t := 0.5 - 0.5*math.Cos(float64(jetzt.UnixMilli()%3200)/3200*2*math.Pi)
		m.kasten(b, l+(r-l-w)*t, y+16, w, 8, 4, rotAn)
		m.text(b, m.normal, l, y+50, a.Text, leise, 0)
	}
	fuss := "Danach lädt der Launcher das Spiel."
	if a.Version != "" {
		fuss = "Launcher " + a.Version + " · " + fuss
	}
	m.text(b, m.klein, l, hoehe-20, fuss, color.NRGBA{201, 188, 174, 170}, 0)
	return b
}
