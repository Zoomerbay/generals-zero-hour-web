/* Jouer au doigt. Les gestes sont traduits pour le moteur (fonctions GeneralsXTouch…, ajoutées à SDL3GameEngine.cpp).
   Sur le terrain : toucher = clic ; glisser = déplacer la carte ; rester appuyé puis glisser = encadrer des unités ;
   deux doigts = déplacer et zoomer ; toucher à deux doigts = annuler. Sur les menus et la barre du bas : comme une souris. */
window.Doigt = (() => {
  const $ = id => document.getElementById(id), points = new Map(), SEUIL = 10;
  let M = null, mode = '', debut = null, avant = null, minuteur = 0, tape = null, pose = null, encadrer = false, zone = 0, bouge = false, t0 = 0, actif = matchMedia('(pointer: coarse)').matches;
  const enJeu = e => { const r = $('canvas').getBoundingClientRect(), l = M._GeneralsXTouchWidth(), h = M._GeneralsXTouchHeight(), b = (v, m) => Math.max(0, Math.min(m - 1, Math.round(v))); return { x: b((e.clientX - r.left) / r.width * l, l), y: b((e.clientY - r.top) / r.height * h, h), cx: e.clientX, cy: e.clientY }; };
  const souris = (type, p, bouton = 1, clics = 1) => M._GeneralsXTouchPointer(type, p.x, p.y, bouton, clics);
  const appuyer = (p, clics) => { souris(0, p); souris(1, p, 1, clics); };
  const loin = (a, b) => Math.hypot(a.cx - b.cx, a.cy - b.cy);
  const milieu = () => { const [a, b] = [...points.values()]; return { x: Math.round((a.x + b.x) / 2), y: Math.round((a.y + b.y) / 2), cx: (a.cx + b.cx) / 2, cy: (a.cy + b.cy) / 2, d: Math.max(20, loin(a, b)) }; };
  const cadrer = oui => { encadrer = oui; $('d-cadre').setAttribute('aria-pressed', oui); };
  const annuler = () => { const p = pose || { x: M._GeneralsXTouchWidth() >> 1, y: M._GeneralsXTouchHeight() >> 1 }; souris(0, p); souris(1, p, 2); souris(2, p, 2); cadrer(false); };
  const marque = p => { const m = $('d-marque'); m.style.left = p.cx + 'px'; m.style.top = p.cy + 'px'; m.hidden = false; setTimeout(() => { m.hidden = true; }, 350); };

  function bas(e) {
    const p = enJeu(e); points.set(e.pointerId, p);
    if (points.size === 2 && ['attente', 'carte', 'pose'].includes(mode)) { clearTimeout(minuteur); mode = 'deux'; avant = milieu(); debut = avant; bouge = false; t0 = e.timeStamp; return; }
    if (points.size > 1) return;
    debut = avant = p; clearTimeout(minuteur);
    const double = tape && e.timeStamp - tape.t < 400 && loin(tape, p) < 30 ? 2 : 1;
    zone = M._GeneralsXTouchZone(p.x, p.y);
    if (!zone) { mode = 'souris'; appuyer(p, double); tape = { ...p, t: e.timeStamp }; return; }
    if (zone === 3) { mode = 'mini'; M._GeneralsXTouchRadar(p.x, p.y); minuteur = setTimeout(() => { mode = 'fin'; appuyer(debut, 1); souris(2, debut); marque(debut); }, 600); return; }
    if (zone === 1 && encadrer) { mode = 'cadre'; appuyer(p, 1); return; }
    mode = zone === 2 ? 'pose' : 'attente';
    if (zone === 2) { pose = p; souris(0, p); }
    minuteur = setTimeout(() => { mode = 'cadre'; appuyer(debut, 1); marque(debut); }, zone === 2 ? 600 : 350);
  }
  function glisse(e) {
    if (!points.has(e.pointerId)) return;
    const p = enJeu(e); points.set(e.pointerId, p);
    if (mode === 'deux') {
      if (points.size < 2) return;
      const m = milieu(); if (!bouge && (loin(m, debut) > SEUIL || Math.abs(m.d - debut.d) > SEUIL)) bouge = true;
      if (bouge) { M._GeneralsXTouchCamera(avant.x, avant.y, m.x, m.y, m.d / avant.d); avant = m; }
      return;
    }
    if (points.keys().next().value !== e.pointerId) return;
    if (mode === 'attente' && loin(p, debut) > SEUIL) { clearTimeout(minuteur); mode = 'carte'; }
    if (mode === 'carte') { M._GeneralsXTouchCamera(avant.x, avant.y, p.x, p.y, 1); avant = p; }
    else if (mode === 'mini') { if (loin(p, debut) > SEUIL) clearTimeout(minuteur); M._GeneralsXTouchRadar(p.x, p.y); }
    else if (mode === 'pose') { if (loin(p, debut) > SEUIL) clearTimeout(minuteur); pose = p; souris(0, p); }
    else if (mode === 'souris' || mode === 'cadre') souris(0, p);
  }
  function haut(e) {
    if (!points.has(e.pointerId)) return;
    const premier = points.keys().next().value === e.pointerId, p = e.type === 'pointerup' ? enJeu(e) : points.get(e.pointerId);
    if (mode === 'deux') { mode = 'fin'; if (!bouge && e.type === 'pointerup' && e.timeStamp - t0 < 350) annuler(); }
    else if (premier) {
      clearTimeout(minuteur);
      if (mode === 'souris' || mode === 'cadre') { souris(0, p); souris(2, p); if (mode === 'cadre') cadrer(false); }
      else if (mode === 'attente' && e.type === 'pointerup') {
        const clics = tape && e.timeStamp - tape.t < 400 && loin(tape, p) < 30 ? 2 : 1;
        appuyer(p, clics); souris(2, p, 1, clics); tape = { ...p, t: clics === 2 ? 0 : e.timeStamp };
      }
      mode = 'fin';
    }
    points.delete(e.pointerId); if (!points.size) mode = '';
  }

  // Le moteur ne voit pas les doigts lui-même : il ferait un clic à chaque contact.
  function brancher(moteur) {
    M = moteur; const s = $('scene'), c = $('canvas');
    for (const [nom, f] of [['pointerdown', bas], ['pointermove', glisse], ['pointerup', haut], ['pointercancel', haut]])
      s.addEventListener(nom, e => { if (e.pointerType !== 'touch' || (e.target !== c && !points.has(e.pointerId))) return; e.stopPropagation(); if (nom === 'pointerdown') { montrer(); try { c.setPointerCapture(e.pointerId); } catch {} } f(e); }, true);
    for (const nom of ['touchstart', 'touchmove', 'touchend', 'touchcancel']) s.addEventListener(nom, e => { if (e.target === c) { e.stopPropagation(); if (nom !== 'touchend') e.preventDefault(); } }, { capture: true, passive: false });
    for (const nom of ['gesturestart', 'gesturechange', 'dblclick']) s.addEventListener(nom, e => e.preventDefault());
    // une vraie souris prévient aussi après un toucher : ces échos sont ignorés
    for (const nom of ['mousedown', 'mouseup', 'mousemove']) s.addEventListener(nom, e => { if (e.sourceCapabilities?.firesTouchEvents) e.stopPropagation(); }, true);

    $('d-cadre').onclick = () => cadrer(!encadrer);
    $('d-armee').onclick = () => M._GeneralsXTouchCommand(1);
    $('d-base').onclick = () => M._GeneralsXTouchCommand(2);
    $('d-annuler').onclick = annuler;
    $('d-menu').onclick = () => M._GeneralsXTouchZone(-1, -1) ? M._GeneralsXTouchCommand(3) : M._GeneralsXTouchKey(41);
    $('d-poser').onclick = () => { if (pose) { appuyer(pose, 1); souris(2, pose); } };
    // un appui : un huitième de tour ; rester appuyé : tourner doucement
    const b = $('d-tourner'); let tour = 0, continu = false; const stop = () => { clearTimeout(tour); clearInterval(tour); };
    b.onpointerdown = () => { stop(); continu = false; tour = setTimeout(() => { continu = true; tour = setInterval(() => M._GeneralsXTouchRotate(-3), 33); }, 350); };
    b.onpointerup = b.onpointercancel = b.onpointerleave = stop;
    b.onclick = () => { if (!continu) M._GeneralsXTouchRotate(-45); continu = false; };
    // curseur de zoom : le doigt peut se poser n'importe où dessus (l'iPhone n'accepte sinon que la poignée)
    const c2 = $('d-zoom'), regler = v => { c2.value = v; M._GeneralsXTouchSetZoom(c2.value / 100); };
    const viser = e => { const r = c2.getBoundingClientRect(), d = r.height > r.width; regler(100 * Math.max(0, Math.min(1, d ? (r.bottom - 13 - e.clientY) / (r.height - 26) : (e.clientX - r.left - 13) / (r.width - 26)))); };
    c2.onpointerdown = e => { e.preventDefault(); zoome = true; try { c2.setPointerCapture(e.pointerId); } catch {} viser(e); };
    c2.onpointermove = e => { if (zoome) viser(e); };
    c2.onpointerup = c2.onpointercancel = () => { zoome = false; };
    c2.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
    c2.oninput = () => regler(c2.value);
    // flèches des bords, à la souris ou au doigt : rester appuyé fait défiler ; deux flèches ensemble = en diagonale
    const f = $('fleches'), tenues = new Map();
    const defiler = () => {
      let x = 0, y = 0; for (const b of tenues.values()) { x += +(b.dataset.x || 0); y += +(b.dataset.y || 0); }
      const d = Math.hypot(x, y) || 1; M._GeneralsXTouchScroll?.(x / d, y / d);
      for (const b of f.children) b.classList.toggle('on', [...tenues.values()].includes(b));
    };
    lacher = () => { if (tenues.size) { tenues.clear(); defiler(); } };
    for (const b of f.children) {
      b.onpointerdown = e => { if (e.button) return; tenues.set(e.pointerId, b); try { b.setPointerCapture(e.pointerId); } catch {} defiler(); };
      b.onpointerup = b.onpointercancel = b.onlostpointercapture = e => { if (tenues.delete(e.pointerId)) defiler(); };
      b.onmousedown = b.oncontextmenu = e => e.preventDefault();   // le clavier reste au jeu
      b.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
    }
    addEventListener('blur', lacher); document.addEventListener('visibilitychange', () => { if (document.hidden) lacher(); });
    const t = $('d-texte'), vide = () => { t.value = '··'; t.setSelectionRange(2, 2); };
    $('d-clavier').onclick = () => { vide(); t.focus(); };
    t.oninput = () => { const v = t.value; if (v.length < 2) M._GeneralsXTouchKey(42); else if (v.length > 2) M.ccall('GeneralsXTouchText', null, ['string'], [v.replaceAll('·', '')]); vide(); };
    for (const nom of ['keydown', 'keyup', 'keypress']) t.addEventListener(nom, e => { e.stopPropagation(); if (nom === 'keydown' && e.key === 'Enter') { M._GeneralsXTouchKey(40); t.blur(); } });
    if (actif) montrer();
    setInterval(voir, 250);
  }
  function montrer() { actif = true; $('doigt').hidden = false; $('scene').classList.add('tactile'); }
  let zoome = false, lacher = () => {};
  function voir() {
    const z = M._GeneralsXTouchZone(-1, -1), aide = !!z && !M._GeneralsXTouchHasRadar?.();
    $('fleches').hidden = !aide; if (!aide) lacher();   // mini-carte allumée : plus besoin des flèches
    if (!actif) return;
    if (z === 2 && !pose) { pose = { x: M._GeneralsXTouchWidth() >> 1, y: Math.round(M._GeneralsXTouchHeight() * .42) }; souris(0, pose); }
    if (z !== 2) pose = null;
    for (const id of ['d-cadre', 'd-armee', 'd-base', 'd-annuler']) $(id).hidden = !z;
    $('zoom').hidden = !z; if (z && !zoome) $('d-zoom').value = Math.round(M._GeneralsXTouchGetZoom() * 100);
    $('d-poser').hidden = $('d-tourner').hidden = z !== 2; $('d-clavier').hidden = !M._GeneralsXTouchWantsText();
  }
  return { brancher, tactile: () => actif };
})();
