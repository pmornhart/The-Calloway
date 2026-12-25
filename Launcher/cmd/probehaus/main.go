// Befehl probehaus spielt GitHub auf dem eigenen PC, damit sich das Setup ohne Freigabe prüfen lässt.
//
//	go run ./cmd/probehaus -ordner ../aus   dann   The-Calloway-Setup.exe --probe http://127.0.0.1:8099
package main

import (
	"flag"
	"log"
	"net/http"
	"path"
	"path/filepath"
)

func main() {
	ordner := flag.String("ordner", ".", "Ordner mit stand.json und Launcher")
	flag.Parse()
	log.Fatal(http.ListenAndServe("127.0.0.1:8099", http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		http.ServeFile(w, r, filepath.Join(*ordner, path.Base(r.URL.Path)))
	})))
}
