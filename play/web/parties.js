/* Parties et réglages du jeu, partagés entre les appareils par le serveur (../sauvegardes.php).
   Lus et écrits dans le profil du moteur (FS). Sur le serveur, un nom est « p » + le chemin en hexadécimal, le contenu est compressé.
   localStorage.zhParties retient la version et l'empreinte communes à l'appareil et au serveur. Rien n'est jamais effacé du serveur. */
window.Parties = (() => {
  const U = '../sauvegardes.php?jeu=generals', VOULU = /^(Save\/[^/]+\.sav|[^/]+\.ini)$/i, EXCLU = /^(Options|SagePatch|Network|GameSpy)/i;
  const appareil = /iPhone/.test(navigator.userAgent) ? 'iPhone' : /Mac/.test(navigator.userAgent) && navigator.maxTouchPoints > 1 ? 'iPad' : /Android/.test(navigator.userAgent) ? 'Android' : /Windows/.test(navigator.userAgent) ? 'PC' : 'ordinateur';
  const enNom = c => 'p' + Array.from(new TextEncoder().encode(c), o => o.toString(16).padStart(2, '0')).join('');
  const enChemin = n => new TextDecoder().decode(Uint8Array.from(n.slice(1).match(/../g), h => parseInt(h, 16)));
  const connu = (() => { try { return JSON.parse(localStorage.zhParties) || {}; } catch { return {}; } })();
  const retenir = (nom, version, h) => { connu[nom] = { version, h }; try { localStorage.zhParties = JSON.stringify(connu); } catch {} };
  const passer = async (o, flux) => new Uint8Array(await new Response(new Blob([o]).stream().pipeThrough(flux)).arrayBuffer());
  const enB64 = o => { let s = ''; for (let i = 0; i < o.length; i += 32768) s += String.fromCharCode(...o.subarray(i, i + 32768)); return btoa(s); };
  const lireContenu = t => passer(Uint8Array.from(atob(t), c => c.charCodeAt(0)), new DecompressionStream('gzip'));
  const empreinte = async o => Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', o)), x => x.toString(16).padStart(2, '0')).join('');
  let FS = null, profil = '', depart = 0, vus = {}, occupe = false, retard = 0;

  async function serveur(suite, corps) {
    let r;
    try { r = await fetch(U + (suite || ''), { method: corps ? 'POST' : 'GET', cache: 'no-store', headers: corps ? { 'Content-Type': 'application/json', 'X-Jeux': '1' } : {}, body: corps && JSON.stringify(corps), signal: AbortSignal.timeout(20000) }); }
    catch { throw new Error('serveur injoignable'); }
    if (r.status === 401) throw new Error('accès refusé par le serveur');
    const j = await r.json().catch(() => null);
    if (r.status === 409) return { conflit: true };
    if (!r.ok || !j) throw new Error(j?.erreur || 'erreur du site');
    return j;
  }
  function locales() {
    const r = {};
    const voir = (d, c) => { for (const n of FS.readdir(profil + '/' + d)) { if (n === '.' || n === '..') continue; const e = c + n, s = FS.stat(profil + '/' + e); if (FS.isDir(s.mode)) { if (/^save$/i.test(n) && !c) voir(e, e + '/'); } else if (VOULU.test(e) && !EXCLU.test(e) && s.size && enNom(e).length <= 181) r[enNom(e)] = { chemin: profil + '/' + e, le: +s.mtime, taille: s.size }; } };
    voir('', ''); return r;
  }
  const octets = l => FS.readFile(l.chemin).slice();
  function ecrire(nom, o, le) {
    const c = enChemin(nom);
    if (!VOULU.test(c) || EXCLU.test(c) || c.includes('..')) throw new Error('nom de partie inattendu');
    const i = c.lastIndexOf('/'); if (i > 0) FS.mkdirTree(profil + '/' + c.slice(0, i));
    FS.writeFile(profil + '/' + c, o); FS.utime(profil + '/' + c, le, le);
  }
  async function envoyer(nom, o, le, version) {
    const r = await serveur('', { nom, contenu: enB64(await passer(o, new CompressionStream('gzip'))), le, appareil, version });
    if (!r.conflit) retenir(nom, r.version, await empreinte(o));
    return r;
  }
  // Avant le démarrage du moteur. Deux parties différentes sous le même numéro : les deux restent, celle d'ici change de numéro.
  async function ouvrir(fs, dossier) {
    FS = fs; profil = dossier;
    const { parties } = await serveur('&leger=1'), ici = locales(); delete parties.depart; let recues = 0;
    const libre = () => { let m = 0; for (const n of [...Object.keys(parties), ...Object.keys(locales())]) { const x = /(\d{8})\.sav$/i.exec(enChemin(n)); if (x) m = Math.max(m, +x[1]); } return String(m + 1).padStart(8, '0'); };
    for (const nom of new Set([...Object.keys(parties), ...Object.keys(ici)])) {
      const s = parties[nom], l = ici[nom], c = connu[nom];
      if (!l) { if (c?.version === s.version) continue; }   // effacée ici par le joueur
      else {
        const o = octets(l), h = await empreinte(o), change = h !== c?.h;
        if (!s) { await envoyer(nom, o, l.le, 0); continue; }
        if (s.version === c?.version) { if (change) await envoyer(nom, o, l.le, s.version); continue; }
        if (change) {
          const autre = await lireContenu((await serveur('&version=' + s.version)).contenu);
          if (await empreinte(autre) === h) { retenir(nom, s.version, h); continue; }
          if (/\.sav$/i.test(enChemin(nom))) { const n = enNom(enChemin(nom).replace(/[^/]+$/, libre() + '.sav')); ecrire(n, o, l.le); await envoyer(n, o, l.le, 0); }
          else if (l.le > s.le) { await envoyer(nom, o, l.le, s.version); continue; }
        }
      }
      const o = await lireContenu((await serveur('&version=' + s.version)).contenu);
      ecrire(nom, o, s.le); retenir(nom, s.version, await empreinte(o)); recues++;
    }
    vus = {}; for (const [n, l] of Object.entries(locales())) vus[n] = l.le + ':' + l.taille + '!';
    return recues;
  }
  // Pendant la partie : un fichier qui a changé puis n'a plus bougé est envoyé.
  async function surveiller(quitte) {
    if (!FS || occupe || (!quitte && Date.now() < retard)) return 0;
    occupe = true; let n = 0;
    try {
      for (const [nom, l] of Object.entries(locales())) {
        const m = l.le + ':' + l.taille; if (vus[nom] === m + '!') continue;
        if (vus[nom] !== m && !quitte) { vus[nom] = m; continue; }
        const o = octets(l);
        if (await empreinte(o) !== connu[nom]?.h) { const r = await envoyer(nom, o, l.le, connu[nom]?.version || 0); if (!r.conflit) n++; }   // conflit : réglé à la prochaine ouverture
        vus[nom] = m + '!';
      }
    } catch (x) { retard = Date.now() + 30000; throw x; } finally { occupe = false; }
    return n;
  }
  return {
    ouvrir, surveiller,
    async lireDepart() { try { const p = (await serveur('&leger=1')).parties.depart; if (!p) return null; depart = p.version; return JSON.parse(new TextDecoder().decode(await lireContenu((await serveur('&version=' + p.version)).contenu))); } catch { return null; } },
    async noterDepart(l) { try { const r = await serveur('', { nom: 'depart', contenu: enB64(await passer(new TextEncoder().encode(JSON.stringify(l)), new CompressionStream('gzip'))), le: Date.now(), appareil, version: depart }); if (r.version) depart = r.version; } catch {} },
  };
})();
