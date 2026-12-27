/* Garde le jeu dans le stockage privé du navigateur et le télécharge depuis le serveur, par blocs de 1 Mo.
   Tous les fichiers sont rangés à la suite dans « jeu.bin » ; « etat.json » dit où est chacun et quels blocs sont là.
   La page lit pendant que le moteur attend : elle demande un morceau, la réponse passe par la mémoire partagée. */
const BLOC = 1 << 20, LOT = 32 << 20;
const pause = ms => new Promise(ok => setTimeout(ok, ms));
const dire = m => postMessage(m);
let dossier, acces, sortie, signal, carte, unites = [], voulus = [], sale = false, etat;

const lireJson = async nom => { try { return JSON.parse(await (await (await dossier.getFileHandle(nom)).getFile()).text()); } catch { return null; } };
async function noter() {
  if (!sale) return; sale = false;
  acces.flush();
  etat.fichiers.forEach(f => { f.b = carte.slice(f.un, f.un + f.nb).join(''); });
  const a = await (await dossier.getFileHandle('etat.json', { create: true })).createSyncAccessHandle();
  try { a.truncate(0); a.write(new TextEncoder().encode(JSON.stringify(etat)), { at: 0 }); a.flush(); } finally { a.close(); }
}
function poser(b, octets) {
  if (carte[b]) return;
  const u = unites[b];
  if (acces.write(octets, { at: u.ou }) !== octets.length) throw new DOMException('', 'QuotaExceededError');
  Atomics.store(carte, b, 1); sale = true;
}

const passees = [];
async function demander(lot) {
  for (;;) {   // quelques requêtes par seconde au plus
    const t = Date.now(); while (passees.length && t - passees[0] > 60000) passees.shift();
    if (passees.length < 300) { passees.push(t); break; }
    await pause(1000);
  }
  const r = await fetch('paquet.php', { method: 'POST', cache: 'no-store', body: JSON.stringify(lot.map(b => { const u = unites[b]; return [u.f.nom, u.i * BLOC, u.n]; })) });
  if (!r.ok || !/octet-stream/.test(r.headers.get('content-type'))) throw Object.assign(new Error(r.status === 401 ? 'accès refusé par le serveur' : 'erreur ' + r.status), { statut: r.status });
  const l = r.body.getReader(); let t = new Uint8Array(0);
  const prendre = async n => {
    const s = new Uint8Array(n);
    for (let k = 0; k < n;) {
      while (!t.length) { const { done, value } = await l.read(); if (done) throw new Error('envoi interrompu'); t = value; }
      const x = t.subarray(0, n - k); s.set(x, k); k += x.length; t = t.subarray(x.length);
    }
    return s;
  };
  for (const b of lot) {
    const { f, n } = unites[b];
    if (new DataView((await prendre(4)).buffer).getUint32(0, true) !== n) throw Object.assign(new Error(f.nom + ' a changé sur le serveur, rechargez la page'), { statut: 400 });
    poser(b, await prendre(n));
  }
}

async function preparer({ depart, partage }) {
  await new Promise((ok, non) => navigator.locks.request('heure-h', { signal: AbortSignal.timeout(4000) }, () => { ok(); return new Promise(() => {}); }).catch(() => non(new Error('le jeu est ouvert dans un autre onglet'))));
  const r = await fetch('liste.php', { cache: 'no-store' });
  if (!r.ok) throw new Error(r.status === 401 ? 'accès refusé par le serveur' : 'liste du jeu refusée (erreur ' + r.status + ')');
  // ni programmes, ni vidéos : le moteur n'en a pas l'usage
  const liste = (await r.json()).filter(([n]) => !/^(Manuals|MSS|RedistInstallers)\//i.test(n) && !/\.(exe|dll|bik|pdf|ico|lnk|url|filepart|html?|txt)$/i.test(n));
  if (!liste.some(([n]) => /^INIZH\.big$/i.test(n))) throw new Error('INIZH.big est introuvable dans le dossier du jeu');
  if (!liste.some(([n]) => /^ZH_Generals\/.*\.big$/i.test(n))) throw new Error('le dossier ZH_Generals manque dans le dossier du jeu ou est vide');

  dossier = await (await navigator.storage.getDirectory()).getDirectoryHandle('heureh', { create: true });
  acces = await (await dossier.getFileHandle('jeu.bin', { create: true })).createSyncAccessHandle();
  let avant = await lireJson('etat.json'); if (!Array.isArray(avant?.fichiers)) avant = { fin: 0, fichiers: [] };
  const connus = new Map(avant.fichiers.map(f => [f.nom, f])), pareil = (f, t, m) => f && f.taille === t && f.mtime === m;
  const garde = liste.reduce((s, [n, t, m]) => s + (pareil(connus.get(n), t, m) ? t : 0), 0);
  if (avant.fin - garde > 600e6) { connus.clear(); avant.fin = 0; }   // trop de place perdue par d'anciens fichiers
  if (!avant.fin) acces.truncate(0);
  etat = { fin: avant.fin, fichiers: [] }; let un = 0, total = 0;
  for (const [nom, taille, mtime] of liste) {
    const c = connus.get(nom), nb = Math.ceil(taille / BLOC), f = pareil(c, taille, mtime) ? { ...c } : { nom, taille, mtime, base: etat.fin, b: '' };
    if (!f.b && nb) etat.fin += taille;
    f.un = un; f.nb = nb; un += nb; total += taille; etat.fichiers.push(f);
    for (let i = 0; i < nb; i++) unites.push({ f, i, n: Math.min(BLOC, taille - i * BLOC), ou: f.base + i * BLOC });
  }
  carte = new Uint8Array(new SharedArrayBuffer(Math.max(1, un)));
  for (const f of etat.fichiers) for (let i = 0; i < f.b.length; i++) carte[f.un + i] = +f.b[i];
  sale = true; await noter();
  signal = new Int32Array(partage, 0, 2); sortie = new Uint8Array(partage, 8);
  const reste = l => l.reduce((s, b) => s + (carte[b] ? 0 : unites[b].n), 0), tous = unites.map((_, b) => b);
  const e = await navigator.storage.estimate().catch(() => ({}));
  if (e.quota && reste(tous) + 100e6 > e.quota - e.usage) throw new Error('pas assez de place : il faut ' + Math.ceil(reste(tous) / 1e6 + 100) + ' Mo, il reste ' + Math.floor((e.quota - e.usage) / 1e6) + ' Mo');

  // Indispensable : ce qu'une vraie partie a lu, sinon tout sauf les sons et la musique.
  const son = f => /audio|music|speech/i.test(f.nom), parNom = new Map(etat.fichiers.map(f => [f.nom.toLowerCase(), f]));
  let essentiels = [];
  if (Array.isArray(depart)) for (const [n, l] of depart) { const f = parNom.get(String(n).toLowerCase()); if (f && Array.isArray(l)) for (const i of l) if (Number.isInteger(i) && i >= 0 && i < f.nb) essentiels.push(f.un + i); }
  if (essentiels.length < 20) essentiels = tous.filter(b => !son(unites[b].f));
  const ordre = [...new Set([...essentiels, ...tous.filter(b => !son(unites[b].f)), ...tous])], poids = essentiels.reduce((s, b) => s + unites[b].n, 0);
  dire({ table: etat.fichiers.map(f => [f.nom, f.taille, f.base, f.un, f.nb]), carte: carte.buffer });

  let pret = false, fini = false;
  const bilan = () => { const m = reste(essentiels); dire({ manque: m, poids, recu: total - reste(tous), total }); if (!m && !pret) { pret = true; dire({ pret: true }); } };
  bilan();
  const horloge = setInterval(() => { bilan(); if (fini) clearInterval(horloge); }, 400);
  setInterval(() => noter().catch(() => {}), 5000);
  for (let essai = 0, d = 0; ;) {
    const lot = []; let o = 0;
    for (const b of voulus.splice(0)) if (!carte[b] && !lot.includes(b)) { lot.push(b); o += unites[b].n; }
    while (d < ordre.length && carte[ordre[d]]) d++;
    for (let k = d; k < ordre.length && o < LOT && lot.length < 900; k++) if (!carte[ordre[k]] && !lot.includes(ordre[k])) { lot.push(ordre[k]); o += unites[ordre[k]].n; }
    if (!lot.length) break;
    try { await demander(lot); if (essai) dire({ souci: '' }); essai = 0; }
    catch (x) {
      if (x.name === 'QuotaExceededError') throw new Error('il n\'y a plus de place sur cet appareil');
      if ([400, 401, 403, 404].includes(x.statut)) throw x;
      const limite = x.statut === 429 || x.statut === 503;
      dire({ souci: limite ? 'L\'hébergeur limite les téléchargements. Reprise automatique…' : 'Connexion interrompue. Reprise automatique…' });
      await pause(limite ? 30000 : [1000, 3000, 8000, 15000, 30000][Math.min(essai++, 4)]);
    }
  }
  fini = true; await noter(); bilan(); dire({ complet: true });
}

onmessage = async ({ data: d }) => {
  if (d.lire) {
    const [ou, n] = d.lire;
    try { signal[1] = acces.read(sortie.subarray(0, n), { at: ou }); Atomics.store(signal, 0, 1); } catch { Atomics.store(signal, 0, 2); }
  } else if (d.poser) { try { d.poser.forEach(([b, o]) => poser(b, o)); } catch {} }
  else if (d.voulus) voulus.push(...d.voulus);
  else if (d.noter) { await noter().catch(() => {}); dire({ note: true }); }
  else if (d.supprimer) {
    try { acces?.close(); acces = null; await (await navigator.storage.getDirectory()).removeEntry('heureh', { recursive: true }); } catch {}
    dire({ supprime: true });
  } else if (d.preparer) preparer(d.preparer).catch(x => dire({ erreur: x.message || String(x) }));
};
