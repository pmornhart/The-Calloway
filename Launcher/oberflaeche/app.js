/* The Calloway Launcher - Oberfläche. Der Zustand kommt fertig aus Go, hier wird nur gezeichnet. */
(function () {
  'use strict';
  const T = window.TEXTE, t = window.t;
  const go = () => window.go.api.Api;
  const $ = (id) => document.getElementById(id);
  const fenster = $('fenster');

  /* ---------------------------------------------------------------- Helfer */

  // h('button.knopf.voll', {onclick: f}, 'Text', kind) baut ein Element. Text wird nie als HTML gelesen.
  function h(was, eig, ...kinder) {
    const [name, ...klassen] = was.split('.');
    const e = document.createElement(name || 'div');
    if (klassen.length) e.className = klassen.join(' ');
    for (const [k, v] of Object.entries(eig || {})) {
      if (v === undefined || v === null || v === false) continue;
      if (k.startsWith('on')) e.addEventListener(k.slice(2), v);
      else if (k === 'value' || k === 'checked') e[k] = v;
      else e.setAttribute(k, v === true ? '' : v);
    }
    for (const k of kinder.flat()) if (k !== null && k !== undefined && k !== false) e.append(k);
    return e;
  }

  const FORMEN = {
    zahnrad: '<circle cx="12" cy="12" r="3.2"/><path d="M12 2.8v3M12 18.2v3M2.8 12h3M18.2 12h3M5.5 5.5l2.1 2.1M16.4 16.4l2.1 2.1M5.5 18.5l2.1-2.1M16.4 7.6l2.1-2.1"/>',
    strich: '<path d="M4 12h16"/>', kreuz: '<path d="M5 5l14 14M19 5L5 19"/>', haken: '<path d="M4.5 12.5l5 5 10-11"/>',
    pause: '<path d="M8 5v14M16 5v14"/>', punkte: '<path d="M5 12h.01M12 12h.01M19 12h.01" stroke-width="3.4"/>',
    warnung: '<path d="M12 3.5L22 20.5H2zM12 10v5M12 17.8v.1"/>', ordner: '<path d="M3 6h6l2 2.5h10V19H3z"/>',
    werkzeug: '<path d="M14.5 6.5a4.5 4.5 0 0 1 5.8 5.8L12 20.5a2.8 2.8 0 0 1-4-4z M14.5 6.5l3 3"/>',
    suchen: '<circle cx="10.5" cy="10.5" r="6.5"/><path d="M15.5 15.5L21 21"/>', diskette: '<path d="M4 4h13l3 3v13H4zM8 4v5h7V4M8 20v-6h8v6"/>',
    muell: '<path d="M4 7h16M9 7V4h6v3M6.5 7l1 13h9l1-13"/>', info: '<circle cx="12" cy="12" r="9"/><path d="M12 11v5.5M12 7.6v.1"/>',
    rad: '<path d="M12 3a9 9 0 1 0 9 9"/>', pfeil: '<path d="M5 9l7 7 7-7"/>', start: '<path d="M7 4.5v15l12-7.5z"/>',
    kiste: '<path d="M3 7.5L12 3l9 4.5v9L12 21l-9-4.5zM3 7.5l9 4.5 9-4.5M12 12v9"/>', hoch: '<path d="M12 20V5M5.5 11.5L12 5l6.5 6.5"/>',
    neu: '<path d="M20 11a8 8 0 1 0-2.3 6.2M20 4.5V11h-6.5"/>'
  };
  function bild(name) {
    const s = h('span'); // nur feste Formen von oben, nie fremder Text
    s.innerHTML = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">' + FORMEN[name] + '</svg>';
    return s.firstChild;
  }
  function siegel() {
    const s = h('span');
    s.innerHTML = '<svg class="siegel" viewBox="0 0 48 48" fill="none" stroke="currentColor" aria-hidden="true"><circle cx="24" cy="24" r="21.5" stroke-width="2"/><circle cx="24" cy="24" r="17.5" stroke-width="1"/><path d="M31 18.2A9.3 9.3 0 1 0 31 29.8" stroke-width="3.6"/></svg>';
    return s.firstChild;
  }

  const zahl = (n, stellen) => n.toLocaleString('de-DE', { minimumFractionDigits: stellen, maximumFractionDigits: stellen });
  function menge(b) {
    if (b >= 1073741824) return zahl(b / 1073741824, b < 10737418240 ? 1 : 0) + ' GB';
    if (b >= 1048576) return zahl(b / 1048576, 0) + ' MB';
    return zahl(Math.max(1, Math.ceil(b / 1024)), 0) + ' KB';
  }
  const datum = (s) => { const m = /^(\d+)-(\d+)-(\d+)(?:T(\d+):(\d+))?/.exec(s || ''); return m ? m[3] + '.' + m[2] + '.' + m[1] + (m[4] ? ', ' + m[4] + ':' + m[5] : '') : ''; };
  const laufwerk = (o) => { const m = /^[A-Za-z]:/.exec(o || ''); return m ? m[0] : 'deinem PC'; };
  function rest(sek) {
    const f = T.fortschritt;
    if (sek < 0) return f.restBerechnen;
    if (sek <= 2) return f.gleich;
    if (sek < 60) return t(f.restSekunden, { zahl: sek < 10 ? sek : Math.round(sek / 5) * 5 });
    const m = Math.round(sek / 60);
    if (m <= 1) return f.restMinute;
    if (m < 60) return t(f.restMinuten, { zahl: m });
    const st = Math.floor(m / 60), mi = m % 60;
    if (st === 1) return mi ? t(f.restStundeMinuten, { zahl: mi }) : f.restStunde;
    return t(f.restStunden, { zahl: Math.round(m / 60) });
  }

  // Ab einer Minute steht dabei, um wie viel Uhr es fertig ist.
  function restMitUhr(sek) {
    if (sek < 60) return rest(sek);
    const d = new Date(Date.now() + sek * 1000);
    return rest(sek) + ' · ' + t(T.fortschritt.fertigUm, { uhrzeit: d.getHours() + ':' + String(d.getMinutes()).padStart(2, '0') });
  }
  const tempo = (b) => b >= 0 ? t(T.fortschritt.tempo, { zahl: zahl(b / 1048576, b < 104857600 ? 1 : 0) }) : '';

  /* ---------------------------------------------------------------- Zustand */

  let z = null, e = null, seite = 'spielen', kleinGemeldet = false, uhrwerk = null;
  let menueOffen = false;
  const werk = { schritt: '', art: '', beginn: 0, ende: 0, stand: {}, mitlaufen: true, info: null, zeilen: [], fehler: '' };

  const LAEDT = ['laden_neu', 'laden_update', 'laden_reparatur'];
  const ARBEIT = ['suchen', 'pruefen', 'einrichten', 'startet', 'entfernen', 'baut'].concat(LAEDT);
  const RUHE = ['laeuft', 'nichts_da'];

  function werte() {
    const p = z.gesamt > 0 ? Math.min(100, Math.floor(z.fertig * 100 / z.gesamt)) : 0;
    return { groesse: menge(z.groesse || z.updateGroesse), updategroesse: menge(z.updateGroesse), frei: menge(z.frei), laufwerk: laufwerk(z.ordner),
      neueste: z.neueste, installiert: z.installiert, anzahl: z.dateien, prozent: p + ' %', sekunden: z.sekunden };
  }

  /* ---------------------------------------------------------------- Kopf */

  function zeichneKopf() {
    const reiter = (name, text) => h('button', { role: 'tab', 'aria-selected': String(seite === name), onclick: () => zeige(name) }, text);
    $('kopf').replaceChildren(
      h('div.marke', null, siegel(), h('span.marke-zusatz', null, T.kopf.zusatz)),
      z.werkstatt ? h('div.reiter', { role: 'tablist' }, reiter('spielen', T.kopf.reiterSpielen), reiter('werkstatt', T.kopf.reiterWerkstatt)) : h('div.reiter'),
      h('div.kopf-platz', { style: '--wails-draggable:drag' }),
      h('button.kopf-knopf', { onclick: () => einstellungen('allgemein') }, bild('zahnrad'), T.kopf.einstellungen),
      h('button.fenster-knopf', { 'aria-label': T.kopf.verkleinern, onclick: () => window.runtime.WindowMinimise() }, bild('strich')),
      h('button.fenster-knopf.zu', { 'aria-label': T.kopf.schliessen, onclick: () => window.runtime.Quit() }, bild('kreuz')));
  }

  function zeige(name) {
    seite = name;
    fenster.dataset.seite = name;
    zeichneKopf();
    zeichneSeite(true);
  }

  /* ---------------------------------------------------------------- Seite Spielen */

  const tue = (f) => () => Promise.resolve(f()).catch(() => hinweis(T.fehler.unbekannt.titel, 'warn'));

  // Ist schon ein Spiel da, bleibt „Spielen“ der große Knopf, auch wenn gerade ein Update gebaut wird.
  const spielbar = () => z.eigen && !!z.installiert && (z.lage === 'baut' || z.lage === 'neu_bauen' && z.vonSelbst);

  function hauptAktion() {
    if (spielbar()) return tue(() => go().Spiele());
    switch (z.lage) {
      case 'nicht_installiert': return installieren;
      case 'pausiert': case 'update_da': return tue(() => go().Lade());
      case 'bereit': case 'kein_netz_spiel': return tue(() => go().Spiele());
      case 'bauen': case 'neu_bauen': return () => schritt('bauen');
      case 'kein_netz': return tue(() => go().Suche());
      case 'fehler':
        switch (z.fehler.art) {
          case 'start': return tue(() => go().Repariere());
          case 'bau': return () => schritt('bauen');
          case 'absturz': case 'absturz_eigen': return tue(() => go().Spiele());
          case 'abbruch': case 'kaputt': case 'platz': case 'gesperrt': case 'ordner': return tue(() => go().Lade());
          default: return tue(() => go().Suche());
        }
    }
    return null;
  }

  // Beim Bauen: links der Schritt, rechts seine Restzeit, darunter die Zeit bis zum Spielen.
  function bauTeil() {
    const f = T.fortschritt, b = z.bau, v = T.zustand.baut;
    if (!b) {
      return h('div.baustand', null, h('p.stand-titel', null, v.titel), h('div.balken', { 'data-unbestimmt': 1 }, h('i')),
        h('div.zahlen', null, h('span.stark', null, T.werkstatt.beginnt), h('span.rechts', null, f.restBerechnen)));
    }
    const d = new Date(Date.now() + b.alles * 1000), m = Math.max(1, Math.round(b.alles / 60));
    const zeitBis = t(b.grob ? f.bisGrob : f.bis, { dauer: (m >= 60 ? Math.floor(m / 60) + ' Std. ' : '') + (m % 60) + ' Min.', uhrzeit: d.getHours() + ':' + String(d.getMinutes()).padStart(2, '0') });
    return h('div.baustand', null, h('p.stand-titel', null, t(z.installiert ? v.titelUpdate : b.laedt ? v.titelLaden : v.titelSchritt, b)),
      h('div.balken', { role: 'progressbar', 'aria-valuemin': 0, 'aria-valuemax': 100, 'aria-valuenow': b.prozent }, h('i', { style: 'width:' + Math.max(1, b.prozent) + '%' })),
      h('div.zahlen', null,
        h('span.stark', null, b.laedt ? t(f.vonGesamt, { geladen: menge(b.fertig), gesamt: menge(b.gesamt) }) + (b.rate >= 0 ? ' · ' + tempo(b.rate) : '') : b.schritt), h('span.rechts', null, rest(b.rest))),
      h('div.zahlen', null, h('span', null, z.installiert ? f.insgesamtUpdate : f.insgesamt), h('span.rechts', null, zeitBis)));
  }

  function standTeil() {
    const w = werte(), lage = z.lage;
    if (lage === 'fehler') {
      const f = T.fehler[z.fehler.art] || T.fehler.unbekannt, fw = Object.assign({}, z.fehler.werte);
      if (fw.fehlt) fw.fehlt = menge(Number(fw.fehlt));
      return h('div.stand', { 'data-ton': 'warn' },
        h('p.stand-titel', null, bild('warnung'), t(f.titel, fw)), h('p.stand-text', null, t(f.text, fw)),
        h('div.verweise', null,
          z.installiert && !['start', 'absturz', 'absturz_eigen'].includes(z.fehler.art) ? h('button.textknopf', { onclick: tue(() => go().Spiele()) }, T.verweis.trotzdemSpielen) : null,
          z.fehler.art === 'bau' ? h('button.textknopf', { onclick: () => zeige('werkstatt') }, T.verweis.protokoll) : null,
          h('button.textknopf', { onclick: hilfe }, T.verweis.hilfe), h('span.fehlernummer', null, t(T.fehler.nummer, { code: f.code }))));
    }
    const v = T.zustand[lage === 'neu_bauen' && z.vonSelbst ? 'neu_von_selbst' : lage];
    if (lage === 'baut') {
      return h('div.stand', null, bauTeil(),
        h('div.verweise', null, h('button.textknopf', { onclick: () => zeige('werkstatt') }, T.verweis.protokoll)));
    }
    if (LAEDT.includes(lage) || ['pausiert', 'pruefen'].includes(lage) && z.gesamt > 0) {
      return h('div.stand', null,
        h('p.stand-titel', null, t(v.titel, w)),
        h('div.balken', { role: 'progressbar', 'aria-valuemin': 0, 'aria-valuemax': 100, 'aria-valuenow': parseInt(w.prozent, 10), 'data-ruhe': lage === 'pausiert' ? 1 : null }, h('i', { style: 'width:' + (z.gesamt ? z.fertig * 100 / z.gesamt : 0) + '%' })),
        h('div.zahlen', null, h('span.stark', null, w.prozent), h('span.rechts', null, t(T.fortschritt.vonGesamt, { geladen: menge(z.fertig), gesamt: menge(z.gesamt) })),
          h('span', null, LAEDT.includes(lage) ? tempo(z.rate) : ''), h('span.rechts', null, lage === 'pausiert' ? '' : restMitUhr(z.rest))));
    }
    const titel = lage === 'pausiert' ? 'Pausiert' : t(v.titel, w); // nach einem Neustart ist der Prozentwert noch unbekannt
    let text = t(v.text || '', w);
    if (lage === 'nichts_da' && z.werkstatt) text += ' ' + T.zustand.nichts_da_werkstatt.text;
    if (lage === 'nicht_installiert') text = t(v.text, Object.assign(w, { groesse: menge(z.updateGroesse > z.groesse ? z.updateGroesse : z.groesse) }));
    const verweise = [];
    if (lage === 'neu_bauen') verweise.push(z.vonSelbst ? h('button.textknopf', { onclick: () => schritt('bauen') }, T.verweis.jetztBauen) : h('button.textknopf', { onclick: tue(() => go().Spiele()) }, T.verweis.ohneUpdate));
    if (lage === 'update_da') verweise.push(h('button.textknopf', { onclick: tue(() => go().Spiele()) }, T.verweis.ohneUpdate));
    if (lage === 'update_da' && z.neuigkeiten && z.neuigkeiten.length) verweise.push(h('button.textknopf', { onclick: () => neuigkeit(0) }, T.verweis.wasIstNeu));
    if (lage === 'nichts_da' && !z.werkstatt) verweise.push(h('button.textknopf', { onclick: tue(() => go().SelbstBauen()) }, T.verweis.selbstBauen));
    if (lage === 'nichts_da') verweise.push(h('button.textknopf', { onclick: tue(() => go().Suche()) }, T.verweis.nochmalSuchen));
    return h('div.stand', { 'data-ton': lage === 'bereit' ? 'gut' : null },
      h('p.stand-titel', null, lage === 'bereit' ? bild('haken') : null, titel),
      ['pruefen', 'einrichten', 'entfernen'].includes(lage) ? h('div.balken', { 'data-unbestimmt': 1 }, h('i')) : null,
      text ? h('p.stand-text', null, text) : null, verweise.length ? h('div.verweise', null, verweise) : null);
  }

  // Der Knopf „Update“ sagt immer, was los ist: nichts Neues, etwas Neues oder ein neuer Launcher, der auf den Bau wartet.
  function aktualisiere() {
    if (z.launcherNeu) return launcherFrage();
    if (z.lage === 'neu_bauen') return schritt('bauen');
    if (z.lage === 'update_da') return tue(() => go().Lade())();
    kleinGemeldet = true;
    tue(() => go().Aktualisiere())();
  }
  const launcherFrage = () => z.lage === 'baut'
    ? frage(t(T.frage.launcherTitel, { version: z.launcherNeu }), T.frage.launcherText, T.frage.launcherJa, T.frage.launcherNein, () => go().Aktualisiere())
    : tue(() => go().Aktualisiere())();
  function updateKnopf() {
    const x = T.updateKnopf, spiel = z.lage === 'neu_bauen' || z.lage === 'update_da';
    const text = z.launcherNeu ? t(x.launcher, { version: z.launcherNeu }) : spiel ? t(x.spiel, { version: z.neueste }) : x.aktuell;
    return h('button.nebenknopf', { id: 'update', title: text, 'aria-label': x.knopf + ': ' + text, 'data-neu': z.launcherNeu || spiel ? '' : null,
      disabled: ARBEIT.concat('laeuft').includes(z.lage) && z.lage !== 'baut', onclick: aktualisiere }, bild('neu'), x.knopf);
  }

  function menue() {
    const p = (icon, text, f, heikel) => h('button' + (heikel ? '.heikel' : ''), { role: 'menuitem', onclick: () => { menueOffen = false; f(); zeichneSeite(); } }, bild(icon), text);
    const m = T.mehr, da = !!z.installiert && !z.eigen;
    return h('div.menue', { role: 'menu' },
      z.eigen ? p('kiste', m.neuBauen, () => schritt('bauen')) : null,
      da ? p('werkzeug', m.reparieren, tue(() => go().Repariere())) : null,
      p('ordner', m.spielordner, tue(() => go().Oeffne(z.eigen ? 'paket' : 'spiel'))), p('diskette', m.spielstaende, tue(() => go().Oeffne('staende'))),
      z.angefangen > 0 || da ? h('div.trenner') : null,
      z.angefangen > 0 ? p('muell', m.verwerfen, () => frage(T.frage.verwerfenTitel, t(T.frage.verwerfenText, { groesse: menge(z.angefangen) }), T.frage.verwerfenJa, T.frage.verwerfenNein, () => go().Verwirf()), true) : null,
      da ? p('muell', m.entfernen, frageEntfernen, true) : null);
  }
  const frageEntfernen = () => frage(T.frage.entfernenTitel, t(T.frage.entfernenText, { groesse: menge(z.groesse) }), T.frage.entfernenJa, T.frage.entfernenNein, () => go().Entferne());

  function bildZu(n, i) {
    const erlaubt = ['schuldbuch', 'strasse', 'penthouse', 'held'];
    return 'bilder/' + (erlaubt.includes(n.bild) ? n.bild : erlaubt[i % 3]) + '.jpg';
  }

  function neuigkeiten() {
    const l = z.neuigkeiten || [], x = T.neuigkeiten;
    return h('section.neuigkeiten', null,
      h('div.neu-kopf', null, h('h2', null, x.titel), l.length > 2 ? h('button.textknopf', { onclick: alleNeuigkeiten }, x.alle) : null),
      l.length ? h('div.neu-kacheln', null, l.slice(0, 2).map((n, i) => h('button.kachel', { onclick: () => neuigkeit(i) },
        h('img.kachel-bild', { src: bildZu(n, i), alt: '' }),
        h('span.kachel-text', null, h('span.kachel-datum', null, datum(n.datum), i === 0 && n.version && n.version !== z.installiert ? h('span.marke-neu', null, x.neu) : null), h('span.kachel-titel', null, n.titel)))))
        : h('p.neu-leer', null, x.leer));
  }

  function spielen() {
    const art = spielbar() ? 'los' : ARBEIT.includes(z.lage) ? 'arbeit' : RUHE.includes(z.lage) ? 'ruhe' : 'los';
    const f = z.lage === 'fehler' ? T.fehler[z.fehler.art] || T.fehler.unbekannt : null;
    const knopf = spielbar() ? T.zustand.bereit.knopf : f && f.knopf || T.zustand[z.lage].knopf;
    const aktion = hauptAktion(), kannPause = LAEDT.includes(z.lage);
    const mehr = kannPause
      ? h('button.nebenknopf', { onclick: tue(() => go().Pause()) }, bild('pause'), T.neben.pause)
      : h('button.nebenknopf', { 'data-klein': '', 'aria-label': T.neben.mehr, title: T.neben.mehr, 'aria-haspopup': 'menu', 'aria-expanded': String(menueOffen), disabled: ARBEIT.concat('laeuft').includes(z.lage), onclick: (ev) => { ev.stopPropagation(); menueOffen = !menueOffen; zeichneSeite(); } }, bild('punkte'));
    return h('div.seite', null,
      h('section.plakat', null,
        h('h1.titel', null, h('span.titel-artikel', null, T.plakat.artikel), h('span.titel-name', null, T.plakat.name)),
        h('div.zierlinie', { 'aria-hidden': 'true' }, h('i')),
        h('p.spruch', null, T.plakat.spruch1, h('br'), T.plakat.spruch2),
        h('div.knopfzeile', null,
          h('button.hauptknopf', { id: 'los', 'data-art': art, 'aria-disabled': aktion ? null : 'true', onclick: () => aktion && aktion() }, h('span', null, knopf)),
          kannPause ? null : updateKnopf(), mehr, menueOffen ? menue() : null),
        standTeil()),
      neuigkeiten(),
      h('p.fuss', null, z.installiert ? t(T.plakat.fuss, { spiel: z.installiert, launcher: z.launcher }) : t(T.plakat.fussOhneSpiel, { launcher: z.launcher })));
  }

  /* ---------------------------------------------------------------- Seite Werkstatt */

  const SCHRITTE = [['bauen', 'haken'], ['einrichten', 'werkzeug'], ['update', 'neu'], ['starten', 'start'], ['paket', 'kiste'], ['veroeffentlichen', 'hoch']];
  const zeit = (ms) => { const s = Math.max(0, Math.floor(ms / 1000)); return Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0') + ' min'; };

  function werkstandText() {
    if (!werk.art) return '';
    const bau = werk.art === 'laeuft' && werk.schritt === 'bauen' && z && z.bau;
    return t(T.werkstatt.status[werk.art], { zeit: zeit((werk.art === 'laeuft' ? Date.now() : werk.ende) - werk.beginn) }) + (bau ? ' · ' + rest(bau.alles) : '');
  }

  function zeileArt(s) {
    if (/^=== .* ===$/.test(s.text)) return 'z-titel';
    if (s.quelle === 'fehler' || /\berror\b|fehlgeschlagen|Fehler/i.test(s.text)) return 'z-fehler';
    if (/^(Fertig|Build fertig|Update fertig|Inhalte fertig)/.test(s.text)) return 'z-gut';
    return '';
  }

  function werkstatt() {
    const w = T.werkstatt, info = werk.info || {}, laeuft = werk.art === 'laeuft';
    const plakette = (ok, text) => h('span.plakette', { 'data-fehlt': ok ? null : 1 }, bild(ok ? 'haken' : 'warnung'), text);
    const name = werk.schritt ? w.schritt[werk.schritt].name : '';
    const zeilen = h('div.protokoll-zeilen', { id: 'zeilen', tabindex: 0 }, werk.zeilen.map((s) => h('div' + (zeileArt(s) ? '.' + zeileArt(s) : ''), null, s.text || ' ')));
    return h('div.seite.werk', null,
      h('div.werk-kopf', null, h('h2', null, w.titel), h('p', null, w.text),
        h('div.werk-bereit', null, plakette(info.gebaut, info.gebaut ? 'Spiel gebaut' : 'Noch nicht gebaut'), plakette(info.paket > 0, info.paket > 0 ? w.bereit.paket + ' ' + menge(info.paket) : w.bereit.paketFehlt))),
      h('div.werk-liste', null, SCHRITTE.map(([id, icon]) => {
        const s = w.schritt[id], lauf = laeuft && werk.schritt === id;
        return h('button.schritt', { 'data-lauf': lauf ? 1 : null, 'data-stand': werk.stand[id], 'data-besonders': id === 'veroeffentlichen' ? 1 : null, 'aria-disabled': laeuft && !lauf ? 'true' : null,
          onclick: () => { if (laeuft) { if (!lauf) hinweis(T.hinweis.schrittLaeuft, 'warn'); return; } if (id === 'veroeffentlichen') veroeffentlichen(); else schritt(id); } },
          h('span.schritt-zeichen', null, bild(lauf ? 'rad' : icon)), h('span', null, h('span.schritt-name', null, s.name), h('span.schritt-text', null, s.text)),
          h('span.schritt-rechts', null, h('span.schritt-los', null, lauf ? w.laeuft : w.starten), h('span.schritt-dauer', null, s.dauer)));
      })),
      h('section.protokoll', null,
        h('div.protokoll-kopf', null, h('h3', null, name ? t(w.protokollVon, { name }) : w.protokoll), h('span.protokoll-stand', { id: 'werkstand', 'data-art': werk.art }, werkstandText()),
          laeuft ? h('button.kleinknopf.heikel', { onclick: () => frage(T.frage.schrittTitel, t(T.frage.schrittText, { name }), T.frage.schrittJa, T.frage.schrittNein, () => go().WerkstattStopp()) }, w.abbrechen) : null),
        werk.zeilen.length || laeuft ? zeilen : h('p.protokoll-leer', null, w.leer),
        werk.art === 'fehler' ? h('div.protokoll-fehler', null, bild('warnung'), h('div', null, h('b', null, w.fehlerTitel), werk.fehler || 'Kopier das Protokoll und schick es an Claude. Dann wird der Fehler behoben.')) : null,
        h('div.protokoll-fuss', null,
          haken(w.mitlaufen, werk.mitlaufen, (an) => { werk.mitlaufen = an; }), h('span.platz'),
          h('button.kleinknopf', { onclick: tue(() => go().Oeffne('logs')) }, bild('ordner'), w.ordner),
          h('button.kleinknopf', { disabled: !werk.zeilen.length, onclick: () => kopiere(werk.zeilen.map((s) => s.text).join('\n')) }, w.kopieren))));
  }

  function beginne(id) {
    Object.assign(werk, { schritt: id, art: 'laeuft', beginn: Date.now(), zeilen: [], fehler: '' });
    delete werk.stand[id];
    zeichneSeite();
  }

  async function schritt(id, ausgabe) {
    beginne(id);
    try {
      await go().WerkstattStart(id, ausgabe || { version: '', titel: '', text: '' });
    } catch (f) {
      Object.assign(werk, { art: 'fehler', ende: Date.now(), fehler: String(f) });
      zeichneSeite();
    }
  }

  async function ladeWerkstatt() {
    if (!z.werkstatt) return;
    werk.info = await go().Werkstatt();
    if (seite === 'werkstatt') zeichneSeite();
  }

  function veroeffentlichen() {
    const w = T.werkstatt, info = werk.info || {}, m = /^(\d+)\.(\d+)\.(\d+)$/.exec(info.neueste || '');
    const nr = h('input.feld', { value: m ? m[1] + '.' + (Number(m[2]) + 1) + '.0' : '0.1.0', maxlength: 20, id: 'v-nr' });
    const titel = h('input.feld', { maxlength: 80, id: 'v-titel', placeholder: 'Zum Beispiel: Neue Autos in der Garage' });
    const text = h('textarea.feld', { maxlength: 2000, id: 'v-text' });
    const da = info.paket > 0;
    const los = h('button.knopf.voll', { disabled: !da, onclick: () => {
      if (!/^\d+\.\d+\.\d+$/.test(nr.value.trim())) { nr.focus(); return; }
      if (!titel.value.trim()) { titel.focus(); return; }
      zu(); schritt('veroeffentlichen', { version: nr.value.trim(), titel: titel.value.trim(), text: text.value.trim() });
    } }, w.vLos);
    blatt('mittel', w.vTitel, [
      h('div.kasten', { 'data-ton': da ? 'gut' : 'warn' }, bild(da ? 'haken' : 'warnung'), h('span', null, da ? t(w.vPaketDa, { groesse: menge(info.paket), datum: datum(info.paketVom) }) + ' ' + w.vKnapp : w.vPaketFehlt)),
      h('label.feld-name', { for: 'v-nr' }, w.vNummer), h('div.feld-zeile', null, nr), info.neueste ? h('span.feld-hinweis', null, t(w.vNummerHinweis, { version: info.neueste })) : null,
      h('label.feld-name', { for: 'v-titel' }, w.vUeberschrift), h('div.feld-zeile', null, titel),
      h('label.feld-name', { for: 'v-text' }, w.vText), h('div.feld-zeile', null, text)
    ], [h('button.knopf.rand', { onclick: zu }, w.vAbbrechen), los]);
  }

  /* ---------------------------------------------------------------- Zeichnen */

  let gezeichnet = '';
  function zeichneSeite(immer) {
    if (!z) return;
    const s = seite === 'werkstatt' && z.werkstatt ? 'werkstatt' : 'spielen';
    // Beim Laden kommen viele Meldungen: nur den Bereich unter dem Knopf neu zeichnen.
    const schluessel = [s, z.lage, menueOffen, z.werkstatt, z.installiert, z.vonSelbst, z.launcherNeu].join('|');
    if (!immer && s === 'spielen' && schluessel === gezeichnet && z.lage === 'baut') {
      const alt = fenster.querySelector('.baustand');
      if (alt) { alt.replaceWith(bauTeil()); return; }
    }
    if (!immer && s === 'spielen' && schluessel === gezeichnet && LAEDT.concat('pruefen').includes(z.lage)) {
      const alt = fenster.querySelector('.stand');
      if (alt) { alt.replaceWith(standTeil()); return; }
    }
    gezeichnet = schluessel;
    const fokus = document.activeElement && document.activeElement.id;
    const zeilen = $('zeilen'), rolle = zeilen ? zeilen.scrollTop : 0;
    $('seite').replaceChildren(s === 'werkstatt' ? werkstatt() : spielen());
    if (fokus && $(fokus)) $(fokus).focus();
    if ($('zeilen')) $('zeilen').scrollTop = werk.mitlaufen ? 1e9 : rolle;
  }

  function hinweis(text, ton) {
    const e = h('div.hinweis', { 'data-ton': ton }, bild(ton === 'warn' ? 'warnung' : 'haken'), text);
    $('hinweise').append(e);
    setTimeout(() => e.remove(), 5200);
  }

  const kopiere = (text) => window.runtime.ClipboardSetText(text).then(() => hinweis(T.hinweis.kopiert));

  /* ---------------------------------------------------------------- Überlagerungen */

  let vorher = null, frageNr = 0;
  function zu() {
    frageNr++;
    $('ueber').replaceChildren();
    if (vorher && vorher.isConnected) vorher.focus();
    vorher = null;
  }
  function lege(inhalt) {
    if (!vorher) vorher = document.activeElement;
    menueOffen = false;
    // War schon ein Blatt offen, wechselt nur der Inhalt. Neu einblenden ließe das Fenster kurz verschwinden.
    const offen = !!$('ueber').querySelector('.vorhang');
    $('ueber').replaceChildren(h('div.vorhang' + (offen ? '.gleich' : ''), { onmousedown: (ev) => { if (ev.target === ev.currentTarget) zu(); } }, inhalt));
    const f = inhalt.querySelector('[data-zuerst]') || inhalt.querySelector('input:not([type=checkbox]), .knopf, button');
    if (f) f.focus();
  }
  const zuKnopf = (text) => h('button.blatt-zu', { 'aria-label': text || T.einstellungen.schliessen, onclick: zu }, bild('kreuz'));
  function blatt(groesse, titel, inhalt, fuss) {
    lege(h('div.blatt.' + groesse, { role: 'dialog', 'aria-modal': 'true', 'aria-label': titel },
      h('div.blatt-kopf', null, h('h2', null, titel), zuKnopf()), h('div.blatt-inhalt', null, inhalt), h('div.blatt-fuss', null, fuss)));
  }
  function frage(titel, text, ja, nein, f) {
    blatt('schmal', titel, [h('p', null, text)], [h('button.knopf.rand', { 'data-zuerst': 1, onclick: zu }, nein), h('button.knopf.voll', { onclick: () => { zu(); tue(f)(); } }, ja)]);
  }

  function haken(text, an, f) {
    return h('label.haken', null, h('input', { type: 'checkbox', checked: an, onchange: (ev) => f(ev.target.checked) }), h('i', null, bild('haken')), text);
  }

  async function installieren() {
    const x = T.installieren;
    let platz = await go().Platz(''), verknuepfung = true;
    const braucht = Math.max(z.updateGroesse, z.groesse);
    const zeichne = () => {
      const fehlt = platz.frei ? braucht - platz.frei : 0;
      blatt('mittel', x.titel, [
        h('p', null, x.text),
        h('div.feld-zeile', null, h('input.feld', { readonly: true, value: platz.ordner, 'aria-label': x.titel }), h('button.knopf.rand', { onclick: tue(async () => { const n = await go().WaehleOrdner(); if (n && n.ordner) { platz = n; zeichne(); } }) }, x.aendern)),
        fehlt > 0 ? h('div.kasten', { 'data-ton': 'warn' }, bild('warnung'), h('span', null, t(x.zuWenig, { fehlt: menge(fehlt) })))
          : h('span.feld-hinweis', null, t(x.platz, { groesse: menge(braucht), frei: menge(platz.frei) })),
        h('div.kasten', null, bild('info'), h('span', null, x.hinweis)),
        h('div', { style: 'margin-top:16px' }, haken(x.verknuepfung, verknuepfung, (an) => { verknuepfung = an; }))
      ], [h('button.knopf.rand', { onclick: zu }, x.abbrechen),
        h('button.knopf.voll', { 'data-zuerst': 1, disabled: fehlt > 0, onclick: () => { zu(); tue(() => go().Installiere(platz.ordner, verknuepfung))(); } }, x.los)]);
    };
    zeichne();
  }

  function neuigkeit(i) {
    const n = z.neuigkeiten[i];
    lege(h('div.blatt.neuigkeit', { role: 'dialog', 'aria-modal': 'true', 'aria-label': n.titel },
      h('img.neuigkeit-bild', { src: bildZu(n, i), alt: '' }), zuKnopf(T.neuigkeiten.schliessen),
      h('div.neuigkeit-inhalt', null, h('div.kachel-datum', null, datum(n.datum)), h('h2', null, n.titel), (n.text || []).map((a) => h('p', null, a)), n.version ? h('p.leise', null, t(T.neuigkeiten.zuVersion, { version: n.version })) : null),
      h('div.blatt-fuss', null, h('button.knopf.rand', { 'data-zuerst': 1, onclick: zu }, T.neuigkeiten.schliessen))));
  }
  function alleNeuigkeiten() {
    lege(h('div.blatt.alle', { role: 'dialog', 'aria-modal': 'true', 'aria-label': T.neuigkeiten.alleTitel },
      h('div.blatt-kopf', null, h('h2', null, T.neuigkeiten.alleTitel), zuKnopf()),
      h('div.blatt-inhalt', null, h('div.alle-liste', null, z.neuigkeiten.map((n, i) => h('button', { onclick: () => neuigkeit(i) }, h('img', { src: bildZu(n, i), alt: '' }), h('span', null, h('span.kachel-datum', null, datum(n.datum)), h('b', null, n.titel))))))));
  }

  function hilfe() {
    const x = T.hilfe;
    blatt('mittel', x.titel, [h('p', null, x.einleitung), h('ol.liste-nummern', null, x.schritte.map((s) => h('li', null, h('span', null, s)))), h('p.leise', { style: 'margin-top:14px' }, x.berichtText)],
      [h('button.knopf.rand', { onclick: tue(async () => kopiere(await go().Bericht())) }, x.bericht), h('button.knopf.voll', { 'data-zuerst': 1, onclick: zu }, x.schliessen)]);
  }

  /* ---------------------------------------------------------------- Einstellungen */

  async function einstellungen(reiter) {
    const x = T.einstellungen, nr = ++frageNr;
    const [stand, sicher] = await Promise.all([go().Einstellung(), reiter === 'spielstaende' ? go().Sicherungen() : []]);
    if (nr !== frageNr) return; // inzwischen anderer Reiter oder geschlossen
    e = stand;
    const speichere = (aend) => { Object.assign(e, aend); fenster.classList.toggle('ruhig', !e.bewegung); return go().Stelle(e); };
    const schalter = (name, an) => { const b = h('button.schalter', { role: 'switch', 'aria-checked': String(an), 'aria-label': name.titel, onclick: () => { an = !an; b.setAttribute('aria-checked', String(an)); b.lastChild.textContent = an ? x.an : x.aus; speichere({ [name.feld]: an }); } }, h('i'), h('span', null, an ? x.an : x.aus)); return b; };
    const auswahl = (feld, wahl, jetzt, zahlig, titel) => h('div.auswahl', null, h('select', { 'aria-label': titel, onchange: (ev) => speichere({ [feld]: zahlig ? Number(ev.target.value) : ev.target.value }) },
      Object.entries(wahl).sort((a, b) => zahlig ? (Number(a[0]) || 99) < (Number(b[0]) || 99) ? 1 : -1 : 0).map(([k, v]) => h('option', { value: k, selected: String(jetzt) === k }, v))), bild('pfeil'));
    const wahl = (name, text, rechts, breit) => h('div.wahl' + (breit ? '.breit' : ''), null, h('span.wahl-name', null, name), h('span.wahl-text', null, text), h('div.wahl-rechts', null, rechts));
    const klein = (text, f, art) => h('button.kleinknopf' + (art || ''), { onclick: f }, text);
    const beschaeftigt = ARBEIT.concat('laeuft').includes(z.lage);
    let inhalt;
    if (reiter === 'allgemein') inhalt = [h('h3', null, x.reiter.allgemein),
      wahl(x.autoUpdate, x.autoUpdateText, schalter({ feld: 'autoUpdate', titel: x.autoUpdate }, e.autoUpdate)),
      wahl(x.tempo, x.tempoText, auswahl('tempo', x.tempoWahl, e.tempo, true, x.tempo)),
      wahl(x.beimStart, x.beimStartText, auswahl('beimStart', x.beimStartWahl, e.beimStart, false, x.beimStart)),
      wahl(x.bewegung, x.bewegungText, schalter({ feld: 'bewegung', titel: x.bewegung }, e.bewegung))];
    if (reiter === 'spiel') inhalt = [h('h3', null, x.reiter.spiel),
      h('div.wahl.breit', null, h('span.wahl-name', null, x.speicherort), h('span.wahl-text', null, z.installiert ? t(x.belegt, { version: z.installiert, groesse: menge(z.groesse) }) : x.nichtInstalliert), h('span.pfad', { title: e.ordner }, e.ordner),
        h('div.wahl-rechts', null, klein(x.ordnerOeffnen, tue(() => go().Oeffne('spiel')))), z.installiert ? h('span.wahl-text', null, x.umzug) : null),
      z.installiert ? wahl(x.reparieren, x.reparierenText, h('button.kleinknopf', { disabled: beschaeftigt, onclick: () => { zu(); tue(() => go().Repariere())(); } }, x.reparierenKnopf)) : null,
      z.installiert ? wahl(x.entfernen, x.entfernenText, h('button.kleinknopf.heikel', { disabled: beschaeftigt, onclick: frageEntfernen }, x.entfernenKnopf)) : null];
    if (reiter === 'spielstaende') inhalt = [h('h3', null, x.reiter.spielstaende),
      wahl(x.staende, x.staendeText, klein(x.ordnerOeffnen, tue(() => go().Oeffne('staende')))),
      h('div.wahl.breit', null, h('span.wahl-name', null, x.sicherungen), h('span.wahl-text', null, x.sicherungenText),
        sicher.length ? h('ul.sicherungen', null, sicher.map((s) => h('li', null, s.version === 'Zurueckholen' ? datum(s.datum) + ' · vor dem Zurückholen' : t(x.sicherungZeile, { datum: datum(s.datum), version: s.version }),
          klein(x.zurueckholen, () => frage(t(T.frage.zurueckTitel, { datum: datum(s.datum) }), T.frage.zurueckText, T.frage.zurueckJa, T.frage.zurueckNein, async () => { await go().HoleZurueck(s.name); hinweis(t(T.hinweis.zurueck, { datum: datum(s.datum) })); })))))
          : h('p.leise', { style: 'margin-top:8px' }, x.keineSicherung))];
    if (reiter === 'ueber') inhalt = [h('h3', null, x.reiter.ueber),
      h('div.ueber-kopf', null, siegel(), h('div', null, h('b', null, t(x.ueberLauncher, { version: z.launcher })), h('span', null, z.installiert ? t(x.ueberSpiel, { version: z.installiert }) : x.ueberKeinSpiel))),
      h('div.ueber-text', null, h('p.hell', null, x.daten), h('p', null, x.bilder), h('p', null, x.schriften), h('p.hell', null, x.verfasst)),
      h('div.ueber-knoepfe', null, klein(x.suchen, () => { zu(); kleinGemeldet = true; tue(() => go().Aktualisiere())(); }), klein(x.protokolle, tue(() => go().Oeffne('daten'))),
        z.werkstatt ? null : klein(x.werkstatt, async () => { try { if (await go().WaehleProjekt()) { zu(); zeige('werkstatt'); ladeWerkstatt(); } } catch (f) { hinweis(String(f), 'warn'); } }))];
    // Ist das Fenster schon offen, bleibt es stehen und nur die rechte Seite wechselt.
    const da = $('ueber').querySelector('.blatt.einstellungen');
    if (da) {
      da.querySelectorAll('.ein-reiter button').forEach((b) => b.setAttribute('aria-selected', String(b.dataset.reiter === reiter)));
      da.querySelector('.ein-feld').replaceWith(h('div.ein-feld', null, inhalt));
      return;
    }
    lege(h('div.blatt.einstellungen', { role: 'dialog', 'aria-modal': 'true', 'aria-label': x.titel },
      h('div.ein-seite', null, h('h2', null, x.titel), h('div.ein-reiter', { role: 'tablist' }, Object.entries(x.reiter).map(([k, v]) => h('button', { role: 'tab', 'data-reiter': k, 'aria-selected': String(k === reiter), 'data-zuerst': k === reiter ? 1 : null, onclick: () => einstellungen(k) }, v)))),
      h('div.ein-haupt', null, zuKnopf(), h('div.ein-feld', null, inhalt))));
  }

  /* ---------------------------------------------------------------- Ereignisse */

  function neuerZustand(n) {
    const alt = z, war = alt && alt.lage;
    z = n;
    if (alt && JSON.stringify(alt) === JSON.stringify(n)) return; // nichts Neues: nicht neu zeichnen, sonst flackert die Seite
    if (!alt || alt.werkstatt !== n.werkstatt) { zeichneKopf(); ladeWerkstatt(); }
    if (war && war !== n.lage) menueOffen = false;
    if (kleinGemeldet && n.lage !== 'suchen') { kleinGemeldet = false; 
      if (n.lage === 'baut' && n.launcherNeu) launcherFrage();
      else if (n.lage === 'neu_bauen') hinweis(t(T.hinweis.updateDa, { version: n.neueste }));
      else if (n.lage === 'bereit' || n.lage === 'bauen') hinweis(T.hinweis.aktuell);
      else if (n.lage === 'baut') hinweis(T.hinweis.aktuellBaut);
    }
    if (seite === 'spielen') zeichneSeite();
  }

  document.addEventListener('click', () => { if (menueOffen) { menueOffen = false; zeichneSeite(); } });
  document.addEventListener('contextmenu', (ev) => { if (!ev.target.closest('input, textarea, .protokoll-zeilen')) ev.preventDefault(); });
  document.addEventListener('dragstart', (ev) => ev.preventDefault());
  document.addEventListener('keydown', (ev) => {
    const b = $('ueber').querySelector('.blatt');
    if (ev.key === 'Escape') { if (b) zu(); else if (menueOffen) { menueOffen = false; zeichneSeite(); } }
    if (ev.key === 'Tab' && b) { // Tastatur bleibt im offenen Blatt
      const l = [...b.querySelectorAll('button:not([disabled]), input, select, textarea')], i = l.indexOf(document.activeElement);
      if (ev.shiftKey ? i <= 0 : i === l.length - 1) { ev.preventDefault(); l[ev.shiftKey ? l.length - 1 : 0].focus(); }
    }
  });

  window.runtime.EventsOn('zustand', neuerZustand);
  window.runtime.EventsOn('hinweis', (d) => hinweis(t(T.hinweis[d.name] || '', d.werte || {}), d.name === 'launcherAlt' ? 'warn' : null));
  window.runtime.EventsOn('selbstupdate', (an) => {
    $('ueber').replaceChildren(...(an ? [h('div.selbst', { role: 'alert' }, h('div', null, siegel(), h('h2', null, T.selbstupdate.titel), h('p', null, T.selbstupdate.text), an.fertig ? h('div.balken', null, h('i', { style: 'width:' + an.fertig * 100 / an.gesamt + '%' })) : h('div.balken', { 'data-unbestimmt': 1 }, h('i')),
      an.fertig ? h('p', null, menge(an.fertig) + ' von ' + menge(an.gesamt) + ' · ' + rest(an.rest)) : null))] : []));
  });
  window.runtime.EventsOn('werkstatt_beginn', (id) => { if (werk.art !== 'laeuft') beginne(id); }); // der Launcher baut von selbst
  window.runtime.EventsOn('werkstatt_zeilen', (l) => {
    werk.zeilen.push(...l);
    if (werk.zeilen.length > 4000) werk.zeilen.splice(0, werk.zeilen.length - 4000);
    const k = $('zeilen');
    if (!k) return;
    for (const s of l) k.append(h('div' + (zeileArt(s) ? '.' + zeileArt(s) : ''), null, s.text || ' '));
    while (k.childElementCount > 4000) k.firstChild.remove();
    if (werk.mitlaufen) k.scrollTop = 1e9;
  });
  window.runtime.EventsOn('werkstatt_ende', (d) => {
    Object.assign(werk, { art: d.abgebrochen ? 'abgebrochen' : d.ok ? 'fertig' : 'fehler', ende: Date.now(), fehler: d.text });
    werk.stand[d.schritt] = d.ok ? 'gut' : 'fehler';
    if (seite === 'werkstatt') zeichneSeite();
    ladeWerkstatt();
  });
  uhrwerk = setInterval(() => {
    if (werk.art === 'laeuft' && $('werkstand')) $('werkstand').textContent = werkstandText();
    if (z && z.lage === 'kein_netz' && z.sekunden > 1) { z.sekunden--; zeichneSeite(); }
  }, 1000);

  go().Einstellung().then((x) => { e = x; fenster.classList.toggle('ruhig', !x.bewegung); return go().Bereit(); }).then((x) => { if (!z) neuerZustand(x); });
})();
