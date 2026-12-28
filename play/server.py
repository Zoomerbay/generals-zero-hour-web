#!/usr/bin/env python3
"""Serves the game page, your own game files, saved games and the multiplayer lobby.

    python3 server.py --game "/path/to/Command & Conquer Generals - Zero Hour"

then open http://localhost:8000/ on the same computer. No package to install (Python 3.8 or later).

Browsers only allow WebGPU and shared memory on https:// pages, or on localhost. To play from a phone or
another computer, give a certificate that these devices trust (mkcert makes one):

    python3 server.py --game "..." --lan --cert cert.pem --key key.pem

There is no password: whoever can reach this server can download the game files you put behind it.
Keep it on your own computer or your own network, never on the public Internet.
"""
import argparse, base64, binascii, hashlib, json, os, re, ssl, struct, sys, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

HERE = Path(__file__).resolve().parent
WEB = HERE / 'web'
TYPES = {'html': 'text/html; charset=utf-8', 'js': 'text/javascript; charset=utf-8', 'json': 'application/json', 'bin': 'application/octet-stream'}


class Refused(Exception):
    def __init__(self, code, answer):
        self.code, self.answer = code, answer


def find_game(start):
    """The folder that holds INIZH.big: the one given, or one of its sub-folders."""
    level = [Path(start).resolve()]
    for _ in range(4):
        following = []
        for folder in level:
            try:
                content = sorted(folder.iterdir())
            except OSError:
                continue
            if any(x.name.lower() == 'inizh.big' for x in content):
                return folder
            following += [x for x in content if x.is_dir() and not x.name.startswith('.')]
        level = following
    return None


# ---- Saved games: saves/<name>-<version>[-a].json, the newest version is the current one ----
class Saves:
    NAME = re.compile(r'(?:depart|p(?:[0-9a-f]{2}){1,90})')
    FILE = re.compile(r'([a-z0-9]+)-(\d+)(-a)?\.json')
    KEPT, LARGEST = 4, 8_000_000

    def __init__(self, folder):
        self.folder, self.lock = folder, threading.Lock()

    def all(self):
        found = {}
        if self.folder.is_dir():
            for f in self.folder.iterdir():
                m = self.FILE.fullmatch(f.name)
                if m and self.NAME.fullmatch(m[1]):
                    found.setdefault(m[1], []).append((int(m[2]), bool(m[3]), f))
        for versions in found.values():
            versions.sort(key=lambda x: -x[0])
        return found

    @staticmethod
    def read(f):
        try:
            return json.loads(f.read_text('utf-8'))
        except (OSError, ValueError):
            return None

    def get(self, query):
        if 'version' in query:
            for versions in self.all().values():
                for version, _, f in versions:
                    if str(version) == query['version'][0]:
                        save = self.read(f)
                        if save:
                            return save
            raise Refused(404, {'erreur': 'Version introuvable.'})
        current, older, light = {}, [], 'leger' in query
        for name, versions in self.all().items():
            now = next((v for v in versions if not v[1]), None)
            for v in versions:
                save = self.read(v[2])
                if not save:
                    continue
                if v is now:
                    if light:
                        save.pop('contenu', None)
                    current[name] = save
                elif not light:
                    save.pop('contenu', None)
                    older.append({**save, 'nom': name})
        return {'parties': current} if light else {'parties': current, 'anciennes': older}

    def post(self, d):
        name, content = d.get('nom'), d.get('contenu')
        data = b''
        if isinstance(content, str) and len(content) <= self.LARGEST:
            try:
                data = base64.b64decode(content, validate=True)
            except (binascii.Error, ValueError):
                pass
        if not isinstance(name, str) or not self.NAME.fullmatch(name) or not data:
            raise Refused(400, {'erreur': 'Partie illisible.'})
        with self.lock:
            versions, archive = self.all().get(name, []), bool(d.get('archive'))
            now = next((v for v in versions if not v[1]), None)
            if not archive and (now[0] if now else 0) != whole(d.get('version')):
                raise Refused(409, {'conflit': True})  # another device saved in the meantime
            version = max(int(time.time() * 1000), (versions[0][0] if versions else 0) + 1)
            save = {'version': version, 'le': whole(d.get('le')) or version, 'appareil': str(d.get('appareil') or '')[:30],
                    'empreinte': hashlib.sha256(data).hexdigest(), 'contenu': content}
            if archive:
                save['archive'] = True
            self.folder.mkdir(parents=True, exist_ok=True)
            f = self.folder / f"{name}-{version}{'-a' if archive else ''}.json"
            draft = f.with_suffix('.tmp')
            draft.write_text(json.dumps(save, ensure_ascii=False), 'utf-8')
            draft.replace(f)
            for old in [v for v in versions if v[1] == archive][self.KEPT - 1:]:
                old[2].unlink(missing_ok=True)
        return {'version': version}


# ---- Lobby: puts the devices in touch, the game then goes directly from browser to browser ----
class Lobby:
    ABSENT = 45

    def __init__(self):
        self.changed, self.seats, self.words, self.count = threading.Condition(), {}, [], 0

    def tidy(self):
        for seat in [k for k, p in self.seats.items() if p['vu'] < time.time() - self.ABSENT]:
            del self.seats[seat]

    def seat(self, who):
        return next((k for k, p in self.seats.items() if p['id'] == who), 0)

    def others(self, who):
        return [{'place': k, 'id': p['id'], 'nom': p['nom'], 'appareil': p['appareil']} for k, p in sorted(self.seats.items()) if p['id'] != who]

    @staticmethod
    def clean(x):  # at most 12 characters, none that the game refuses
        return re.sub(r'[^\w .\-]+', '', x if isinstance(x, str) else '').strip()[:12].strip()

    def post(self, d):
        who, action = d.get('id'), d.get('action')
        if not isinstance(who, str) or not re.fullmatch(r'[0-9a-f]{16}', who):
            raise Refused(400, {'erreur': 'Demande illisible.'})
        with self.changed:
            self.tidy()
            if action == 'entrer':
                return self.enter(who, d)
            if action == 'sortir':
                self.seats.pop(self.seat(who), None)
                self.changed.notify_all()
                return {'ok': True}
            if action == 'dire':
                to, word = d.get('pour'), d.get('mot')
                if not isinstance(to, str) or not isinstance(word, (dict, list)):
                    raise Refused(400, {'erreur': 'Demande illisible.'})
                if not self.seat(who) or not self.seat(to):
                    return {'ok': False}
                self.count += 1
                self.words = (self.words + [{'n': self.count, 'de': who, 'pour': to, 'mot': word}])[-40:]
                self.changed.notify_all()
                return {'ok': True}
            if action == 'attendre':
                return self.wait(who, whole(d.get('depuis')), d.get('autres') or '')
        raise Refused(400, {'erreur': 'Demande inconnue.'})

    def enter(self, who, d):
        device = self.clean(d.get('appareil')) or 'appareil'
        name = self.clean(d.get('nom')) or device
        seat = self.seat(who)
        if not seat:
            wanted = whole(d.get('place'))
            seat = next((k for k in ([wanted] if 1 <= wanted <= 4 else range(1, 5)) if k not in self.seats), 0)
        if not seat:
            raise Refused(409, {'erreur': 'La place est prise. Réessayez dans une minute.'})
        taken, base, i = {p['nom'].lower() for k, p in self.seats.items() if k != seat}, name, 2
        while name.lower() in taken:  # the game refuses two players with the same name
            name, i = base[:11] + str(i), i + 1
        self.seats[seat] = {'id': who, 'nom': name, 'appareil': device, 'vu': time.time()}
        self.words = [w for w in self.words if w['pour'] != who]
        self.changed.notify_all()
        return {'place': seat, 'nom': name, 'n': self.count, 'autres': self.others(who), 'relais': None}

    def wait(self, who, since, known):
        end = time.time() + 20
        while True:
            self.tidy()
            seat = self.seat(who)
            if not seat:
                raise Refused(410, {'erreur': 'Place perdue.'})
            self.seats[seat]['vu'] = time.time()
            words, others = [w for w in self.words if w['pour'] == who and w['n'] > since], self.others(who)
            if words or ' '.join(o['id'] for o in others) != known or time.time() > end:
                return {'autres': others, 'mots': words}
            self.changed.wait(min(5, max(.1, end - time.time())))


def whole(x):
    try:
        return int(x or 0)
    except (TypeError, ValueError):
        return 0


class Handler(BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    game = saves = None
    lobbies = {'generals': Lobby(), 'generals-carte': Lobby()}  # -carte: a phone showing the map of a computer

    def log_message(self, *_):
        pass

    def head(self, code, kind, size):
        self.send_response(code)
        self.send_header('Content-Type', kind)
        self.send_header('Content-Length', str(size))
        self.send_header('Cache-Control', 'private, no-store')
        self.send_header('X-Content-Type-Options', 'nosniff')
        # The engine needs these: memory shared between threads.
        self.send_header('Cross-Origin-Opener-Policy', 'same-origin')
        self.send_header('Cross-Origin-Embedder-Policy', 'require-corp')
        self.send_header('Cross-Origin-Resource-Policy', 'same-origin')
        self.end_headers()

    def answer(self, x, code=200):
        data = json.dumps(x, ensure_ascii=False).encode()
        self.head(code, 'application/json; charset=utf-8', len(data))
        self.wfile.write(data)

    def body(self, most):
        size = whole(self.headers.get('Content-Length'))
        if size > most or size < 0:
            self.close_connection = True
            raise Refused(413, {'erreur': 'Demande trop longue.'})
        try:
            return json.loads(self.rfile.read(size) or b'null')
        except ValueError:
            raise Refused(400, {'erreur': 'Demande illisible.'})

    def handle_with(self, action):
        try:
            action()
        except Refused as e:
            self.answer(e.answer, e.code)
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError):
            self.close_connection = True

    def do_GET(self):
        self.handle_with(self.get)

    def do_POST(self):
        self.handle_with(self.post)

    def get(self):
        u = urlsplit(self.path)
        if u.path in ('/', '/generals'):
            self.send_response(302)
            self.send_header('Location', '/generals/' + ('?ancien' if 'ancien' in u.query else ''))
            self.send_header('Content-Length', '0')
            self.end_headers()
        elif u.path == '/sauvegardes.php':
            self.answer(self.saves.get(parse_qs(u.query, keep_blank_values=True)))
        elif u.path == '/generals/liste.php':
            files = []
            for folder, folders, names in os.walk(self.game):
                folders[:] = [x for x in folders if not x.startswith('.')]
                for name in names:
                    if not name.startswith('.'):
                        f = Path(folder, name)
                        s = f.stat()
                        files.append([f.relative_to(self.game).as_posix(), s.st_size, int(s.st_mtime)])
            self.answer(sorted(files))
        else:
            m = re.fullmatch(r'/generals/((?:[a-z-]+\.(html|js|json|bin))?)', u.path)
            f = WEB / (m[1] or 'index.html') if m else None
            if not f or not f.is_file():
                raise Refused(404, {'erreur': 'Introuvable.'})
            data = f.read_bytes()
            self.head(200, TYPES[f.suffix[1:]], len(data))
            self.wfile.write(data)

    def post(self):
        u = urlsplit(self.path)
        if u.path == '/generals/paquet.php':
            return self.pack(self.body(1_000_000))
        if u.path not in ('/salon.php', '/sauvegardes.php'):
            self.close_connection = True
            raise Refused(404, {'erreur': 'Introuvable.'})
        d = self.body(12_000_000 if u.path == '/sauvegardes.php' else 40_000)
        if self.headers.get('X-Jeux') != '1':  # a header that another site cannot send
            raise Refused(403, {'erreur': 'Requête refusée.'})
        if not isinstance(d, dict):
            raise Refused(400, {'erreur': 'Demande illisible.'})
        if u.path == '/sauvegardes.php':
            return self.answer(self.saves.post(d))
        lobby = self.lobbies.get(parse_qs(u.query).get('jeu', [''])[0])
        if not lobby:
            raise Refused(400, {'erreur': 'Jeu inconnu.'})
        self.answer(lobby.post(d))

    def pack(self, wanted):
        """Several pieces of files in one answer: the size of each (4 bytes, little-endian, ffffffff if missing), then its content."""
        if not isinstance(wanted, list) or len(wanted) > 1000:
            raise Refused(400, {'erreur': 'Demande illisible.'})
        parts = []
        for x in wanted:
            name, start, size = (list(x) + [0, 0])[:3] if isinstance(x, list) and x else (x, 0, None)
            f = (self.game / name).resolve() if isinstance(name, str) and '\0' not in name else None
            if not f or self.game not in f.parents or not f.is_file() or f.name.startswith('.'):
                parts.append((None, 0, 0))
                continue
            start = max(0, whole(start))
            rest = max(0, f.stat().st_size - start)
            parts.append((f, start, rest if size is None else min(rest, max(0, whole(size)))))
        self.head(200, 'application/octet-stream', sum(4 + p[2] for p in parts))
        for f, start, size in parts:
            self.wfile.write(struct.pack('<I', size if f else 0xffffffff))
            if not f:
                continue
            with f.open('rb') as h:
                h.seek(start)
                while size:
                    data = h.read(min(262144, size))
                    if not data:
                        self.close_connection = True
                        return
                    self.wfile.write(data)
                    size -= len(data)


class Server(ThreadingHTTPServer):
    daemon_threads = True
    tls = None

    def finish_request(self, request, client_address):
        if self.tls:  # here, in the thread of this connection: a slow device does not hold up the others
            request.settimeout(60)
            request = self.tls.wrap_socket(request, server_side=True)
        super().finish_request(request, client_address)

    def handle_error(self, request, client_address):
        if not isinstance(sys.exc_info()[1], (OSError, ssl.SSLError)):
            super().handle_error(request, client_address)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--game', default=str(HERE / 'game'), help='your Zero Hour folder, the one that holds INIZH.big (default: play/game)')
    p.add_argument('--saves', default=str(HERE / 'saves'), help='where saved games are kept (default: play/saves)')
    p.add_argument('--port', type=int, default=8000)
    p.add_argument('--lan', action='store_true', help='also answer the other devices of your network')
    p.add_argument('--cert', help='certificate, needed by every device but this computer')
    p.add_argument('--key', help='private key of the certificate')
    a = p.parse_args()
    Handler.game = find_game(a.game)
    if not Handler.game:
        sys.exit(f'INIZH.big was not found in "{a.game}". Give the folder of your own copy of Zero Hour with --game.')
    if not any(x.is_dir() and x.name.lower() == 'zh_generals' for x in Handler.game.iterdir()):
        print('Warning: no ZH_Generals folder there. It holds the .big files of the original Generals, and the game needs them.')
    if not (WEB / 'moteur.js').is_file():
        sys.exit('play/web/moteur.js is missing: see build/README.md.')
    Handler.saves = Saves(Path(a.saves))
    server = Server(('0.0.0.0' if a.lan else '127.0.0.1', a.port), Handler)
    if a.cert:
        server.tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        server.tls.load_cert_chain(a.cert, a.key)
    elif a.lan:
        print('Warning: without --cert, the other devices will refuse to start the game.')
    print(f'Game files: {Handler.game}')
    print(f"Open {'https' if a.cert else 'http'}://localhost:{a.port}/  (Ctrl+C to stop)")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == '__main__':
    main()
