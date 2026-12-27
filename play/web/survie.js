/* Mode Survie : tous les joueurs ensemble contre des vagues sans fin, de plus en plus dures. Le moteur fait tout (Survival.cpp) ; ici, seulement l'affichage et les boutons.
   Moteur._GeneralsXSurvival(0) : -1 possible, 0 non, 1 pause avant une vague, 2 vague en cours, 4 perdue ; (1) vague ; (2) ennemis ; (3) secondes. */
window.Survie = (() => {
  let M = null, noter = () => {}, question = false, refus = false, avant = 0, finLe = 0;
  const lire = () => M?._GeneralsXSurvival ? [0, 1, 2, 3].map(i => M._GeneralsXSurvival(i)) : [0, 0, 0, 0];
  const temps = s => Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0'), pluriel = (n, m) => n + ' ' + m + (n > 1 ? 's' : '');
  const record = n => { let r = 0; try { r = +localStorage.zhSurvie || 0; if (n > r) localStorage.zhSurvie = n; } catch {} return Math.max(r, n); };
  const essai = () => !!window.Stress?.actif();   // stress.js : un mode à part, sans record
  // [texte, premier bouton, second bouton]
  function dire([e, vague, ennemis, s]) {
    if (e === -1) return refus ? null : question ? ['Vagues sans fin ?', 'Oui', 'Non'] : ['', 'Mode Survie', ''];
    if (e === 1) return ['Vague ' + (vague + 1) + ' dans ' + temps(s), 'Maintenant', ''];
    if (e === 2) return ['Vague ' + vague + ' · ' + pluriel(ennemis, 'ennemi'), '', ''];
    if (e === 4) return ['Tombés à la vague ' + vague + ' · record : ' + record(vague), '', ''];
    return null;
  }
  function voir() {
    const l = lire(), e = l[0], boite = document.getElementById('survie'), [texte, un, deux] = boite.children;
    if (e !== avant) { noter('SURVIE ' + l.join(' ')); if (e === 4) { if (!essai()) record(l[1]); finLe = Date.now(); } if (e === 0) question = refus = false; avant = e; }
    const d = window.Equipe?.dire() || (finLe && e === 4 && Date.now() - finLe > 20000 ? null : essai() ? window.Stress.dire(l, temps) : dire(l));
    boite.hidden = !d; if (!d) return;
    const barre = document.getElementById('barre'); if (barre) boite.style.setProperty('--apres', barre.getBoundingClientRect().right + 8 + 'px');
    for (const [b, t] of [[texte, d[0]], [un, d[1]], [deux, d[2]]]) { if (b.textContent !== t) b.textContent = t; b.hidden = !t; }
  }
  return {
    lire, dire,
    lancer() { M._GeneralsXTouchCommand(4); },
    brancher(moteur, n) {
      M = moteur; noter = n; const [, un, deux] = document.getElementById('survie').children;
      for (const b of [un, deux]) b.onmousedown = e => e.preventDefault();   // le clavier reste au jeu
      un.onclick = () => { if (window.Equipe?.dire()) { window.Equipe.un(); voir(); return; } if (essai()) { if (lire()[0] === -1) window.Stress.partir(); else window.Survie.lancer(); return; } if (lire()[0] === -1 && !question) question = true; else { question = false; window.Survie.lancer(); } voir(); };
      deux.onclick = () => { if (window.Equipe?.dire()) { window.Equipe.deux(); voir(); return; } if (essai()) { window.Stress.ouvrir(); return; } question = false; refus = true; voir(); };
      setInterval(voir, 500);
    },
  };
})();
