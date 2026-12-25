package main

import (
	"image"
	"os"
	"runtime"
	"strconv"
	"strings"
	"time"
	"unsafe"

	"golang.org/x/sys/windows"

	"calloway-launcher/spiel"
)

// Das Fenster kommt ohne Rahmenwerk aus: Windows liefert nur die Fläche und die Maus, gezeichnet wird in zeichnen.go.

var (
	user32   = windows.NewLazySystemDLL("user32.dll")
	gdi32    = windows.NewLazySystemDLL("gdi32.dll")
	kernel32 = windows.NewLazySystemDLL("kernel32.dll")

	registerClassEx  = user32.NewProc("RegisterClassExW")
	createWindowEx   = user32.NewProc("CreateWindowExW")
	defWindowProc    = user32.NewProc("DefWindowProcW")
	getMessage       = user32.NewProc("GetMessageW")
	translateMessage = user32.NewProc("TranslateMessage")
	dispatchMessage  = user32.NewProc("DispatchMessageW")
	postQuitMessage  = user32.NewProc("PostQuitMessage")
	destroyWindow    = user32.NewProc("DestroyWindow")
	setTimer         = user32.NewProc("SetTimer")
	beginPaint       = user32.NewProc("BeginPaint")
	endPaint         = user32.NewProc("EndPaint")
	invalidateRect   = user32.NewProc("InvalidateRect")
	showWindow       = user32.NewProc("ShowWindow")
	setForeground    = user32.NewProc("SetForegroundWindow")
	setWindowText    = user32.NewProc("SetWindowTextW")
	getDpiForSystem  = user32.NewProc("GetDpiForSystem")
	getSystemMetrics = user32.NewProc("GetSystemMetrics")
	loadCursor       = user32.NewProc("LoadCursorW")
	loadIcon         = user32.NewProc("LoadIconW")
	screenToClient   = user32.NewProc("ScreenToClient")
	getCursorPos     = user32.NewProc("GetCursorPos")
	setDIBits        = gdi32.NewProc("SetDIBitsToDevice")
	getModuleHandle  = kernel32.NewProc("GetModuleHandleW")
)

type wndClassEx struct {
	groesse, stil                            uint32
	proc                                     uintptr
	klasseExtra, fensterExtra                int32
	instanz, icon, zeiger, grund, menue, nam uintptr
	kleinIcon                                uintptr
}
type stelle struct{ x, y int32 }
type nachricht struct {
	fenster uintptr
	art     uint32
	w, l    uintptr
	zeit    uint32
	ort     stelle
	_       uint32
}
type malen struct {
	hdc            uintptr
	loeschen       int32
	l, o, r, u     int32
	wieder, update int32
	_              [32]byte
}
type bitmapKopf struct {
	groesse          uint32
	breite, hoehe    int32
	ebenen, bits     uint16
	packung, bild    uint32
	ppmX, ppmY       int32
	benutzt, wichtig uint32
}

type fenster struct {
	s      *setup
	m      *Maler
	h      uintptr
	punkte []byte
	titel  string
}

var f fenster // die Fensterprozedur von Windows kennt keinen Empfänger

func main() {
	runtime.LockOSThread()
	q, err := spiel.NeueQuelle(quelle)
	if err != nil {
		os.Exit(1)
	}
	// Zum Prüfen: --probe http://127.0.0.1:8099 nimmt statt GitHub einen Server auf demselben PC und lädt langsam.
	if len(os.Args) == 3 && os.Args[1] == "--probe" && strings.HasPrefix(os.Args[2], "http://127.0.0.1:") {
		if q, err = spiel.NeueQuelle(os.Args[2]); err != nil {
			os.Exit(1)
		}
		q.Tempo(1 << 20)
	}
	k := 1.0
	if getDpiForSystem.Find() == nil {
		if d, _, _ := getDpiForSystem.Call(); d > 0 {
			k = float64(d) / 96
		}
	}
	bs, _, _ := getSystemMetrics.Call(0)
	hs, _, _ := getSystemMetrics.Call(1)
	if int(bs) > 0 && int(hs) > 0 { // auf sehr kleinen Bildschirmen kleiner zeichnen, statt über den Rand zu ragen
		k = min(k, float64(bs)/breite, float64(hs)/hoehe)
	}
	m, err := neuerMaler(k)
	if err != nil {
		os.Exit(1)
	}
	f = fenster{s: &setup{q: q, starte: starteLauncher}, m: m}
	w, h := m.bild.Rect.Dx(), m.bild.Rect.Dy()
	f.punkte = make([]byte, w*h*4)

	name := windows.StringToUTF16Ptr("CallowaySetup")
	inst, _, _ := getModuleHandle.Call(0)
	icon, _, _ := loadIcon.Call(inst, 3) // Nummer aus winres.json
	zeiger, _, _ := loadCursor.Call(0, 32512)
	kl := wndClassEx{stil: 0x20000 /* Schatten */, proc: windows.NewCallback(prozedur), instanz: inst, icon: icon, kleinIcon: icon, zeiger: zeiger, nam: uintptr(unsafe.Pointer(name))}
	kl.groesse = uint32(unsafe.Sizeof(kl))
	if r, _, _ := registerClassEx.Call(uintptr(unsafe.Pointer(&kl))); r == 0 {
		os.Exit(1)
	}
	const popup, systemmenue, verkleinern, inTaskleiste = 0x80000000, 0x80000, 0x20000, 0x40000
	f.titel = "The Calloway Setup"
	f.h, _, _ = createWindowEx.Call(inTaskleiste, uintptr(unsafe.Pointer(name)), uintptr(unsafe.Pointer(windows.StringToUTF16Ptr(f.titel))),
		popup|systemmenue|verkleinern, uintptr((int(bs)-w)/2), uintptr((int(hs)-h)/2), uintptr(w), uintptr(h), 0, 0, inst, 0)
	if f.h == 0 {
		os.Exit(1)
	}
	f.s.los()
	setTimer.Call(f.h, 1, 60, 0)
	showWindow.Call(f.h, 5)
	setForeground.Call(f.h)
	var n nachricht
	for {
		r, _, _ := getMessage.Call(uintptr(unsafe.Pointer(&n)), 0, 0, 0)
		if int32(r) <= 0 {
			return
		}
		translateMessage.Call(uintptr(unsafe.Pointer(&n)))
		dispatchMessage.Call(uintptr(unsafe.Pointer(&n)))
	}
}

// punkt rechnet eine Mausstelle ins Entwurfsmaß um.
func punkt(x, y int32) image.Point {
	return image.Pt(int(float64(x)/f.m.k), int(float64(y)/f.m.k))
}
func ausL(l uintptr) (x, y int32) { return int32(int16(l)), int32(int16(l >> 16)) }

func aufKnopf(o image.Point) bool {
	return o.In(knopfZu) || o.In(knopfKlein) || f.s.stand().Knopf != "" && o.In(knopfLos)
}

func prozedur(h, art, w, l uintptr) uintptr {
	switch uint32(art) {
	case 0x0002: // WM_DESTROY
		postQuitMessage.Call(0)
		return 0
	case 0x0010: // WM_CLOSE
		f.s.brichAb() // der Zeitgeber schließt, sobald alles aufgeräumt ist
		return 0
	case 0x0014: // WM_ERASEBKGND
		return 1
	case 0x0113: // WM_TIMER
		a := f.s.stand()
		if a.Ende {
			destroyWindow.Call(h)
			return 0
		}
		t := "The Calloway Setup"
		if a.Gesamt > 0 { // so steht der Fortschritt auch in der Taskleiste
			t = strconv.Itoa(a.prozent()) + " % – " + t
		} else if a.Schritt == 0 {
			t = a.Titel
		}
		if t != f.titel {
			f.titel = t
			setWindowText.Call(h, uintptr(unsafe.Pointer(windows.StringToUTF16Ptr(t))))
		}
		invalidateRect.Call(h, 0, 0)
		return 0
	case 0x000F: // WM_PAINT
		var p malen
		hdc, _, _ := beginPaint.Call(h, uintptr(unsafe.Pointer(&p)))
		maleFenster(h, hdc)
		endPaint.Call(h, uintptr(unsafe.Pointer(&p)))
		return 0
	case 0x0084: // WM_NCHITTEST: alles außer den Knöpfen ist Griff zum Verschieben
		x, y := ausL(l)
		o := stelle{x, y}
		screenToClient.Call(h, uintptr(unsafe.Pointer(&o)))
		if aufKnopf(punkt(o.x, o.y)) {
			return 1
		}
		return 2
	case 0x0202: // WM_LBUTTONUP
		switch o := punkt(ausL(l)); {
		case o.In(knopfZu):
			f.s.brichAb()
		case o.In(knopfKlein):
			showWindow.Call(h, 6)
		case f.s.stand().Knopf != "" && o.In(knopfLos):
			f.s.los()
		}
		return 0
	case 0x00A3: // Doppelklick auf den Griff soll nicht vergrößern
		return 0
	case 0x0100: // WM_KEYDOWN
		switch w {
		case 0x1B:
			f.s.brichAb()
		case 0x0D, 0x20:
			if f.s.stand().Knopf != "" {
				f.s.los()
			}
		}
		return 0
	}
	r, _, _ := defWindowProc.Call(h, art, w, l)
	return r
}

func maleFenster(h, hdc uintptr) {
	var o stelle
	getCursorPos.Call(uintptr(unsafe.Pointer(&o)))
	screenToClient.Call(h, uintptr(unsafe.Pointer(&o)))
	b := f.m.Male(f.s.stand(), punkt(o.x, o.y), time.Now())
	for i := 0; i < len(b.Pix); i += 4 { // Windows will Blau zuerst
		f.punkte[i], f.punkte[i+1], f.punkte[i+2] = b.Pix[i+2], b.Pix[i+1], b.Pix[i]
	}
	w, ho := b.Rect.Dx(), b.Rect.Dy()
	k := bitmapKopf{breite: int32(w), hoehe: int32(-ho), ebenen: 1, bits: 32}
	k.groesse = uint32(unsafe.Sizeof(k))
	setDIBits.Call(hdc, 0, 0, uintptr(w), uintptr(ho), 0, 0, 0, uintptr(ho), uintptr(unsafe.Pointer(&f.punkte[0])), uintptr(unsafe.Pointer(&k)), 0)
}
