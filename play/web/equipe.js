/* Base partagée : celui qui entre dans la partie comme observateur rejoint la base d'un joueur, et la commande avec lui (SharedBase.cpp).
   Moteur._GeneralsXShare(-1) : 0 rien, 1 peut rejoindre une base, 2 joue dans celle d'un autre ; (0), (1)... : les joueurs possibles, puis -1.
   _GeneralsXShareName(joueur) : son nom ; _GeneralsXShareJoin(joueur) : le rejoindre. L'affichage est celui de survie.js. */
window.Equipe = (() => {
  let M = null, noter = () => {}, choix = 0, non = false, demande = 0, avant = 0;
  const etat = () => M?._GeneralsXShare ? M._GeneralsXShare(-1) : 0, attend = () => demande && Date.now() - demande < 5000;
  function bases() { const r = []; for (let i = 0; i < 8; i++) { const j = M._GeneralsXShare(i); if (j < 0) break; r.push(j); } return r; }
  const nom = j => M.ccall('GeneralsXShareName', 'string', ['number'], [j]) || 'joueur ' + j;
  return {
    // [texte, premier bouton, second bouton], ou null : rien à proposer
    dire() {
      const e = etat(); if (e !== avant) { noter('BASE ' + e); avant = e; demande = 0; non = false; choix = 0; }
      if (e !== 1) return null; if (non) return ['', 'Rejoindre une base', '']; if (attend()) return ['Un instant…', '', ''];
      const b = bases(); if (!b.length) return null; choix %= b.length;
      return ['Base de ' + nom(b[choix]), 'Rejoindre', choix < b.length - 1 ? 'Autre' : 'Regarder'];
    },
    un() { if (non) { non = false; choix = 0; return; } const b = bases(); if (attend() || !b.length) return; demande = Date.now(); M._GeneralsXShareJoin(b[choix % b.length]); },
    deux() { if (choix < bases().length - 1) choix++; else non = true; },
    brancher(moteur, n) { M = moteur; noter = n; },
  };
})();
