/* Stress test : un mode à part, ouvert depuis la page d'accueil, pour mesurer les performances. Vague choisie, argent illimité, aucun record.
   Moteur._GeneralsXSurvivalTest(vague, ennemis à la fois) : au début d'une partie, ou pour changer de vague pendant le test ; _GeneralsXSurvival(4) : 0, ou le nombre à la fois.
   _GeneralsXPerf(0) : pas de calcul faits (30 par seconde à vitesse normale) ; (8) : images dessinées. */
window.Stress = (() => {
  const $ = id => document.getElementById(id), FOULES = [70, 120, 200, 300], borner = v => Math.max(1, Math.min(99, v | 0));
  let M = null, noter = () => {}, signaler = () => {}, choisi = false, vague = 10, foule = 70, mesures = [], bilan = null, vueVague = 0;
  try { const [v, f] = (localStorage.zhStress || '').split(',').map(Number); if (v) vague = borner(v); if (FOULES.includes(f)) foule = f; } catch {}
  function montrer() {
    $('stress-vague').value = vague; $('stress-numero').textContent = vague;
    for (const b of $('stress-foule').children) b.setAttribute('aria-pressed', +b.value === foule);
    $('stress-lancer').textContent = !M ? 'Lancer le jeu' : M._GeneralsXSurvival(4) ? 'Passer à la vague ' + vague : 'Démarrer le test';
    try { localStorage.zhStress = vague + ',' + foule; } catch {}
  }
  const ouvrir = () => { montrer(); if (!$('stress').open) $('stress').showModal(); };
  const partir = () => M._GeneralsXSurvivalTest(vague, foule);
  // images par seconde et vitesse du jeu, sur les deux dernières secondes
  function mesurer() {
    const t = performance.now(); mesures.push([t, M._GeneralsXPerf(0), M._GeneralsXPerf(8)]); while (mesures.length > 5) mesures.shift();
    const a = mesures[0], b = mesures.at(-1), s = (b[0] - a[0]) / 1000; return s < 1 || s > 6 ? null : [Math.round((b[2] - a[2]) / s), Math.round((b[1] - a[1]) / s / .3)];
  }
  function finir() {
    if (bilan?.n) { const t = 'Vague ' + bilan.v + ' : ' + Math.round(bilan.i / bilan.n) + ' images/s en moyenne, ' + bilan.mi + ' au plus bas ; vitesse ' + Math.round(bilan.s / bilan.n) + ' %, ' + bilan.ms + ' au plus bas'; noter('STRESS ' + t + ' ; ' + bilan.e + ' ennemis au plus, ' + foule + ' à la fois'); signaler(t, 9000); }
    bilan = null;
  }
  return {
    // appelé par survie.js deux fois par seconde : [texte, premier bouton, second bouton], ou rien si ce n'est pas un test
    dire([e, v, ennemis, s], temps) {
      const actif = !!M?._GeneralsXSurvival(4); if (e === -1) return choisi ? ['Stress test · vague ' + vague, 'Démarrer', 'Régler'] : null;
      if (!actif) return null;
      const m = mesurer(), p = m ? ' · ' + m[0] + ' im/s · ' + m[1] + ' %' : '';
      if (e !== 2 || (bilan && bilan.v !== v)) finir();
      if (e === 1) return ['TEST · vague ' + (v + 1) + ' dans ' + temps(s) + p, 'Maintenant', 'Régler'];
      if (e !== 2) return ['TEST terminé à la vague ' + v, '', ''];
      if (m) { bilan ||= { v, n: 0, i: 0, s: 0, mi: 999, ms: 999, e: 0 }; bilan.n++; bilan.i += m[0]; bilan.s += m[1]; bilan.mi = Math.min(bilan.mi, m[0]); bilan.ms = Math.min(bilan.ms, m[1]); bilan.e = Math.max(bilan.e, ennemis); }
      return ['TEST · vague ' + v + ' · ' + ennemis + p, '', 'Régler'];
    },
    actif: () => choisi || !!M?._GeneralsXSurvival(4),
    partir, ouvrir,
    brancher(moteur, x) { M = moteur; ({ noter, signaler } = x); },
    preparer(jouer) {
      $('stress-ouvrir').onclick = ouvrir; $('stress-fermer').onclick = () => $('stress').close();
      $('stress-vague').oninput = e => { vague = borner(e.target.value); montrer(); };
      for (const b of document.querySelectorAll('#stress [data-pas]')) b.onclick = () => { vague = borner(vague + +b.dataset.pas); montrer(); };
      for (const b of $('stress-foule').children) b.onclick = () => { foule = +b.value; montrer(); };
      $('stress-lancer').onclick = () => { $('stress').close(); if (M) return partir(); choisi = true; jouer(); };
      // rien de ce qui se passe dans cette fenêtre ne va au jeu
      for (const n of ['pointerdown', 'pointermove', 'pointerup', 'mousedown', 'mousemove', 'mouseup', 'touchstart', 'touchmove', 'touchend', 'wheel', 'keydown', 'keyup']) $('stress').addEventListener(n, e => e.stopPropagation(), { passive: true });
      $('stress').addEventListener('close', () => { if (M) $('canvas').focus(); });
    },
  };
})();
