/* La carte tactique : un téléphone montre la partie d'un ordinateur et lui donne des ordres.
   Les deux se trouvent par ../salon.php (« generals-carte »), puis se parlent directement ; rien de la partie ne passe par le serveur.
   Ordinateur → téléphone : O (objets), T (terrain), B (brouillard), S (survie). Téléphone → ordinateur : [ordre, x, y, texte], voir GeneralsXMapOrder. */
window.Carte = (() => {
  const U = '../salon.php?jeu=generals-carte', ESSAI = 14000, pause = ms => new Promise(ok => setTimeout(ok, ms));
  const id = Array.from(crypto.getRandomValues(new Uint8Array(8)), x => x.toString(16).padStart(2, '0')).join('');
  let passe = 0, voulu = false, pc = null, canal = null, relais = null, loin = false, noter = () => {}, dedans = false;
  let surOuvert = () => {}, surFerme = () => {}, surMessage = () => {};
  async function appel(action, plus, reste) {
    const r = await fetch(U, { method: 'POST', cache: 'no-store', keepalive: !!reste, headers: { 'Content-Type': 'application/json', 'X-Jeux': '1' }, body: JSON.stringify({ id, action, ...plus }), signal: reste ? undefined : AbortSignal.timeout(35000) });
    const j = await r.json().catch(() => null);
    if (!r.ok || !j) throw Object.assign(new Error(r.status === 401 ? 'Accès refusé par le serveur.' : j?.erreur || 'Le serveur ne répond pas (' + r.status + ').'), { code: r.status });
    return j;
  }
  // Reste au salon jusqu'à ce que « passe » change.
  async function salon(moi, surListe, surMot, surSouci) {
    const k = ++passe; let n = 0, connus = '', soucis = 0; dedans = false;
    while (k === passe) {
      try {
        let r;
        if (!dedans) { r = await appel('entrer', moi); if (k !== passe) return; dedans = true; n = r.n; relais = r.relais || null; r.mots = []; }
        else r = await appel('attendre', { depuis: n, autres: connus });
        if (k !== passe) return; soucis = 0; connus = r.autres.map(a => a.id).join(' '); surListe(r.autres);
        for (const m of r.mots) { n = m.n; Promise.resolve(surMot(m)).catch(e => noter('CARTE ' + e.message)); }
      } catch (e) {
        if (k !== passe) return; noter('CARTE ' + e.message); if (e.code === 410) { dedans = false; await pause(500); continue; }
        if (e.code === 401 || e.code === 400 || ++soucis > 6) { passe++; return surSouci(e.code === 400 ? 'Le serveur n\'est pas à jour.' : e.message); }
        await pause(e.code === 429 ? 12000 : 3000);
      }
    }
  }
  const quitterSalon = () => { passe++; if (dedans) { dedans = false; appel('sortir', {}, true).catch(() => {}); } };
  addEventListener('pagehide', quitterSalon);
  function lacher() { const p = pc, c = canal; pc = canal = null; if (c) c.onopen = c.onclose = c.onmessage = null; if (p) { p.onconnectionstatechange = p.ondatachannel = null; p.close(); } }
  function nouvelle() {
    lacher(); const p = pc = new RTCPeerConnection({ iceServers: [...(relais ? [relais] : []), ...(loin ? [{ urls: 'stun:stun.cloudflare.com:3478' }] : [])] });
    p.onconnectionstatechange = () => { noter('CARTE ' + p.connectionState); if (p === pc && p.connectionState === 'failed') { lacher(); surFerme(); } };
    return p;
  }
  function prendre(c) {
    canal = c; let suite = '';
    c.onopen = () => { quitterSalon(); surOuvert(); };
    c.onclose = () => { if (c === canal) { lacher(); surFerme(); } };
    c.onmessage = ({ data }) => { if (typeof data !== 'string') return; suite += data.slice(1); if (data[0] === '+') return; const t = suite; suite = ''; surMessage(t); };
  }
  const adresses = p => p.iceGatheringState === 'complete' ? 0 : new Promise(ok => { setTimeout(ok, relais ? 6000 : 3000); p.addEventListener('icegatheringstatechange', () => p.iceGatheringState === 'complete' && ok()); });
  // Un message long part en morceaux : « + » s'il y a une suite, « . » sinon.
  function envoyer(t) {
    if (canal?.readyState !== 'open') return false; const L = 15000;
    for (let i = 0; i === 0 || i < t.length; i += L) canal.send((i + L < t.length ? '+' : '.') + t.slice(i, i + L)); return true;
  }

  // --- Sur l'ordinateur ---
  let M = null, etat = () => {}, survie = () => [], vue = () => [], monNom = '', horloge = 0, limite = 0;
  function ecouter() {
    clearTimeout(limite); limite = setTimeout(() => { if (canal?.readyState !== 'open') arreter(); }, 15 * 60000); etat('attente');
    salon({ nom: monNom, appareil: 'Ordinateur' }, () => {}, async m => {
      if (!m.mot.offre) return; loin = !!m.mot.loin;
      const p = nouvelle(); p.ondatachannel = e => { if (p === pc) prendre(e.channel); };
      await p.setRemoteDescription({ type: 'offer', sdp: m.mot.offre }); await p.setLocalDescription(); await adresses(p); if (p !== pc) return;
      await appel('dire', { pour: m.de, mot: { reponse: p.localDescription.sdp, tour: m.mot.tour } });
    }, t => { noter('CARTE ' + t); arreter(); });
  }
  function arreter() { voulu = false; clearTimeout(limite); clearInterval(horloge); quitterSalon(); lacher(); etat('arret'); }
  const lireCarte = q => M.ccall('GeneralsXMap', 'string', ['number'], [q]);
  function diffuser() {
    let pas = -1, radar = false, tour = 0, s0 = ''; clearInterval(horloge);
    horloge = setInterval(() => {
      if (canal?.readyState !== 'open' || canal.bufferedAmount > 100000) return;
      try {
        const o = lireCarte(0), e = o.split('\n', 1)[0].split(' '), n = o ? +e[2] : -1, r = e[4] === '1';
        if (r && (!radar || pas < 0 || n < pas)) { envoyer('T' + lireCarte(1)); tour = 0; }
        pas = n; radar = r; envoyer('O' + o); if (r && tour++ % 4 === 0) envoyer('B' + lireCarte(2));
        const s = JSON.stringify([...survie(), ...vue()]); if (s !== s0) envoyer('S' + (s0 = s));
      } catch (e) { noter('CARTE ' + e.message); clearInterval(horloge); }
    }, 250);
  }
  function obeir(t) {
    let x; try { x = JSON.parse(t); } catch { return; }
    if (!Array.isArray(x) || !x.slice(0, 3).every(Number.isInteger)) return; const [o, a, b, c] = x;
    if (o === 20) return void M._GeneralsXTouchCommand(4);   // Survie
    if (o === 21 || o === 22) return void M._GeneralsXTouchCommand(o - 16);   // vue de l'unité : 5 entrer ou changer, 6 quitter
    if (o >= 1 && o <= 10) M.ccall('GeneralsXMapOrder', null, ['number', 'number', 'number', 'string'], [o, a, b, typeof c === 'string' && /^[\d ]{0,6000}$/.test(c) ? c : '']);
  }

  // --- Sur le téléphone ---
  let garde = 0;
  return {
    get actif() { return voulu; }, envoyer, arreter,
    ordinateur(moteur, x) { M = moteur; ({ noter, etat, survie, vue } = x); surMessage = obeir; surOuvert = () => { clearTimeout(limite); etat('relie'); diffuser(); }; surFerme = () => { clearInterval(horloge); if (voulu) ecouter(); }; etat('arret'); },
    attendre(nom) { voulu = true; monNom = nom || 'PC'; ecouter(); },
    // x : liste(ordinateurs), etat(quoi, texte), message(texte)
    telephone(x) {
      let choisi = null, tour = 0, rates = 0, ouvert = false; surMessage = x.message;
      surOuvert = () => { clearTimeout(garde); rates = 0; ouvert = true; x.etat('relie', ''); };
      const chercher = () => { clearTimeout(garde); salon({ nom: 'Carte', appareil: 'Téléphone' }, l => {
        const pcs = l.filter(a => a.appareil === 'Ordinateur'); x.liste(pcs);
        const meme = pcs.find(a => a.id === choisi); if (meme && !pc) proposer(meme); else if (!choisi && pcs.length === 1) { choisi = pcs[0].id; proposer(pcs[0]); }
      }, async m => { if (m.mot.reponse && m.mot.tour === tour && pc?.signalingState === 'have-local-offer') await pc.setRemoteDescription({ type: 'answer', sdp: m.mot.reponse }); }, t => x.etat('arret', t)); };
      async function proposer(a) {
        const p = nouvelle(), t = tour = 1 + Math.floor(Math.random() * 1e9); x.etat('liaison', a.nom); prendre(p.createDataChannel('carte'));
        clearTimeout(garde); garde = setTimeout(() => { if (p === pc && canal?.readyState !== 'open') rate(a); }, ESSAI);
        try { await p.setLocalDescription(); await adresses(p); if (p === pc) await appel('dire', { pour: a.id, mot: { offre: p.localDescription.sdp, tour: t, loin } }); } catch (e) { noter('CARTE ' + e.message); }
      }
      const rate = a => { lacher(); x.etat(++rates > 1 && !loin ? 'bloque' : 'liaison', a.nom); proposer(a); };
      surFerme = () => { if (ouvert) { ouvert = false; x.etat('coupe', ''); chercher(); } };   // sinon, « garde » relance l'essai
      return { chercher, choisir(a) { choisi = a.id; rates = 0; proposer(a); }, autrement(a) { loin = true; rates = 0; if (a) proposer(a); } };
    },
  };
})();
