/* Icônes de la carte tactique : une silhouette par type d'unité, vue de dessus, l'avant en haut, dans un carré de 24.
   c : la forme, à la couleur du camp ; d : les détails, en sombre ; fixe : ne tourne pas avec l'unité (soldats, bâtiments). */
window.Icones = (() => {
  // rectangle arrondi, disque, barre d'un point à un autre (épaisseur e)
  const R = (x, y, l, h, a = 0) => a ? `M${x + a} ${y}h${l - 2 * a}a${a} ${a} 0 0 1 ${a} ${a}v${h - 2 * a}a${a} ${a} 0 0 1 ${-a} ${a}h${2 * a - l}a${a} ${a} 0 0 1 ${-a} ${-a}v${2 * a - h}a${a} ${a} 0 0 1 ${a} ${-a}z` : `M${x} ${y}h${l}v${h}h${-l}z`;
  const D = (x, y, r) => `M${x - r} ${y}a${r} ${r} 0 1 0 ${2 * r} 0a${r} ${r} 0 1 0 ${-2 * r} 0z`;
  const B = (x, y, X, Y, e) => { const n = Math.hypot(X - x, Y - y), a = (Y - y) / n * e / 2, b = (X - x) / n * e / 2; return `M${x + a} ${y - b}L${X + a} ${Y - b}L${X - a} ${Y + b}L${x - a} ${y + b}z`; };
  const HELICE = (x, y, r, e = 1.7) => B(x - r * .71, y - r * .71, x + r * .71, y + r * .71, e) + B(x + r * .71, y - r * .71, x - r * .71, y + r * .71, e);
  const CHENILLES = (x, y, l, h, e = 3.6) => R(x, y, e, h, 1) + R(x + l - e, y, e, h, 1), CRANS = (x, l, y, h, e = 3.6) => { let s = ''; for (let j = y + 2; j < y + h - 1; j += 2.6) s += R(x, j, e, .9) + R(x + l - e, j, e, .9); return s; };
  const ROUES = (x, l, ...ys) => ys.map(y => R(x, y, 2.6, 4.4, .8) + R(x + l - 2.6, y, 2.6, 4.4, .8)).join('');
  const TETE = D(12, 7, 4), BUSTE = 'M4.5 21.500v-2.500a7.500 6.500 0 0 1 15 0v2.500z', SOLDAT = D(10, 7, 3.7) + 'M3 21.500v-2.500a7 6.500 0 0 1 14 0v2.500z', MAISON = 'M2 22V9L12 2l10 7v13z';
  const ETOILE = (x, y, r) => { let s = ''; for (let i = 0; i < 10; i++) { const a = i * Math.PI / 5 - Math.PI / 2, k = i % 2 ? r * .42 : r; s += (i ? 'L' : 'M') + (x + k * Math.cos(a)).toFixed(2) + ' ' + (y + k * Math.sin(a)).toFixed(2); } return s + 'z'; };
  const L = {
    // --- en l'air ---
    helico: ['Hélicoptère', D(12, 9, 0.1) + 'M12 2c2 0 2.800 2 2.800 4.500V12l-1.500 3v4.500h3v2h-8.600v-2h3V15l-1.500-3V6.500C9.200 4 10 2 12 2z' + R(5.500, 9.500, 13, 2.2, 1) + HELICE(12, 9, 11, 1.8), D(12, 9, 1.5) + 'M10.500 5.500a1.500 2 0 0 1 3 0z'],
    chinook: ['Hélicoptère de transport', R(8.200, 2.500, 7.600, 19, 3.6) + HELICE(12, 6, 8, 1.7) + HELICE(12, 18, 8, 1.7), D(12, 6, 1.4) + D(12, 18, 1.4) + R(10.500, 10, 3, 4, .6)],
    helix: ['Hélicoptère lourd', R(7, 3, 10, 14, 4.5) + R(10.500, 15, 3, 7) + R(7, 20, 10, 2.200, .8) + R(2.500, 9, 19, 3.500, 1.2) + B(12, -1.5, 12, 19, 1.7) + B(1.5, 9, 22.500, 9, 1.700), D(12, 9, 2) + R(3, 10.500, 2, 3) + R(19, 10.500, 2, 3)],
    avion: ['Avion de chasse', 'M12 1l1.800 6v3l8.200 6v2.500l-8-2V19l2.500 2v1.700L12 21.700l-4.500 1V21l2.500-2v-2.500l-8 2V16l8.200-6V7z', 'M11.200 6.500h1.600V10h-1.600z' + B(6.500, 14, 6.500, 17, .9) + B(17.500, 14, 17.500, 17, .9)],
    furtif: ['Avion furtif', 'M12 3l10 14.500-4.500-1L15 21l-3-2.500L9 21l-2.500-4.500-4.500 1z', 'M12 6.500l2 4h-4z' + B(12, 12, 12, 17, .8)],
    bombe: ['Bombardier rapide', 'M12 .5l2 9 5 9v3l-5-1.500-2 2.500-2-2.500-5 1.500v-3l5-9z', 'M11.300 7h1.400l.5 4h-2.400z' + R(9, 17, 1.500, 3) + R(13.500, 17, 1.500, 3)],
    gros: ['Gros avion', R(10.300, 1, 3.400, 21, 1.6) + 'M12 7.500l11 3.500v2.500l-11-.5-11 .5V11z' + 'M12 18l5 2v2H7v-2z' + R(4.500, 8.500, 2, 4, .8) + R(17.500, 8.500, 2, 4, .8), R(11, 3, 2, 1.500)],
    // --- chars ---
    char: ['Char', CHENILLES(4, 4.500, 16, 17.500) + R(6.500, 6, 11, 15) + R(10.900, -1, 2.200, 10), CRANS(4, 16, 4.500, 17.500) + 'M12 9a4.300 4.300 0 1 0 0 8.600A4.300 4.300 0 0 0 12 9zm0 1.300a3 3 0 1 1 0 6 3 3 0 0 1 0-6z'],
    lourd: ['Char lourd', CHENILLES(2, 4, 20, 19, 4.6) + R(6, 5.500, 12, 16.500) + R(8.300, -1.500, 2.200, 11) + R(13.500, -1.500, 2.200, 11), CRANS(2, 20, 4, 19, 4.6) + R(7.500, 9.500, 9, .001) + 'M7.500 9.500h9v8h-9zm1.300 1.300v5.400h6.400v-5.400z'],
    gatling: ['Char mitrailleur', CHENILLES(4, 6, 16, 16) + R(6.500, 7.500, 11, 13) + R(8, -.5, 1.500, 10) + R(11.250, -1.500, 1.500, 10) + R(14.500, -.5, 1.500, 10), CRANS(4, 16, 6, 16) + R(7.700, 9.500, 8.600, 2) + R(9.500, 13, 5, 4, 1)],
    dragon: ['Char lance-flammes', CHENILLES(4, 8, 16, 14.500) + R(6.500, 9, 11, 12.500) + 'M12-2c1 3 4.500 4.500 4.500 8A4.500 4.500 0 0 1 13 10h-2a4.500 4.500 0 0 1-3.500-4C7.500 4 9.500 4 9.500 1.500 11 2 11.500 0 12-2z', CRANS(4, 16, 8, 14.500) + 'M12 3.500c.3 1.500 1.800 1.800 1.800 3.500a1.800 1.800 0 0 1-3.600 0c0-1.500 1.200-1.500 1.800-3.500z' + D(12, 15.500, 2.600)],
    canon: ['Canon', CHENILLES(4, 9, 16, 13.500) + R(6.500, 10, 11, 11.500) + R(10.300, -2, 3.400, 15) + R(9.300, -2, 5.400, 2.800), CRANS(4, 16, 9, 13.500) + R(8.500, 12, 7, 6.500, 1)],
    ondes: ['Char à ondes', CHENILLES(4, 10, 16, 13) + R(6.500, 11, 11, 11) + R(11, 5, 2, 8) + 'M2 3.500A11.500 11.500 0 0 1 22 3.500l-2.600 1.700a8.500 8.500 0 0 0-14.800 0zM6.500 7a6.500 6.500 0 0 1 11 0l-2.500 1.500a3.500 3.500 0 0 0-6 0z', CRANS(4, 16, 10, 13) + D(12, 16, 2.800)],
    // --- sur roues ---
    jeep: ['Jeep', ROUES(3.500, 17, 4.500, 15) + R(5.200, 2, 13.600, 20, 2.4), R(6.700, 7.500, 10.600, 3, .6) + R(6.700, 17.500, 10.600, 2, .5) + D(12, 14, 2)],
    armee: ['Véhicule armé', ROUES(3.500, 17, 5.500, 15.500) + R(5.200, 4, 13.600, 18, 2.2) + R(11.100, -.5, 1.800, 13), R(6.700, 7, 3.600, 3, .5) + R(13.700, 7, 3.600, 3, .5) + D(12, 15.500, 3.2)],
    moto: ['Moto', R(10.300, .5, 3.400, 7, 1.5) + R(10.300, 16, 3.400, 7.500, 1.5) + R(10.600, 5, 2.800, 13) + R(5.500, 6.500, 13, 2, 1) + D(12, 13, 3.900), D(12, 13, 1.900)],
    buggy: ['Buggy à roquettes', ROUES(1.500, 21, 2.500, 16) + 'M9.500 1h5l1.500 6v14.500H8V7z' + R(3.500, 4, 17, 1.500) + R(3.500, 17.500, 17, 1.500), D(10, 14, 1.100) + D(14, 14, 1.100) + D(10, 17.300, 1.100) + D(14, 17.300, 1.100) + R(9.800, 5.500, 4.400, 3, .5)],
    quad: ['Quad antiaérien', ROUES(3, 18, 8, 16.500) + R(5, 6.500, 14, 16, 1.8) + [6.200, 9, 13.300, 15.800].map(x => R(x, -1.500, 1.700, 14)).join(''), R(6.200, 13, 11.600, 4.500, 1)],
    fusee: ['Lance-missile', ROUES(3, 18, 3, 11, 18) + R(4.800, 1, 14.400, 22, 1.8), R(6.300, 2.500, 2, 3, .4) + R(15.700, 2.500, 2, 3, .4) + 'M12 1.500l2.300 4.500v10l2.700 3.500v2H7v-2L9.700 16V6z'],
    camion: ['Camion', ROUES(3.500, 17, 3, 12, 17) + R(6, 1, 12, 6.500, 1.8) + R(5, 8.500, 14, 14.500, .8), R(7.500, 3.500, 9, 2, .5) + R(6.500, 10, 11, 1.100) + R(6.500, 14, 11, 1.100) + R(6.500, 18, 11, 1.100)],
    bus: ['Transport de troupes', ROUES(3, 18, 4, 16) + R(4.800, .5, 14.400, 22.500, 2.5), R(6.500, 2.500, 11, 2.500, .6) + [7.500, 11.500, 15.500].map(y => D(9, y + 1, 1.500) + D(15, y + 1, 1.500)).join('')],
    soins: ['Ambulance', ROUES(3, 18, 4, 16) + R(4.800, 1, 14.400, 22, 2.2), R(6.500, 3, 11, 2.200, .6) + 'M10.500 8.500h3v3.300h3.300v3h-3.300V18h-3v-3.200H7.200v-3h3.300z'],
    radar: ['Radar', ROUES(3, 18, 5, 16) + R(5, 3, 14, 20, 1.8), R(6.800, 4.200, 10.400, 1.800, .5) + 'M12 8a6 6 0 1 0 0 12 6 6 0 0 0 0-12zm0 1.300a4.700 4.700 0 1 1 0 9.400 4.700 4.700 0 0 1 0-9.400zM12 14l1.800-4.300a4.700 4.700 0 0 1 2.500 2.500z'],
    toxine: ['Véhicule toxique', ROUES(2.500, 19, 12.500) + R(7.500, 5.500, 9, 5, 1) + R(5.500, 9, 13, 14, 4) + R(11, -1, 2, 8) + R(8.500, -1.500, 7, 1.800, .8), 'M12 10.500c1 2.200 3.200 3.600 3.200 6a3.200 3.200 0 0 1-6.400 0c0-2.400 2.200-3.800 3.200-6z'],
    piege: ['Camion piégé', ROUES(3.500, 17, 3, 16.500) + R(6, 1, 12, 6, 1.8) + R(5, 8, 14, 15, .8), R(7.500, 3, 9, 1.800, .5) + D(11.500, 16.500, 3.900) + B(13.800, 13.500, 16.200, 10.500, 1.300)],
    laser: ['Véhicule laser', ROUES(3, 18, 5.500, 16) + R(5, 5, 14, 17.500, 2) + R(7, -1.500, 2.200, 13) + R(14.800, -1.500, 2.200, 13), D(12, 14, 3.600) + R(11.300, 1.500, 1.400, 2.400) + R(11.300, 5.500, 1.400, 2.400)],
    drone: ['Drone', D(6, 6, 4) + D(18, 6, 4) + D(6, 18, 4) + D(18, 18, 4) + R(8, 8, 8, 8, 2) + B(5, 5, 19, 19, 2.200) + B(19, 5, 5, 19, 2.200), D(12, 12, 2) + D(6, 6, 1.500) + D(18, 6, 1.500) + D(6, 18, 1.500) + D(18, 18, 1.500)],
    bateau: ['Bateau', 'M12 0c4 4 5.500 8 5.500 12v10h-11V12C6.500 8 8 4 12 0z', R(8.500, 11, 7, 5, 1) + D(12, 7, 1.500)],
    bulldozer: ['Bulldozer', R(1.500, .5, 21, 4.200, 1) + R(6.500, 4, 2.400, 6) + R(15.100, 4, 2.400, 6) + CHENILLES(3.500, 8.500, 17, 14.500, 4) + R(7, 8, 10, 13.500, 1), CRANS(3.500, 17, 8.500, 14.500, 4) + R(8.800, 12.500, 6.400, 5.500, 1) + R(3, 1.800, 18, .9)],
    // --- à pied ---
    soldat: ['Soldat', SOLDAT + B(18.500, 22, 21, 6, 2), 'M6 6.500h8v1.500H6z'],
    missile: ['Soldat à missiles', SOLDAT + B(14, 19.500, 21, 4, 4) + 'M18 5l5.200-1L22-.5z', B(15.600, 17.300, 16.600, 15.300, 3.900)],
    tireur: ['Tireur d\'élite', D(12, 12, 9.500) + R(11, -1, 2, 5) + R(11, 20, 2, 5) + R(-1, 11, 5, 2) + R(20, 11, 5, 2), 'M12 5a7 7 0 1 0 0 14 7 7 0 0 0 0-14zm0 1.500a5.500 5.500 0 1 1 0 11 5.500 5.500 0 0 1 0-11z' + D(12, 12, 1.700)],
    heros: ['Héros', ETOILE(12, 12.500, 12.500), D(12, 10.800, 2.200) + 'M8 17a4 3.500 0 0 1 8 0z'],
    pirate: ['Pirate informatique', TETE + BUSTE, R(6.500, 13.500, 11, 7, 1) + D(12, 6.800, .01)],
    kamikaze: ['Kamikaze', TETE + BUSTE, [7.300, 11, 14.700].map(x => R(x, 14.500, 2, 5, .4)).join('') + R(6.500, 16.400, 11, 1)],
    foule: ['Foule', D(5.500, 9, 3.200) + D(18.500, 9, 3.200) + 'M-.5 21v-2a6 5.500 0 0 1 9-4.500h7a6 5.500 0 0 1 9 4.500v2z' + D(12, 7, 3.700) + 'M5.500 21.500v-3a6.500 6 0 0 1 13 0v3z', ''],
    ouvrier: ['Ouvrier', 'M4 9a8 8 0 0 1 5.500-7.300h5A8 8 0 0 1 20 9h1.500v2h-19V9z' + 'M7 11h10a5 5 0 0 1-10 0z' + 'M4 22.500v-1.500a8 5.500 0 0 1 16 0v1.500z', R(9.800, 2, 1.200, 5) + R(13, 2, 1.200, 5) + R(4, 8.600, 16, .9)],
    // --- bâtiments ---
    batiment: ['Bâtiment', MAISON, R(9, 14, 6, 8) + R(5, 11, 3, 2.500) + R(16, 11, 3, 2.500)],
    centre: ['Centre de commandement', MAISON, ETOILE(12, 14, 6.500)],
    energie: ['Centrale', MAISON, 'M13.500 6.500L7 15h4l-1.500 6L17 12.500h-4.200z'],
    caserne: ['Caserne', MAISON, D(12, 11, 2.600) + 'M7 20.500v-1.500a5 4.500 0 0 1 10 0v1.500z'],
    usine: ['Usine de véhicules', MAISON, R(6, 14.500, 12, 4.500, 2) + R(9, 11.500, 5, 3) + R(13, 12.200, 6, 1.400)],
    aerodrome: ['Aérodrome', MAISON, 'M12 7l1 4 6 4v1.700l-6-1.700v2.800l1.800 1.400v1H9.200v-1l1.800-1.400V15l-6 1.700V15l6-4z'],
    depot: ['Dépôt', MAISON, R(6, 12, 5.500, 4, .4) + R(12.500, 12, 5.500, 4, .4) + R(6, 17, 5.500, 4, .4) + R(12.500, 17, 5.500, 4, .4)],
    defense: ['Défense', 'M12 1l9.500 3.500v7C21.500 17 17.500 21 12 23c-5.500-2-9.500-6-9.500-11.500v-7z', D(12, 14, 3.700) + R(11, 5.500, 2, 7)],
    super: ['Superarme', MAISON, 'M12 6l2.300 3.700v6l2.700 4H7l2.700-4v-6z'],
    argent: ['Revenus', MAISON, 'M11 8.500h2v1.700c1.700.3 2.800 1.300 3 2.800h-2.200c-.2-.7-.8-1-1.800-1-1.200 0-1.800.4-1.800 1s.5.900 2 1.200c2.500.5 4 1.200 4 3 0 1.600-1.200 2.700-3.200 3V22h-2v-1.800c-2-.3-3.200-1.400-3.300-3.200H10c.1.800.8 1.300 2 1.300s1.900-.4 1.900-1-.6-1-2.300-1.300C9.200 15.500 8 14.700 8 13.100c0-1.500 1.200-2.600 3-2.900z'],
    techno: ['Technologie', MAISON, 'M12 9.500a5.500 5.500 0 1 0 0 11 5.500 5.500 0 0 0 0-11zm0 1.500a4 4 0 1 1 0 8 4 4 0 0 1 0-8z' + D(12, 15, 1.800)],
    tunnel: ['Tunnel', 'M1 22a11 13 0 0 1 22 0z', 'M6.500 22a5.500 7.500 0 0 1 11 0z'],
    ressource: ['Ressources', 'M12 1l11 11-11 11L1 12z', R(7.500, 9, 9, 7, .8) + R(7.500, 11.800, 9, .001)],
  };
  const FIXES = new Set(['soldat', 'missile', 'tireur', 'heros', 'pirate', 'kamikaze', 'foule', 'ouvrier', 'batiment', 'centre', 'energie', 'caserne', 'usine', 'aerodrome', 'depot', 'defense', 'super', 'argent', 'techno', 'tunnel', 'ressource']);
  // Noms internes du jeu (Zero Hour), du plus précis au plus général. Un modèle inconnu garde l'icône de sa famille.
  const NOMS = {
    2: [[/chinook/i, 'chinook'], [/helix/i, 'helix'], [/comanche|helicopter/i, 'helico'], [/stealth/i, 'furtif'], [/aurora/i, 'bombe'], [/b52|b3|cargo|spectre|a10|bomber/i, 'gros'], [/drone/i, 'drone']],
    1: [[/overlord|emperor|mammoth/i, 'lourd'], [/gatt?ling/i, 'gatling'], [/dragon/i, 'dragon'], [/inferno|nukecannon|nukelauncher|howitzer/i, 'canon'], [/microwave|ecm/i, 'ondes'], [/tomahawk|scudlauncher/i, 'fusee'], [/medic|ambulance/i, 'soins'], [/troopcrawler|battlebus|listeningoutpost/i, 'bus'], [/radarvan/i, 'radar'], [/toxin/i, 'toxine'], [/bombtruck|carbomb/i, 'piege'], [/avenger/i, 'laser'], [/combatbike|combatcycle|motorcycle/i, 'moto'], [/rocketbuggy/i, 'buggy'], [/quadcannon/i, 'quad'], [/technical/i, 'armee'], [/humvee/i, 'jeep'], [/drone/i, 'drone'], [/truck/i, 'camion'], [/tank|crusader|paladin|battlemaster|marauder|scorpion/i, 'char']],
    0: [[/burton|jarmen|kell|blacklotus/i, 'heros'], [/hacker/i, 'pirate'], [/terrorist/i, 'kamikaze'], [/mob/i, 'foule'], [/pathfinder|sniper/i, 'tireur'], [/missiledefender|tankhunter|tunneldefender|rpg/i, 'missile']],
    4: [[/worker/i, 'ouvrier'], [/chinook/i, 'chinook'], [/helix/i, 'helix'], [/truck/i, 'camion'], [/dozer/i, 'bulldozer']],
    3: [[/commandcenter/i, 'centre'], [/tunnel/i, 'tunnel'], [/scudstorm|nuclearmissile|particle/i, 'super'], [/patriot|gatt?lingcannon|stinger|bunker|firebase|demotrap/i, 'defense'], [/powerplant|reactor/i, 'energie'], [/barracks/i, 'caserne'], [/warfactory|armsdealer/i, 'usine'], [/airfield/i, 'aerodrome'], [/dropzone|blackmarket|internetcenter|derrick/i, 'argent'], [/suppl/i, 'depot'], [/strategy|palace|propaganda|technology/i, 'techno']],
    5: [],
  };
  const FAMILLE = { 0: 'soldat', 1: 'jeep', 2: 'avion', 3: 'batiment', 4: 'bulldozer', 5: 'ressource' };
  // nature, dite par le jeu : 1 hélicoptère, 2 chenilles, 3 roues, 4 héros, 5 moto, 6 à pied, 7 bateau
  function type(q, nature, interne) {
    if (nature === 4) return 'heros';
    const l = (NOMS[q] || []).find(([r]) => r.test(interne || '')); if (l) return l[1];
    if (q === 4) return nature === 6 ? 'ouvrier' : nature === 1 ? 'chinook' : nature === 3 ? 'camion' : 'bulldozer';
    if (nature === 1) return 'helico'; if (nature === 7) return 'bateau';
    if (q === 1) return nature === 2 ? 'char' : nature === 5 ? 'moto' : 'jeep';
    return FAMILLE[q] || 'batiment';
  }
  const chemins = {}, chemin = k => chemins[k] ||= [new Path2D(L[k][1]), new Path2D(L[k][2])];
  // Une fois dessinée, l'image sert à toutes les unités pareilles.
  let images = new Map(), densite = 0;
  function image(k, couleur, trait, taille, d) {
    if (d !== densite) { images = new Map(); densite = d; }
    const cle = k + couleur + trait + taille; let i = images.get(cle); if (i) return i;
    if (images.size > 900) images.clear();
    const c = document.createElement('canvas'), n = c.width = c.height = Math.ceil(taille * 1.5 * d), g = c.getContext('2d'), e = taille / 24 * d, [corps, detail] = chemin(k);
    g.translate(n / 2, n / 2); g.scale(e, e); g.translate(-12, -12); g.lineJoin = 'round'; g.strokeStyle = trait; g.lineWidth = 3.4; g.stroke(corps); g.fillStyle = couleur; g.fill(corps); g.fillStyle = '#05070fd0'; g.fill(detail, 'evenodd');
    images.set(cle, i = { c, l: taille * 1.5 }); return i;
  }
  const svg = k => `<svg viewBox="-2 -2 28 28" aria-hidden="true"><path d="${L[k][1]}"/><path class="ombre" fill-rule="evenodd" d="${L[k][2]}"/></svg>`;
  return { type, image, svg, nom: k => L[k][0], fixe: k => FIXES.has(k), tous: Object.keys(L) };
})();
