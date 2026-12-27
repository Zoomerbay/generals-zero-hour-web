# Generals: Zero Hour in the browser, with extras

*[Version française : LISEZMOI.md](LISEZMOI.md)*

Command & Conquer Generals: Zero Hour running in a web page (WebAssembly and WebGPU), on computers and phones, with an endless survival mode, unit piloting in first person, a base shared by several players, a tactical map on your phone and more. The page is in French.

**The game itself is not included.** You need your own copy. This is an unofficial fan project, not endorsed or supported by Electronic Arts.

## 1. Install the original game

| | |
|---|---|
| **Game** | Command & Conquer Generals **and** its expansion Zero Hour |
| **Version** | Zero Hour **1.04** (with Generals **1.08**), the last official patches |
| **Where** | Steam or the EA app; the original discs also work, patched to these versions |
| **Mods** | None: use unmodified files |

On Windows, install it, start it once, then find the folder **Command & Conquer Generals - Zero Hour**. On Steam: right-click the game, *Manage*, *Browse local files*.

It must contain:

```
Command & Conquer Generals - Zero Hour/
├── INIZH.big, W3DZH.big, TexturesZH.big ...   the expansion
├── Data/
└── ZH_Generals/                                the original game
    └── INI.big, W3D.big, Textures.big ...
```

The digital editions already have `ZH_Generals`. If yours does not (discs), create it and copy the `.big` files of the original Generals folder into it.

Only the French digital edition has been played by the author. Other languages should work but are untested.

## 2. Play

You need [Python](https://www.python.org/downloads/) 3.8 or later, and an up-to-date Chrome, Edge or Firefox. Allow about 2.5 GB of free space for the browser's copy of the game.

1. Download this repository (green **Code** button, **Download ZIP**) and unzip it.
2. Start the server with the path of your game:

   ```
   python3 play/server.py --game "C:\path\to\Command & Conquer Generals - Zero Hour"
   ```

   On Windows, type `py` instead of `python3`.
3. Open <http://localhost:8000/>, install the game in the browser, then play.

### On a phone or with friends

Browsers refuse WebGPU on plain `http://` addresses other than localhost, so the other devices need https. The simplest way is [mkcert](https://github.com/FiloSottile/mkcert), using the address of your computer on your network:

```
mkcert -install
mkcert -cert-file cert.pem -key-file key.pem localhost 192.168.1.20
python3 play/server.py --game "..." --lan --cert cert.pem --key key.pem
```

Install mkcert's root certificate on each device (see its documentation), then open `https://192.168.1.20:8000/` there. From 2 to 4 devices can play together. All of them must use the same version of this repository: reload the page everywhere after an update.

> **Do not put this server on the public Internet.** It has no password, and it would hand out the files of your game.

**To share one base:** choose *Observateur* as your army in the game lobby, then tap *Rejoindre* once the match has started.

If the picture looks wrong, add `?ancien` to the address to go back to the former renderer.

## 3. Change the code

See [build/README.md](build/README.md). What was added is listed in [CHANGES.md](CHANGES.md).

| Folder | Content |
|---|---|
| `play/` | the server, the page and the compiled engine |
| `engine/` | the full source code of the engine, with the changes |
| `build/` | how to compile it |
| `art/cockpits/` | the Blender scripts that draw the cockpits |

## Licence and credits

GPL-3.0 with Electronic Arts' additional terms: see [LICENSE.md](LICENSE.md). If you share a modified version, share its source code too.

- Electronic Arts: the original source code
- [GeneralsX](https://github.com/fbraz3/GeneralsX) and [TheSuperHackers](https://github.com/TheSuperHackers/GeneralsGameCode): the modern ports
- [origami-ltd/wasm-generals](https://github.com/origami-ltd/wasm-generals), commit `46382a383da270e16a60a28ecf342b569b998111`: the WebAssembly and WebGPU port this one starts from. Its web page (`web/`) is under another licence and is neither used nor included here; `engine/LICENSE.md` is its original notice.
- Liberation Sans: SIL Open Font License, see `licenses/`

Command & Conquer is a trademark of Electronic Arts.
