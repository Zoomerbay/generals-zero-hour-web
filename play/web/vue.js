/* Vue de l'unité : derrière elle ou à son bord, la conduire et tirer. Le moteur fait tout (W3DView.cpp, SDL3GameEngine.cpp).
   Moteur._GeneralsXUnitView(0) : 0 vue normale, 1 à bord, 2 derrière ; (1) : 0 rien de choisi, 1 soldat, 2 véhicule, 3 avion ; (2) : 1 si on peut la conduire, 2 un avion (il décolle, avance seul, et rentre quand on tire vers soi).
   (3) : hélicoptère, 1 à 101 selon sa hauteur, sinon 0.
   _GeneralsXDriveActions() : ce qu'elle peut faire autour d'elle, un bit par action (enum DriveAction de Patrol.h) ; _GeneralsXDriveAct(n) : le faire.
   _GeneralsXAim(n, x, y) : cible (0 : état ; 1 : suivante ; 3 à 6 : gauche, droite, haut, bas ; 7 : à cet endroit) ; GeneralsXAmmo() : armes et munitions ; _GeneralsXAmmoPick(n) : cette arme, -1 : automatique.
   Regarder autour : clic droit maintenu, stick droit, un doigt sur l'image ; R ou appui sur le stick droit : devant soi.
   Ordinateur : ZQSD, Espace pour tirer, flèches pour changer de cible, X pour changer d'arme, E et A pour la hauteur, ou la manette. Téléphone : le manche, « Tirer », les deux flèches. */
window.Vue = (() => {
  const $ = id => document.getElementById(id), lire = () => M?._GeneralsXUnitView ? [M._GeneralsXUnitView(0), M._GeneralsXUnitView(1)] : [0, 0];
  const dire = (vue, sorte) => vue === 2 ? (sorte === 1 ? 'Vue de près' : 'Vue à bord') : vue === 1 ? 'Vue de derrière' : ['', 'Vue du soldat', 'Vue du véhicule', 'Vue de l\'avion'][sorte] || '';
  let M = null, dedans = false, conduit = false, vole = false, aide = [0, 0, 0], signaler = () => {};
  const ACTIONS = ['', 'Ravitailler', 'Livrer', 'Se réparer', 'Se soigner', 'Entrer', 'Réparer', 'Construire', 'Capturer', 'Faire descendre', 'Sortir'];
  const CLES = ['KeyF', 'KeyG', 'KeyH'], ORDRE = [10, 1, 2, 8, 7, 6, 5, 9, 3, 4]; let offertes = [], armes = [], dites = '', prevenu = 0;
  function agir(i) {
    const n = offertes[i], b = $('actions').children[i]; if (!n || !M._GeneralsXDriveAct(n)) return;
    b.classList.add('on'); setTimeout(() => b.classList.remove('on'), 350);
  }
  function voirActions() {
    const bits = dedans ? M._GeneralsXDriveActions?.() || 0 : 0, l = ORDRE.filter(n => bits >> n & 1).slice(0, 3), d = $('actions'); d.hidden = !l.length;
    if (l.join() === offertes.join()) return; offertes = l;
    d.replaceChildren(...l.map((n, i) => { const b = document.createElement('button'), k = document.createElement('kbd'); k.textContent = 'FGH'[i]; b.append(k, ACTIONS[n]); b.tabIndex = -1; b.onmousedown = e => e.preventDefault(); b.onclick = () => agir(i); return b; }));
  }
  // Armes de l'unité : munitions restantes ; toucher une arme n'utilise qu'elle, la toucher encore rend le choix au jeu.
  const NOM = [[/bomb|napalm/i, 'Bombes'], [/rocket/i, 'Roquettes'], [/missile|tow|hellfire|stinger/i, 'Missiles'], [/gatt?ling|minigun|machine|rifle/i, 'Mitrailleuse'], [/laser/i, 'Laser'], [/flame|fire/i, 'Flammes'], [/toxin|poison/i, 'Toxines'], [/gun|cannon|20mm|vulcan/i, 'Canon']];
  function lireArmes() {
    if (!conduit || !M.ccall || !M._GeneralsXAmmo) return [];
    const lu = M.ccall('GeneralsXAmmo', 'string', [], []); if (typeof lu !== 'string') return [];
    return lu.split(';').filter(Boolean).map(t => { const [n, nom, reste, plein, pret, choix] = t.split(','); return { n: +n, nom: (NOM.find(([r]) => r.test(nom)) || [0, 'Arme'])[1], reste: +reste, plein: +plein, pret: +pret, choix: +choix }; });
  }
  function voirArmes() {
    armes = lireArmes(); const d = $('munitions'), k = JSON.stringify(armes); d.hidden = !armes.length; if (k === dites) return; dites = k;
    while (d.children.length > armes.length) d.lastChild.remove();
    armes.forEach((a, i) => {
      let b = d.children[i]; if (!b) { b = document.createElement('button'); b.tabIndex = -1; b.append(document.createElement('span'), document.createElement('b')); b.onmousedown = e => e.preventDefault(); b.onclick = () => choisir(armes[i]?.choix === 2 ? -1 : armes[i]?.n ?? -1); d.append(b); }
      const vide = a.plein > 0 && !a.reste; b.children[0].textContent = a.nom; b.children[1].textContent = !a.plein ? '∞' : vide && a.pret > 0 && a.pret < 100 ? a.pret + ' %' : a.reste + '/' + a.plein;
      b.classList.toggle('sert', a.choix > 0); b.classList.toggle('peu', a.plein > 0 && a.reste <= a.plein / 4); b.setAttribute('aria-pressed', a.choix === 2);
    });
  }
  function choisir(n) { M._GeneralsXAmmoPick?.(n); setTimeout(voirArmes, 150); }
  // automatique, puis chaque arme, puis automatique
  function changerArme() { if (armes.length < 2) return; const i = armes.findIndex(a => a.choix === 2), a = armes[i + 1]; choisir(a ? a.n : -1); signaler(a ? a.nom : 'Arme automatique', 1500); }
  const vise = () => conduit && M._GeneralsXAim ? M._GeneralsXAim(0, 0, 0) : -1;
  const RAISON = { 2: 'Tournez-vous vers la cible', 3: 'Trop près de la cible', 4: 'Trop loin : approchez', 5: 'Plus de munitions : rentrez recharger' };
  function voirCible() {
    const e = vise(); $('cible').hidden = e < 0; const r = RAISON[e & 15];
    if (e > 0 && r && (tir || tenues.has('Space') || manette[4]) && performance.now() - prevenu > 4000) { prevenu = performance.now(); signaler(r, 1800); }
  }
  function voir() {
    const [v, s] = lire(), sorte = v ? M._GeneralsXUnitView(2) : 0, [un, deux] = $('vue').children, t = dire(v, s), avant = conduit, y = dedans;
    $('vue').hidden = !t; deux.hidden = !v; if (t && un.textContent !== t) un.textContent = t;
    dedans = !!v; conduit = !!sorte; $('scene').classList.toggle('embarque', !!v);
    $('conduite').hidden = !conduit || !Doigt.tactile();
    voirActions(); voirArmes(); voirCible(); window.Cockpit?.voir(v === 1);
    const volait = vole; vole = conduit && !!M._GeneralsXUnitView(3); $('hauteur').hidden = !vole;
    if ((avant && !conduit) || (y && !dedans)) toutLacher(); else if (volait && !vole) { hauteur = 0; envoyer(); }
    if (sorte === 2 && !avant && aide[2]++ < 2) signaler(Doigt.tactile() ? 'Manche en haut : décoller, puis il avance seul · côtés : tourner · en bas : rentrer se poser' : 'Z : décoller, puis il avance seul · Q D : tourner · Espace : attaquer devant · S : rentrer se poser', 7000);
    else if (conduit && !avant && !Doigt.tactile() && aide[+vole]++ < 2) signaler(vole ? 'Z Q S D : piloter · E : monter · A : descendre · Espace : tirer · flèches : changer de cible · X : changer d\'arme · F : action · clic droit maintenu : regarder autour' : 'Z Q S D : conduire · S : demi-tour · Espace : tirer · flèches : changer de cible · F : action · clic droit maintenu : regarder autour · R : devant', 7000);
  }

  // Trois commandes possibles, réunies : clavier, manche à l'écran, manette.
  const TOUCHES = { KeyW: [0, 1], KeyS: [0, -1], KeyA: [-1, 0], KeyD: [1, 0], ArrowUp: null, ArrowDown: null, ArrowLeft: null, ArrowRight: null, KeyR: null, KeyX: null, Space: null, KeyE: null, KeyQ: null, KeyF: null, KeyG: null, KeyH: null };
  const tenues = new Set(); let manche = [0, 0], tir = false, hauteur = 0, manette = [0, 0, 0, 0, false, 0], dit = '', regard = '';
  function envoyer() {
    if (!M) return; let [x, y] = manche;
    for (const k of tenues) if (TOUCHES[k]) { x += TOUCHES[k][0]; y += TOUCHES[k][1]; }
    x += manette[0]; y += manette[1]; const n = Math.max(1, Math.hypot(x, y)), feu = tir || tenues.has('Space') || manette[4];
    const h = vole ? Math.sign(hauteur + manette[5] + tenues.has('KeyE') - tenues.has('KeyQ')) : 0;
    const m = conduit ? [(x / n).toFixed(2), (y / n).toFixed(2), +feu, h].join() : '0.00,0.00,0,0'; if (m === dit) return; dit = m;
    const [a, b, f, k] = m.split(',').map(Number); M._GeneralsXDriveClimb?.(k); M._GeneralsXDrive(a, b); M._GeneralsXDriveFire(f); window.Cockpit?.tirer(f);
  }
  // tourner la tête aux flèches ou au stick droit
  function regarder() {
    const n = k => +tenues.has(k), b = v => Math.max(-1, Math.min(1, v)), x = b(manette[2] + n('ArrowRight') - n('ArrowLeft')), y = b(manette[3] + n('ArrowDown') - n('ArrowUp'));
    const r = x.toFixed(2) + ',' + y.toFixed(2); if (M && r !== regard) { regard = r; M._GeneralsXTouchScroll(x, y); }
  }
  // à la souris : clic droit maintenu ; sans bouger, il reste un clic droit du jeu
  let tete = null, doigtVise = null;
  function brancherSouris() {
    const c = $('canvas'), DEGRES = .12, ici = e => { const r = c.getBoundingClientRect(); return [Math.round((e.clientX - r.left) / r.width * M._GeneralsXTouchWidth()), Math.round((e.clientY - r.top) / r.height * M._GeneralsXTouchHeight())]; };
    const arreter = e => { e.preventDefault(); e.stopImmediatePropagation(); };
    addEventListener('pointerdown', e => {
      if (e.pointerType === 'touch') { doigtVise = dedans && e.isPrimary && e.target === c ? { id: e.pointerId, x: e.clientX, y: e.clientY, t: e.timeStamp } : null; return; }
      // clic gauche sur un ennemi : il devient la cible, et le jeu ne reçoit pas ce clic
      if (conduit && e.button === 0 && e.target === c && M._GeneralsXTouchZone(...ici(e)) === 1 && M._GeneralsXAim?.(7, ...ici(e))) { arreter(e); tete = { id: e.pointerId, gauche: true }; return; }
      if (!dedans || e.button !== 2 || e.target !== c || M._GeneralsXTouchZone(...ici(e)) !== 1) return;
      arreter(e); tete = { id: e.pointerId, x: e.clientX, y: e.clientY, loin: 0 }; try { c.setPointerCapture(e.pointerId); } catch {}
    }, true);
    addEventListener('pointermove', e => {
      if (!tete || e.pointerId !== tete.id) return; if (tete.gauche) { if (e.buttons & 1) arreter(e); else tete = null; return; } if (!(e.buttons & 2)) { tete = null; return; } arreter(e); const x = e.clientX - tete.x, y = e.clientY - tete.y; tete.x = e.clientX; tete.y = e.clientY; tete.loin += Math.hypot(x, y);
      if (tete.loin > 4 && (x || y)) M._GeneralsXLook?.(x * DEGRES, -y * DEGRES);
    }, true);
    addEventListener('pointerup', e => {
      const d = doigtVise; doigtVise = null; if (!d || e.pointerId !== d.id || !conduit || e.timeStamp - d.t > 350 || Math.hypot(e.clientX - d.x, e.clientY - d.y) > 10 || M._GeneralsXTouchZone(...ici(e)) !== 1 || !M._GeneralsXAim?.(7, ...ici(e))) return;
      arreter(e); c.dispatchEvent(new PointerEvent('pointercancel', { pointerId: e.pointerId, pointerType: 'touch', bubbles: true }));
    }, true);
    addEventListener('pointerup', e => { if (tete?.gauche && e.pointerId === tete.id) { arreter(e); setTimeout(() => { tete = null; }); return; } if (!tete || e.pointerId !== tete.id || e.button !== 2) return; arreter(e); if (tete.loin <= 4) { const p = ici(e); for (const n of [0, 1, 2]) M._GeneralsXTouchPointer(n, ...p, 2, 1); } setTimeout(() => { tete = null; }); }, true);
    for (const n of ['mousedown', 'mousemove', 'mouseup', 'contextmenu']) addEventListener(n, e => { if (tete) arreter(e); }, true);
  }
  function toutLacher() { tete = null;  tenues.clear(); manche = [0, 0]; tir = false; hauteur = 0; manette = [0, 0, 0, 0, false, 0]; $('manche').firstElementChild.style.transform = ''; for (const b of [$('tirer'), ...$('hauteur').children]) b.classList.remove('on'); envoyer(); regarder(); }
  const FLECHES = { ArrowLeft: 3, ArrowRight: 4, ArrowUp: 5, ArrowDown: 6 };
  function touche(e) {
    // dans cette vue, aucune de ces touches ne va au jeu : Q y choisirait toute l'armée
    if (!(e.code in TOUCHES) || e.ctrlKey || e.altKey || e.metaKey) return;
    if (e.type === 'keyup' ? !tenues.has(e.code) : !dedans || M._GeneralsXTouchWantsText()) return;
    e.preventDefault(); e.stopImmediatePropagation();
    if (e.type === 'keydown' && e.code in FLECHES && vise() >= 0) { if (!e.repeat) M._GeneralsXAim(FLECHES[e.code], 0, 0); return; }
    if (e.code === 'KeyX') { if (e.type === 'keydown' && !tenues.has('KeyX')) changerArme(); }
    if (e.type === 'keyup') tenues.delete(e.code); else { if (!tenues.has(e.code) && CLES.includes(e.code)) agir(CLES.indexOf(e.code)); if (e.code === 'KeyR') M._GeneralsXLook?.(0, 0); tenues.add(e.code); } envoyer(); regarder();
  }
  let bas = [false, false, false], croix = {};
  function lireManette() {
    if (!dedans) return; const p = [...navigator.getGamepads?.() || []].find(g => g?.connected && g.mapping === 'standard'); if (!p) { if (manette.some(Boolean)) { manette = [0, 0, 0, 0, false, 0]; envoyer(); regarder(); } return; }
    const z = v => Math.abs(v) < .2 ? 0 : v; manette = [z(p.axes[0]), -z(p.axes[1]), z(p.axes[2]), z(p.axes[3]), p.buttons[7].pressed || p.buttons[0].pressed, p.buttons[5].pressed - p.buttons[4].pressed]; envoyer();
    [2, 3, 1].forEach((n, i) => { const v = p.buttons[n].pressed; if (v && !bas[i]) agir(i); bas[i] = v; });
    // croix : changer de cible ; gâchette gauche : changer d'arme
    for (const [n, f] of [[14, () => M._GeneralsXAim?.(3, 0, 0)], [15, () => M._GeneralsXAim?.(4, 0, 0)], [12, () => M._GeneralsXAim?.(5, 0, 0)], [13, () => M._GeneralsXAim?.(6, 0, 0)], [6, changerArme]]) { const v = !!p.buttons[n]?.pressed; if (v && !croix[n] && conduit) f(); croix[n] = v; }
    if (p.buttons[11]?.pressed) M._GeneralsXLook?.(0, 0); regarder();
  }
  function brancherDoigts() {
    const m = $('manche'), bille = m.firstElementChild, t = $('tirer'); let doigt = null;
    const pousser = e => {
      const r = m.getBoundingClientRect(), R = r.width / 2, x = (e.clientX - r.left - R) / R, y = (r.top + R - e.clientY) / R, n = Math.max(1, Math.hypot(x, y));
      manche = [x / n, y / n]; bille.style.transform = `translate(${manche[0] * R * .55}px, ${-manche[1] * R * .55}px)`; envoyer();
    };
    m.onpointerdown = e => { if (doigt !== null) return; doigt = e.pointerId; try { m.setPointerCapture(doigt); } catch {} pousser(e); };
    m.onpointermove = e => { if (e.pointerId === doigt) pousser(e); };
    m.onpointerup = m.onpointercancel = m.onlostpointercapture = e => { if (e.pointerId !== doigt) return; doigt = null; manche = [0, 0]; bille.style.transform = ''; envoyer(); };
    const tenir = (b, f) => { const g = oui => { f(oui); b.classList.toggle('on', oui); envoyer(); }; b.onpointerdown = e => { try { b.setPointerCapture(e.pointerId); } catch {} g(true); }; b.onpointerup = b.onpointercancel = b.onlostpointercapture = () => g(false); };
    const [haut, bas] = $('hauteur').children;
    tenir(t, oui => { tir = oui; }); tenir(haut, oui => { hauteur = oui ? 1 : 0; }); tenir(bas, oui => { hauteur = oui ? -1 : 0; });
    const s = $('cible'); s.onpointerdown = e => { M._GeneralsXAim?.(1, 0, 0); s.classList.add('on'); setTimeout(() => s.classList.remove('on'), 200); };
    for (const b of [m, t, haut, bas, s]) { b.addEventListener('touchstart', e => e.preventDefault(), { passive: false }); b.onmousedown = b.oncontextmenu = e => e.preventDefault(); }
  }
  return {
    lire, dire,
    brancher(moteur, x = {}) {
      M = moteur; ({ signaler = signaler } = x); const [un, deux] = $('vue').children;
      for (const [b, n] of [[un, 5], [deux, 6]]) { b.onmousedown = e => e.preventDefault(); b.onclick = () => { M._GeneralsXTouchCommand(n); setTimeout(voir, 120); }; }
      addEventListener('keydown', touche, true); addEventListener('keyup', touche, true);
      addEventListener('blur', toutLacher); document.addEventListener('visibilitychange', () => { if (document.hidden) toutLacher(); });
      window.Cockpit?.brancher(M); brancherDoigts(); brancherSouris(); setInterval(voir, 300); setInterval(lireManette, 40);
    },
  };
})();
