/* Le cockpit de la vue à bord : six images de l'intérieur (devant, gauche, droite, arrière, haut, bas) dessinées tout autour de l'œil (WebGL).
   Elles tournent avec la tête, donc on regarde par les côtés ou par le plancher. Il ne reçoit aucun clic et ne change rien à la partie.
   cockpit-*.bin : nombre d'images, longueur de chacune (entiers de 4 octets), puis les images WebP dans l'ordre de FACES. Chargé une seule fois, au premier usage.
   Moteur : _GeneralsXUnitView(4) : 1 véhicule à roues, 2 char, 3 hélicoptère, 4 avion, 5 hélicoptère d'attaque (place arrière) ; _GeneralsXCockpit(1) : l'œil à la place du pilote, sans le véhicule ;
   _GeneralsXLookAt(n) : 0 et 1 l'angle de la tête, 2 l'ouverture, 3 le milieu de l'image, 5 le nez de l'hélicoptère ; _GeneralsXBarTop(x) : où commence le menu du jeu, qui reste visible. */
window.Cockpit = (() => {
  const $ = id => document.getElementById(id), NOMS = ['', 'roues', 'char', 'helico', 'avion', 'apache'], PENCHE = [0, -9, -9, -11, -11, -4], PLONGE = .35, VOILE = [1, .6, .3];   // PENCHE : tableau de bord relevé (+) ou abaissé (-) de ces degrés ; PLONGE : ce qu'un hélicoptère qui avance ajoute, pour sentir le nez descendre ; VOILE : opacité de l'avant, au calme, avec un ennemi à portée ou un appareil invisible, et pendant un tir
  const FACES = 'fgdahb', prets = {};   // devant, gauche, droite, arrière, haut, bas
  let M = null, sorte = 0, posee = 0, voulu = true, contour = '', passe = 0, boucle = 0, monde = null, place = '', feu = false, ennemi = 0, voile = VOILE[0];
  try { voulu = localStorage.getItem('heure-h-cockpit') !== '0'; } catch {}
  async function charger(s) {
    const r = await fetch(`cockpit-${NOMS[s]}.bin`); if (!r.ok) throw new Error('cockpit ' + r.status);
    const b = await r.arrayBuffer(), v = new DataView(b), n = v.getUint32(0, true), l = []; let o = 4 + 4 * n;
    for (let i = 0; i < n; i++) { const t = v.getUint32(4 + 4 * i, true); l.push(t ? new Blob([new Uint8Array(b, o, t)], { type: 'image/webp' }) : null); o += t; }
    return l;
  }
  // Chaque point de l'écran cherche dans quelle image il regarde. Rien n'est redessiné tant que la tête ne bouge pas.
  const FOND = 'attribute vec2 a;varying vec2 p;void main(){p=a;gl_Position=vec4(a,0.,1.);}', POINT = `precision highp float;varying vec2 p;uniform vec2 taille,milieu;uniform vec4 tete;uniform float loin,voile;uniform sampler2D f,g,d,a,h,b;
vec2 c(float x,float y){return vec2(x*.5+.5,.5-y*.5);}
void main(){vec2 e=((p*.5+.5)*taille-milieu)/loin;vec3 v=vec3(e.x,e.y*tete.x+tete.y,e.y*tete.y-tete.x);v=vec3(v.x*tete.z+v.z*tete.w,v.y,v.z*tete.z-v.x*tete.w);vec3 n=abs(v);
if(n.z>=n.x&&n.z>=n.y){if(v.z<0.)gl_FragColor=texture2D(f,c(v.x/n.z,v.y/n.z));else gl_FragColor=texture2D(a,c(-v.x/n.z,v.y/n.z));}
else if(n.x>=n.y){if(v.x<0.)gl_FragColor=texture2D(g,c(-v.z/n.x,v.y/n.x));else gl_FragColor=texture2D(d,c(v.z/n.x,v.y/n.x));}
else if(v.y>0.)gl_FragColor=texture2D(h,c(v.x/n.y,v.z/n.y));else gl_FragColor=texture2D(b,c(v.x/n.y,-v.z/n.y));
// devant, au-dessus de l'horizon à peine, en dessous beaucoup ; le tableau redevient net quand on baisse la tête
if(voile<1.){vec3 q=normalize(v);float k=smoothstep(.25,.6,-q.z)*smoothstep(-.62,-.45,q.y);gl_FragColor*=mix(1.,mix(voile,mix(voile,1.,.5),smoothstep(-.02,.12,q.y)),k);}}`;
  function preparer() {
    const c = document.createElement('canvas'), g = c.getContext('webgl', { alpha: true, premultipliedAlpha: true, antialias: false, depth: false, powerPreference: 'low-power' }); if (!g) throw new Error('WebGL absent');
    const pr = g.createProgram(); for (const [t, x] of [[g.VERTEX_SHADER, FOND], [g.FRAGMENT_SHADER, POINT]]) { const o = g.createShader(t); g.shaderSource(o, x); g.compileShader(o); g.attachShader(pr, o); }
    g.linkProgram(pr); if (!g.getProgramParameter(pr, g.LINK_STATUS)) throw new Error('WebGL ' + g.getProgramInfoLog(pr)); g.useProgram(pr);
    g.bindBuffer(g.ARRAY_BUFFER, g.createBuffer()); g.bufferData(g.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), g.STATIC_DRAW); g.bindAttribLocation(pr, 0, 'a'); const n = g.getAttribLocation(pr, 'a'); g.enableVertexAttribArray(n); g.vertexAttribPointer(n, 2, g.FLOAT, false, 0, 0);
    [...FACES].forEach((x, i) => g.uniform1i(g.getUniformLocation(pr, x), i)); const u = {}; for (const x of ['taille', 'milieu', 'tete', 'loin', 'voile']) u[x] = g.getUniformLocation(pr, x);
    // le téléphone peut reprendre la mémoire graphique : tout sera rechargé
    c.addEventListener('webglcontextlost', e => { e.preventDefault(); if (monde?.c === c) { cacher(); vider(); sorte = 0; } });
    return { c, g, u, images: [] };
  }
  // le téléphone reçoit des images plus petites en mémoire : le jeu en a besoin
  async function poser(s) {
    const petit = matchMedia('(pointer: coarse)').matches, l = await (prets[s] ||= charger(s)); if (s !== sorte) return; vider(); const m = preparer(), g = m.g;
    for (let i = 0; i < FACES.length; i++) {
      const c = document.createElement('canvas'); c.width = c.height = 1;
      if (l[i]) { const im = await createImageBitmap(l[i]); c.width = c.height = Math.min(im.width, petit ? (i ? 768 : 1536) : 2560, g.getParameter(g.MAX_TEXTURE_SIZE)); c.getContext('2d').drawImage(im, 0, 0, c.width, c.height); im.close(); }
      if (s !== sorte) { g.getExtension('WEBGL_lose_context')?.loseContext(); return; }
      g.activeTexture(g.TEXTURE0 + i); g.bindTexture(g.TEXTURE_2D, g.createTexture()); g.pixelStorei(g.UNPACK_PREMULTIPLY_ALPHA_WEBGL, true); g.texImage2D(g.TEXTURE_2D, 0, g.RGBA, g.RGBA, g.UNSIGNED_BYTE, c);
      for (const [a, b] of [[g.TEXTURE_WRAP_S, g.CLAMP_TO_EDGE], [g.TEXTURE_WRAP_T, g.CLAMP_TO_EDGE], [g.TEXTURE_MIN_FILTER, g.LINEAR], [g.TEXTURE_MAG_FILTER, g.LINEAR]]) g.texParameteri(g.TEXTURE_2D, a, b);
      c.width = c.height = 0;
    }
    monde = m; posee = s; place = ''; $('cockpit').replaceChildren(m.c);
  }
  function vider() { const m = monde; monde = null; posee = 0; $('cockpit').replaceChildren(); m?.g.getExtension('WEBGL_lose_context')?.loseContext(); }
  // Ce que le cockpit ne doit jamais couvrir : le menu du bas, selon le vrai dessin de chaque camp, et les boutons du jeu au-dessus. null si un menu occupe l'écran.
  const SECOURS = [[.225, .68], [.245, .74], [.31, .77], [.38, .765], [.405, .74], [.595, .72], [.625, .74], [1, .765]];   // si le moteur ne connaît pas le dessin
  function bas() {
    const l = M._GeneralsXTouchWidth(), h = M._GeneralsXTouchHeight(), N = 96, PAS = .02, p = []; if (!l || !h || !M._GeneralsXTouchZone(l >> 1, h * .4 | 0)) return null;
    const pc = v => (v * 100).toFixed(2) + '%', menu = Math.abs(M._GeneralsXLookAt(3) - .5) > .01, trous = []; let avant = null;
    for (let i = 0; i < N; i++) {
      const de = i / N, a = (i + 1) / N, x = Math.min(l - 1, (de + a) / 2 * l | 0); let haut = 1;
      const v = [de, (de + a) / 2, a - .001].map(k => M._GeneralsXBarTop ? M._GeneralsXBarTop(k * l | 0) : -1);
      haut = v.some(k => k < 0) ? (menu ? SECOURS.find(k => x / l < k[0])[1] : 1) : Math.max(.3, Math.min(...v) / h - (Math.min(...v) < h ? .004 : 0));
      p.push(`${pc(de)} ${pc(haut)}`, `${pc(a)} ${pc(haut)}`);
      const zones = []; let debut = -1;
      for (let y = PAS; y < haut + PAS; y += PAS) {
        const plein = y < haut && !(M._GeneralsXTouchZone(x, y * h | 0) % 3);   // 0 : un bouton, 3 : le radar
        if (plein && debut < 0) debut = y; if (!plein && debut >= 0) { zones.push([Math.max(0, debut - PAS), Math.min(haut, y)]); debut = -1; }
      }
      const cle = zones.join(';'); if (avant?.cle === cle) avant.a = a; else trous.push(avant = { cle, zones, de, a });
    }
    let t = `polygon(evenodd,0 0,100% 0,${p.reverse().join()},0 0`;
    for (const { zones, de, a } of trous) for (const [y, z] of zones) t += `,${pc(de)} ${pc(y)},${pc(a)} ${pc(y)},${pc(a)} ${pc(z)},${pc(de)} ${pc(z)},${pc(de)} ${pc(y)},0 0`;
    return t + ')';
  }
  // solide au calme ; laisse voir dehors tant qu'un ennemi est à portée ou que l'appareil est invisible, et une seconde et demie après
  function opacite() {
    if (posee < 3) return 1; const but = VOILE[feu ? 2 : ennemi && performance.now() - ennemi < 1500 ? 1 : 0], v = Math.min(voile, 1);
    return Math.abs(v - but) < .01 ? but : v + (but - v) * .12;
  }
  function tourner() {
    boucle = 0; const d = $('cockpit'); if (d.hidden || !monde) return; boucle = requestAnimationFrame(tourner);
    const { c, g, u } = monde, z = Math.min(devicePixelRatio || 1, 2560 / Math.max(1, d.clientWidth)), l = Math.round(d.clientWidth * z), h = Math.round(d.clientHeight * z); if (!l || !h) return;
    const yaw = M._GeneralsXLookAt(0), haut = M._GeneralsXLookAt(1) - PENCHE[posee] * Math.PI / 180 + (M._GeneralsXLookAt(5) || 0) * PLONGE, loin = l / 2 / (M._GeneralsXLookAt(2) || .6745), y = h * (1 - (M._GeneralsXLookAt(3) || .5));
    const t = [l, h, (voile = opacite()).toFixed(3), yaw.toFixed(4), haut.toFixed(4), loin.toFixed(1), y.toFixed(1)].join(); if (t === place) return; place = t;
    if (c.width !== l || c.height !== h) { c.width = l; c.height = h; } g.viewport(0, 0, l, h);
    g.uniform2f(u.taille, l, h); g.uniform2f(u.milieu, l / 2, y); g.uniform1f(u.loin, loin); g.uniform1f(u.voile, voile); g.uniform4f(u.tete, Math.cos(haut), Math.sin(haut), Math.cos(yaw), Math.sin(yaw)); g.drawArrays(g.TRIANGLES, 0, 3);
  }
  function cacher() { $('cockpit').hidden = true; passe = 0; M._GeneralsXCockpit?.(0); }
  return {
    tirer(oui) { feu = !!oui; },
    // appelé par vue.js environ trois fois par seconde
    voir(aBord) {
      if (!M?._GeneralsXLookAt) return; const s = aBord ? M._GeneralsXUnitView(4) : 0, b = $('cockpit-choix'), d = $('cockpit'); if (!s) ennemi = 0; else if (M._GeneralsXUnitView(5) === 1) ennemi = performance.now();
      b.hidden = !NOMS[s]; b.setAttribute('aria-pressed', voulu);
      if (!NOMS[s] || !voulu) { sorte = 0; if (!d.hidden) cacher(); if (posee && !aBord) vider(); return; }
      if (s !== sorte) { sorte = s; if (s !== posee) { if (!d.hidden) cacher(); poser(s).catch(e => { delete prets[s]; console.error('Cockpit : ' + e.message); }); } }
      if (posee !== s) return;
      if (d.hidden || passe++ % 4 === 0) { const c = bas(); d.hidden = !c; if (c && c !== contour) { contour = c; d.style.clipPath = c; } }
      M._GeneralsXCockpit(1); if (!d.hidden && !boucle) tourner();
    },
    brancher(moteur) {
      M = moteur; const b = $('cockpit-choix'); b.onmousedown = e => e.preventDefault();
      b.onclick = () => { voulu = !voulu; try { localStorage.setItem('heure-h-cockpit', voulu ? '1' : '0'); } catch {} this.voir(true); };
    },
  };
})();
