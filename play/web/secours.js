/* Panne de l'affichage (GPU) : sur téléphone, le navigateur peut couper la carte graphique, souvent faute de mémoire.
   Les appels graphiques cessent alors de lever des erreurs, ce qui laisse le moteur entier : la page peut enregistrer la partie. */
window.Secours = (() => {
  let perdu = false;
  const vide = new Proxy(function () {}, { get: (_, c) => c === 'then' ? undefined : c === Symbol.toPrimitive ? () => 0 : () => vide, set: () => true });
  function armer(prevenir) {
    if (!window.GPUDevice) return;
    const panne = t => { if (!perdu) { perdu = true; prevenir(t); } };
    for (const T of ['GPUDevice', 'GPUQueue', 'GPUTexture', 'GPUCommandEncoder', 'GPURenderPassEncoder', 'GPUCanvasContext']) {
      const P = window[T]?.prototype; if (!P) continue;
      for (const nom of Object.getOwnPropertyNames(P)) {
        const d = Object.getOwnPropertyDescriptor(P, nom); if (typeof d.value !== 'function' || nom === 'constructor') continue;
        const f = d.value, attente = nom === 'onSubmittedWorkDone';
        P[nom] = function (...a) {
          if (perdu) return attente ? new Promise(() => {}) : vide;
          try { return f.apply(this, a); } catch (e) { panne(T + '.' + nom + ' : ' + (e?.message || e)); return attente ? new Promise(() => {}) : vide; }
        };
      }
    }
    const demander = GPUAdapter.prototype.requestDevice;
    GPUAdapter.prototype.requestDevice = async function (...a) {
      const d = await demander.apply(this, a);
      d.lost.then(i => { if (i.reason !== 'destroyed' || d.zhPerdre) panne('carte graphique perdue' + (i.message ? ' : ' + i.message : '')); });
      return d;
    };
  }
  return { armer, perdu: () => perdu };
})();
