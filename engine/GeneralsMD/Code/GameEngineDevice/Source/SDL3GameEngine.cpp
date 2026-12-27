/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/*
** SDL3GameEngine.cpp
**
** Linux implementation of GameEngine using SDL3 for windowing/input.
**
** TheSuperHackers @feature CnC_Generals_Linux 07/02/2026
** Provides SDL3-based input and window management for Linux builds.
** Based on fighter19 reference implementation.
*/

#ifndef _WIN32

#include "SDL3GameEngine.h"
#include "NullAudioDevice/NullAudioManager.h"
// GeneralsX @build Mr. Meeseeks 16/06/2026 Make audio headers mutually exclusive to avoid redefinition conflicts
#ifdef SAGE_USE_MINIAUDIO
#include "MiniAudioDevice/MiniAudioManager.h"
#elif defined(SAGE_USE_OPENAL)
#include "OpenALAudioManager.h"
#endif
#include "SDL3Device/GameClient/SDL3Mouse.h"
#include "SDL3Device/GameClient/SDL3Keyboard.h"
#include "GameClient/Mouse.h"
#include "GameClient/Keyboard.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Gadget.h"
#include "GameClient/Shell.h"
#include "W3DDevice/GameLogic/W3DGameLogic.h"
#include "W3DDevice/GameClient/W3DGameClient.h"
#include "W3DDevice/Common/W3DModuleFactory.h"
#include "W3DDevice/Common/W3DThingFactory.h"
#include "W3DDevice/Common/W3DFunctionLexicon.h"
#include "W3DDevice/Common/W3DRadar.h"
#include "W3DDevice/GameClient/W3DParticleSys.h"
#include "W3DDevice/GameClient/W3DWebBrowser.h"
#include "StdDevice/Common/StdLocalFileSystem.h"
#include "StdDevice/Common/StdBIGFileSystem.h"
#include "Common/CommandLine.h"
#include "Common/FramePacer.h"
#include "Common/GlobalData.h"
#include "Common/MessageStream.h"
#include "GameLogic/VictoryConditions.h"
#include "GameLogic/Survival.h"
#include "GameLogic/SharedBase.h"
#include "Common/Recorder.h"
#include "Common/GameUtility.h"
#include "Common/ThingTemplate.h"
#include "GameLogic/Patrol.h"
#include "GameLogic/Weapon.h"
#include "GameLogic/WeaponSet.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/JetAIUpdate.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Module/SupplyCenterDockUpdate.h"
#include "Common/ActionManager.h"
#include "Common/SpecialPower.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameLogic/TerrainLogic.h"
#include "GameClient/TerrainVisual.h"
#include "Common/AudioAffect.h"
#include "Common/GameAudio.h"
#include "GameClient/MapUtil.h"
#include "GameNetwork/LANAPICallbacks.h"
#include "GameNetwork/NetworkInterface.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#include "WebGPUDevice/WebGPUD3D8.h"
#endif
#if defined(__EMSCRIPTEN__)
#include <deque>
#include <string>
#include "GameClient/Display.h"
#include "Common/GameState.h"
#include "Common/GameUtility.h"
#include "Common/Radar.h"
#include "GameClient/ControlBar.h"
#include "GameClient/ControlBarScheme.h"
#include "GameClient/Image.h"
#include "WW3D2/assetmgr.h"
#include "WW3D2/texture.h"
#include "GameClient/ParticleSys.h"
#include "GameNetwork/NetworkInterface.h"
#include "GameClient/InGameUI.h"
#include "GameClient/View.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(__EMSCRIPTEN__)
extern int __argc;
extern char **__argv;
extern void StartPressed();

// GeneralsX @feature Codex 04/08/2026 Expose deterministic browser CLI navigation without synthetic physical input.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXOpenLanMenu()
{
	if (TheShell == nullptr)
		return FALSE;
	TheShell->push("Menus/LanLobbyMenu.wnd", TRUE);
	return TRUE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXCommandLineArgc()
{
	return __argc;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXHasReplayArgument()
{
	for (Int index = 1; index < __argc; ++index)
	{
		if (__argv[index] != nullptr && stricmp(__argv[index], "-replay") == 0)
			return TRUE;
	}
	return FALSE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXQueuedReplayCount()
{
	return TheGlobalData != nullptr ? static_cast<Int>(TheGlobalData->m_simulateReplays.size()) : 0;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLogicFrame()
{
	return TheGameLogic != nullptr ? TheGameLogic->getFrame() : 0;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanSetIdentity(Int client)
{
	if (TheLAN == nullptr || client < 1 || client > 254)
		return FALSE;
	UnicodeString name;
	name.format(L"Browser%d", client);
	TheLAN->RequestSetName(name);
	return TRUE;
}

// GeneralsX @feature Codex 06/08/2026 Let the page choose the lobby name (ASCII, page-supplied).
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanSetName(const char *label)
{
	if (TheLAN == nullptr || label == nullptr || label[0] == '\0')
		return FALSE;
	AsciiString ascii(label);
	UnicodeString name;
	name.translate(ascii);
	TheLAN->RequestSetName(name);
	return TRUE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanHost()
{
	if (TheLAN == nullptr || TheLAN->GetMyGame() != nullptr)
		return FALSE;
	TheLAN->RequestGameCreate(L"GeneralsX", FALSE);
	return TRUE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanJoinFirst()
{
	if (TheLAN == nullptr || TheLAN->GetMyGame() != nullptr)
		return FALSE;
	LANGameInfo *game = TheLAN->LookupGameByListOffset(0);
	if (game == nullptr)
		return FALSE;
	TheLAN->RequestGameJoin(game);
	return TRUE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanAccept()
{
	if (TheLAN == nullptr || TheLAN->GetMyGame() == nullptr)
		return FALSE;
	TheLAN->RequestAccept();
	return TRUE;
}

// GeneralsX @feature Codex 05/08/2026 Expose the engine's cursor position so the page can draw the game cursor
// while the pointer is locked (the browser hides the OS cursor under pointer lock).
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXMouseX()
{
	return TheMouse != nullptr ? TheMouse->getMouseStatus()->pos.x : -1;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXMouseY()
{
	return TheMouse != nullptr ? TheMouse->getMouseStatus()->pos.y : -1;
}

// GeneralsX @feature Codex 05/08/2026 Engine-level mute for the browser Sound button.
// Never patch window.AudioContext for this: doing so wedges MiniAudio init and the game never starts.
// GeneralsX @bugfix Codex 06/08/2026 Mute through the script-volume slot, not setOn(): the on/off
// flags only gate NEW events, so muting left the looping music audible and unmuting never brought
// anything back. A volume write reaches every playing voice via m_volumeHasChanged, and the system
// (options) volumes stay untouched — unmute restores exactly what the player configured.
#include "Common/ArchiveFileSystem.h"
#include "Common/ArchiveFile.h"
#include "Common/LocalFileSystem.h"

EM_JS(int, GeneralsXEnsureResident, (const char *big, double offset, double size), {
	const ensure = globalThis.__gxEnsure;
	return ensure ? ensure(UTF8ToString(big), offset, size) : 1;
});

// 1 = safe to read this file synchronously (bytes resident, loose file, unknown file, or a
// blocking-tolerant moment: boot, frontend, match load screen).
// 0 = archive bytes still crossing the network — a background fetch was kicked, retry later.
extern "C" int GeneralsXFileResident(const char *name)
{
	if (TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isLoadingMap())
		return 1;
	if (name == nullptr || *name == '\0' || TheArchiveFileSystem == nullptr)
		return 1;
	if (TheLocalFileSystem != nullptr && TheLocalFileSystem->doesFileExist(name))
		return 1; // loose file on MEMFS: local read, no network involved
	AsciiString path(name);
	ArchiveFile *archive = TheArchiveFileSystem->getArchiveFile(path);
	if (archive == nullptr)
		return 1;
	const ArchivedFileInfo *info = archive->friend_getArchivedFileInfo(path);
	if (info == nullptr)
		return 1;
	// Small files (UI clicks, unit voices) must play on the trigger that asked for them — skipping
	// shifts the sound to its NEXT trigger, which is heard as menu-open playing on menu-close. A
	// couple of 256K chunks over the LAN is a one-time ~2-frame cost, cached forever after.
	// ponytail: 512K line; raise/lower if profiling shows first-play hitches or late voices.
	if (info->m_size <= 512 * 1024)
		return 1;
	return GeneralsXEnsureResident(archive->getName().str(), (double)info->m_offset, (double)info->m_size);
}

// ---- Touch play, driven by the web page ----
// The page turns gestures into these calls; they are queued and applied at the start of the next
// frame, one button change per frame so that a quick tap is never lost at a low frame rate.
struct TouchEvent { Int type; Int x; Int y; Int button; Int clicks; std::string text; };
static std::deque<TouchEvent> s_touchEvents;
static Bool s_touchPan = FALSE;
static ICoord2D s_touchPanFrom, s_touchPanTo;
static Real s_touchScrollX = 0.0f, s_touchScrollY = 0.0f;	// arrows held on the page, -1 to 1
static Real s_touchZoom = 1.0f;

enum { TOUCH_MOVE = 0, TOUCH_DOWN = 1, TOUCH_UP = 2, TOUCH_KEY = 3, TOUCH_TEXT = 4, TOUCH_COMMAND = 5, TOUCH_ORDER = 6 };

// 0: menu, control bar or cinematic (behave as a mouse). 1: battlefield. 2: battlefield while placing a building. 3: radar.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXTouchZone(Int x, Int y)
{
	if (TheGameLogic == nullptr || TheInGameUI == nullptr || TheWindowManager == nullptr || TheTacticalView == nullptr)
		return 0;
	if (!TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isLoadingMap() || TheGameLogic->isGamePaused())
		return 0;
	if ((TheShell != nullptr && TheShell->isShellActive()) || !TheInGameUI->getInputEnabled())
		return 0;
	if (x >= 0)
	{
		for (GameWindow *window = TheWindowManager->getWindowUnderCursor(x, y); window != nullptr; window = window->winGetParent())
		{
			if (TheRadar != nullptr && TheRadar->isRadarWindow(window) && rts::localPlayerHasRadar())
			{
				// a special power can be aimed on the radar: leave that touch to the game
				const CommandButton *command = TheInGameUI->getGUICommand();
				return command != nullptr && BitIsSet(command->getOptions(), NEED_TARGET_POS) ? 0 : 3;
			}
			if (!BitIsSet(window->winGetStatus(), WIN_STATUS_SEE_THRU))
				return 0;
		}
	}
	return TheInGameUI->getPendingPlaceType() != nullptr ? 2 : 1;
}

extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchPointer(Int type, Int x, Int y, Int button, Int clicks)
{
	if (type < TOUCH_MOVE || type > TOUCH_UP || s_touchEvents.size() > 500)
		return;
	if (type == TOUCH_MOVE && !s_touchEvents.empty() && s_touchEvents.back().type == TOUCH_MOVE)
		s_touchEvents.pop_back();
	s_touchEvents.push_back({ type, x, y, button, clicks, std::string() });
}

extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchCamera(Int fromX, Int fromY, Int toX, Int toY, float zoom)
{
	if (!s_touchPan)
	{
		s_touchPan = TRUE;
		s_touchPanFrom.x = fromX;
		s_touchPanFrom.y = fromY;
	}
	s_touchPanTo.x = toX;
	s_touchPanTo.y = toY;
	if (zoom > 0.2f && zoom < 5.0f)
		s_touchZoom *= zoom;
}

// Look at the place touched on the radar.
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchScroll(float x, float y)
{
	s_touchScrollX = max(-1.0f, min(1.0f, x));
	s_touchScrollY = max(-1.0f, min(1.0f, y));
}
// The minimap can be used: the player has a radar, and the power for it.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXTouchHasRadar()
{
	return GeneralsXTouchZone(-1, -1) != 0 && TheRadar != nullptr && rts::localPlayerHasRadar() ? 1 : 0;
}
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXTouchRadar(Int x, Int y)
{
	if (GeneralsXTouchZone(-1, -1) == 0 || TheRadar == nullptr || !rts::localPlayerHasRadar())
		return 0;
	ICoord2D pixel = { x, y };
	Coord3D world;
	return TheRadar->screenPixelToWorld(&pixel, &world) && TheTacticalView->userLookAt(&world) ? 1 : 0;
}

extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchRotate(float degrees)
{
	if (GeneralsXTouchZone(-1, -1) == 2)
		TheInGameUI->rotatePlacement(DEG_TO_RADF(degrees));
}

// The browser lost the GPU: the match itself is intact, so it is written to disk between two frames.
// GeneralsXRescue(1) asks for it; GeneralsXRescue(0) reads the state. 1: waiting, 2: saved, 3: nothing to save.
static const char *const RESCUE_FILE = "00009999.sav";
static Int s_rescue = 0;
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXRescue(Int ask)
{
	if (ask && s_rescue == 0)
		s_rescue = 1;
	return s_rescue;
}

static void RescueMatch()
{
	if (TheGameLogic == nullptr || TheGameState == nullptr || TheNetwork != nullptr || !TheGameLogic->isInGame() ||
		TheGameLogic->isInShellGame() || TheGameLogic->isLoadingMap())
	{
		s_rescue = 3;
		return;
	}
	UnicodeString description;
	description.translate("Reprise");
	s_rescue = TheGameState->saveGame(RESCUE_FILE, description, SAVE_FILE_TYPE_NORMAL) == SC_OK ? 2 : 3;
}

// What the page shows of the survival mode. 0: state (Survival::State, or -1 if it can be started), 1: wave,
// 2: enemies left, 3: seconds before the next wave.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXSurvival(Int what)
{
	if (TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isLoadingMap())
		return 0;
	switch (what)
	{
		case 0: return TheSurvival.canStart() ? -1 : TheSurvival.getState();
		case 1: return TheSurvival.getWave();
		case 2: return TheSurvival.getEnemies();
		case 3: return TheSurvival.getSeconds();
		case 4: return TheSurvival.getTest();
	}
	return 0;
}

// Shared base, for an observer. -1: 0 nothing to propose, 1 may join a base, 2 plays in the base of another.
// 0, 1, 2...: the players he may join, or -1 after the last one.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXShare(Int what)
{
	const Bool playing = TheGameLogic != nullptr && TheGameLogic->isInGame() && !TheGameLogic->isInShellGame() && !TheGameLogic->isLoadingMap()
		&& TheRecorder != nullptr && TheRecorder->getMode() != RECORDERMODETYPE_PLAYBACK && TheGameLogic->getFrame() > 0;
	if (!playing)
		return what < 0 ? 0 : -1;
	if (what < 0 && TheSharedBase.isGuest() && TheSharedBase.getOwner(TheSharedBase.getSelf()) != TheSharedBase.getSelf())
		return 2;
	for (Int i = 0, found = 0; i < ThePlayerList->getPlayerCount(); ++i)
		if (TheSharedBase.mayJoin(TheSharedBase.getSelf(), ThePlayerList->getNthPlayer(i)) && found++ == max(0, what))
			return what < 0 ? 1 : i;
	return what < 0 ? 0 : -1;
}

extern "C" EMSCRIPTEN_KEEPALIVE const char *GeneralsXShareName(Int player)
{
	static std::string name;
	name.clear();
	if (GeneralsXShare(-1) != 0 && player >= 0 && player < ThePlayerList->getPlayerCount())
	{
		const WideChar *text = ThePlayerList->getNthPlayer(player)->getPlayerDisplayName().str();
		for (; *text; ++text)
		{
			const UnsignedInt c = (UnsignedInt)*text;
			if (c < 0x80)
				name += (char)c;
			else if (c < 0x800)
			{
				name += (char)(0xC0 | (c >> 6));
				name += (char)(0x80 | (c & 0x3F));
			}
			else if (c < 0x10000)
			{
				name += (char)(0xE0 | (c >> 12));
				name += (char)(0x80 | ((c >> 6) & 0x3F));
				name += (char)(0x80 | (c & 0x3F));
			}
		}
	}
	return name.c_str();
}

// ---- Tactical map: a phone shows the match of this machine, chooses units and gives orders ----
// Only what the player of this machine may see leaves the engine, as on the radar. Positions: 0 to 4095 on each side.
static Bool MapPlace(Int x, Int y, Coord3D *place)
{
	Region3D extent;
	TheTerrainLogic->getExtent(&extent);
	place->x = extent.lo.x + extent.width() * max(0, min(4095, x)) / 4095.0f;
	place->y = extent.lo.y + extent.height() * max(0, min(4095, y)) / 4095.0f;
	place->z = TheTerrainLogic->getGroundHeight(place->x, place->y);
	return extent.width() > 0.0f && extent.height() > 0.0f;
}

static Bool MapShows(const Object *object, const Player *player)
{
	if (object->isEffectivelyDead() || object->isContained() || object->isOffMap() || object->getDrawable() == nullptr ||
		object->isKindOf(KINDOF_PROJECTILE) || object->isKindOf(KINDOF_MINE) || object->isKindOf(KINDOF_DRONE))
		return FALSE;
	if (object->getControllingPlayer() == player)
		return TRUE;
	if (object->getShroudedStatus(player->getPlayerIndex()) > OBJECTSHROUD_PARTIAL_CLEAR)
		return FALSE;
	return player->getRelationship(object->getTeam()) == ALLIES || object->testStatus(OBJECT_STATUS_DETECTED) ||
		!(object->testStatus(OBJECT_STATUS_STEALTHED) || object->testStatus(OBJECT_STATUS_DISGUISED));
}

// What the picture of a unit on the map needs, beside its name: 0 nothing special, 1 helicopter, 2 tracks, 3 wheels, 4 hero, 5 motorbike, 6 on foot, 7 boat
static Int MapNature(const Object *object)
{
	if (object->isKindOf(KINDOF_STRUCTURE))
		return 0;
	if (object->isKindOf(KINDOF_HERO))
		return 4;
	if (object->isKindOf(KINDOF_BOAT))
		return 7;
	const AIUpdateInterface *ai = object->getAI();
	if (object->isKindOf(KINDOF_AIRCRAFT))
		return ai != nullptr && ai->getJetAIUpdate() != nullptr && !object->isKindOf(KINDOF_PRODUCED_AT_HELIPAD) ? 0 : 1;
	if (object->isKindOf(KINDOF_INFANTRY))
		return 6;
	const Locomotor *loco = ai != nullptr ? ai->getCurLocomotor() : nullptr;
	if (loco == nullptr)
		return 0;
	return loco->getAppearance() == LOCO_TREADS ? 2 : loco->getAppearance() == LOCO_MOTORCYCLE ? 5 : 3;
}

static void MapObjects(std::string &out)
{
	const Player *player = rts::getObservedOrLocalPlayer();
	Region3D extent;
	TheTerrainLogic->getExtent(&extent);
	const Real width = 4095.0f / extent.width(), height = 4095.0f / extent.height();
	char text[160];
	// Same rule as the minimap of the game: without a working radar, no map. The units of the player are only counted.
	const Bool radar = rts::localPlayerHasRadar();
	snprintf(text, sizeof(text), "%d %d %u %u %d", (int)extent.width(), (int)extent.height(), TheGameLogic->getFrame(), player->getMoney()->countMoney(), radar ? 1 : 0);
	out = text;
	Coord3D corner[4];
	if (radar && TheTacticalView->getScreenCornerWorldPointsAtZ(&corner[0], &corner[1], &corner[2], &corner[3], TheTerrainLogic->getGroundHeight(TheTacticalView->getPosition2D().x, TheTacticalView->getPosition2D().y)) != PlaneClass::NO_INTERSECTION)
		for (Int i = 0; i < 4; ++i)
		{
			snprintf(text, sizeof(text), " %d %d", (int)((corner[i].x - extent.lo.x) * width), (int)((corner[i].y - extent.lo.y) * height));
			out += text;
		}
	Int count = 0;
	for (Object *object = TheGameLogic->getFirstObject(); object != nullptr && count < 1500; object = object->getNextObject())
	{
		if (!MapShows(object, player))
			continue;
		const Bool mine = object->getControllingPlayer() == player;
		if (!mine && !radar)
			continue;
		const Relationship relation = player->getRelationship(object->getTeam());
		Int kind;	// 0: soldier, 1: vehicle, 2: aircraft, 3: building, 4: worker, 5: supplies or technical building
		if (object->isKindOf(KINDOF_SUPPLY_SOURCE) || (object->isKindOf(KINDOF_TECH_BUILDING) && !mine))
			kind = 5;
		else if (object->isKindOf(KINDOF_STRUCTURE))
			kind = 3;
		else if (object->isKindOf(KINDOF_DOZER) || object->isKindOf(KINDOF_HARVESTER))
			kind = 4;
		else if (object->isKindOf(KINDOF_AIRCRAFT))
			kind = 2;
		else if (object->isKindOf(KINDOF_VEHICLE))
			kind = 1;
		else if (object->isKindOf(KINDOF_INFANTRY))
			kind = 0;
		else
			continue;
		if (!mine && relation == NEUTRAL && kind != 5)
			continue;	// scenery
		const Int side = mine ? 0 : relation == ALLIES ? 1 : relation == ENEMIES ? 2 : 3;
		const BodyModuleInterface *body = object->getBodyModule();
		const Real most = body != nullptr ? body->getMaxHealth() : 0.0f;
		const Int health = most > 0.0f ? (Int)(100.0f * body->getHealth() / most) : 100;
		const Bool idle = mine && kind == 4 && object->getAI() != nullptr && object->getAI()->isIdle();
		const Int flags = (mine && object->getDrawable()->isSelected() ? 1 : 0) | (idle ? 2 : 0) | (mine && object->isSelectable() ? 4 : 0);
		snprintf(text, sizeof(text), "\n%u %d %d %d %d %d %d %d %d %.60s", (unsigned int)object->getID(), kind, side, flags,
			radar ? (int)((object->getPosition()->x - extent.lo.x) * width) : 0, radar ? (int)((object->getPosition()->y - extent.lo.y) * height) : 0,
			(int)(object->getOrientation() * 100.0f), health, MapNature(object), object->getTemplate()->getName().str());
		out += text;
		++count;
	}
}

// 0: what is on the map, 1: the ground (160 x 160, 3 characters a point, from the south-west), 2: the fog (64 x 64)
extern "C" EMSCRIPTEN_KEEPALIVE const char *GeneralsXMap(Int what)
{
	static std::string out;
	out.clear();
	if (TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isLoadingMap() ||
		TheTerrainLogic == nullptr || TheTerrainVisual == nullptr || TheTacticalView == nullptr || rts::getObservedOrLocalPlayer() == nullptr)
		return "";
	Region3D extent;
	TheTerrainLogic->getExtent(&extent);
	if (extent.width() <= 0.0f || extent.height() <= 0.0f)
		return "";
	if (what == 0)
		MapObjects(out);
	else if (!rts::localPlayerHasRadar())
		return "";
	else if (what == 1)
	{
		enum { SIDE = 160 };
		for (Int j = 0; j < SIDE; ++j)
			for (Int i = 0; i < SIDE; ++i)
			{
				const Real x = extent.lo.x + extent.width() * (i + 0.5f) / SIDE, y = extent.lo.y + extent.height() * (j + 0.5f) / SIDE;
				RGBColor color;
				color.red = color.green = color.blue = 0.3f;
				if (TheTerrainLogic->isUnderwater(x, y))
				{
					color.red = 0.13f;
					color.green = 0.27f;
					color.blue = 0.38f;
				}
				else
				{
					TheTerrainVisual->getTerrainColorAt(x, y, &color);
					// lit from the north-west, so that hills and cliffs can be seen
					const Real step = extent.width() / SIDE;
					const Real light = 1.0f + max(-0.45f, min(0.45f, (TheTerrainLogic->getGroundHeight(x + step, y - step) - TheTerrainLogic->getGroundHeight(x - step, y + step)) / (step * -4.0f)));
					color.red *= light;
					color.green *= light;
					color.blue *= light;
				}
				out += (char)(48 + (Int)(63.0f * max(0.0f, min(1.0f, color.red))));
				out += (char)(48 + (Int)(63.0f * max(0.0f, min(1.0f, color.green))));
				out += (char)(48 + (Int)(63.0f * max(0.0f, min(1.0f, color.blue))));
			}
	}
	else
	{
		const Int player = rts::getObservedOrLocalPlayer()->getPlayerIndex();
		for (Int j = 0; j < 64; ++j)
			for (Int i = 0; i < 64; ++i)
			{
				Coord3D place;
				place.x = extent.lo.x + extent.width() * (i + 0.5f) / 64;
				place.y = extent.lo.y + extent.height() * (j + 0.5f) / 64;
				place.z = 0.0f;
				const CellShroudStatus status = ThePartitionManager->getShroudStatusForPlayer(player, &place);
				out += status == CELLSHROUD_CLEAR ? '0' : status == CELLSHROUD_FOGGED ? '1' : '2';
			}
	}
	return out.c_str();
}

// Orders of the phone. They become the same messages as those of the mouse, so a network match stays in step.
// 1: look at a place, 2: choose these units (text: their numbers), 3: move, 4: move and attack on the way,
// 11: go back and forth along the line of the text, 5: attack this object (x), 6: stop, 7: scatter, 8: make group x, 9: choose group x, 10: look at this unit of the player (x)
// The places of the map (1, 3, 4, 5) need the radar, as in the game.
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXMapOrder(Int order, Int x, Int y, const char *text)
{
	if (s_touchEvents.size() < 200)
		s_touchEvents.push_back({ TOUCH_ORDER, x, y, order, 0, std::string(text != nullptr ? text : "") });
}

static void ApplyMapOrder(const TouchEvent &touch)
{
	Coord3D place;
	if (!MapPlace(touch.x, touch.y, &place) || !rts::getObservedOrLocalPlayer()->isLocalPlayer())
		return;
	if ((touch.button == 1 || (touch.button >= 3 && touch.button <= 5)) && !rts::localPlayerHasRadar())
		return;
	const Bool chosen = TheInGameUI->getSelectCount() > 0 && TheInGameUI->getFirstSelectedDrawable()->getObject() != nullptr &&
		TheInGameUI->getFirstSelectedDrawable()->getObject()->isLocallyControlled();
	switch (touch.button)
	{
		case 1:
			TheTacticalView->userLookAt(&place);
			break;
		case 10:
		{
			const Object *mine = TheGameLogic->findObjectByID((ObjectID)touch.x);
			if (mine != nullptr && mine->isLocallyControlled() && !mine->isEffectivelyDead())
				TheTacticalView->userLookAt(mine->getPosition());
			break;
		}
		case 2:
		{
			TheInGameUI->deselectAllDrawables();
			std::vector<ObjectID> units;
			const char *next = touch.text.c_str();
			while (*next != '\0' && units.size() < 400)
			{
				char *end = nullptr;
				const unsigned long id = strtoul(next, &end, 10);
				if (end == next)
					break;
				next = end;
				Object *object = TheGameLogic->findObjectByID((ObjectID)id);
				if (object == nullptr || !object->isLocallyControlled() || !object->isSelectable() || object->isContained() || object->isEffectivelyDead() ||
					object->getDrawable() == nullptr || object->getDrawable()->isSelected())
					continue;
				TheInGameUI->selectDrawable(object->getDrawable());
				units.push_back(object->getID());
			}
			if (units.empty())
				break;
			GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_CREATE_SELECTED_GROUP);
			message->appendBooleanArgument(TRUE);
			for (size_t i = 0; i < units.size(); ++i)
				message->appendObjectIDArgument(units[i]);
			break;
		}
		case 3:
		case 4:
			if (chosen)
				TheMessageStream->appendMessage(touch.button == 3 ? GameMessage::MSG_DO_MOVETO : GameMessage::MSG_DO_ATTACKMOVETO)->appendLocationArgument(place);
			break;
		case 5:
		{
			const Object *target = TheGameLogic->findObjectByID((ObjectID)touch.x);
			if (chosen && target != nullptr && MapShows(target, ThePlayerList->getLocalPlayer()) && ThePlayerList->getLocalPlayer()->getRelationship(target->getTeam()) == ENEMIES)
				TheMessageStream->appendMessage(GameMessage::MSG_DO_ATTACK_OBJECT)->appendObjectIDArgument(target->getID());
			break;
		}
		case 6:
		case 7:
			if (chosen)
				TheMessageStream->appendMessage(touch.button == 6 ? GameMessage::MSG_DO_STOP : GameMessage::MSG_DO_SCATTER);
			break;
		case 8:
			if (chosen && touch.x >= 0 && touch.x < 10)
				TheMessageStream->appendMessage((GameMessage::Type)(GameMessage::MSG_META_CREATE_TEAM0 + touch.x));
			break;
		case 9:
			if (touch.x >= 0 && touch.x < 10)
				TheMessageStream->appendMessage((GameMessage::Type)(GameMessage::MSG_META_SELECT_TEAM0 + touch.x));
			break;
	}
}

// See the match from a unit. 0: how (0 ordinary camera, 1 through its eyes, 2 from behind).
// 1: the kind of unit chosen or watched (0 none, 1 soldier, 2 vehicle, 3 aircraft). 2: 1 when the player may drive the unit seen from.
static const Object *UnitToWatch()
{
	if (TheTacticalView->getUnitViewMode() != View::UNIT_VIEW_NONE)
		return TheGameLogic->findObjectByID(TheTacticalView->getUnitView());
	const DrawableList *chosen = TheInGameUI->getAllSelectedDrawables();
	for (DrawableList::const_iterator it = chosen->begin(); it != chosen->end(); ++it)
	{
		const Object *object = *it != nullptr ? (*it)->getObject() : nullptr;
		if (object != nullptr && object->isLocallyControlled() && !object->isEffectivelyDead() &&
			(object->isKindOf(KINDOF_INFANTRY) || object->isKindOf(KINDOF_VEHICLE)))
			return object;
	}
	return nullptr;
}
static const Object *UnitToDrive();
static Bool IsPlane(const Object *object)
{
	return object != nullptr && object->getAI() != nullptr && object->getAI()->getJetAIUpdate() != nullptr && !object->isKindOf(KINDOF_PRODUCED_AT_HELIPAD);
}
static Real s_driveHeight = 1.0f;
static Bool s_enemyNear = FALSE;
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXUnitView(Int what)
{
	if (GeneralsXTouchZone(-1, -1) == 0)
		return 0;
	if (what == 0)
		return TheTacticalView->getUnitViewMode();
	if (what == 2)
	{	// 2: a plane
		const Object *object = UnitToDrive();
		return object == nullptr ? 0 : IsPlane(object) ? 2 : 1;
	}
	if (what == 3)	// a helicopter: 1 to 101, its height
	{
		const Object *object = UnitToDrive();
		return object != nullptr && object->isKindOf(KINDOF_AIRCRAFT) && !IsPlane(object) ? 1 + REAL_TO_INT(s_driveHeight * 100.0f) : 0;
	}
	if (what == 4)	// the cockpit to draw: 1 on wheels, 2 tank, 3 helicopter, 4 plane, 5 attack helicopter
	{
		const Object *object = TheGameLogic->findObjectByID(TheTacticalView->getUnitView());
		for (Int i = 0; i < 4 && object != nullptr && object->getContainedBy() != nullptr; ++i)
			object = object->getContainedBy();
		const AIUpdateInterface *ai = object != nullptr && object->isKindOf(KINDOF_VEHICLE) ? object->getAI() : nullptr;
		if (ai == nullptr)
			return 0;
		if (object->isKindOf(KINDOF_AIRCRAFT))
			return ai->getJetAIUpdate() != nullptr && !object->isKindOf(KINDOF_PRODUCED_AT_HELIPAD) ? 4 : object->isKindOf(KINDOF_PRODUCED_AT_HELIPAD) ? 5 : 3;
		const Locomotor *loco = ai->getCurLocomotor();
		return loco == nullptr || loco->getAppearance() == LOCO_MOTORCYCLE ? 0 : loco->getAppearance() == LOCO_TREADS ? 2 : 1;
	}
	if (what == 5)	// the cockpit lets the outside be seen: an enemy in reach, or a unit the enemies cannot see
	{
		const Object *object = TheGameLogic->findObjectByID(TheTacticalView->getUnitView());
		for (Int i = 0; i < 4 && object != nullptr && object->getContainedBy() != nullptr; ++i)
			object = object->getContainedBy();
		if (object == nullptr)
			return 0;
		return s_enemyNear || (object->testStatus(OBJECT_STATUS_STEALTHED) && !object->testStatus(OBJECT_STATUS_DETECTED)) ? 1 : 0;
	}
	const Object *object = UnitToWatch();
	return object == nullptr ? 0 : object->isKindOf(KINDOF_INFANTRY) ? 1 : object->isKindOf(KINDOF_AIRCRAFT) ? 3 : 2;
}
static void ApplyUnitView(Bool leave)
{
	const Object *object = UnitToWatch();
	if (leave || object == nullptr)
		TheTacticalView->setUnitView(INVALID_ID, View::UNIT_VIEW_NONE);
	else if (!TheTacticalView->isUserControlLocked())
		TheTacticalView->setUnitView(object->getID(), TheTacticalView->getUnitViewMode() == View::UNIT_VIEW_BEHIND ? View::UNIT_VIEW_EYES : View::UNIT_VIEW_BEHIND);
}

static void normAngle(Real &angle)
{
	while (angle > PI) angle -= 2 * PI;
	while (angle < -PI) angle += 2 * PI;
}

// Drive the unit seen from. x: right, y: ahead, each from -1 to 1; 0, 0 lets go. Pulling back turns the unit around.
static Real s_driveX = 0.0f, s_driveY = 0.0f;
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXDrive(float x, float y)
{
	s_driveX = max(-1.0f, min(1.0f, x));
	s_driveY = max(-1.0f, min(1.0f, y));
}
static const Object *UnitToDrive()
{
	if (TheTacticalView->getUnitViewMode() == View::UNIT_VIEW_NONE || TheTacticalView->isUserControlLocked())
		return nullptr;
	const Object *object = TheGameLogic->findObjectByID(TheTacticalView->getUnitView());
	for (Int i = 0; i < 4 && object != nullptr && object->getContainedBy() != nullptr; ++i)
		object = object->getContainedBy();
	if (object == nullptr || !object->isLocallyControlled() || object->isEffectivelyDead() || !object->isMobile() || (!object->isKindOf(KINDOF_INFANTRY) && !object->isKindOf(KINDOF_VEHICLE)) ||
		object->getAIUpdateInterface() == nullptr)
		return nullptr;
	return object;
}
// Helicopter: 1 climbs, -1 goes down, 0 stays. Never above the ordinary height of the game.
static Int s_driveClimb = 0;
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXDriveClimb(Int way)
{
	s_driveClimb = way > 0 ? 1 : way < 0 ? -1 : 0;
}
static void SendDriveHeight(ObjectID id)
{
	GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE);
	message->appendObjectIDArgument(id);
	message->appendRealArgument(s_driveHeight);
}
static void ApplyDriveHeight()
{
	static ObjectID flown = INVALID_ID;
	static double last = 0.0, sent = 0.0;
	static Real told = 1.0f;
	if (GeneralsXTouchZone(-1, -1) == 0 || TheMessageStream == nullptr)
	{
		flown = INVALID_ID;
		s_driveHeight = told = 1.0f;
		return;
	}
	if (TheGameLogic->isGamePaused())
		return;
	const double now = emscripten_get_now();
	const Real elapsed = (Real)min(now - last, 100.0) / 1000.0f;
	last = now;
	const Object *object = UnitToDrive();
	const ObjectID id = object != nullptr && object->isKindOf(KINDOF_AIRCRAFT) && !IsPlane(object) ? object->getID() : INVALID_ID;
	if (id != flown)
	{
		// left: back to its ordinary height
		s_driveHeight = 1.0f;
		if (flown != INVALID_ID && told < 1.0f)
			SendDriveHeight(flown);
		flown = id;
		told = 1.0f;
	}
	if (id == INVALID_ID)
		return;
	s_driveHeight = max(0.0f, min(1.0f, s_driveHeight + s_driveClimb * elapsed / 2.0f));
	if (s_driveHeight != told && now - sent > 150.0)
	{
		SendDriveHeight(id);
		told = s_driveHeight;
		sent = now;
	}
}
// a unit that must stop to shoot does not go on while it shoots
static Bool s_driveHolds = FALSE;

// What the unit seen from can do around it: the nearest place for each action. Asked by the page, a few times a second.
static ObjectID s_actTargets[DRIVE_ACT_COUNT];
static ObjectID s_actUnit = INVALID_ID;
static const CommandButton *s_actCapture = nullptr;
static Bool s_actWaits = FALSE;		// the keys still held do not take back the order just given
static void OfferAction(Int action, ObjectID target, Real distance, Real most)
{
	static Real nearest[DRIVE_ACT_COUNT];
	if (distance <= most && (s_actTargets[action] == INVALID_ID || distance < nearest[action]))
	{
		s_actTargets[action] = target;
		nearest[action] = distance;
	}
}
static const CommandButton *CaptureButton(const Object *unit)
{
	const CommandSet *set = TheControlBar != nullptr ? TheControlBar->findCommandSet(unit->getCommandSetString()) : nullptr;
	for (Int i = 0; set != nullptr && i < MAX_COMMANDS_PER_SET; ++i)
	{
		const CommandButton *command = set->getCommandButton(i);
		if (command == nullptr || command->getCommandType() != GUI_COMMAND_SPECIAL_POWER || command->getSpecialPowerTemplate() == nullptr)
			continue;
		const SpecialPowerType type = command->getSpecialPowerTemplate()->getSpecialPowerType();
		if (type == SPECIAL_INFANTRY_CAPTURE_BUILDING || type == SPECIAL_BLACKLOTUS_CAPTURE_BUILDING)
			return command;
	}
	return nullptr;
}
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXDriveActions()
{
	static double last = -1000.0;
	static Int offered = 0;
	const double now = emscripten_get_now();
	if (now - last < 200.0)
		return offered;
	last = now;
	offered = 0;
	for (Int i = 0; i < DRIVE_ACT_COUNT; ++i)
		s_actTargets[i] = INVALID_ID;
	s_actUnit = INVALID_ID;
	if (GeneralsXTouchZone(-1, -1) == 0 || TheActionManager == nullptr || TheTacticalView->getUnitViewMode() == View::UNIT_VIEW_NONE || TheTacticalView->isUserControlLocked())
		return 0;
	const Object *seen = TheGameLogic->findObjectByID(TheTacticalView->getUnitView());
	if (seen == nullptr || !seen->isLocallyControlled() || seen->isEffectivelyDead())
		return 0;
	if (seen->getContainedBy() != nullptr && seen->getContainedBy()->isKindOf(KINDOF_STRUCTURE))
	{
		s_actUnit = seen->getID();
		s_actTargets[DRIVE_ACT_EXIT] = seen->getContainedBy()->getID();
		return offered = 1 << DRIVE_ACT_EXIT;
	}
	const Object *unit = UnitToDrive();
	if (unit == nullptr || unit->isContained() || IsPlane(unit))
		return 0;
	s_actUnit = unit->getID();
	const Bool flies = unit->isKindOf(KINDOF_AIRCRAFT), infantry = unit->isKindOf(KINDOF_INFANTRY), builder = unit->isKindOf(KINDOF_DOZER);
	const Bool gathers = unit->getAI()->getSupplyTruckAIInterface() != nullptr;
	s_actCapture = infantry ? CaptureButton(unit) : nullptr;
	static const NameKeyType centerKey = NAMEKEY("SupplyCenterDockUpdate");
	for (const Object *other = TheGameLogic->getFirstObject(); other != nullptr; other = other->getNextObject())
	{
		if (other == unit || other->isEffectivelyDead() || (!other->isKindOf(KINDOF_STRUCTURE) && !other->isKindOf(KINDOF_VEHICLE)))
			continue;
		const Real x = other->getPosition()->x - unit->getPosition()->x, y = other->getPosition()->y - unit->getPosition()->y;
		const Real distance = max(0.0f, sqrtf(x * x + y * y) - other->getGeometryInfo().getBoundingCircleRadius());
		const Real anywhere = 1.0e9f;
		if (gathers && other->isKindOf(KINDOF_STRUCTURE) && TheActionManager->canTransferSuppliesAt(unit, other))
			OfferAction(other->findUpdateModule(centerKey) != nullptr ? DRIVE_ACT_UNLOAD : DRIVE_ACT_LOAD, other->getID(), distance, anywhere);
		if (!infantry && TheActionManager->canGetRepairedAt(unit, other, CMD_FROM_PLAYER))
			OfferAction(DRIVE_ACT_REPAIRED, other->getID(), distance, anywhere);
		if (infantry && TheActionManager->canGetHealedAt(unit, other, CMD_FROM_PLAYER))
			OfferAction(DRIVE_ACT_HEALED, other->getID(), distance, anywhere);
		if (distance > 250.0f)
			continue;
		if (builder && TheActionManager->canRepairObject(unit, other, CMD_FROM_PLAYER))
			OfferAction(DRIVE_ACT_REPAIR, other->getID(), distance, 250.0f);
		if (builder && TheActionManager->canResumeConstructionOf(unit, other, CMD_FROM_PLAYER))
			OfferAction(DRIVE_ACT_BUILD, other->getID(), distance, 250.0f);
		if (s_actCapture != nullptr && TheActionManager->canCaptureBuilding(unit, other, CMD_FROM_PLAYER))
			OfferAction(DRIVE_ACT_CAPTURE, other->getID(), distance, 200.0f);
		if (!flies && distance < 120.0f && unit->getRelationship(other) != ENEMIES && !(other->getContain() != nullptr && other->getContain()->isHealContain()) &&
			TheActionManager->canEnterObject(unit, other, CMD_FROM_PLAYER, CHECK_CAPACITY))
			OfferAction(DRIVE_ACT_ENTER, other->getID(), distance, 120.0f);
	}
	if (!unit->isKindOf(KINDOF_MOB_NEXUS) && unit->getContain() != nullptr && unit->getContain()->getContainedItemsList() != nullptr)
	{
		const ContainedItemsList *items = unit->getContain()->getContainedItemsList();
		for (ContainedItemsList::const_iterator it = items->begin(); it != items->end(); ++it)
			if (*it != nullptr && !(*it)->isKindOf(KINDOF_PORTABLE_STRUCTURE) && ((*it)->isKindOf(KINDOF_INFANTRY) || (*it)->isKindOf(KINDOF_VEHICLE)))
				s_actTargets[DRIVE_ACT_EVACUATE] = unit->getID();
	}
	for (Int i = 1; i < DRIVE_ACT_COUNT; ++i)
		if (s_actTargets[i] != INVALID_ID)
			offered |= 1 << i;
	return offered;
}
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXDriveAct(Int action)
{
	if (action <= 0 || action >= DRIVE_ACT_COUNT || (GeneralsXDriveActions() & (1 << action)) == 0 || TheMessageStream == nullptr || TheGameLogic->isGamePaused())
		return 0;
	if (action == DRIVE_ACT_CAPTURE)
	{
		// the message of the button of the game
		GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DO_SPECIAL_POWER_AT_OBJECT);
		message->appendIntegerArgument(s_actCapture->getSpecialPowerTemplate()->getID());
		message->appendObjectIDArgument(s_actTargets[action]);
		message->appendIntegerArgument(s_actCapture->getOptions());
		message->appendObjectIDArgument(s_actUnit);
	}
	else
	{
		GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE);
		message->appendObjectIDArgument(s_actUnit);
		message->appendObjectIDArgument(s_actTargets[action]);
		message->appendIntegerArgument(action);
	}
	s_actWaits = TRUE;
	s_driveHeight = 1.0f;
	return 1;
}

// A plane never stops: pushed once, it takes off and goes on ahead by itself; left and right turn it; pulled, it comes back to land.
static void ApplyPlane(const Object *object, double now)
{
	static ObjectID flown = INVALID_ID;
	static Bool ahead = FALSE, was = FALSE;
	static Real heading = 0.0f, sentHeading = 0.0f;
	static double last = 0.0, sent = 0.0;
	if (object == nullptr)
	{
		flown = INVALID_ID;
		return;
	}
	const Bool pulled = s_driveY < -0.4f, pushed = !pulled && s_driveX * s_driveX + s_driveY * s_driveY > 0.04f;
	const Real body = object->getOrientation();
	if (flown != object->getID())
	{
		flown = object->getID();
		ahead = FALSE;
		was = pulled;
	}
	const Bool released = !pulled || was;
	was = pulled;
	if (s_driveHolds)	// sent on a target
	{
		ahead = FALSE;
		return;
	}
	if (pulled)
	{
		if (!released)
			TheMessageStream->appendMessage(GameMessage::MSG_DRIVE)->appendObjectIDArgument(flown);
		ahead = FALSE;
		return;
	}
	const AIUpdateInterface *ai = object->getAI();
	const Bool busy = ai->getJetAIUpdate()->friend_isTakeoffOrLandingInProgress(), flies = !busy && object->isSignificantlyAboveTerrain();
	if (pushed && !ahead)
	{
		ahead = TRUE;
		heading = body;
		sent = 0.0;
		last = now;
	}
	else if (ahead && !pushed && flies && ai->isAttacking())
		ahead = FALSE;	// an order given with the mouse
	if (ahead && !pushed && flies && ai->getJetAIUpdate()->isOutOfSpecialReloadAmmo())
	{
		// no more missiles: back to load them, unless the player holds the stick
		TheMessageStream->appendMessage(GameMessage::MSG_DRIVE)->appendObjectIDArgument(flown);
		ahead = FALSE;
	}
	if (!ahead)
		return;
	const Real elapsed = (Real)min(now - last, 100.0) / 1000.0f;
	last = now;
	if (flies)
	{
		heading -= s_driveX * elapsed * DEG_TO_RADF(100.0f);
		Real turn = heading - body;
		normAngle(turn);
		const Real most = DEG_TO_RADF(70.0f);
		heading = body + max(-most, min(most, turn));
		normAngle(heading);
	}
	else
		heading = body;
	Real since = heading - sentHeading;
	normAngle(since);
	if (busy || now - sent < (flies ? 130.0 : 2000.0) || (now - sent < 500.0 && fabs(since) < DEG_TO_RADF(3.0f)))
		return;
	sent = now;
	sentHeading = heading;
	Coord3D place = *object->getPosition();
	place.x += Cos(heading) * 900.0f;
	place.y += Sin(heading) * 900.0f;
	Region3D extent;
	TheTerrainLogic->getExtent(&extent);
	place.x = max(extent.lo.x + 5.0f, min(extent.hi.x - 5.0f, place.x));
	place.y = max(extent.lo.y + 5.0f, min(extent.hi.y - 5.0f, place.y));
	place.z = TheTerrainLogic->getGroundHeight(place.x, place.y);
	GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE);
	message->appendObjectIDArgument(flown);
	message->appendLocationArgument(place);
}
static void ApplyDrive()
{
	static ObjectID driven = INVALID_ID;
	static Real heading = 0.0f;
	static Bool back = FALSE, turning = FALSE;
	static double last = 0.0, sent = 0.0;
	static Real sentHeading = 0.0f;
	const double now = emscripten_get_now();
	const Object *object = GeneralsXTouchZone(-1, -1) != 0 && TheMessageStream != nullptr && !TheGameLogic->isGamePaused() ? UnitToDrive() : nullptr;
	ApplyPlane(IsPlane(object) ? object : nullptr, now);
	if (object != nullptr && (s_driveHolds || IsPlane(object)))
	{
		driven = INVALID_ID;
		return;
	}
	const Bool pushed = object != nullptr && s_driveX * s_driveX + s_driveY * s_driveY > 0.04f;
	if (s_actWaits)
	{
		// the unit is busy with what it was sent to do, until it is driven anew
		if (!pushed)
			s_actWaits = FALSE;
		driven = INVALID_ID;
		return;
	}
	if (!pushed)
	{
		// let go: stop there
		if (driven != INVALID_ID && object != nullptr && object->getID() == driven)
			TheMessageStream->appendMessage(GameMessage::MSG_DRIVE)->appendObjectIDArgument(driven);
		driven = INVALID_ID;
		return;
	}
	const Real body = object->getOrientation();
	if (driven != object->getID())
	{
		driven = object->getID();
		heading = body;
		back = turning = FALSE;
		last = now;
		sent = 0.0;
	}
	const Real elapsed = (Real)min(now - last, 100.0) / 1000.0f;
	last = now;
	const Bool pulled = s_driveY < -0.4f;
	if (pulled && !back)
	{
		heading = body + PI;
		turning = TRUE;
		sent = 0.0;
	}
	back = pulled;
	heading -= s_driveX * elapsed * DEG_TO_RADF(object->isKindOf(KINDOF_INFANTRY) ? 150.0f : 110.0f);
	normAngle(heading);
	Real ahead = heading - body;
	normAngle(ahead);
	// the wheel turns no further than the body can follow, except for a half-turn
	const Real most = DEG_TO_RADF(75.0f);
	if (fabs(ahead) <= most)
		turning = FALSE;
	else if (!turning)
	{
		heading = body + (ahead > 0.0f ? most : -most);
		normAngle(heading);
	}
	// a new order when the wheel turned, or before the end of the way
	Real since = heading - sentHeading;
	normAngle(since);
	if (now - sent < 130.0 || (now - sent < 500.0 && fabs(since) < DEG_TO_RADF(3.0f)))
		return;
	sent = now;
	sentHeading = heading;
	Coord3D place = *object->getPosition();
	// further for a helicopter: it would brake before the next order
	const Real distance = object->isKindOf(KINDOF_AIRCRAFT) ? 350.0f : 130.0f;
	place.x += Cos(heading) * distance;
	place.y += Sin(heading) * distance;
	Region3D extent;
	TheTerrainLogic->getExtent(&extent);
	place.x = max(extent.lo.x + 5.0f, min(extent.hi.x - 5.0f, place.x));
	place.y = max(extent.lo.y + 5.0f, min(extent.hi.y - 5.0f, place.y));
	place.z = TheTerrainLogic->getGroundHeight(place.x, place.y);
	GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE);
	message->appendObjectIDArgument(driven);
	message->appendLocationArgument(place);
	if (object->isKindOf(KINDOF_AIRCRAFT))
		message->appendRealArgument(s_driveHeight);
}

// The unit seen from shoots. Its target is the enemy nearest to the middle of the image, marked on the screen.
static Bool s_driveFire = FALSE;
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXDriveFire(Int held)
{
	s_driveFire = held != 0;
}
// What it aims at. The page asks and chooses with GeneralsXAim.
static ObjectID s_aim = INVALID_ID;
static HitState s_aimHit = HIT_NEVER;
static Bool s_aimChosen = FALSE;	// by the player: kept until it is gone or left far behind
static Real AimRange(const Object *object, Bool freely)
{
	Real range = 0.0f;
	for (Int i = 0; i < WEAPONSLOT_COUNT; ++i)
		if (const Weapon *weapon = object->getWeaponInWeaponSlot((WeaponSlotType)i))
			range = max(range, freely ? Patrol::freeRange(object, weapon) : weapon->getAttackRange(object));
	return range > 0.0f ? max(100.0f, range) : 320.0f;
}
static Bool AimAllowed(const Object *object, const Object *other)
{
	const Player *player = object->getControllingPlayer();
	return other != object && player->getRelationship(other->getTeam()) == ENEMIES && MapShows(other, player);
}
static Real AimAway(const Object *object, const Object *other)
{
	const Real dx = other->getPosition()->x - object->getPosition()->x, dy = other->getPosition()->y - object->getPosition()->y;
	return max(0.0f, sqrtf(dx * dx + dy * dy) - other->getGeometryInfo().getBoundingCircleRadius());
}
static Bool AimOnScreen(const Object *other, ICoord2D *on)
{
	Coord3D middle = *other->getPosition();
	middle.z += other->getGeometryInfo().getMaxHeightAbovePosition() * 0.5f;
	return TheTacticalView->worldToScreen(&middle, on);
}
static void ShowAim(const Object *object, Bool freely)
{
	const Object *target = s_aim != INVALID_ID ? TheGameLogic->findObjectByID(s_aim) : nullptr;
	if (target == nullptr)
	{
		s_aim = INVALID_ID;
		s_aimChosen = FALSE;
	}
	s_aimHit = target != nullptr ? Patrol::canHit(object, target, freely) : HIT_NEVER;
	TheTacticalView->setUnitViewAim(s_aim, s_aimHit == HIT_NOW, s_aimChosen);
}
// 0: what a shot would do now (HitState, plus 16 if the player chose the target himself), or -1: it does not shoot.
// 1, 2: the next target, the one before. 3 to 6: the nearest one on the left, the right, above, below.
// 7: the enemy at this place of the screen. 8: choose by itself again. 1 if there is a new target.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXAim(Int what, Int x, Int y)
{
	const Object *object = GeneralsXTouchZone(-1, -1) != 0 ? UnitToDrive() : nullptr;
	if (object == nullptr || !object->isAbleToAttack())
		return what == 0 ? -1 : 0;
	if (what == 0)
		return s_aimHit | (s_aimChosen ? 16 : 0);
	if (what == 7 && TheInGameUI->getGUICommand() != nullptr)
		return 0;	// the click is for a power, or an order that waits for its target
	const Bool freely = Patrol::firesFreely(object);
	if (what == 8)
	{
		s_aimChosen = FALSE;
		return 0;
	}
	const Real most = AimRange(object, freely) * (IsPlane(object) ? 5.0f : 2.0f);
	const Int width = max(1, TheTacticalView->getWidth()), height = max(1, TheTacticalView->getHeight());
	const Object *now = s_aim != INVALID_ID ? TheGameLogic->findObjectByID(s_aim) : nullptr;
	ICoord2D from;
	from.x = width / 2;
	from.y = height / 2;
	if (now != nullptr)
		AimOnScreen(now, &from);
	const Object *found = nullptr, *around = nullptr;
	Real best = 1.0e9f, farthest = -1.0e9f;
	for (const Object *other = TheGameLogic->getFirstObject(); other != nullptr; other = other->getNextObject())
	{
		ICoord2D on;
		if ((other == now && what != 7) || !AimAllowed(object, other) || AimAway(object, other) > most || !AimOnScreen(other, &on))
			continue;
		Real score, back = -1.0e9f;
		if (what == 7)
		{
			// a finger is not precise, and what is close is large
			const Real size = other->getGeometryInfo().getBoundingCircleRadius() / max(30.0f, AimAway(object, other)) * width * 0.5f;
			const Real miss = sqrtf(sqr((Real)(on.x - x)) + sqr((Real)(on.y - y)));
			if (miss > max(width * 0.045f, min(width * 0.2f, size)))
				continue;
			score = miss;
		}
		else
		{
			const Real right = on.x - from.x, down = on.y - from.y;
			Real along, across;
			switch (what)
			{
				case 1: along = right + down * 0.001f; across = 0.0f; break;
				case 2: along = -right - down * 0.001f; across = 0.0f; break;
				case 3: along = -right; across = down; break;
				case 4: along = right; across = down; break;
				case 5: along = -down; across = right; break;
				case 6: along = down; across = right; break;
				default: return 0;
			}
			score = along + fabs(across) * 2.0f;
			if (along <= 0.0f || (what >= 3 && fabs(across) > along * 3.0f + 20.0f))
			{
				// at the end of the image, start again from the other side
				if (what > 4)
					continue;
				back = -along - fabs(across) * 0.5f;
				score = 1.0e9f;
			}
		}
		if ((score >= best && back <= farthest) || !Patrol::mayAim(object, other, freely))
			continue;
		if (score < best)
		{
			best = score;
			found = other;
		}
		else if (back > farthest)
		{
			farthest = back;
			around = other;
		}
	}
	if (found == nullptr)
		found = around;
	if (found == nullptr)
		return 0;
	s_aim = found->getID();
	s_aimChosen = TRUE;
	ShowAim(object, freely);
	return 1;
}
// Shoot with this weapon only (see GeneralsXAmmo), or -1: the best one for each target.
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXAmmoPick(Int slot)
{
	const Object *object = GeneralsXTouchZone(-1, -1) != 0 && TheMessageStream != nullptr && !TheGameLogic->isGamePaused() ? UnitToDrive() : nullptr;
	if (object == nullptr)
		return;
	GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE_FIRE);
	message->appendObjectIDArgument(object->getID());
	message->appendIntegerArgument(slot);
}
// The weapons of the unit seen from: number, name, shots left, shots in a full clip (0: no limit), percent loaded, 1 for the one in use or 2 if the player chose it; and so on.
extern "C" EMSCRIPTEN_KEEPALIVE const char *GeneralsXAmmo()
{
	static std::string out;
	out.clear();
	const Object *object = GeneralsXTouchZone(-1, -1) != 0 ? UnitToDrive() : nullptr;
	if (object == nullptr)
		return "";
	for (Int i = 0; i < WEAPONSLOT_COUNT; ++i)
	{
		const Weapon *weapon = object->getWeaponInWeaponSlot((WeaponSlotType)i);
		if (weapon == nullptr)
			continue;
		char text[160];
		snprintf(text, sizeof(text), "%d,%s,%d,%d,%d,%d;", (int)i, weapon->getName().str(), (int)weapon->getRemainingAmmo(), (int)weapon->getClipSize(),
			REAL_TO_INT(max(0.0f, min(1.0f, weapon->getPercentReadyToFire())) * 100.0f), weapon != object->getCurrentWeapon() ? 0 : object->isCurWeaponLocked() ? 2 : 1);
		out += text;
	}
	return out.c_str();
}
// While the player is in the view of his unit, it does not shoot by itself. Not on a patrol: there it goes on alone.
static void ApplyPilot()
{
	static ObjectID piloted = INVALID_ID;
	static double told = 0.0;
	if (GeneralsXTouchZone(-1, -1) == 0 || TheMessageStream == nullptr)
	{
		piloted = INVALID_ID;
		return;
	}
	if (TheGameLogic->isGamePaused())
		return;
	const Object *object = UnitToDrive();
	const ObjectID id = object != nullptr && ThePatrol.getRoute(object->getID()) == nullptr ? object->getID() : INVALID_ID;
	const double now = emscripten_get_now();
	if (id != piloted && piloted != INVALID_ID)
	{
		GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE);
		message->appendObjectIDArgument(piloted);
		message->appendBooleanArgument(FALSE);
	}
	if (id != INVALID_ID && (id != piloted || now - told > 1000.0))
	{
		told = now;
		GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE);
		message->appendObjectIDArgument(id);
		message->appendBooleanArgument(TRUE);
	}
	piloted = id;
}
static void ApplyDriveFire()
{
	static double looked = 0.0, shot = 0.0, seen = 0.0, noted = 0.0;
	static Bool was = FALSE;
	static ObjectID shooter = INVALID_ID, shotAt = INVALID_ID, aimer = INVALID_ID;
	const double now = emscripten_get_now();
	s_driveHolds = FALSE;
	const Object *object = GeneralsXTouchZone(-1, -1) != 0 && TheMessageStream != nullptr && !TheGameLogic->isGamePaused() ? UnitToDrive() : nullptr;
	if (GeneralsXTouchZone(-1, -1) == 0 || TheMessageStream == nullptr)
		shooter = INVALID_ID;
	else if (shooter != INVALID_ID && !TheGameLogic->isGamePaused() && (!s_driveFire || object == nullptr || object->getID() != shooter))
	{
		// trigger let go
		TheMessageStream->appendMessage(GameMessage::MSG_DRIVE_FIRE)->appendObjectIDArgument(shooter);
		shooter = INVALID_ID;
	}
	if (object == nullptr || !object->isAbleToAttack() || object->getID() != aimer)
	{
		s_aimChosen = FALSE;
		if (s_aim != INVALID_ID)
			TheTacticalView->setUnitViewAim(s_aim = INVALID_ID, FALSE, FALSE);
		s_aimHit = HIT_NEVER;
		s_enemyNear = FALSE;
		looked = 0.0;
		aimer = object != nullptr ? object->getID() : INVALID_ID;
	}
	if (object == nullptr || !object->isAbleToAttack())
	{
		was = s_driveFire;
		return;
	}
	const Bool freely = Patrol::firesFreely(object);	// it shoots while it flies
	const Real range = AimRange(object, freely);
	if (now - looked > 200.0)
	{
		looked = now;
		const Real width = max(1, TheTacticalView->getWidth()), height = max(1, TheTacticalView->getHeight());
		const Bool plane = IsPlane(object);
		// The one chosen by the player stays, even out of the image for a while; the one it shoots at too.
		const Object *kept = s_aim != INVALID_ID && (s_aimChosen || shooter != INVALID_ID) ? TheGameLogic->findObjectByID(s_aim) : nullptr;
		if (kept != nullptr)
		{
			ICoord2D on;
			if (AimOnScreen(kept, &on))
				seen = now;
			if (!AimAllowed(object, kept) || AimAway(object, kept) > range * (plane ? 5.0f : s_aimChosen ? 2.2f : 1.7f) || now - seen > (s_aimChosen ? 5000.0 : 1500.0))
				kept = nullptr;
		}
		const ObjectID old = s_aim;
		if (kept == nullptr)
		{
			s_aim = INVALID_ID;
			s_aimChosen = FALSE;
		}
		// a plane comes fast: see it earlier. Once seen, not lost at the slightest move.
		const Real near = range * (plane ? 2.5f : 1.0f) * (s_enemyNear ? 1.2f : 1.0f);
		s_enemyNear = kept != nullptr && AimAway(object, kept) <= near;
		Real best = 1.0e9f;
		for (const Object *other = TheGameLogic->getFirstObject(); (kept == nullptr || !s_enemyNear) && other != nullptr; other = other->getNextObject())
		{
			if (!AimAllowed(object, other))
				continue;
			const Real away = AimAway(object, other);
			if (away > range * (plane ? 5.0f : 1.6f))
				continue;
			if (!s_enemyNear && away <= near)
				s_enemyNear = Patrol::mayAim(object, other, freely);
			ICoord2D on;
			if (kept != nullptr || !AimOnScreen(other, &on))
				continue;
			const Real aside = fabs(on.x - width * 0.5f) / width, above = fabs(on.y - height * 0.45f) / height;
			// what it can hit now first, then what fights back; the same one as before unless another is clearly better
			Real score = aside * 3.0f + above * 0.7f + away / range;
			if (!plane && away > range)
				score += 1.0f;
			if (other->isKindOf(KINDOF_STRUCTURE) && !other->isAbleToAttack())
				score += 0.5f;
			if (other->getID() == old)
				score -= 0.5f;
			if (aside > 0.42f || score >= best || !Patrol::mayAim(object, other, freely))
				continue;
			best = score;
			s_aim = other->getID();
			seen = now;
		}
		ShowAim(object, freely);
	}
	const ObjectID aim = s_aim;
	if (s_driveFire && now - noted > 3000.0)
	{
		// for the journal: why nothing leaves
		noted = now;
		const Object *target = TheGameLogic->findObjectByID(aim);
		const Weapon *weapon = object->getCurrentWeapon();
		fprintf(stderr, "TIR %s vise %s etat %d distance %d portee %d arme %s munitions %d en vol %d\n", object->getTemplate()->getName().str(), target != nullptr ? target->getTemplate()->getName().str() : "-",
			(int)s_aimHit, target != nullptr ? REAL_TO_INT(AimAway(object, target)) : 0, REAL_TO_INT(range), weapon != nullptr ? weapon->getName().str() : "-", weapon != nullptr ? (int)weapon->getRemainingAmmo() : 0, freely ? 1 : 0);
	}
	const Bool pressed = s_driveFire && !was;
	was = s_driveFire;
	if (!s_driveFire)
		return;
	s_driveHolds = !freely && aim != INVALID_ID && object->getAIUpdateInterface()->getWhichTurretForCurWeapon() == TURRET_INVALID;
	if (!pressed && now - shot < (aim != shotAt ? 150.0 : 400.0))
		return;
	shot = now;
	shotAt = aim;
	shooter = object->getID();
	if (aim != INVALID_ID)
	{
		// the order given once is enough for a unit that stays there
		GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE_FIRE);
		message->appendObjectIDArgument(object->getID());
		message->appendObjectIDArgument(aim);
		return;
	}
	if (IsPlane(object))
		return;
	ICoord2D centre;
	centre.x = TheTacticalView->getWidth() / 2;
	centre.y = TheTacticalView->getHeight() / 2;
	Coord3D place;
	TheTacticalView->screenToTerrain(&centre, &place);
	Real dx = place.x - object->getPosition()->x, dy = place.y - object->getPosition()->y;
	const Real length = sqrtf(dx * dx + dy * dy);
	if (length < 1.0f)
		return;
	const Real far = min(length, range * 0.9f);
	place.x = object->getPosition()->x + dx / length * far;
	place.y = object->getPosition()->y + dy / length * far;
	place.z = TheTerrainLogic->getGroundHeight(place.x, place.y);
	GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_DRIVE_FIRE);
	message->appendObjectIDArgument(object->getID());
	message->appendLocationArgument(place);
}

// The units chosen go back and forth along a line drawn on the screen (text: x y x y..., in pixels of the game).
static void ApplyPatrol(const std::string &text)
{
	if (TheInGameUI->getSelectCount() <= 0 || TheInGameUI->getFirstSelectedDrawable()->getObject() == nullptr || !TheInGameUI->getFirstSelectedDrawable()->getObject()->isLocallyControlled())
		return;
	std::vector<Coord3D> route;
	const char *next = text.c_str();
	while (route.size() < Patrol::MOST_POINTS)
	{
		char *end = nullptr;
		ICoord2D on;
		on.x = strtol(next, &end, 10);
		if (end == next)
			break;
		next = end;
		on.y = strtol(next, &end, 10);
		if (end == next)
			break;
		next = end;
		Coord3D place;
		TheTacticalView->screenToTerrain(&on, &place);
		route.push_back(place);
	}
	if (route.size() < 2)
		return;
	GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_PATROL);
	for (size_t i = 0; i < route.size(); ++i)
		message->appendLocationArgument(route[i]);
}

// 1: whole army, 2: go to the base, 3: game menu, 4: start the survival mode or its next wave,
// 5: see from the unit chosen, then change between its eyes and behind it, 6: back to the ordinary camera
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchCommand(Int command)
{
	s_touchEvents.push_back({ TOUCH_COMMAND, 0, 0, command, 0, std::string() });
}

// An observer joins the base of this player.
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXShareJoin(Int player)
{
	s_touchEvents.push_back({ TOUCH_COMMAND, player, 0, 8, 0, std::string() });
}

// Stress test: this wave, with so many enemies at the same time.
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXSurvivalTest(Int wave, Int most)
{
	s_touchEvents.push_back({ TOUCH_COMMAND, wave, most, 7, 0, std::string() });
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXTouchWidth() { return TheDisplay != nullptr ? TheDisplay->getWidth() : 0; }
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXTouchHeight() { return TheDisplay != nullptr ? TheDisplay->getHeight() : 0; }

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXTouchWantsText()
{
	GameWindow *window = TheWindowManager != nullptr ? TheWindowManager->winGetFocus() : nullptr;
	return window != nullptr && BitIsSet(window->winGetStyle(), GWS_ENTRY_FIELD) ? 1 : 0;
}

extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchText(const char *text)
{
	if (text != nullptr && *text != '\0')
		s_touchEvents.push_back({ TOUCH_TEXT, 0, 0, 0, 0, std::string(text) });
}

extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchKey(Int scancode)
{
	s_touchEvents.push_back({ TOUCH_KEY, 0, 0, scancode, 1, std::string() });
	s_touchEvents.push_back({ TOUCH_KEY, 0, 0, scancode, 0, std::string() });
}

// Zoom slider of the page: 0 is the highest camera, 1 the closest one. Negative: nothing asked.
static Real s_touchZoomLevel = -1.0f;
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXTouchSetZoom(float level)
{
	s_touchZoomLevel = max(0.0f, min(1.0f, level));
}

extern "C" EMSCRIPTEN_KEEPALIVE float GeneralsXTouchGetZoom()
{
	if (TheTacticalView == nullptr)
		return 0.0f;
	const Real highest = TheTacticalView->getMaxHeightAboveGround();
	const Real range = highest - TheTacticalView->getMinHeightAboveGround();
	return range > 0.0f ? max(0.0f, min(1.0f, (highest - TheTacticalView->getHeightAboveGround()) / range)) : 0.0f;
}

// Look around from a unit: angles in degrees, right and up. 0, 0: straight ahead again.
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXLook(float right, float up)
{
	if (TheTacticalView == nullptr || TheTacticalView->getUnitViewMode() == View::UNIT_VIEW_NONE)
		return;
	if (right == 0.0f && up == 0.0f)
		TheTacticalView->centerUnitView();
	else
		TheTacticalView->turnUnitView(-DEG_TO_RADF(right), DEG_TO_RADF(up));
}
// How solid a point of a picture of the interface is, 0 to 255. u and v: 0 to 1, in the picture as it is drawn.
static Int PictureAlpha(const D3DLOCKED_RECT &rect, const D3DSURFACE_DESC &desc, const Image *image, Real u, Real v)
{
	const Region2D *uv = image->getUV();
	if (BitIsSet(image->getStatus(), IMAGE_STATUS_ROTATED_90_CLOCKWISE))
	{
		const Real along = u;
		u = 1.0f - v;
		v = along;
	}
	const Int x = max(0, min((Int)desc.Width - 1, REAL_TO_INT((uv->lo.x + (uv->hi.x - uv->lo.x) * u) * desc.Width)));
	const Int y = max(0, min((Int)desc.Height - 1, REAL_TO_INT((uv->lo.y + (uv->hi.y - uv->lo.y) * v) * desc.Height)));
	const UnsignedByte *bits = (const UnsignedByte *)rect.pBits;
	const Int cell = (y >> 2) * (((Int)desc.Width + 3) >> 2) + (x >> 2), at = (y & 3) * 4 + (x & 3);
	switch (desc.Format)
	{
		case D3DFMT_A8R8G8B8: return bits[y * rect.Pitch + x * 4 + 3];
		case D3DFMT_A4R4G4B4: return (bits[y * rect.Pitch + x * 2 + 1] >> 4) * 17;
		case D3DFMT_A1R5G5B5: return bits[y * rect.Pitch + x * 2 + 1] & 0x80 ? 255 : 0;
		case D3DFMT_DXT1:
		{
			const UnsignedByte *block = bits + cell * 8;
			const Bool holes = (block[0] | block[1] << 8) <= (block[2] | block[3] << 8);
			return holes && ((block[4 + (at >> 2)] >> ((at & 3) * 2)) & 3) == 3 ? 0 : 255;
		}
		case D3DFMT_DXT2:
		case D3DFMT_DXT3: return ((bits[cell * 16 + (at >> 1)] >> ((at & 1) * 4)) & 15) * 17;
		case D3DFMT_DXT4:
		case D3DFMT_DXT5:
		{
			const UnsignedByte *block = bits + cell * 16;
			unsigned long long codes = 0;
			for (Int i = 0; i < 6; ++i)
				codes |= (unsigned long long)block[2 + i] << (i * 8);
			const Int code = (Int)(codes >> (at * 3)) & 7, a = block[0], b = block[1];
			if (code < 2)
				return code == 0 ? a : b;
			return a > b ? ((8 - code) * a + (code - 1) * b) / 7 : code == 6 ? 0 : code == 7 ? 255 : ((6 - code) * a + (code - 1) * b) / 5;
		}
		default: return 255;
	}
}
// Where the control bar begins in this column of the screen, whatever the faction: its height when there is none, -1 when not known.
// Its windows cannot tell: its background lets the clicks through.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXBarTop(Int x)
{
	constexpr const Int COLUMNS = 256;
	static Int tops[COLUMNS];
	static const ControlBarScheme *known = nullptr;
	static ICoord2D knownOffset = { 0, 0 }, knownSize = { 0, 0 };
	const ControlBarSchemeManager *manager = TheControlBar != nullptr ? TheControlBar->getControlBarSchemeManager() : nullptr;
	const ControlBarScheme *scheme = manager != nullptr ? manager->getCurrentScheme() : nullptr;
	if (scheme == nullptr || TheDisplay == nullptr || TheWindowManager == nullptr)
		return -1;
	static const NameKeyType markerKey = NAMEKEY("ControlBar.wnd:BackgroundMarker");
	GameWindow *marker = TheWindowManager->winGetWindowFromId(nullptr, markerKey);
	if (marker == nullptr)
		return -1;
	const ICoord2D size = { (Int)TheDisplay->getWidth(), (Int)TheDisplay->getHeight() };
	for (GameWindow *window = marker; window != nullptr; window = window->winGetParent())
		if (window->winIsHidden())
			return size.y;
	ICoord2D place, base, offset;
	marker->winGetScreenPosition(&place.x, &place.y);
	TheControlBar->getBackgroundMarkerPos(&base.x, &base.y);
	offset.x = place.x - base.x;
	offset.y = place.y - base.y;
	if (scheme != known || offset.x != knownOffset.x || offset.y != knownOffset.y || size.x != knownSize.x || size.y != knownSize.y)
	{
		known = scheme;
		knownOffset = offset;
		knownSize = size;
		for (Int &top : tops)
			top = size.y;
		const Coord2D multi = manager->getMultiplier();
		for (const ControlBarScheme::ControlBarSchemeImageList &layer : scheme->m_layer)
			for (const ControlBarSchemeImage *part : layer)
			{
				if (part == nullptr || part->m_image == nullptr || part->m_size.x <= 0 || part->m_size.y <= 0)
					continue;
				const Bool raw = BitIsSet(part->m_image->getStatus(), IMAGE_STATUS_RAW_TEXTURE);
				TextureClass *texture = raw ? (TextureClass *)part->m_image->getRawTextureData() : WW3DAssetManager::Get_Instance()->Get_Texture(part->m_image->getFilename().str(), MIP_LEVELS_1);
				if (texture == nullptr)
					continue;
				if (!texture->Is_Initialized())
					texture->Init();
				IDirect3DTexture8 *surface = texture->Peek_D3D_Texture();
				D3DSURFACE_DESC desc;
				D3DLOCKED_RECT rect;
				if (surface != nullptr && SUCCEEDED(surface->GetLevelDesc(0, &desc)) && SUCCEEDED(surface->LockRect(0, &rect, nullptr, D3DLOCK_READONLY)))
				{
					const Real left = part->m_position.x * multi.x + offset.x, top = part->m_position.y * multi.y + offset.y;
					const Real wide = part->m_size.x * multi.x, high = part->m_size.y * multi.y;
					for (Int i = 0; i < COLUMNS; ++i)
					{
						const Real u = ((i + 0.5f) * size.x / COLUMNS - left) / wide;
						if (u < 0.0f || u >= 1.0f)
							continue;
						const Int from = max(0, REAL_TO_INT(top)), to = min(tops[i], REAL_TO_INT(top + high));
						for (Int y = from; y < to; y += 2)
							if (PictureAlpha(rect, desc, part->m_image, u, (y - top) / high) > 100)
							{
								tops[i] = y;
								break;
							}
					}
					surface->UnlockRect(0);
				}
				if (!raw)
					texture->Release_Ref();
			}
	}
	return tops[max(0, min(COLUMNS - 1, x * COLUMNS / max(1, size.x)))];
}
// For the drawing of the cockpit. 0: yaw, 1: pitch, 2: half of the width of the image at a distance of 1, 3: middle of the view, from the top of the screen (0 to 1), 4: is it the view from inside, 5: how much the nose of a helicopter is down.
extern "C" EMSCRIPTEN_KEEPALIVE float GeneralsXLookAt(Int what)
{
	if (TheTacticalView == nullptr || TheDisplay == nullptr)
		return 0.0f;
	if (what == 3)
	{
		Int x = 0, y = 0;
		TheTacticalView->getOrigin(&x, &y);
		return (y + TheTacticalView->getHeight() * 0.5f) / max(1, (Int)TheDisplay->getHeight());
	}
	if (what == 4)
		return TheTacticalView->getUnitViewCockpit() != INVALID_DRAWABLE_ID ? 1.0f : 0.0f;
	return TheTacticalView->getUnitViewLook(what);
}
extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXCockpit(Int shown)
{
	if (TheTacticalView != nullptr)
		TheTacticalView->setUnitViewCockpit(shown != 0);
}

static void ApplyTouchCamera()
{
	if (TheTacticalView != nullptr && TheTacticalView->getUnitViewMode() != View::UNIT_VIEW_NONE)
	{
		// from a unit, the finger and the arrows look around
		static double turned = 0.0;
		const double time = emscripten_get_now();
		const Real step = DEG_TO_RADF(95.0f) * (Real)min(time - turned, 100.0) / 1000.0f;
		turned = time;
		TheTacticalView->turnUnitView(-s_touchScrollX * step, -s_touchScrollY * step * 0.6f);
		// the head stays where it was turned, unless the unit is being driven
		if (s_driveX * s_driveX + s_driveY * s_driveY < 0.04f)
			TheTacticalView->keepUnitViewTurn();
		if (s_touchPan)
		{
			const Real scale = DEG_TO_RADF(120.0f) / max(1, TheTacticalView->getWidth());
			TheTacticalView->turnUnitView((s_touchPanTo.x - s_touchPanFrom.x) * scale, (s_touchPanTo.y - s_touchPanFrom.y) * scale);
		}
		s_touchPan = FALSE;
		s_touchZoom = 1.0f;
		s_touchZoomLevel = -1.0f;
		return;
	}
	if (s_touchZoomLevel >= 0.0f)
	{
		const Real highest = TheTacticalView != nullptr ? TheTacticalView->getMaxHeightAboveGround() : 0.0f;
		if (GeneralsXTouchZone(-1, -1) != 0 && !TheTacticalView->isUserControlLocked())
		{
			const Real height = highest - s_touchZoomLevel * (highest - TheTacticalView->getMinHeightAboveGround());
			TheTacticalView->userZoom(height - TheTacticalView->getHeightAboveGround());
		}
		s_touchZoomLevel = -1.0f;
	}
	static double scrolled = 0.0;
	const double now = emscripten_get_now();
	if ((s_touchScrollX != 0.0f || s_touchScrollY != 0.0f) && !s_touchPan)
	{
		// one screen height a second, whatever the frame rate
		const Real step = TheTacticalView->getHeight() * (Real)min(now - scrolled, 200.0) / 1000.0f;
		s_touchPan = TRUE;
		s_touchPanFrom.x = TheTacticalView->getWidth() / 2;
		s_touchPanFrom.y = TheTacticalView->getHeight() / 2;
		s_touchPanTo.x = s_touchPanFrom.x - REAL_TO_INT(s_touchScrollX * step);
		s_touchPanTo.y = s_touchPanFrom.y - REAL_TO_INT(s_touchScrollY * step);
	}
	scrolled = now;
	if (!s_touchPan)
		return;
	const Real zoom = s_touchZoom;
	s_touchPan = FALSE;
	s_touchZoom = 1.0f;
	if (GeneralsXTouchZone(-1, -1) == 0 || TheTacticalView->isUserControlLocked())
		return;
	// The ground under the finger stays under the finger.
	Coord3D from, to;
	if ((s_touchPanFrom.x != s_touchPanTo.x || s_touchPanFrom.y != s_touchPanTo.y) &&
		TheTacticalView->screenToTerrain(&s_touchPanFrom, &from) && TheTacticalView->screenToTerrain(&s_touchPanTo, &to))
	{
		Coord2D position = TheTacticalView->getPosition2D();
		const Real x = max(-600.0f, min(600.0f, from.x - to.x));
		const Real y = max(-600.0f, min(600.0f, from.y - to.y));
		Coord2D nudge = { 0.0001f, 0.0f };	// marks the camera as moved by the player
		if (TheTacticalView->userScrollBy(&nudge))
		{
			position.x += x;
			position.y += y;
			TheTacticalView->setPosition2D(position);
		}
		nudge.x = 0.0f;
		TheTacticalView->scrollBy(&nudge);
	}
	if (zoom < 0.995f || zoom > 1.005f)
		TheTacticalView->userZoom(TheTacticalView->getHeightAboveGround() * (1.0f / zoom - 1.0f));
}

void SDL3GameEngine::applyTouchEvents()
{
	ApplyTouchCamera();
	ApplyDriveHeight();
	ApplyDrive();
	ApplyPilot();
	ApplyDriveFire();
	SDL3Mouse *mouse = dynamic_cast<SDL3Mouse *>(TheMouse);
	SDL3Keyboard *keyboard = dynamic_cast<SDL3Keyboard *>(TheKeyboard);
	Bool done = FALSE;
	while (!done && !s_touchEvents.empty())
	{
		const TouchEvent touch = s_touchEvents.front();
		s_touchEvents.pop_front();
		SDL_Event event;
		SDL_zero(event);
		if (touch.type == TOUCH_MOVE && mouse != nullptr)
		{
			event.type = SDL_EVENT_MOUSE_MOTION;
			event.motion.timestamp = SDL_GetTicksNS();
			event.motion.windowID = SDL_GetWindowID(m_SDLWindow);
			event.motion.x = static_cast<float>(touch.x);
			event.motion.y = static_cast<float>(touch.y);
			mouse->addSDLEvent(&event);
		}
		else if ((touch.type == TOUCH_DOWN || touch.type == TOUCH_UP) && mouse != nullptr)
		{
			event.type = touch.type == TOUCH_DOWN ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
			event.button.timestamp = SDL_GetTicksNS();
			event.button.windowID = SDL_GetWindowID(m_SDLWindow);
			event.button.button = touch.button == 2 ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
			event.button.down = touch.type == TOUCH_DOWN;
			event.button.clicks = static_cast<Uint8>(max(1, touch.clicks));
			event.button.x = static_cast<float>(touch.x);
			event.button.y = static_cast<float>(touch.y);
			mouse->addSDLEvent(&event);
			done = TRUE;
		}
		else if (touch.type == TOUCH_KEY && keyboard != nullptr)
		{
			event.type = touch.clicks ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
			event.key.timestamp = SDL_GetTicksNS();
			event.key.windowID = SDL_GetWindowID(m_SDLWindow);
			event.key.scancode = static_cast<SDL_Scancode>(touch.button);
			event.key.key = SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false);
			event.key.down = touch.clicks != 0;
			keyboard->addSDLEvent(&event);
			done = TRUE;
		}
		else if (touch.type == TOUCH_TEXT)
		{
			updateTextInputState();
			forwardTextInputEvent(touch.text.c_str());
		}
		else if (touch.type == TOUCH_COMMAND && TheMessageStream != nullptr && GeneralsXTouchZone(-1, -1) != 0)
		{
			if (touch.button == 5 || touch.button == 6)
			{
				ApplyUnitView(touch.button == 6);
				continue;
			}
			if (touch.button == 7)
			{
				GameMessage *message = TheMessageStream->appendMessage(GameMessage::MSG_SURVIVAL);
				message->appendIntegerArgument(touch.x);
				message->appendIntegerArgument(touch.y);
				continue;
			}
			if (touch.button == 8)
			{
				TheMessageStream->appendMessage(GameMessage::MSG_SHARE_BASE)->appendIntegerArgument(touch.x);
				continue;
			}
			TheMessageStream->appendMessage(touch.button == 1 ? GameMessage::MSG_META_SELECT_ALL :
				touch.button == 2 ? GameMessage::MSG_META_VIEW_COMMAND_CENTER :
				touch.button == 4 ? GameMessage::MSG_SURVIVAL : GameMessage::MSG_META_OPTIONS);
			done = TRUE;
		}
		else if (touch.type == TOUCH_ORDER && TheMessageStream != nullptr && GeneralsXTouchZone(-1, -1) != 0)
		{
			if (touch.button == 11)
				ApplyPatrol(touch.text);
			else
				ApplyMapOrder(touch);
			done = touch.button != 1 && touch.button != 10;
		}
	}
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXSetAudioMuted(Int muted)
{
	if (TheAudio == nullptr)
		return FALSE;
	TheAudio->setVolume(muted ? 0.0f : 1.0f, AudioAffect_All);
	return TRUE;
}

// GeneralsX @feature Codex 06/08/2026 Pause when the player leaves the game surface. Esc cannot
// pause in a browser — the pointer-lock exit consumes it before the engine ever sees the key — so
// the page calls this when focus moves outside the canvas and when it comes back.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXSetPaused(Int paused)
{
	if (TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isLoadingMap())
		return FALSE;
	if (TheNetwork != nullptr)
		return FALSE; // a LAN match cannot pause: the other players' simulation marches on
	const Bool want = paused ? TRUE : FALSE;
	if ((TheGameLogic->isGamePaused() ? TRUE : FALSE) == want)
		return TRUE;
	TheGameLogic->setGamePaused(want);
	return TRUE;
}

// GeneralsX @feature Codex 05/08/2026 Pick the smallest official map that fits the requested player count.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanSetMapMinPlayers(Int minPlayers)
{
	if (TheLAN == nullptr || TheLAN->GetMyGame() == nullptr || !TheLAN->AmIHost() || TheMapCache == nullptr)
		return FALSE;
	TheMapCache->updateCache();
	const MapMetaData *best = nullptr;
	AsciiString bestName;
	for (std::map<AsciiString, MapMetaData>::iterator it = TheMapCache->begin(); it != TheMapCache->end(); ++it)
	{
		const MapMetaData &meta = it->second;
		if (!meta.m_isMultiplayer || !meta.m_isOfficial || meta.m_numPlayers < minPlayers)
			continue;
		if (best == nullptr || meta.m_numPlayers < best->m_numPlayers)
		{
			best = &it->second;
			bestName = it->first;
		}
	}
	if (best == nullptr)
		return FALSE;
	LANGameInfo *game = TheLAN->GetMyGame();
	game->setMap(bestName);
	game->getSlot(0)->setMapAvailability(true);
	game->setMapCRC(best->m_CRC);
	game->setMapSize(best->m_filesize);
	game->resetStartSpots();
	game->adjustSlotsForMap();
	game->resetAccepted();
	TheLAN->RequestGameOptions(GenerateGameOptionsString(), true);
	printf("GeneralsXLanSetMapMinPlayers: %s (%d players)\n", bestName.str(), best->m_numPlayers);
	return TRUE;
}

// GeneralsX @feature Codex 05/08/2026 Let the browser console place an AI in a LAN lobby slot.
extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanSetSlotAI(Int slotIndex, Int difficulty)
{
	if (TheLAN == nullptr || TheLAN->GetMyGame() == nullptr || !TheLAN->AmIHost())
		return FALSE;
	if (slotIndex < 1 || slotIndex >= MAX_SLOTS || difficulty < 0 || difficulty > 2)
		return FALSE;
	LANGameInfo *game = TheLAN->GetMyGame();
	GameSlot *slot = game->getLANSlot(slotIndex);
	if (slot == nullptr || slot->getState() == SLOT_PLAYER)
		return FALSE;
	static const SlotState aiStates[3] = { SLOT_EASY_AI, SLOT_MED_AI, SLOT_BRUTAL_AI };
	slot->setState(aiStates[difficulty]);
	game->resetAccepted();
	TheLAN->RequestGameOptions(GenerateGameOptionsString(), true);
	return TRUE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanStart()
{
	if (TheLAN == nullptr || TheLAN->GetMyGame() == nullptr || !TheLAN->AmIHost())
		return FALSE;
	StartPressed();
	return TRUE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanSurrender()
{
	if (TheGameLogic == nullptr || TheGameLogic->getGameMode() != GAME_LAN)
		return FALSE;
	GameMessage *msg = TheMessageStream->appendMessage(GameMessage::MSG_SELF_DESTRUCT);
	msg->appendBooleanArgument(TRUE);
	return TRUE;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanState()
{
	Int state = 0;
	if (TheLAN != nullptr)
		state |= 1;
	if (TheLAN != nullptr && TheLAN->GetMyGame() != nullptr)
		state |= 2;
	if (TheLAN != nullptr && TheLAN->AmIHost())
		state |= 4;
	if (TheLAN != nullptr && TheLAN->GetMyGame() != nullptr && TheLAN->GetMyGame()->isGameInProgress())
		state |= 8;
	if (TheNetwork != nullptr)
		state |= 16;
	if (TheGameLogic != nullptr && TheGameLogic->getGameMode() == GAME_LAN)
		state |= 32;
	if (TheVictoryConditions != nullptr && TheVictoryConditions->getEndFrame() != 0)
		state |= 64;
	if (TheNetwork != nullptr && TheNetwork->sawCRCMismatch())
		state |= 128;
	return state;
}

extern "C" EMSCRIPTEN_KEEPALIVE Int GeneralsXLanEndFrame()
{
	return TheVictoryConditions != nullptr ? TheVictoryConditions->getEndFrame() : 0;
}
#endif

// Extern globals for input devices (set by GameClient)
extern Mouse *TheMouse;
extern Keyboard *TheKeyboard;
extern GameWindowManager *TheWindowManager;

namespace {

Bool DecodeNextUtf8Codepoint(const char* text, size_t length, size_t& offset, UnsignedInt& outCodepoint)
{
	outCodepoint = 0;
	if (!text || offset >= length) {
		return false;
	}

	const unsigned char first = static_cast<unsigned char>(text[offset]);
	if (first == 0) {
		return false;
	}

	if (first < 0x80) {
		outCodepoint = first;
		offset += 1;
		return true;
	}

	if ((first & 0xE0) == 0xC0 && offset + 1 < length) {
		const unsigned char second = static_cast<unsigned char>(text[offset + 1]);
		if ((second & 0xC0) == 0x80) {
			outCodepoint = ((first & 0x1F) << 6) | (second & 0x3F);
			offset += 2;
			return true;
		}
	}

	if ((first & 0xF0) == 0xE0 && offset + 2 < length) {
		const unsigned char second = static_cast<unsigned char>(text[offset + 1]);
		const unsigned char third = static_cast<unsigned char>(text[offset + 2]);
		if ((second & 0xC0) == 0x80 && (third & 0xC0) == 0x80) {
			outCodepoint = ((first & 0x0F) << 12) | ((second & 0x3F) << 6) | (third & 0x3F);
			offset += 3;
			return true;
		}
	}

	if ((first & 0xF8) == 0xF0 && offset + 3 < length) {
		const unsigned char second = static_cast<unsigned char>(text[offset + 1]);
		const unsigned char third = static_cast<unsigned char>(text[offset + 2]);
		const unsigned char fourth = static_cast<unsigned char>(text[offset + 3]);
		if ((second & 0xC0) == 0x80 && (third & 0xC0) == 0x80 && (fourth & 0xC0) == 0x80) {
			outCodepoint = ((first & 0x07) << 18) | ((second & 0x3F) << 12) | ((third & 0x3F) << 6) | (fourth & 0x3F);
			offset += 4;
			return true;
		}
	}

	// Invalid UTF-8 sequence: skip one byte and keep processing.
	offset += 1;
	return false;
}

}

/**
 * Constructor: Initialize SDL3 game engine state
 */
SDL3GameEngine::SDL3GameEngine()
	: GameEngine(),
	  m_SDLWindow(nullptr),
	  m_IsInitialized(false),
	  m_IsActive(false),
	  m_IsTextInputActive(false),
	  m_TextInputFocusWindow(nullptr)
{
	fprintf(stderr, "DEBUG: SDL3GameEngine::SDL3GameEngine() created\n");
}

/**
 * Destructor: Cleanup SDL3 resources
 */
SDL3GameEngine::~SDL3GameEngine()
{
	if (m_SDLWindow && m_IsTextInputActive) {
		SDL_StopTextInput(m_SDLWindow);
		m_IsTextInputActive = false;
		m_TextInputFocusWindow = nullptr;
	}

	if (m_IsInitialized) {
		// Window cleanup is done in reset/shutdown
	}
	fprintf(stderr, "DEBUG: SDL3GameEngine::~SDL3GameEngine() destroyed\n");
}

/**
 * From GameEngine: init() - initialize subsystems
 * 
 * GeneralsX @bugfix felipebraz 16/02/2026
 * Simplified to follow fighter19 pattern - SDL3/Vulkan initialized in SDL3Main.cpp
 * before GameEngine is created. This init() only delegates to parent GameEngine::init().
 * ApplicationHWnd and TheSDL3Window are already set by main() before this is called.
 */
void SDL3GameEngine::init(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::init() starting\n");

	if (TheGlobalData && TheGlobalData->m_headless) {
		// GeneralsX @bugfix Copilot 17/05/2026 Allow headless replay path to initialize engine subsystems without an SDL window.
		fprintf(stderr, "INFO: SDL3GameEngine::init() headless mode - skipping SDL window binding\n");
		m_SDLWindow = nullptr;
		m_IsInitialized = true;
		m_IsActive = true;
		GameEngine::init();
		return;
	}

	// Verify window was created by SDL3Main.cpp
	extern SDL_Window* TheSDL3Window;
	extern HWND ApplicationHWnd;
	
	if (!TheSDL3Window || !ApplicationHWnd) {
		fprintf(stderr, "FATAL: SDL3 window not initialized before GameEngine::init()\n");
		fprintf(stderr, "FATAL: TheSDL3Window=%p, ApplicationHWnd=%p\n", TheSDL3Window, ApplicationHWnd);
		return;
	}

	// Store window reference locally
	m_SDLWindow = TheSDL3Window;
	m_IsInitialized = true;
	m_IsActive = true;

	fprintf(stderr, "INFO: SDL3GameEngine using pre-initialized window\n");

	// Call parent init to initialize game subsystems
	GameEngine::init();
}

/**
 * From GameEngine: reset() - reset system to starting state
 */
void SDL3GameEngine::reset(void)
{
	fprintf(stderr, "DEBUG: SDL3GameEngine::reset()\n");
	if (m_SDLWindow && m_IsTextInputActive) {
		SDL_StopTextInput(m_SDLWindow);
		m_IsTextInputActive = false;
		m_TextInputFocusWindow = nullptr;
	}
	GameEngine::reset();
}

/**
 * From GameEngine: update() - per-frame update
 */
void SDL3GameEngine::update(void)
{
	pollSDL3Events();
	GameEngine::update();
}

/**
 * From GameEngine: execute() - main game loop
 */
void SDL3GameEngine::execute(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::execute() - entering main loop\n");
#if defined(__EMSCRIPTEN__)
	// GeneralsX @port Codex 04/08/2026 Let Chrome own frame scheduling and keep the engine alive.
	TheFramePacer->reset();
	emscripten_set_main_loop_arg(browserFrame, this, 0, true);
	// GeneralsX @bugfix Codex 06/08/2026 requestAnimationFrame stops in a window that is unfocused or
	// occluded (macOS marks background windows occluded), which freezes one LAN client while its peer
	// keeps simulating — the match then starts desynced. setTimeout keeps stepping regardless of focus.
	emscripten_set_main_loop_timing(EM_TIMING_SETTIMEOUT, 16);
#else
	GameEngine::execute();
	fprintf(stderr, "INFO: SDL3GameEngine::execute() - exited main loop\n");
#endif
}

#if defined(__EMSCRIPTEN__)
// Chrome throttles window timers in hidden tabs (down to once a minute), which freezes the main
// loop and desyncs LAN peers. The page drives frames from a worker while hidden via this export.
// The guard makes overlapping entry impossible: executeFrame can suspend in emscripten_sleep,
// and a pump arriving during that suspension must be dropped, not run reentrantly.
static void* s_gxPumpEngine = nullptr;
static Bool s_gxInFrame = FALSE;

// Where the time goes, for the log of the page.
extern double GeneralsXLogicMilliseconds;
extern unsigned int GeneralsXLogicFrames;
extern unsigned int GeneralsXLogicLate;
static double s_frameMilliseconds = 0.0;
static unsigned int s_framesWithoutGpu = 0;
static unsigned int s_framesDrawn = 0;
extern "C" EMSCRIPTEN_KEEPALIVE unsigned int GeneralsXPerf(int what)
{
	switch (what)
	{
		case 0: return GeneralsXLogicFrames;
		case 1: return (unsigned int)GeneralsXLogicMilliseconds;
		case 2: return GeneralsXLogicLate;
		case 3: return TheGameLogic != nullptr ? TheGameLogic->getObjectCount() : 0;
		case 4: return TheParticleSystemManager != nullptr ? TheParticleSystemManager->getParticleCount() : 0;
		case 5: return TheNetwork != nullptr ? TheNetwork->getFrameRate() : 0;
		case 6: return (unsigned int)s_frameMilliseconds;
		case 7: return s_framesWithoutGpu;
		case 8: return s_framesDrawn;
	}
	return 0;
}

extern "C" EMSCRIPTEN_KEEPALIVE void GeneralsXPump(void)
{
	if (s_gxPumpEngine != nullptr)
		SDL3GameEngine::browserFrame(s_gxPumpEngine);
}

void SDL3GameEngine::browserFrame(void* enginePointer)
{
	if (s_gxInFrame)
		return;
	s_gxInFrame = TRUE;
	s_gxPumpEngine = enginePointer;
	SDL3GameEngine* engine = static_cast<SDL3GameEngine*>(enginePointer);
	if (engine->getQuitting())
	{
		s_gxInFrame = FALSE;
		emscripten_cancel_main_loop();
		return;
	}

	if (s_rescue != 0)
	{
		if (s_rescue == 1)
			RescueMatch();
		s_gxInFrame = FALSE;
		return;
	}

	const UnsignedInt speed = TheCommandLineBotMatchMap[0] != '\0' ?
		TheCommandLineBotMatchSpeed : TheCommandLineReplaySpeed;
	const Bool canAccelerate = speed > 1 && TheGameLogic && TheGameClient &&
		TheGameLogic->isInGame() && !TheGameLogic->isLoadingMap() && !TheGameLogic->isGamePaused();
	const UnsignedInt iterations = canAccelerate ? max(1u, (speed + 1) / 2) : 1u;
	const Bool canDraw = WebGPUDeviceCanSubmitFrame();
	const double started = emscripten_get_now();
	engine->applyTouchEvents();
	Bool renderedFrame = FALSE;
	for (UnsignedInt i = 0; i < iterations; ++i)
	{
		const Bool drawFrame = canDraw && i + 1 == iterations;
		TheGameClient->setDrawingEnabled(drawFrame);
		engine->executeFrame();
		renderedFrame |= drawFrame;
		if (engine->getQuitting() || !TheGameLogic->isInGame() || TheGameLogic->isLoadingMap() ||
			TheGameLogic->isGamePaused())
			break;
	}
	if (!engine->getQuitting() && !renderedFrame && canDraw)
	{
		TheGameClient->setDrawingEnabled(TRUE);
		engine->executeFrame();
	}
	TheGameClient->setDrawingEnabled(TRUE);
	s_frameMilliseconds += emscripten_get_now() - started;
	++(canDraw ? s_framesDrawn : s_framesWithoutGpu);
	s_gxInFrame = FALSE;
}
#endif

/**
 * From GameEngine: serviceWindowsOS() - native OS service
 * On Linux, process SDL3 events
 */
void SDL3GameEngine::serviceWindowsOS(void)
{
	pollSDL3Events();
}

/**
 * Check if game has OS focus
 */
Bool SDL3GameEngine::isActive(void)
{
	return m_IsActive;
}

/**
 * Set OS focus status
 */
void SDL3GameEngine::setIsActive(Bool isActive)
{
	m_IsActive = isActive;
}

/**
 * Poll and process SDL3 events
 * Handles keyboard, mouse, window, and quit events
 */
void SDL3GameEngine::pollSDL3Events(void)
{
	if (!m_SDLWindow) {
		return;
	}

	updateTextInputState();

	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
			case SDL_EVENT_QUIT:
				m_quitting = true;
				break;

			case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
				m_quitting = true;
				break;

			case SDL_EVENT_WINDOW_FOCUS_GAINED:
				m_IsActive = true;
				if (TheMouse) {
					TheMouse->regainFocus();
					TheMouse->refreshCursorCapture();
				}
				break;

			case SDL_EVENT_WINDOW_FOCUS_LOST:
				m_IsActive = false;
				if (m_IsTextInputActive) {
					SDL_StopTextInput(m_SDLWindow);
					m_IsTextInputActive = false;
					m_TextInputFocusWindow = nullptr;
				}
				if (TheMouse) {
					TheMouse->loseFocus();
				}
				break;

			case SDL_EVENT_WINDOW_MOUSE_ENTER:
				if (TheMouse) {
					TheMouse->onCursorMovedInside();
				}
				break;

			case SDL_EVENT_WINDOW_MOUSE_LEAVE:
				if (TheMouse) {
					TheMouse->onCursorMovedOutside();
				}
				break;

			case SDL_EVENT_KEY_DOWN:
			case SDL_EVENT_KEY_UP:
				if (TheCommandLinePauseFrame != 0 && TheGlobalData->m_simulateReplays.empty()) {
					break;
				}
				// Fighter19 pattern: direct addSDLEvent() call
				// GeneralsX @refactor felipebraz 16/02/2026 Simplified event routing
				if (TheKeyboard) {
					SDL3Keyboard* keyboard = dynamic_cast<SDL3Keyboard*>(TheKeyboard);
					if (keyboard) {
						keyboard->addSDLEvent(&event);
					}
				}
				break;

			case SDL_EVENT_TEXT_INPUT:
				if (TheCommandLinePauseFrame == 0 || !TheGlobalData->m_simulateReplays.empty()) {
					forwardTextInputEvent(event.text.text);
				}
				break;

			case SDL_EVENT_MOUSE_MOTION:
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP:
			case SDL_EVENT_MOUSE_WHEEL:
				if (TheCommandLinePauseFrame != 0 && TheGlobalData->m_simulateReplays.empty()) {
					break;
				}
				// Fighter19 pattern: direct addSDLEvent() call with raw SDL_Event
				// GeneralsX @refactor felipebraz 16/02/2026 Simplified event routing
				if (TheMouse) {
					SDL3Mouse* mouse = dynamic_cast<SDL3Mouse*>(TheMouse);
					if (mouse) {
						mouse->addSDLEvent(&event);
					}
				}
				break;

			case SDL_EVENT_WINDOW_RESIZED:
				handleWindowEvent(event.window);
				break;

			default:
				// Ignore other events for now
				break;
		}

		updateTextInputState();
	}
}

// GeneralsX @bugfix felipebraz 01/04/2026 Enable SDL text input only while an entry gadget owns focus.
void SDL3GameEngine::updateTextInputState(void)
{
	if (!m_SDLWindow || !TheWindowManager) {
		return;
	}

	GameWindow* focusedWindow = TheWindowManager->winGetFocus();
	const Bool wantsTextInput =
		focusedWindow != nullptr && BitIsSet(focusedWindow->winGetStyle(), GWS_ENTRY_FIELD);

	if (wantsTextInput) {
		if (!m_IsTextInputActive) {
			if (SDL_StartTextInput(m_SDLWindow)) {
				m_IsTextInputActive = true;
			}
		}
		m_TextInputFocusWindow = focusedWindow;
	} else {
		if (m_IsTextInputActive) {
			SDL_StopTextInput(m_SDLWindow);
			m_IsTextInputActive = false;
		}
		m_TextInputFocusWindow = nullptr;
	}
}

// GeneralsX @bugfix felipebraz 01/04/2026 Forward SDL UTF-8 text input through existing GWM_IME_CHAR path.
void SDL3GameEngine::forwardTextInputEvent(const char* utf8Text)
{
	if (!utf8Text || !TheWindowManager) {
		return;
	}

	// GeneralsX @bugfix felipebraz 01/04/2026 Use tracked text-input focus window to keep SDL text delivery stable.
	GameWindow* targetWindow = m_TextInputFocusWindow;
	if (!targetWindow || !BitIsSet(targetWindow->winGetStyle(), GWS_ENTRY_FIELD)) {
		return;
	}

	const size_t textLength = strlen(utf8Text);
	size_t offset = 0;
	while (offset < textLength) {
		UnsignedInt codepoint = 0;
		if (!DecodeNextUtf8Codepoint(utf8Text, textLength, offset, codepoint)) {
			continue;
		}

		// GeneralsX @bugfix felipebraz 01/04/2026 Clamp IME char forwarding to BMP and reject UTF-16 surrogate range.
		if (codepoint == 0 || codepoint > 0x10FFFFU) {
			continue;
		}

		if (codepoint >= 0xD800U && codepoint <= 0xDFFFU) {
			continue;
		}

		if (codepoint > 0xFFFFU) {
			continue;
		}

		const WideChar wideCharacter = static_cast<WideChar>(codepoint);
		TheWindowManager->winSendInputMsg(targetWindow, GWM_IME_CHAR, static_cast<WindowMsgData>(wideCharacter), 0);
	}
}

/**
 * Handle keyboard event -dispatch to Keyboard manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleKeyboardEvent(const SDL_KeyboardEvent& event)
{
	// Dispatch to SDL3Keyboard if available
	if (TheKeyboard) {
		SDL3Keyboard* sdlKeyboard = dynamic_cast<SDL3Keyboard*>(TheKeyboard);
		if (sdlKeyboard) {
			sdlKeyboard->addSDL3KeyEvent(event);
		}
	}
}

/**
 * Handle mouse motion event - dispatch to Mouse manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleMouseMotionEvent(const SDL_MouseMotionEvent& event)
{
	// Dispatch to SDL3Mouse if available
	if (TheMouse) {
		SDL3Mouse* sdlMouse = dynamic_cast<SDL3Mouse*>(TheMouse);
		if (sdlMouse) {
			sdlMouse->addSDL3MouseMotionEvent(event);
		}
	}
}

/**
 * Handle mouse button event - dispatch to Mouse manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleMouseButtonEvent(const SDL_MouseButtonEvent& event)
{
	// Dispatch to SDL3Mouse if available
	if (TheMouse) {
		SDL3Mouse* sdlMouse = dynamic_cast<SDL3Mouse*>(TheMouse);
		if (sdlMouse) {
			sdlMouse->addSDL3MouseButtonEvent(event);
		}
	}
}

/**
 * Handle mouse wheel event - dispatch to Mouse manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleMouseWheelEvent(const SDL_MouseWheelEvent& event)
{
	// Dispatch to SDL3Mouse if available
	if (TheMouse) {
		SDL3Mouse* sdlMouse = dynamic_cast<SDL3Mouse*>(TheMouse);
		if (sdlMouse) {
			sdlMouse->addSDL3MouseWheelEvent(event);
		}
	}
}

/**
 * Handle window event (resize, etc.)
 */
void SDL3GameEngine::handleWindowEvent(const SDL_WindowEvent& event)
{
	// TODO: Phase 2 - Handle window resize, notify graphics subsystem
	// fprintf(stderr, "DEBUG: Window event (type=%d)\n", event.type);
}

/**
 * Factory Methods for GameEngine subsystems
 * TheSuperHackers @build felipebraz 13/02/2026
 * Implementations in .cpp to provide complete type definitions and avoid circular includes
 */

LocalFileSystem *SDL3GameEngine::createLocalFileSystem(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createLocalFileSystem() -> StdLocalFileSystem\n");
	return NEW StdLocalFileSystem;
}

ArchiveFileSystem *SDL3GameEngine::createArchiveFileSystem(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createArchiveFileSystem() -> StdBIGFileSystem\n");
	return NEW StdBIGFileSystem;
}

GameLogic *SDL3GameEngine::createGameLogic(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createGameLogic() -> W3DGameLogic\n");
	return NEW W3DGameLogic;
}

GameClient *SDL3GameEngine::createGameClient(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createGameClient() -> W3DGameClient\n");
	return NEW W3DGameClient;
}

ModuleFactory *SDL3GameEngine::createModuleFactory(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createModuleFactory() -> W3DModuleFactory\n");
	return NEW W3DModuleFactory;
}

ThingFactory *SDL3GameEngine::createThingFactory(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createThingFactory() -> W3DThingFactory\n");
	return NEW W3DThingFactory;
}

FunctionLexicon *SDL3GameEngine::createFunctionLexicon(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createFunctionLexicon() -> W3DFunctionLexicon\n");
	return NEW W3DFunctionLexicon;
}

// GeneralsX @bugfix Copilot 15/04/2026 Match upstream GameEngine pure-virtual signature after sync.
Radar *SDL3GameEngine::createRadar(Bool dummy)
{
	// GeneralsX @bugfix fbraz 04/05/2026 Respect headless mode and create dummy radar.
	// Upstream reference: Win32GameEngine headless factory behavior, TheSuperHackers/GeneralsGameCode
	// https://github.com/TheSuperHackers/GeneralsGameCode
	if (dummy) {
		fprintf(stderr, "INFO: SDL3GameEngine::createRadar() -> RadarDummy (headless)\n");
		return NEW RadarDummy;
	}
	fprintf(stderr, "INFO: SDL3GameEngine::createRadar() -> W3DRadar\n");
	return NEW W3DRadar;
}

// GeneralsX @bugfix Copilot 24/03/2026 Match upstream GameEngine pure-virtual signature after sync.
ParticleSystemManager* SDL3GameEngine::createParticleSystemManager(Bool dummy)
{
	// GeneralsX @bugfix fbraz 04/05/2026 Respect headless mode and create dummy particle manager.
	if (dummy) {
		fprintf(stderr, "INFO: SDL3GameEngine::createParticleSystemManager() -> ParticleSystemManagerDummy (headless)\n");
		return NEW ParticleSystemManagerDummy;
	}
	fprintf(stderr, "INFO: SDL3GameEngine::createParticleSystemManager() -> W3DParticleSystemManager\n");
	return NEW W3DParticleSystemManager;
}

WebBrowser *SDL3GameEngine::createWebBrowser(void)
{
	// WebBrowser uses Windows COM (CComObject<W3DWebBrowser>)
	// Not available on Linux - return nullptr
	fprintf(stderr, "WARNING: WebBrowser not available on Linux platform\n");
	return nullptr;
}

/**
 * Factory method: AudioManager
 * Select audio backend based on compile flags
 * GeneralsX @bugfix Copilot 15/04/2026 Match upstream GameEngine pure-virtual signature after sync.
 */
AudioManager *SDL3GameEngine::createAudioManager(Bool dummy)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createAudioManager()\n");
	if (dummy || (TheGlobalData && !TheGlobalData->m_audioOn)) {
		fprintf(stderr, "INFO: Creating NullAudio audio backend\n");
		return new NullAudioManager();
	}

#ifdef SAGE_USE_MINIAUDIO
	fprintf(stderr, "INFO: Creating MiniAudio audio backend\n");
	return new MiniAudioManager();
#elif defined(SAGE_USE_OPENAL)
	fprintf(stderr, "INFO: Creating OpenAL audio backend\n");
	return new OpenALAudioManager();
#else
	fprintf(stderr, "INFO: Audio backend not available (SAGE_USE_OPENAL/SAGE_USE_MINIAUDIO not defined)\n");
	return new NullAudioManager();
#endif
}

#endif // !_WIN32
