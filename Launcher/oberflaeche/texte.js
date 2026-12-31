/* The Calloway Launcher - alle Texte an einer Stelle.
   Platzhalter in geschweiften Klammern werden beim Anzeigen ersetzt.
   Regeln: Du-Form, kurze Sätze, keine Technikwörter, kein Englisch. */
(function (welt) {
  'use strict';

  const TEXTE = {
    kopf: {
      marke: 'The Calloway',
      zusatz: 'Launcher',
      reiterSpielen: 'Spielen',
      reiterWerkstatt: 'Werkstatt',
      einstellungen: 'Einstellungen',
      verkleinern: 'Verkleinern',
      schliessen: 'Schließen'
    },

    plakat: {
      artikel: 'The',
      name: 'Calloway',
      spruch1: 'Zwölf Jahre warst du tot.',
      spruch2: 'Jetzt holst du dir Port Halden zurück.',
      fuss: 'Spiel {spiel} · Launcher {launcher}',
      fussOhneSpiel: 'Launcher {launcher}'
    },

    /* Der große Knopf: Beschriftung, Überschrift und Erklärung je Zustand */
    zustand: {
      suchen:           { knopf: 'Sucht …',            titel: 'Sucht nach Updates',                       text: 'Einen Moment.' },
      willkommen:       { knopf: 'Installieren',       titel: 'Willkommen in Port Halden.',               text: 'Ein Klick, dann kommt das Spiel auf deinen PC. Es braucht {groesse}.' },
      nicht_installiert:{ knopf: 'Installieren',       titel: 'The Calloway ist noch nicht auf diesem PC.', text: 'Es braucht {groesse}. Auf {laufwerk} sind {frei} frei.' },
      laden_neu:        { knopf: 'Lädt …',             titel: 'Das Spiel wird geladen' },
      laden_update:     { knopf: 'Lädt …',             titel: 'Version {neueste} wird geladen' },
      laden_reparatur:  { knopf: 'Lädt …',             titel: '{anzahl} Dateien werden neu geladen' },
      pausiert:         { knopf: 'Weiter laden',       titel: 'Pausiert bei {prozent}',                   text: 'Was schon da ist, bleibt. Du kannst jederzeit weitermachen.' },
      pruefen:          { knopf: 'Prüft …',            titel: 'Die Dateien werden geprüft' },
      einrichten:       { knopf: 'Richtet ein …',      titel: 'Gleich fertig',                            text: 'Das Spiel wird eingerichtet. Dein Spielstand ist gesichert.' },
      bereit:           { knopf: 'Spielen',            titel: 'Alles aktuell.',                           text: 'Version {installiert}' },
      update_da:        { knopf: 'Aktualisieren',      titel: 'Version {neueste} ist da.',                text: 'Nur {updategroesse}. Dein Spielstand bleibt erhalten.' },
      startet:          { knopf: 'Startet …',          titel: 'Das Spiel startet',                        text: 'Das kann ein paar Sekunden dauern.' },
      laeuft:           { knopf: 'Spiel läuft',        titel: 'Viel Spaß in Port Halden.',                text: 'Der Launcher wartet hier, bis du fertig bist.' },
      kein_netz_spiel:  { knopf: 'Spielen',            titel: 'Kein Internet. Spielen geht trotzdem.',    text: 'Version {installiert}. Nach Updates wird gesucht, sobald du wieder verbunden bist.' },
      kein_netz:        { knopf: 'Nochmal versuchen',  titel: 'Kein Internet.',                           text: 'Es geht von selbst weiter, sobald die Verbindung wieder da ist. Nächster Versuch in {sekunden} Sekunden.' },
      nichts_da:        { knopf: 'Noch nicht da',      titel: 'Das Spiel ist noch nicht hochgeladen.',    text: 'Sobald es da ist, lädst du es hier fertig herunter. Unreal Engine brauchst du nicht.' },
      nichts_da_werkstatt: { text: 'Hochladen kannst du es in der Werkstatt.' },
      bauen:            { knopf: 'Spiel bauen',        titel: 'Ein Klick, dann baut dein PC das Spiel.',  text: 'Der Launcher holt alles selbst. Beim ersten Mal dauert das eine Weile, danach geht es viel schneller.' },
      neu_bauen:        { knopf: 'Update bauen',       titel: 'Version {neueste} ist da.',                text: 'Der PC holt sie und baut sie. Dein Spielstand bleibt erhalten.' },
      baut:             { knopf: 'Baut …',             titel: 'Dein PC baut das Spiel', titelLaden: 'Spiel wird heruntergeladen · Schritt {nr} von {von}', titelSchritt: 'Dein PC baut das Spiel · Schritt {nr} von {von}', titelUpdate: 'Update wird gebaut · Schritt {nr} von {von}' },
      neu_von_selbst:   { knopf: 'Spielen',            titel: 'Version {neueste} ist da.',                text: 'Dein PC baut sie gleich im Hintergrund.' },
      entfernen:        { knopf: 'Entfernt …',         titel: 'Das Spiel wird entfernt',                  text: 'Deine Spielstände bleiben.' },
      fehler:           { knopf: 'Nochmal versuchen' }
    },

    neben: {
      mehr: 'Mehr',
      pause: 'Pause',
      abbrechen: 'Abbrechen'
    },

    updateKnopf: { knopf: 'Update', aktuell: 'Nach Updates suchen', launcher: 'Launcher {version} ist da', spiel: 'Version {version} ist da' },

    verweis: {
      ohneUpdate: 'Ohne Update spielen',
      wasIstNeu: 'Was ist neu?',
      hilfe: 'Was kann ich tun?',
      nochmalSuchen: 'Nochmal suchen',
      selbstBauen: 'Selbst bauen (braucht Unreal Engine)',
      trotzdemSpielen: 'Mit der alten Version spielen',
      jetztBauen: 'Jetzt bauen',
      zurWerkstatt: 'Zur Werkstatt',
      protokoll: 'Protokoll ansehen'
    },

    mehr: {
      reparieren: 'Dateien reparieren',
      neuBauen: 'Neu bauen',
      freunde: 'Für alle hochladen …',
      spielordner: 'Spielordner öffnen',
      spielstaende: 'Spielstände öffnen',
      entfernen: 'Spiel entfernen …',
      verwerfen: 'Download verwerfen …'
    },

    fortschritt: {
      prozent: '{zahl} %',
      insgesamt: 'Bis zum Spielen',
      insgesamtUpdate: 'Bis es fertig ist',
      bis: '{dauer} · {uhrzeit} Uhr',
      bisGrob: 'grob {dauer} · {uhrzeit} Uhr',
      vonGesamt: '{geladen} von {gesamt}',
      dateien: 'Datei {nr} von {gesamt}',
      restBerechnen: 'Restzeit wird berechnet …',
      restSekunden: 'noch etwa {zahl} Sekunden',
      gleich: 'gleich fertig',
      fertigUm: 'fertig gegen {uhrzeit} Uhr',
      tempo: '{zahl} MB/s',
      restMinute: 'noch etwa 1 Minute',
      restMinuten: 'noch etwa {zahl} Minuten',
      restStunde: 'noch etwa 1 Stunde',
      restStundeMinuten: 'noch etwa 1 Stunde {zahl} Minuten',
      restStunden: 'noch etwa {zahl} Stunden',
      ansage: '{prozent} Prozent, {rest}'
    },

    neuigkeiten: {
      titel: 'Neuigkeiten',
      alle: 'Alle anzeigen',
      neu: 'Neu',
      leer: 'Noch keine Neuigkeiten.',
      alt: 'Stand vom {datum}. Neues kommt, sobald du wieder Internet hast.',
      schliessen: 'Schließen',
      alleTitel: 'Alle Neuigkeiten',
      art: { alle: 'Alles', spiel: 'Spiel', launcher: 'Launcher' },
      marke: { spiel: 'Spiel {version}', launcher: 'Launcher {version}' }
    },

    installieren: {
      titel: 'Wohin mit dem Spiel?',
      text: 'Das Spiel kommt in diesen Ordner:',
      aendern: 'Ändern …',
      platz: 'Es braucht {groesse}. Hier sind {frei} frei.',
      zuWenig: 'Hier ist zu wenig Platz. Es fehlen {fehlt}. Wähle einen anderen Ordner oder räum etwas auf.',
      verknuepfung: 'Verknüpfung auf dem Desktop anlegen',
      hinweis: 'Deine Spielstände liegen getrennt vom Spiel. Sie bleiben bei jedem Update erhalten.',
      los: 'Installieren',
      abbrechen: 'Abbrechen'
    },

    einstellungen: {
      titel: 'Einstellungen',
      schliessen: 'Schließen',
      reiter: { allgemein: 'Allgemein', spiel: 'Spiel', spielstaende: 'Spielstände', ueber: 'Über' },

      autoUpdate: 'Updates von selbst holen',
      autoUpdateText: 'Neue Versionen lädt oder baut dein PC im Hintergrund, solange der Launcher offen ist. Beim Spielen macht er Pause.',
      hochladen: 'Neue Versionen für alle hochladen',
      hochladenText: 'Ist eine Version fertig, packt dein PC sie und lädt sie hoch. So brauchen andere kein Unreal.',
      tempo: 'Tempo beim Laden',
      tempoText: 'Begrenze das Tempo, wenn nebenbei jemand streamt oder telefoniert.',
      tempoWahl: { 0: 'Volles Tempo', 10: 'Höchstens 10 MB/s', 5: 'Höchstens 5 MB/s', 2: 'Höchstens 2 MB/s', 1: 'Höchstens 1 MB/s' },
      beimStart: 'Wenn das Spiel startet',
      beimStartText: 'Was soll der Launcher dann tun?',
      beimStartWahl: { verkleinern: 'Launcher verkleinern', offen: 'Launcher offen lassen', schliessen: 'Launcher schließen' },
      bewegung: 'Bewegung im Hintergrund',
      bewegungText: 'Das Bild bewegt sich ganz leicht. Schalt es aus, wenn es dich stört.',
      an: 'An',
      aus: 'Aus',

      speicherort: 'Speicherort',
      ordnerOeffnen: 'Ordner öffnen',
      ordnerAendern: 'Ändern …',
      umzug: 'Zum Umziehen: Spiel entfernen, hier einen neuen Ordner wählen, neu installieren. Die Spielstände bleiben.',
      belegt: 'Version {version} · belegt {groesse}',
      nichtInstalliert: 'Das Spiel ist noch nicht installiert.',
      reparieren: 'Dateien reparieren',
      reparierenText: 'Prüft alle Dateien und lädt nur neu, was kaputt ist.',
      reparierenKnopf: 'Reparieren',
      entfernen: 'Spiel entfernen',
      entfernenText: 'Löscht das Spiel von diesem PC. Die Spielstände bleiben.',
      entfernenKnopf: 'Entfernen …',

      staende: 'Deine Spielstände',
      staendeText: 'Sie liegen getrennt vom Spiel. Updates und Reparieren fassen sie nicht an.',
      sicherungen: 'Sicherungen',
      sicherungenText: 'Vor jedem Update wird dein Spielstand gesichert. Die letzten 10 Sicherungen bleiben.',
      sicherungZeile: '{datum} · vor Version {version}',
      zurueckholen: 'Zurückholen',
      keineSicherung: 'Noch keine Sicherung. Die erste entsteht beim nächsten Update.',

      ueberLauncher: 'The Calloway Launcher {version}',
      ueberSpiel: 'Spiel: Version {version}',
      ueberKeinSpiel: 'Spiel: noch nicht installiert',
      suchen: 'Nach Updates suchen',
      daten: 'Der Launcher holt neue Versionen von GitHub und schickt nichts über dich oder dein Spielen mit. Kein Konto, keine Anmeldung.',
      bilder: 'Die Bilder im Launcher sind Konzeptbilder, keine Aufnahmen aus dem Spiel.',
      schriften: 'Schriften: Limelight (Sorkin Type Co) und Libre Franklin (The Libre Franklin Project Authors), beide unter der SIL Open Font License 1.1.',
      protokolle: 'Protokoll-Ordner öffnen',
      werkstatt: 'Quellcode-Ordner wählen …',
      verfasst: 'Verfasst mit Claude 🤖'
    },

    frage: {
      entfernenTitel: 'Spiel wirklich entfernen?',
      entfernenText: 'Das Spiel wird von diesem PC gelöscht. {groesse} werden frei. Deine Spielstände bleiben.',
      entfernenAuchStaende: 'Auch die Spielstände löschen',
      entfernenWarnung: 'Gelöschte Spielstände lassen sich nicht zurückholen.',
      entfernenJa: 'Entfernen',
      entfernenNein: 'Abbrechen',

      verwerfenTitel: 'Download verwerfen?',
      verwerfenText: 'Was schon geladen ist, wird gelöscht ({groesse}).',
      verwerfenJa: 'Verwerfen',
      verwerfenNein: 'Behalten',

      zurueckTitel: 'Spielstand vom {datum} zurückholen?',
      zurueckText: 'Dein jetziger Spielstand wird vorher selbst gesichert. Es geht also nichts verloren.',
      zurueckJa: 'Zurückholen',
      zurueckNein: 'Abbrechen',

      launcherTitel: 'Launcher {version} ist da',
      launcherText: 'Der Launcher startet kurz neu. Der Bau macht so lange Pause und geht danach von selbst weiter.',
      launcherJa: 'Jetzt aktualisieren',
      launcherNein: 'Später',

      freundeTitel: 'Spiel für alle hochladen?',
      freundeText: 'Dein PC holt die neueste Version, packt sie und lädt sie hoch. Danach kann sie jeder über den Launcher laden, ganz ohne Unreal Engine. Lass den Launcher so lange offen.',
      freundeJa: 'Hochladen',
      freundeNein: 'Abbrechen',

      schrittTitel: 'Schritt beenden?',
      schrittText: '„{name}“ wird abgebrochen. Du kannst den Schritt später neu starten.',
      schrittJa: 'Schritt beenden',
      schrittNein: 'Weiterlaufen lassen'
    },

    hinweis: {
      gesichert: 'Spielstand gesichert.',
      installiert: 'Version {version} ist installiert. Viel Spaß.',
      aktuell: 'Du bist auf dem neuesten Stand.',
      aktuellBaut: 'Kein neueres Update. Dein PC baut gerade weiter.',
      updateDa: 'Version {version} ist da.',
      heil: 'Alles in Ordnung. Keine Datei musste ersetzt werden.',
      repariert: '{anzahl} Dateien wurden ersetzt. Jetzt ist alles wieder in Ordnung.',
      kopiert: 'In die Zwischenablage kopiert.',
      launcherNeu: 'Der Launcher ist jetzt auf Version {version}.',
      launcherAlt: 'Der Launcher konnte sich nicht aktualisieren. Klick auf „Update“, dann versucht er es noch einmal.',
      entfernt: 'Spiel entfernt. Deine Spielstände sind noch da.',
      zurueck: 'Spielstand vom {datum} ist zurück.',
      verknuepfung: 'Verknüpfung auf dem Desktop angelegt.',
      wiederNetz: 'Wieder verbunden.',
      veroeffentlicht: 'Version {version} ist hochgeladen. Jetzt kann sie jeder laden.',
      hochladenFehler: 'Das Hochladen hat nicht geklappt. Der Grund steht in der Werkstatt.',
      schrittLaeuft: 'Es läuft schon ein Schritt. Warte, bis er fertig ist.'
    },

    /* Fehler: Überschrift, ein Satz Erklärung mit dem nächsten Schritt, Nummer für Rückfragen */
    fehler: {
      server:    { code: 'C-101', titel: 'Der Download-Server antwortet nicht.',       text: 'Das liegt nicht an dir. Versuch es in ein paar Minuten nochmal.' },
      andrang:   { code: 'C-102', titel: 'Gerade ist zu viel los.',                    text: 'GitHub lässt im Moment keine weiteren Anfragen zu. Um {uhrzeit} Uhr geht es von selbst weiter.' },
      abbruch:   { code: 'C-103', titel: 'Die Verbindung ist abgebrochen.',            text: 'Was schon geladen ist, bleibt. Es geht an derselben Stelle weiter.', knopf: 'Weiter laden' },
      platz:     { code: 'C-104', titel: 'Zu wenig Platz auf {laufwerk}',              text: 'Es fehlen {fehlt}. Räum etwas auf und versuch es nochmal.' },
      gesperrt:  { code: 'C-105', titel: 'Eine Datei lässt sich nicht ändern.',        text: 'Läuft das Spiel noch? Schließ es und versuch es nochmal. Hilft das nicht, starte den PC neu.' },
      kaputt:    { code: 'C-106', titel: 'Eine Datei kam beschädigt an.',              text: 'Sie wurde verworfen. Dein Spiel ist unverändert. Versuch es einfach nochmal.' },
      unecht:    { code: 'C-107', titel: 'Das Update wurde abgelehnt.',                text: 'Es ließ sich nicht sicher als echt erkennen. Dein Spiel ist unverändert. Versuch es später nochmal.' },
      zurueck:   { code: 'C-108', titel: 'Das Update hat nicht geklappt.',             text: 'Alles wurde zurückgesetzt. Du kannst mit der alten Version weiterspielen.' },
      start:     { code: 'C-201', titel: 'Das Spiel startet nicht.',                   text: 'Vielleicht fehlt eine Datei. Lass die Dateien reparieren, das dauert ein paar Minuten.', knopf: 'Reparieren' },
      absturz:   { code: 'C-202', titel: 'Das Spiel hat sich gleich wieder beendet.',  text: 'Starte es nochmal. Passiert es wieder, lass die Dateien reparieren.', knopf: 'Nochmal starten' },
      absturz_eigen: { code: 'C-203', titel: 'Das Spiel hat sich gleich wieder beendet.', text: 'Starte es nochmal. Passiert es wieder, kopier unter „Was kann ich tun?“ den Bericht und schick ihn an Claude.', knopf: 'Nochmal starten' },
      bau:       { code: 'C-204', titel: 'Das Bauen hat nicht geklappt.',              text: 'Sieh ins Protokoll, dort steht der Grund. Kommst du nicht weiter, kopier es und schick es an Claude.', knopf: 'Neu bauen' },
      uhr:       { code: 'C-301', titel: 'Die Uhr deines PCs geht falsch.',            text: 'Stell Datum und Uhrzeit in Windows richtig. Dann klappt die Verbindung wieder.' },
      ordner:    { code: 'C-302', titel: 'In diesen Ordner darf der Launcher nicht schreiben.', text: 'Wähle einen anderen Ordner, zum Beispiel C:\\Spiele\\The Calloway.' },
      unbekannt: { code: 'C-999', titel: 'Etwas ist schiefgegangen.',                  text: 'Versuch es nochmal. Passiert es wieder, kopier den Bericht und schick ihn an Claude.' },
      nummer: 'Fehler {code}'
    },

    hilfe: {
      titel: 'Was kann ich tun?',
      einleitung: 'Probier es der Reihe nach:',
      schritte: [
        'Klick auf „Nochmal versuchen“. Oft reicht das schon.',
        'Schließ das Spiel, falls es noch läuft, und starte den Launcher neu.',
        'Lass über „Mehr“ die Dateien reparieren.',
        'Hilft alles nicht: Kopier den Bericht und schick ihn an Claude.'
      ],
      bericht: 'Bericht kopieren',
      berichtText: 'Im Bericht stehen nur die Fehler-Nummer, die Versionen und die letzten Zeilen des Protokolls. Keine Namen, keine Passwörter.',
      schliessen: 'Schließen'
    },

    selbstupdate: {
      titel: 'Der Launcher aktualisiert sich',
      text: 'Das dauert nur einen Moment. Danach startet er von selbst neu.'
    },

    werkstatt: {
      titel: 'Werkstatt',
      text: 'Hier baust du das Spiel aus dem Quellcode. Ein Knopf, ein Schritt.',
      bereit: { unreal: 'Unreal Engine {version}', unrealFehlt: 'Unreal Engine fehlt', vs: 'Visual Studio', git: 'Git', python: 'Python', paket: 'Paket', paketFehlt: 'Noch kein Paket' },
      starten: 'Starten',
      laeuft: 'Läuft …',
      beginnt: 'Es geht los',
      schritt: {
        bauen:           { name: 'Alles bauen',     text: 'Holt, was sich geändert hat, und macht das Spiel spielbar. Danach spielst du auf der ersten Seite.', dauer: 'danach wenige Minuten' },
        einrichten:      { name: 'Einrichten',      text: 'Sucht Unreal, baut das Spiel und legt Materialien und Sounds an.', dauer: '5 bis 15 Minuten' },
        update:          { name: 'Update',          text: 'Holt den neuesten Stand von GitHub und baut neu. Spielstände bleiben.', dauer: '5 bis 15 Minuten' },
        starten:         { name: 'Starten',         text: 'Startet das Spiel direkt aus dem Quellcode.', dauer: 'sofort' },
        paket:           { name: 'Paket',           text: 'Baut das fertige Spiel zum Weitergeben in den Ordner Paket.', dauer: '30 Minuten oder länger' },
        freunde:         { name: 'Für alle hochladen', text: 'Packt die neueste Version und lädt sie hoch. Danach lädt sie jeder ohne Unreal.', dauer: 'gut 30 Minuten' }
      },
      protokoll: 'Protokoll',
      protokollVon: 'Protokoll: {name}',
      leer: 'Hier siehst du, was gerade passiert. Wähle links einen Schritt.',
      status: { laeuft: 'Läuft seit {zeit}', fertig: 'Fertig nach {zeit}', fehler: 'Fehler nach {zeit}', abgebrochen: 'Abgebrochen nach {zeit}' },
      abbrechen: 'Abbrechen',
      kopieren: 'Kopieren',
      ordner: 'Ordner öffnen',
      mitlaufen: 'Mitlaufen',
      fehlerTitel: 'Der Schritt ist fehlgeschlagen.',
      fehlerText: 'Schick die Datei {datei} an Claude. Dann wird der Fehler behoben.',
      dateiZeigen: 'Datei zeigen'
    },

    /* Meldungen von Windows-Fenstern, bevor die Oberfläche da ist (Wails: windows.Messages) */
    vorab: {
      InstallationRequired: 'Für die Anzeige fehlt ein Baustein von Windows (WebView2). Klick auf OK, dann wird er geholt und installiert. Das dauert einen Moment, bitte warten.',
      UpdateRequired: 'Ein Baustein von Windows (WebView2) ist zu alt. Klick auf OK, dann wird er aktualisiert. Das dauert einen Moment, bitte warten.',
      MissingRequirements: 'Es fehlt noch etwas',
      Webview2NotInstalled: 'WebView2 ist nicht installiert',
      Error: 'Fehler',
      FailedToInstall: 'Die Installation hat nicht geklappt. Bitte versuch es nochmal.',
      DownloadPage: 'Für die Anzeige fehlt ein Baustein von Windows (WebView2). Klick auf OK, dann öffnet sich die Seite von Microsoft zum Herunterladen. Nötig ist mindestens Version: ',
      PressOKToInstall: 'Klick auf OK zum Installieren.',
      ContactAdmin: 'Für die Anzeige fehlt ein Baustein von Windows (WebView2). Auf diesem PC darfst du ihn nicht selbst installieren. Frag die Person, die den PC verwaltet.',
      InvalidFixedWebview2: 'Der mitgelieferte Baustein WebView2 passt nicht. Lade den Launcher bitte neu herunter.',
      WebView2ProcessCrash: 'Die Anzeige ist abgestürzt. Der Launcher muss neu gestartet werden.',
      schonOffen: 'Der Launcher ist schon offen.'
    }
  };

  /* Platzhalter ersetzen: t('Version {v}', {v: '0.3.1'}) */
  function t(vorlage, werte) {
    if (!werte) return vorlage;
    return String(vorlage).replace(/\{(\w+)\}/g, function (alles, name) {
      return Object.prototype.hasOwnProperty.call(werte, name) ? String(werte[name]) : alles;
    });
  }

  welt.TEXTE = TEXTE;
  welt.t = t;
})(typeof window !== 'undefined' ? window : globalThis);
