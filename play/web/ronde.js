/* Ronde : tracer un chemin sur le terrain ; les soldats, véhicules, hélicoptères et avions choisis y font des allers et retours jusqu'au prochain ordre.
   Un avion attaque ce qu'il croise, rentre charger ses missiles, puis reprend sa ronde.
   Le moteur reçoit les points en pixels du jeu (ordre 11 de GeneralsXMapOrder) et prévient tous les appareils de la partie. */
window.Ronde = (() => {
  const $ = id => document.getElementById(id), MOST = 12; let M = null, ligne = [], doigt = null, signaler = () => {};
  const jeu = p => { const r = $('canvas').getBoundingClientRect(), l = M._GeneralsXTouchWidth(), h = M._GeneralsXTouchHeight(); return [Math.round((p[0] - r.left) / r.width * l), Math.round((p[1] - r.top) / r.height * h)]; };
  const terrain = p => { const r = $('canvas').getBoundingClientRect(); return p[0] > r.left && p[0] < r.right && p[1] > r.top && p[1] < r.bottom && M._GeneralsXTouchZone(...jeu(p)) === 1; };
  // garder les points qui comptent (Douglas et Peucker), douze au plus
  function alleger(l) {
    const reduire = (l, e) => {
      let k = 0, d = 0; const [a, b] = [l[0], l.at(-1)], n = Math.hypot(b[0] - a[0], b[1] - a[1]);
      for (let i = 1; i < l.length - 1; i++) { const p = l[i], q = n < 1 ? Math.hypot(p[0] - a[0], p[1] - a[1]) : Math.abs((b[0] - a[0]) * (a[1] - p[1]) - (a[0] - p[0]) * (b[1] - a[1])) / n; if (q > d) { d = q; k = i; } }
      return d > e ? [...reduire(l.slice(0, k + 1), e).slice(0, -1), ...reduire(l.slice(k), e)] : [a, b];
    };
    let r = l; for (let e = 6; (r = reduire(l, e)).length > MOST; e *= 1.4); return r;
  }
  function dessiner() {
    const c = $('trace'), d = devicePixelRatio || 1, x = c.getContext('2d'); if (c.width !== Math.round(innerWidth * d) || c.height !== Math.round(innerHeight * d)) { c.width = innerWidth * d; c.height = innerHeight * d; }
    x.setTransform(d, 0, 0, d, 0, 0); x.clearRect(0, 0, innerWidth, innerHeight); if (!ligne.length) return;
    x.lineJoin = x.lineCap = 'round'; for (const [w, s] of [[7, '#000a'], [4, '#d9b45b']]) { x.lineWidth = w; x.strokeStyle = s; x.beginPath(); ligne.forEach((p, i) => i ? x.lineTo(...p) : x.moveTo(...p)); x.stroke(); }
    for (const p of [ligne[0], ligne.at(-1)]) { x.beginPath(); x.arc(...p, 7, 0, 7); x.fillStyle = '#d9b45b'; x.fill(); x.lineWidth = 2; x.strokeStyle = '#000a'; x.stroke(); }
  }
  const actif = () => !$('trace').hidden;
  function fermer() { doigt = null; ligne = []; $('trace').hidden = true; $('ronde').textContent = 'Ronde'; $('ronde').setAttribute('aria-pressed', 'false'); voir(); }
  function ouvrir() { ligne = []; $('trace').hidden = false; dessiner(); $('ronde').textContent = 'Annuler le tracé'; $('ronde').setAttribute('aria-pressed', 'true'); signaler('Tracez le chemin sur le terrain, d\'un seul geste.', 5000); }
  function finir() {
    const l = ligne, long = l.slice(1).reduce((s, p, i) => s + Math.hypot(p[0] - l[i][0], p[1] - l[i][1]), 0); doigt = null;
    if (long < 40) { ligne = []; dessiner(); return signaler('Tracé trop court : glissez sur le terrain.'); }
    M.ccall('GeneralsXMapOrder', null, ['number', 'number', 'number', 'string'], [11, 0, 0, alleger(l).map(p => jeu(p).join(' ')).join(' ')]);
    signaler('Ronde lancée. Un autre ordre l\'arrête.'); setTimeout(fermer, 500);
  }
  function voir() {
    const possible = M._GeneralsXUnitView && !M._GeneralsXUnitView(0) && M._GeneralsXUnitView(1) > 0 && M._GeneralsXTouchZone(-1, -1) === 1;
    $('ronde').hidden = !possible; if (!possible && actif()) fermer();
  }
  return {
    alleger,
    brancher(moteur, x = {}) {
      M = moteur; ({ signaler = signaler } = x); const c = $('trace'), b = $('ronde');
      b.onmousedown = e => e.preventDefault(); b.onclick = () => actif() ? fermer() : ouvrir();
      c.onmousedown = c.oncontextmenu = e => e.preventDefault();   // le clavier reste au jeu
      c.addEventListener('touchstart', e => e.preventDefault(), { passive: false });
      c.onpointerdown = e => { if (e.button === 2) return fermer(); if (e.button || doigt !== null) return; const p = [e.clientX, e.clientY]; if (!terrain(p)) return; doigt = e.pointerId; try { c.setPointerCapture(doigt); } catch {} ligne = [p]; dessiner(); };
      c.onpointermove = e => { if (e.pointerId !== doigt) return; const p = [e.clientX, e.clientY], a = ligne.at(-1); if (Math.hypot(p[0] - a[0], p[1] - a[1]) < 5 || !terrain(p)) return; ligne.push(p); dessiner(); };
      c.onpointerup = e => { if (e.pointerId === doigt) finir(); }; c.onpointercancel = e => { if (e.pointerId === doigt) { doigt = null; ligne = []; dessiner(); } };
      addEventListener('keydown', e => { if (e.code === 'Escape' && actif()) { e.preventDefault(); e.stopImmediatePropagation(); fermer(); } }, true);
      setInterval(voir, 300);
    },
  };
})();
