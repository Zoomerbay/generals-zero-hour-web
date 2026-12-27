/* Jouer en réseau, jusqu'à quatre. Le moteur croit parler à un relais (prise « /GeneralsXLan ») ; cette page le remplace par des liaisons directes : chaque navigateur est relié à tous les autres.
   ../salon.php ne sert qu'à se trouver : une place de 1 à 4, puis échange des adresses. Ensuite plus rien ne passe par le serveur.
   Trame du moteur : [2][adresse 4][port 2][contenu]. Trame entre appareils : [adresse de départ 4][port de départ 2][port d'arrivée 2][contenu]. */
window.Duo = (() => {
  const $ = i => document.getElementById(i), U = '../salon.php?jeu=generals', TOUS = 0xFFFFFFFF, ESSAI = 14000;
  const id = Array.from(crypto.getRandomValues(new Uint8Array(8)), x => x.toString(16).padStart(2, '0')).join('');
  const appareil = /iPhone/.test(navigator.userAgent) ? 'iPhone' : /Mac/.test(navigator.userAgent) ? (navigator.maxTouchPoints > 1 ? 'iPad' : 'Mac') : /Android/.test(navigator.userAgent) ? 'Android' : 'PC';
  const adresse = p => (0x0A000000 + p) >>> 0, pause = ms => new Promise(ok => setTimeout(ok, ms));
  let place = 0, nom = '', n = 0, passe = 0;   // passe : change à chaque « Se relier » ou « Annuler » ; les anciennes attentes s'arrêtent
  let relais = null, sansRelais = false; let loin = false, dejaRelie = false, enJeu = false, moteurLe = 0, cherche = false;
  let ecouter = () => {}, noter = () => {}, signaler = () => {};
  const prises = new Map(), liens = new Map();   // liens : place → { place, id, nom, appareil, pc, canal, tour, delai, rates, relie, vu, attente }

  // --- La prise du moteur ---
  function livrer(ip, port, vers, contenu) {
    const p = prises.get(vers); if (!p) return;
    const t = new Uint8Array(7 + contenu.length), v = new DataView(t.buffer);
    t[0] = 2; v.setUint32(1, ip); v.setUint16(5, port); t.set(contenu, 7); p.emettre('message', { data: t.buffer });
  }
  function partir(l, t) {
    if (l.canal?.readyState === 'open') { try { l.canal.send(t); return; } catch {} }
    if (!l.vu) return;
    l.attente.push(t); if (l.attente.length > 4000) l.attente.shift();   // coupure : gardé pour la reprise
  }
  class Prise {
    constructor() { this.e = {}; this.readyState = 0; this.port = 0; setTimeout(() => { if (this.readyState === 0) { this.readyState = 1; this.emettre('open', {}); } }); }
    addEventListener(q, f) { (this.e[q] ||= []).push(f); }
    emettre(q, x) { for (const f of this.e[q] || []) f(x); }
    send(b) {
      const o = b instanceof ArrayBuffer ? new Uint8Array(b) : b, v = new DataView(o.buffer, o.byteOffset, o.byteLength), ip = v.getUint32(1), port = v.getUint16(5);
      if (o[0] === 1) { this.port = port; prises.set(port, this); return; }
      if (o[0] !== 2) return;
      const contenu = o.subarray(7), moi = adresse(place);
      if (ip === moi) { if (port !== this.port) livrer(moi, this.port, port, contenu); return; }
      const vers = ip === TOUS ? [...liens.values()] : [liens.get(ip & 255)].filter(l => l && ip === adresse(l.place)); if (!vers.length) return;
      const t = new Uint8Array(8 + contenu.length), w = new DataView(t.buffer);
      w.setUint32(0, moi); w.setUint16(4, this.port); w.setUint16(6, port); t.set(contenu, 8); for (const l of vers) partir(l, t);
    }
    close() { if (this.readyState === 3) return; this.readyState = 3; if (prises.get(this.port) === this) prises.delete(this.port); setTimeout(() => this.emettre('close', {})); }
  }
  // Seulement une fois relié. Seul, le moteur garde son comportement d'avant.
  function brancher() {
    globalThis.generalsXLanVirtualIP = adresse(place); const Vraie = window.WebSocket; if (Vraie.duo) return;
    const F = function (u, p) { return /\/GeneralsXLan$/.test(u) ? new Prise() : p === undefined ? new Vraie(u) : new Vraie(u, p); };
    F.duo = true; F.prototype = Vraie.prototype; for (const [c, v] of [['CONNECTING', 0], ['OPEN', 1], ['CLOSING', 2], ['CLOSED', 3]]) F[c] = v;
    window.WebSocket = F;
  }

  // --- Le salon ---
  async function appel(action, plus, reste) {
    const r = await fetch(U, { method: 'POST', cache: 'no-store', keepalive: !!reste, headers: { 'Content-Type': 'application/json', 'X-Jeux': '1' }, body: JSON.stringify({ id, action, ...plus }), signal: reste ? undefined : AbortSignal.timeout(35000) });
    const j = await r.json().catch(() => null);
    if (!r.ok || !j) throw Object.assign(new Error(r.status === 401 ? 'Accès refusé par le serveur.' : r.status === 404 ? 'Le serveur n\'est pas à jour.' : j?.erreur || 'Le serveur ne répond pas (' + r.status + ').'), { code: r.status });
    return j;
  }
  const etat = (quoi, texte) => { noter('DUO ' + quoi + ' : ' + texte); ecouter(quoi, texte); };
  const relies = () => [...liens.values()].filter(l => l.relie), qui = l => l.nom + ' (' + l.appareil + ')', liste = t => t.length < 2 ? t.join('') : t.slice(0, -1).join(', ') + ' et ' + t.at(-1);
  function dire() {
    const oui = relies(), non = [...liens.values()].filter(l => !l.relie);
    if (oui.length) etat('relie', 'Relié à ' + liste(oui.map(qui)) + '.' + (non.length ? ' Liaison en cours avec ' + liste(non.map(qui)) + '…' : ''));
    else if (non.some(l => l.rates)) etat(loin || relais ? 'echec' : 'bloque', relais ? (sansRelais ? 'Votre relais ne répond pas depuis cet appareil. Les essais continuent.' : 'Le relais répond ici, mais la liaison ne passe pas encore. Les essais continuent.') : loin ? 'Cet autre chemin ne passe pas non plus pour l\'instant. Les essais continuent.' : 'Les appareils se sont trouvés, mais ne peuvent pas se parler directement.');
    else if (non.some(l => l.muets > 1)) etat('muet', liste(non.filter(l => l.muets > 1).map(qui)) + ' ne répond pas. Gardez la page ouverte et l\'écran allumé sur chaque appareil.');
    else if (non.length) etat('trouve', liste(non.map(qui)) + (non.length > 1 ? ' trouvés' : ' trouvé') + ', liaison en cours…');
    else etat('attente', 'En attente des autres appareils…');
  }
  function oublier(l) { clearTimeout(l.delai); const c = l.canal, p = l.pc; l.canal = l.pc = null; l.relie = false; if (c) c.onopen = c.onclose = c.onmessage = null; if (p) { p.onconnectionstatechange = p.ondatachannel = null; p.close(); } }

  function nouvelle(l, t) {
    oublier(l); l.tour = t;
    const p = l.pc = new RTCPeerConnection({ iceServers: [...(relais ? [relais] : []), ...(loin ? [{ urls: 'stun:stun.cloudflare.com:3478' }] : [])] });
    p.onconnectionstatechange = () => { noter('DUO ' + l.nom + ' ' + p.connectionState); if (p === l.pc && p.connectionState === 'failed') perdue(l); };
    return p;
  }
  function prendre(l, c) {
    l.canal = c; c.binaryType = 'arraybuffer';
    c.onopen = () => {
      l.pc.getStats().then(r => { for (const x of r.values()) if (x.type === 'candidate-pair' && x.nominated && x.state === 'succeeded') noter('DUO chemin avec ' + l.nom + ' : ' + r.get(x.localCandidateId)?.candidateType + ' - ' + r.get(x.remoteCandidateId)?.candidateType); }).catch(() => {});
      clearTimeout(l.delai); l.relie = true; l.rates = l.muets = 0; brancher(); for (const t of l.attente.splice(0)) partir(l, t);
      if (l.vu && enJeu) signaler('Liaison rétablie avec ' + l.nom); l.vu = dejaRelie = true; if (![...liens.values()].some(x => !x.relie)) taire(); dire();
    };
    c.onclose = () => { if (c === l.canal) perdue(l); };
    c.onmessage = ({ data }) => { const v = new DataView(data); if (data.byteLength >= 8) livrer(v.getUint32(0), v.getUint16(4), v.getUint16(6), new Uint8Array(data, 8)); };
  }
  // Toutes les adresses en une fois : une seule requête par appareil.
  const adresses = p => p.iceGatheringState === 'complete' ? 0 : new Promise(ok => {   // avec un relais : dès qu'il a répondu, 8 s au plus
    setTimeout(ok, relais ? 8000 : 3000); p.addEventListener('icegatheringstatechange', () => p.iceGatheringState === 'complete' && ok());
    if (relais) { const vu = () => / typ relay/.test(p.localDescription?.sdp) && setTimeout(ok, 400); p.addEventListener('icecandidate', vu); vu(); }
  });
  const genres = d => { const g = {}; for (const [, x, y] of (d?.sdp || '').matchAll(/^a=candidate:\S+ \d \w+ \d+ (\S+) \d+ typ (\w+)/gm)) { const k = y + (/\.local$/.test(x) ? ' masquée' : x.includes(':') ? ' v6' : ' v4'); g[k] = (g[k] || 0) + 1; } return Object.entries(g).map(([k, v]) => k + ' ×' + v).join(', ') || 'aucune'; };   // pour le journal : le genre des adresses, jamais les adresses
  function guetter(l, p) { clearTimeout(l.delai); l.delai = setTimeout(() => { if (p === l.pc && !l.relie) rate(l); }, ESSAI); }
  function rate(l) {
    if (l.pc?.remoteDescription) { l.rates++; l.muets = 0; dire(); } else if (l.pc && ++l.muets > 1) dire();
    if (place < l.place) proposer(l); else guetter(l, l.pc);
  }
  // La plus petite place propose, l'autre répond.
  async function proposer(l) {
    const t = 1 + Math.floor(Math.random() * 1e9), p = nouvelle(l, t); prendre(l, p.createDataChannel('jeu'));
    try {
      await p.setLocalDescription(); await adresses(p); if (p !== l.pc) return; sansRelais = !!relais && !/ typ relay/.test(p.localDescription.sdp); noter('DUO adresses d\'ici : ' + genres(p.localDescription));
      await appel('dire', { pour: l.id, mot: { offre: p.localDescription.sdp, tour: t, loin } });
    } catch (e) { noter('DUO ' + e.message); }
    if (p === l.pc && !l.relie) guetter(l, p);
  }
  async function entendre(l, m) {
    if (m.loin === true && !loin) { loin = true; l.rates = 0; dire(); }
    if (m.coupe) { if (place < l.place && m.coupe === l.tour) proposer(l); return; }   // l'autre a vu la coupure avant nous
    if (m.demande) { l.rates = 0; if (place < l.place && !l.relie) proposer(l); return; }
    if (m.offre && place > l.place) {
      const p = nouvelle(l, m.tour); p.ondatachannel = e => { if (p === l.pc) prendre(l, e.channel); };
      await p.setRemoteDescription({ type: 'offer', sdp: m.offre }); await p.setLocalDescription(); await adresses(p); if (p !== l.pc) return; sansRelais = !!relais && !/ typ relay/.test(p.localDescription.sdp); noter('DUO adresses d\'ici : ' + genres(p.localDescription) + ' ; de ' + l.nom + ' : ' + genres(p.remoteDescription));
      await appel('dire', { pour: l.id, mot: { reponse: p.localDescription.sdp, tour: m.tour } }); if (p === l.pc && !l.relie) guetter(l, p);
    } else if (m.reponse && place < l.place && m.tour === l.tour && l.pc?.signalingState === 'have-local-offer') { const p = l.pc; await p.setRemoteDescription({ type: 'answer', sdp: m.reponse }); noter('DUO adresses de ' + l.nom + ' : ' + genres(p.remoteDescription)); if (p === l.pc && !l.relie) guetter(l, p); }
  }
  // Met les liens d'accord avec le salon. Un lien établi reste, même si l'autre a quitté le salon.
  function accorder(autres) {
    let change = false;
    for (const l of [...liens.values()]) if (!l.relie && !l.vu && !autres.some(a => a.id === l.id)) { oublier(l); liens.delete(l.place); change = true; }
    for (const a of autres) {
      const x = liens.get(a.place); if (x?.id === a.id) { if (!x.relie && !x.pc && place < x.place) proposer(x); continue; }
      if (x) { if (x.relie) continue; oublier(x); }
      const l = { ...a, pc: null, canal: null, tour: 0, delai: 0, rates: 0, muets: 0, relie: false, vu: false, attente: [] }; liens.set(a.place, l); change = true;
      if (place < l.place) proposer(l);
    }
    if (change) dire();
  }
  // On reste au salon jusqu'au lancement du jeu, encore 10 minutes ensuite (un retardataire), et tant qu'une liaison est coupée.
  const manque = () => [...liens.values()].some(l => l.vu && !l.relie && l.coupe > Date.now() - 90000);
  async function chercher(k) {
    let entre = false, soucis = 0, connus = ''; const debut = Date.now(); cherche = true;
    while (k === passe) {
      if (enJeu ? Date.now() - moteurLe > 600000 && !manque() : !dejaRelie && Date.now() - debut > 900000) break;
      try {
        if (!entre) {
          const r = await appel('entrer', { nom, appareil, place }); if (k !== passe) return void (place || appel('sortir', {}).catch(() => {}));
          relais = r.relais || null; place = r.place; if (!dejaRelie) nom = r.nom; n = r.n; entre = true; if (!dejaRelie) dire();
          connus = r.autres.map(a => a.id).join(' '); accorder(r.autres);
        }
        const r = await appel('attendre', { depuis: n, autres: connus }); if (k !== passe) return; soucis = 0;
        connus = r.autres.map(a => a.id).join(' '); accorder(r.autres);
        for (const m of r.mots) { n = m.n; const l = [...liens.values()].find(x => x.id === m.de); if (l) entendre(l, m.mot).catch(e => noter('DUO ' + e.message)); }
      } catch (e) {
        if (k !== passe) return; noter('DUO ' + e.message);
        if (e.code === 410) { entre = false; await pause(500); continue; }
        if (++soucis > 4 || [401, 404, 409].includes(e.code)) { if (!dejaRelie) return arreter(e.code ? e.message : 'Le serveur ne répond pas.'); if (soucis > 20) break; }
        await pause(e.code === 429 ? 12000 : 3000);
      }
    }
    if (k !== passe) return; cherche = false; noter('DUO salon quitté');
    if (!dejaRelie) arreter('Personne n\'est venu. Réessayez quand les autres appareils sont prêts.');
  }
  function perdue(l) {
    const avant = l.relie; if (!avant && l.pc?.connectionState !== 'failed') return; if (!avant) { l.rates++; noter('DUO ' + l.nom + ' échec ' + l.rates + (loin ? ', autre chemin' : '')); oublier(l); dire(); return guetterVite(l); } oublier(l);
    l.coupe = Date.now(); if (enJeu) signaler('Liaison avec ' + l.nom + ' coupée, nouvelle tentative…'); dire();
    setTimeout(() => { if (!l.relie && liens.get(l.place) === l) { if (enJeu) signaler('Liaison perdue avec ' + l.nom + '.'); else { oublier(l); liens.delete(l.place); dire(); } } }, enJeu ? 90000 : 4000);
    if (!cherche) chercher(++passe); else if (place < l.place) l.delai = setTimeout(() => { if (!l.relie && liens.get(l.place) === l) proposer(l); }, 1500);
    if (place > l.place) appel('dire', { pour: l.id, mot: { coupe: l.tour } }).catch(e => noter('DUO ' + e.message));
  }
  // Les navigateurs cachent l'adresse locale de l'appareil derrière un nom que tous les wifis ne savent pas retrouver. Micro autorisé, ils donnent la vraie. Aucun son n'est envoyé ; le micro s'éteint dès que c'est relié.
  let micro = null; const taire = () => { micro?.getTracks().forEach(t => t.stop()); micro = null; };
  function reprendre() { for (const l of liens.values()) if (!l.relie) { l.rates = l.muets = 0; if (place < l.place) proposer(l); else appel('dire', { pour: l.id, mot: { loin, demande: true } }).catch(e => noter('DUO ' + e.message)); } dire(); }
  const guetterVite = l => { l.delai = setTimeout(() => { if (place < l.place) proposer(l); }, 2000); };   // l'autre attend la nouvelle proposition
  function arreter(texte) { const l = place; passe++; cherche = false; taire(); for (const x of liens.values()) oublier(x); liens.clear(); place = 0; dejaRelie = false; if (l) appel('sortir', {}, true).catch(() => {}); etat('arret', texte || ''); }
  addEventListener('pagehide', () => { if (place) appel('sortir', {}, true).catch(() => {}); });

  return {
    get relie() { return relies().length > 0; },
    outils(x) { ({ noter, signaler } = x); }, surEtat(f) { ecouter = f; },
    relier(x) { nom = x; place = 0; loin = false; dejaRelie = false; liens.clear(); chercher(++passe); },
    // Avec un service qui indique à chaque appareil son adresse internet.
    autrement() { loin = true; reprendre(); },
    async wifi() {
      const m = await navigator.mediaDevices.getUserMedia({ audio: true }); if (enJeu || ![...liens.values()].some(l => !l.relie)) return m.getTracks().forEach(t => t.stop());
      taire(); micro = m; noter('DUO micro autorisé'); reprendre();
    },
    annuler() { if (place || passe) arreter(''); },
    // Le nom affiché dans le jeu, dans son fichier de réglages réseau : chaque caractère sur deux octets.
    nommer(FS, profil) {
      if (!dejaRelie) return;
      const f = profil + '/Network.ini', o = x => /[0-9A-Za-z]/.test(String.fromCharCode(x)) && x < 128 ? String.fromCharCode(x) : '_' + x.toString(16).toUpperCase().padStart(2, '0');
      const l = FS.analyzePath(f).exists ? FS.readFile(f, { encoding: 'utf8' }).split(/\r?\n/).filter(x => x.trim() && !/^\s*UserName\s*=/.test(x)) : [];
      FS.writeFile(f, [...l, 'UserName = ' + Array.from({ length: nom.length }, (_, i) => o(nom.charCodeAt(i) & 255) + o(nom.charCodeAt(i) >> 8)).join('')].join('\n') + '\n');
    },
    // Onglet caché : le navigateur ralentit la page, ce qui figerait aussi l'autre joueur. Un minuteur à part la fait avancer.
    lancer(moteur) {
      enJeu = true; taire(); moteurLe = Date.now(); if (!dejaRelie) return;
      const w = new Worker(URL.createObjectURL(new Blob(['setInterval(() => postMessage(0), 16)'], { type: 'text/javascript' })));
      w.onmessage = () => { if (document.hidden && dejaRelie) try { moteur._GeneralsXPump(); } catch {} };
    },
  };
})();
