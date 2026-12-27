// Survival: see Survival.h. Everything here is part of the simulation: it must do exactly the same on every machine.
#include "PreRTS.h"

#include "Common/AudioEventRTS.h"
#include "Common/GameAudio.h"
#include "Common/Money.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/PlayerTemplate.h"
#include "Common/Radar.h"
#include "Common/Recorder.h"
#include "Common/Team.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"
#include "Common/Xfer.h"
#include "GameClient/CampaignManager.h"
#include "GameClient/Color.h"
#include "GameClient/InGameUI.h"
#include "GameLogic/AI.h"
#include "GameLogic/AIPathfind.h"
#include "GameLogic/ExperienceTracker.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/LogicRandomValue.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameLogic/Survival.h"
#include "GameLogic/TerrainLogic.h"
#include "GameLogic/Weapon.h"

Survival TheSurvival;

static const UnsignedInt START_LIMIT = 180 * LOGICFRAMES_PER_SECOND;	// the choice is made early in the match
static const UnsignedInt PREPARATION = 240 * LOGICFRAMES_PER_SECOND;	// to build a base
static const UnsignedInt BREAK = 30 * LOGICFRAMES_PER_SECOND;					// between two waves
static const UnsignedInt WAVE_LIMIT = 300 * LOGICFRAMES_PER_SECOND;		// the next wave does not wait for a lost straggler
static const UnsignedInt ORDERS_EVERY = 4 * LOGICFRAMES_PER_SECOND;
static const size_t MOST_ENEMIES = 70;																// at the same time: more would slow the phones down
static const size_t MOST_RESERVE = 400;
static const Int WRITTEN = 10;																				// waves in the table; the last five come back after them

struct WaveUnit { Int wave; const char *name; Int count; Bool boss; };
static const WaveUnit s_units[] =
{
	{ 1, "GLAInfantryRebel", 8, FALSE }, { 1, "GLAVehicleTechnical", 2, FALSE },
	{ 2, "GLAInfantryRebel", 6, FALSE }, { 2, "GLAInfantryTunnelDefender", 4, FALSE }, { 2, "GLATankScorpion", 3, FALSE },
	{ 3, "ChinaInfantryRedguard", 10, FALSE }, { 3, "ChinaInfantryTankHunter", 4, FALSE }, { 3, "ChinaTankBattleMaster", 3, FALSE },
	{ 4, "AmericaInfantryRanger", 8, FALSE }, { 4, "AmericaVehicleHumvee", 3, FALSE }, { 4, "AmericaTankCrusader", 4, FALSE }, { 4, "AmericaVehicleComanche", 1, FALSE },
	{ 5, "ChinaTankOverlord", 1, TRUE }, { 5, "ChinaTankGattling", 3, FALSE }, { 5, "ChinaTankDragon", 2, FALSE }, { 5, "ChinaInfantryRedguard", 6, FALSE }, { 5, "ChinaJetMIG", 1, FALSE },
	{ 6, "GLATankScorpion", 6, FALSE }, { 6, "GLATankMarauder", 3, FALSE }, { 6, "GLAVehicleQuadCannon", 3, FALSE }, { 6, "GLAInfantryTunnelDefender", 6, FALSE },
	{ 7, "AmericaTankPaladin", 4, FALSE }, { 7, "AmericaTankCrusader", 4, FALSE }, { 7, "AmericaInfantryMissileDefender", 6, FALSE }, { 7, "AmericaVehicleTomahawk", 2, FALSE }, { 7, "AmericaJetRaptor", 1, FALSE }, { 7, "AmericaVehicleComanche", 1, FALSE },
	{ 8, "ChinaTankBattleMaster", 9, FALSE }, { 8, "ChinaTankGattling", 4, FALSE }, { 8, "ChinaVehicleInfernoCannon", 3, FALSE }, { 8, "ChinaInfantryTankHunter", 6, FALSE }, { 8, "ChinaJetMIG", 2, FALSE },
	{ 9, "GLATankMarauder", 8, FALSE }, { 9, "GLAVehicleScudLauncher", 2, FALSE }, { 9, "GLAVehicleQuadCannon", 4, FALSE }, { 9, "GLAInfantryTunnelDefender", 8, FALSE },
	{ 10, "ChinaTankOverlord", 2, TRUE }, { 10, "ChinaTankBattleMaster", 8, FALSE }, { 10, "ChinaTankGattling", 4, FALSE }, { 10, "ChinaVehicleNukeLauncher", 1, FALSE }, { 10, "ChinaInfantryTankHunter", 8, FALSE }, { 10, "ChinaVehicleHelix", 1, FALSE }, { 10, "ChinaJetMIG", 2, FALSE },
	// special waves: 100 and their place in s_specials
	{ 100, "AmericaInfantryColonelBurton", 2, FALSE }, { 100, "AmericaInfantryRanger", 5, FALSE }, { 100, "AmericaVehicleHumvee", 2, FALSE },
	{ 101, "AmericaJetRaptor", 2, FALSE }, { 101, "ChinaJetMIG", 2, FALSE }, { 101, "AmericaVehicleComanche", 2, FALSE }, { 101, "ChinaVehicleHelix", 1, FALSE },
	{ 102, "GLAInfantryTerrorist", 12, FALSE }, { 102, "GLAVehicleBombTruck", 2, FALSE }, { 102, "GLAVehicleCombatBike", 4, FALSE },
	{ 103, "GLAInfantryJarmenKell", 2, FALSE }, { 103, "GLAInfantryRebel", 8, FALSE }, { 103, "GLAInfantryTunnelDefender", 6, FALSE }, { 103, "GLAVehicleRocketBuggy", 3, FALSE },
	{ 104, "GLAVehicleScudLauncher", 2, FALSE }, { 104, "AmericaVehicleTomahawk", 2, FALSE }, { 104, "ChinaVehicleInfernoCannon", 3, FALSE }, { 104, "ChinaVehicleNukeLauncher", 1, FALSE }, { 104, "ChinaTankGattling", 4, FALSE },
};
static const WideChar *const s_specials[] = { L"COLONELS BURTON", L"RAID A\u00c9RIEN", L"KAMIKAZES", L"SNIPERS JARMEN KELL", L"ARTILLERIE" };

// Every third wave is special, except those with a boss: 3, 6, 9, 12, 18, 21... Gives its place in s_specials, or -1.
static Int getSpecial( Int wave )
{
	return wave % 3 == 0 && wave % 5 != 0 ? (wave / 3 - wave / 15 - 1) % (Int)(sizeof(s_specials) / sizeof(s_specials[0])) : -1;
}

static Bool isFighter( const Player *player )
{
	return player && player->getPlayerType() == PLAYER_HUMAN && !player->isPlayerObserver() && player->isPlayerActive()
		&& player != ThePlayerList->getNeutralPlayer();
}

static Bool isCivilian( const Player *player )
{
	return player && player != ThePlayerList->getNeutralPlayer() && player->getPlayerTemplate()
		&& player->getPlayerTemplate() == ThePlayerTemplateStore->findPlayerTemplate( NAMEKEY("FactionCivilian") );
}

// The enemies belong to the civilians of the map, in a team of their own: they are the one player every map has.
static Player *getEnemyPlayer()
{
	for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
		if (isCivilian( ThePlayerList->getNthPlayer(i) ))
			return ThePlayerList->getNthPlayer(i);
	return nullptr;
}

static Int countFighters()
{
	Int count = 0;
	for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
	{
		Player *player = ThePlayerList->getNthPlayer(i);
		if (isFighter( player ) && player->hasAnyObjects())
			++count;
	}
	return count;
}

static void announce( const UnicodeString &text )
{
	TheInGameUI->messageNoFormat( text );
	static AudioEventRTS sound("GUIMessageReceived");
	TheAudio->addAudioEvent( &sound );
}

// What the enemies march on: the nearest building of the players, or a unit if they have none left.
static Object *findTarget( const Coord3D *from )
{
	Object *best[2] = { nullptr, nullptr };
	Real bestDistance[2] = { 0.0f, 0.0f };
	for (Object *obj = TheGameLogic->getFirstObject(); obj; obj = obj->getNextObject())
	{
		if (obj->isEffectivelyDead() || !isFighter( obj->getControllingPlayer() ))
			continue;
		const Int kind = obj->isKindOf( KINDOF_STRUCTURE ) ? 0 : 1;
		if (kind == 1 && (!obj->getAI() || obj->isKindOf( KINDOF_AIRCRAFT ) || obj->isKindOf( KINDOF_PROJECTILE ) || obj->getContainedBy()))
			continue;
		const Real x = obj->getPosition()->x - from->x, y = obj->getPosition()->y - from->y, distance = x * x + y * y;
		if (!best[kind] || distance < bestDistance[kind])
		{
			best[kind] = obj;
			bestDistance[kind] = distance;
		}
	}
	return best[0] ? best[0] : best[1];
}

// No cliff nor water on the straight way: what stands at the top of a cliff is near the base, but far from it on foot.
static Bool isOpenWay( const Coord3D &from, const Coord3D &to )
{
	const Real x = to.x - from.x, y = to.y - from.y;
	const Int steps = max( 1, (Int)(sqrtf( x * x + y * y ) / 20.0f) );
	for (Int i = 1; i < steps; ++i)
	{
		const Real px = from.x + x * i / steps, py = from.y + y * i / steps;
		if (TheTerrainLogic->isCliffCell( px, py ) || TheTerrainLogic->isUnderwater( px, py ))
			return FALSE;
	}
	return TRUE;
}

// A free place beside the target: the middle of a building can never be reached.
static Coord3D findApproach( Object *obj, const Object *target )
{
	Coord3D place = *target->getPosition();
	if (!TheAI->pathfinder()->adjustDestination( obj, obj->getAI()->getLocomotorSet(), &place ))
	{
		const Real x = obj->getPosition()->x - place.x, y = obj->getPosition()->y - place.y, distance = max( 1.0f, sqrtf( x * x + y * y ) );
		const Real away = min( distance, target->getGeometryInfo().getBoundingCircleRadius() + 40.0f );
		place.x += x / distance * away;
		place.y += y / distance * away;
		place.z = TheTerrainLogic->getGroundHeight( place.x, place.y );
	}
	return place;
}

void Survival::reset()
{
	m_state = OFF;
	m_test = 0;
	m_wave = 0;
	m_nextFrame = 0;
	m_teamID = 0;
	m_enemies.clear();
	m_waits.clear();
	m_reserve.clear();
	m_steps.clear();
}

Bool Survival::canStart() const
{
	if (m_state != OFF || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->getFrame() > START_LIMIT || !TheRecorder->isMultiplayer())
		return FALSE;
	Campaign *campaign = TheCampaignManager ? TheCampaignManager->getCurrentCampaign() : nullptr;
	if (campaign && campaign->isChallengeCampaign())
		return FALSE;
	return getEnemyPlayer() != nullptr && countFighters() > 0;
}

Int Survival::getSeconds() const
{
	const UnsignedInt now = TheGameLogic->getFrame();
	return m_state == PAUSE && m_nextFrame > now ? (Int)((m_nextFrame - now + LOGICFRAMES_PER_SECOND - 1) / LOGICFRAMES_PER_SECOND) : 0;
}

size_t Survival::getMost() const
{
	return m_test > 0 ? (size_t)m_test : MOST_ENEMIES;
}

void Survival::commandTest( Player *player, Int wave, Int most )
{
	if (!isFighter( player ) || wave < 1 || wave > 99)
		return;
	const Bool fresh = canStart();
	if (!fresh && (m_test == 0 || (m_state != PAUSE && m_state != WAVE)))
		return;
	if (fresh)
		start();
	else
	{
		// another wave at once: the enemies left make room for it
		for (size_t i = 0; i < m_enemies.size(); ++i)
			if (Object *obj = TheGameLogic->findObjectByID( m_enemies[i] ))
				if (obj->getControllingPlayer() == getEnemyPlayer())
					TheGameLogic->destroyObject( obj );
		m_enemies.clear();
		m_waits.clear();
		m_reserve.clear();
		m_steps.clear();
		m_state = PAUSE;
		m_nextFrame = TheGameLogic->getFrame() + LOGICFRAMES_PER_SECOND;
	}
	m_test = max( 20, min( 300, most ) );
	m_wave = wave - 1;
	UnicodeString text;
	text.format( L"STRESS TEST : vague %d, %d ennemis \u00e0 la fois, argent illimit\u00e9", wave, m_test );
	announce( text );
}

void Survival::command( Player *player )
{
	if (!isFighter( player ))
		return;
	if (canStart())
		start();
	else if (m_state == PAUSE)
		m_nextFrame = TheGameLogic->getFrame();
}

Team *Survival::getTeam()
{
	Team *team = m_teamID ? TheTeamFactory->findTeamByID( m_teamID ) : nullptr;
	if (team)
		return team;
	Player *owner = getEnemyPlayer();
	if (!owner || !owner->getDefaultTeam())
		return nullptr;
	team = TheTeamFactory->createTeamOnPrototype( const_cast<TeamPrototype *>( owner->getDefaultTeam()->getPrototype() ), TRUE );
	m_teamID = team->getID();
	for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
	{
		Player *player = ThePlayerList->getNthPlayer(i);
		if (!isFighter( player ))
			continue;
		team->setOverridePlayerRelationship( i, ENEMIES );
		player->setTeamRelationship( team, ENEMIES );
	}
	return team;
}

void Survival::start()
{
	// everyone on the same side; the computer players leave
	for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
	{
		Player *player = ThePlayerList->getNthPlayer(i);
		if (isFighter( player ))
		{
			for (Int j = 0; j < ThePlayerList->getPlayerCount(); ++j)
				if (j != i && isFighter( ThePlayerList->getNthPlayer(j) ))
					player->setPlayerRelationship( ThePlayerList->getNthPlayer(j), ALLIES );
		}
		else if (player && player->getPlayerType() == PLAYER_COMPUTER && player != ThePlayerList->getNeutralPlayer() && !isCivilian( player )
			&& !player->isPlayerObserver() && player->getPlayerTemplate() && player->hasAnyObjects())
			player->killPlayer();
	}
	// share what each one sees
	for (Object *obj = TheGameLogic->getFirstObject(); obj; obj = obj->getNextObject())
		if (isFighter( obj->getControllingPlayer() ))
			obj->handlePartitionCellMaintenance();

	m_state = PAUSE;
	m_wave = 0;
	m_nextFrame = TheGameLogic->getFrame() + PREPARATION;
	announce( UnicodeString( L"MODE SURVIE : tenez le plus longtemps possible. Pr\u00e9parez votre base !" ) );
}

static Bool isWatched( const Coord3D &place )
{
	for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
		if (isFighter( ThePlayerList->getNthPlayer(i) ) && ThePartitionManager->getShroudStatusForPlayer( i, &place ) == CELLSHROUD_CLEAR)
			return TRUE;
	return FALSE;
}

// Places from which the unit can reach the players, out of their sight and at a walking distance: on a large map
// a soldier coming from the edge would need several minutes.
Bool Survival::findEntries( const Object *unit, std::vector<Coord3D> &entries ) const
{
	Region3D extent;
	TheTerrainLogic->getExtent( &extent );
	const AIUpdateInterface *ai = unit->getAI();
	if (!ai)
		return FALSE;

	enum { STEPS = 20, ATTEMPTS = 4, SURE_ATTEMPTS = 3 };
	const Real inset = 60.0f, width = extent.hi.x - extent.lo.x - 2 * inset, height = extent.hi.y - extent.lo.y - 2 * inset;
	static const Real nearest[ATTEMPTS] = { 700.0f, 500.0f, 350.0f, 150.0f }, furthest[ATTEMPTS] = { 1200.0f, 2000.0f, 1.0e6f, 1.0e6f };
	struct Place { Coord3D at; Real distance; Bool watched, known, open; };
	std::vector<Place> places;
	for (Int j = 0; j <= STEPS; ++j)
	{
		for (Int i = 0; i <= STEPS; ++i)
		{
			Place place;
			place.at.x = extent.lo.x + inset + width * i / STEPS;
			place.at.y = extent.lo.y + inset + height * j / STEPS;
			place.at.z = TheTerrainLogic->getGroundHeight( place.at.x, place.at.y );
			if (TheTerrainLogic->isUnderwater( place.at.x, place.at.y ) || TheTerrainLogic->isCliffCell( place.at.x, place.at.y ))
				continue;
			// the unit can stand there: from the place to itself
			if (!TheAI->pathfinder()->clientSafeQuickDoesPathExist( ai->getLocomotorSet(), &place.at, &place.at ))
				continue;
			const Object *target = findTarget( &place.at );
			if (!target)
				return FALSE;
			const Real x = target->getPosition()->x - place.at.x, y = target->getPosition()->y - place.at.y;
			place.distance = sqrtf( x * x + y * y );
			place.watched = isWatched( place.at );
			// and the ground leads to the target, buildings aside
			place.known = TheAI->pathfinder()->clientSafeQuickDoesPathExistForUI( ai->getLocomotorSet(), &place.at, target->getPosition() );
			place.open = place.known && isOpenWay( place.at, *target->getPosition() );
			places.push_back( place );
		}
	}
	Real lastDistance = 0.0f;
	// at best without a cliff on the way; a place without a known way is better than no enemy at all
	for (Int attempt = 0; attempt < 3 * ATTEMPTS && entries.empty(); ++attempt)
		for (size_t p = 0; p < places.size(); ++p)
			if ((attempt < ATTEMPTS ? places[p].open && attempt < SURE_ATTEMPTS : places[p].known || attempt >= 2 * ATTEMPTS) && places[p].distance >= nearest[attempt % ATTEMPTS] && places[p].distance <= furthest[attempt % ATTEMPTS] && (attempt % ATTEMPTS >= SURE_ATTEMPTS || !places[p].watched))
			{
				// last resort, on a small map: only the place furthest from all the bases, never beside one if there is better
				if (attempt % ATTEMPTS < SURE_ATTEMPTS || entries.empty())
					entries.push_back( places[p].at );
				else if (places[p].distance > lastDistance)
					entries[0] = places[p].at;
				else
					continue;
				lastDistance = places[p].distance;
			}
	if (entries.empty())
		fprintf( stderr, "SURVIE aucune entree, %d places vues\n", (Int)places.size() );
	return !entries.empty();
}

void Survival::launchWave()
{
	++m_wave;
	m_state = WAVE;
	m_nextFrame = TheGameLogic->getFrame() + WAVE_LIMIT;

	const Int fighters = max( 1, countFighters() );
	const Int special = getSpecial( m_wave );
	const Int written = special >= 0 ? 100 + special : m_wave <= WRITTEN ? m_wave : WRITTEN / 2 + 1 + (m_wave - 1) % (WRITTEN / 2);
	// one player: twice what is written at first, and more with each wave; two players: half as many again; three: twice...
	const Int percent = (200 + 15 * m_wave) * (fighters + 1) / 2;
	std::vector<Int> left;
	std::vector<Int> lines;
	for (Int u = 0; u < (Int)(sizeof(s_units) / sizeof(s_units[0])); ++u)
	{
		const WaveUnit &line = s_units[u];
		if (line.wave != written)
			continue;
		lines.push_back( u );
		left.push_back( line.boss ? max( line.count, m_wave / 5 ) : max( 1, (line.count * percent + 50) / 100 ) );
	}
	// all kinds mixed, so that each group has some of each
	for (Bool more = TRUE; more && m_reserve.size() < MOST_RESERVE; )
	{
		more = FALSE;
		for (size_t l = 0; l < lines.size(); ++l)
		{
			if (left[l] <= 0)
				continue;
			--left[l];
			m_reserve.push_back( lines[l] );
			more = TRUE;
		}
	}

	if (!bringIn() && m_enemies.empty())
	{
		// nobody could come in: not a victory, try again a little later
		fprintf( stderr, "SURVIE vague %d vide\n", m_wave );
		m_reserve.clear();
		--m_wave;
		m_state = PAUSE;
		m_nextFrame = TheGameLogic->getFrame() + 10 * LOGICFRAMES_PER_SECOND;
		return;
	}
	UnicodeString text;
	if (special >= 0)
		text.format( L"VAGUE SP\u00c9CIALE %d : %ls ! %d ennemis", m_wave, s_specials[special], getEnemies() );
	else
		text.format( m_wave % 5 == 0 ? L"VAGUE %d : BOSS ! %d ennemis" : L"VAGUE %d : %d ennemis", m_wave, getEnemies() );
	announce( text );
}

Bool Survival::bringIn()
{
	Team *team = getTeam();
	if (!team || m_reserve.empty() || m_enemies.size() >= getMost())
		return FALSE;

	// what flies can come from places from which the others could not walk
	std::vector<Coord3D> entriesBy[2], chosenBy[2];
	std::vector<Int> placedBy[2];
	const Int fighters = max( 1, countFighters() );
	const VeterancyLevel level = m_wave >= 13 ? LEVEL_HEROIC : m_wave >= 9 ? LEVEL_ELITE : m_wave >= 5 ? LEVEL_VETERAN : LEVEL_REGULAR;
	const UnsignedInt now = TheGameLogic->getFrame();
	std::vector<Wait> group;	// frame: how long the way takes
	UnsignedInt longest = 0;
	Int indexBy[2] = { 0, 0 };
	size_t used = 0;
	Region3D extent;
	TheTerrainLogic->getExtent( &extent );

	for (; used < m_reserve.size() && m_enemies.size() < getMost(); ++used)
	{
		if (m_reserve[used] < 0 || m_reserve[used] >= (Int)(sizeof(s_units) / sizeof(s_units[0])))
			continue;
		const WaveUnit &line = s_units[ m_reserve[used] ];
		const ThingTemplate *thing = TheThingFactory->findTemplate( line.name, FALSE );
		if (!thing)
		{
			fprintf( stderr, "SURVIE unite inconnue %s\n", line.name );
			continue;
		}
		Object *obj = TheThingFactory->newObject( thing, team );
		if (!obj)
			continue;
		AIUpdateInterface *ai = obj->getAI();
		if (!ai)
		{
			TheGameLogic->destroyObject( obj );
			continue;
		}
		const Int flies = obj->isKindOf( KINDOF_AIRCRAFT ) ? 1 : 0;
		std::vector<Coord3D> &entries = entriesBy[flies], &chosen = chosenBy[flies];
		std::vector<Int> &placed = placedBy[flies];
		if (chosen.empty())
		{
			if (!findEntries( obj, entries ))
			{
				TheGameLogic->destroyObject( obj );
				continue;	// perhaps another kind of unit can
			}
			// one side at first, then two, then three
			const Int sides = min( (Int)entries.size(), m_wave >= 8 ? 3 : m_wave >= 3 ? 2 : 1 );
			for (Int s = 0; s < sides; ++s)
			{
				const Int pick = GameLogicRandomValue( 0, (Int)entries.size() - 1 );
				chosen.push_back( entries[pick] );
				placed.push_back( 0 );
				entries.erase( entries.begin() + pick );
			}
		}

		// side by side around the entry: 1 place, then 6, 12, 18...
		const Int side = indexBy[flies]++ % (Int)chosen.size();
		Int rank = placed[side]++, ring = 0;
		while (rank > 0 && rank > 3 * ring * (ring + 1))
			++ring;
		Coord3D place = chosen[side];
		if (ring > 0)
		{
			const Real angle = 2.0f * PI * (rank - 3 * ring * (ring - 1) - 1) / (6 * ring);
			const Real apart = flies ? 60.0f : 28.0f;
			place.x += apart * ring * Cos( angle );
			place.y += apart * ring * Sin( angle );
		}
		place.x = max( extent.lo.x + 20.0f, min( extent.hi.x - 20.0f, place.x ) );
		place.y = max( extent.lo.y + 20.0f, min( extent.hi.y - 20.0f, place.y ) );
		place.z = TheTerrainLogic->getGroundHeight( place.x, place.y );
		if (flies)
			place.z += ai->getCurLocomotor() ? max( 50.0f, ai->getCurLocomotor()->getPreferredHeight() ) : 80.0f;
		else if (!TheAI->pathfinder()->clientSafeQuickDoesPathExist( ai->getLocomotorSet(), &place, &chosen[side] ))
			place = chosen[side];
		obj->setPosition( &place );

		if (level != LEVEL_REGULAR && obj->getExperienceTracker())
			obj->getExperienceTracker()->setVeterancyLevel( level, FALSE );
		// after the waves of the table, everyone also becomes tougher
		const Real tougher = (line.boss ? 2.0f + fighters : 1.0f) * (1.0f + 0.12f * max( 0, m_wave - WRITTEN ));
		if (tougher > 1.0f && obj->getBodyModule())
			obj->getBodyModule()->setMaxHealth( obj->getBodyModule()->getMaxHealth() * tougher, PRESERVE_RATIO );
		obj->setCustomIndicatorColor( GameMakeColor( 220, 30, 30, 255 ) );
		// the small map took the white of the civilians when the unit was made
		TheRadar->removeObject( obj );
		TheRadar->addObject( obj );
		m_enemies.push_back( obj->getID() );

		Wait wait = { obj->getID(), 0 };
		if (const Object *target = findTarget( &place ))
		{
			const Real x = target->getPosition()->x - place.x, y = target->getPosition()->y - place.y;
			obj->setOrientation( atan2f( y, x ) );
			const Real speed = ai->getCurLocomotor() ? ai->getCurLocomotor()->getMaxSpeedForCondition( BODY_PRISTINE ) : 0.0f;	// each frame
			wait.frame = (UnsignedInt)min( 90.0f * LOGICFRAMES_PER_SECOND, sqrtf( x * x + y * y ) / max( 0.2f, speed ) );
		}
		longest = max( longest, wait.frame );
		group.push_back( wait );
	}
	m_reserve.erase( m_reserve.begin(), m_reserve.begin() + used );

	for (size_t g = 0; g < group.size(); ++g)
	{
		group[g].frame = now + longest - group[g].frame;
		m_waits.push_back( group[g] );
	}
	leave();
	for (Int f = 0; f < 2; ++f)
		for (size_t s = 0; s < chosenBy[f].size(); ++s)
			TheRadar->createEvent( &chosenBy[f][s], RADAR_EVENT_INFORMATION, 8.0f );
	fprintf( stderr, "SURVIE vague %d, %d arrivent, %d en reserve, %d entrees, %d joueur(s), trajet %d s\n", m_wave, (Int)group.size(), (Int)m_reserve.size(), (Int)(chosenBy[0].size() + chosenBy[1].size()), fighters, (Int)(longest / LOGICFRAMES_PER_SECOND) );
	return !group.empty();
}

void Survival::leave()
{
	const UnsignedInt now = TheGameLogic->getFrame();
	size_t kept = 0;
	for (size_t i = 0; i < m_waits.size(); ++i)
	{
		Object *obj = TheGameLogic->findObjectByID( m_waits[i].id );
		if (!obj || obj->isEffectivelyDead() || !obj->getAI())
			continue;
		// found by the players: no more waiting
		const BodyModuleInterface *body = obj->getBodyModule();
		if (now < m_waits[i].frame && !(body && body->getHealth() < body->getMaxHealth() * 0.98f))
		{
			m_waits[kept++] = m_waits[i];
			continue;
		}
		if (Object *target = findTarget( obj->getPosition() ))
			march( obj, target, TRUE );
	}
	m_waits.resize( kept );
}

// Towards the target: ready to fight on the way, or straight on.
void Survival::march( Object *obj, Object *target, Bool fight )
{
	AIUpdateInterface *ai = obj->getAI();
	if (obj->isKindOf( KINDOF_AIRCRAFT ))
	{
		// a plane has no airfield here: once its missiles are gone, it falls by itself
		ai->aiAttackObject( target, NO_MAX_SHOTS_LIMIT, CMD_FROM_AI );
		return;
	}
	const Coord3D approach = findApproach( obj, target );
	ai->aiIdle( CMD_FROM_AI );
	if (fight)
		ai->aiAttackMoveToPosition( &approach, NO_MAX_SHOTS_LIMIT, CMD_FROM_AI );
	else
		ai->aiMoveToPosition( &approach, CMD_FROM_AI );
}

void Survival::direct()
{
	std::vector<Step> steps;
	Int helped = 0, moved = 0;
	for (size_t i = 0; i < m_enemies.size(); ++i)
	{
		Object *obj = TheGameLogic->findObjectByID( m_enemies[i] );
		AIUpdateInterface *ai = obj ? obj->getAI() : nullptr;
		if (!ai)
			continue;

		Bool waits = FALSE;
		for (size_t w = 0; w < m_waits.size() && !waits; ++w)
			waits = m_waits[w].id == m_enemies[i];
		if (waits)
			continue;
		if (obj->isKindOf( KINDOF_AIRCRAFT ))
		{
			Object *under = ai->isIdle() && obj->isAbleToAttack() ? findTarget( obj->getPosition() ) : nullptr;
			if (under)
				march( obj, under, TRUE );
			continue;
		}

		Step step;
		step.id = m_enemies[i];
		step.at.x = obj->getPosition()->x;
		step.at.y = obj->getPosition()->y;
		step.stuck = 0;
		step.around = step.at;
		step.turns = 0;
		for (size_t s = 0; s < m_steps.size(); ++s)
		{
			if (m_steps[s].id != step.id)
				continue;
			const Real x = step.at.x - m_steps[s].at.x, y = step.at.y - m_steps[s].at.y;
			const Bool shoots = obj->testStatus( OBJECT_STATUS_IS_FIRING_WEAPON ) || obj->testStatus( OBJECT_STATUS_IS_AIMING_WEAPON );
			// going to and fro without a way to the base is being stuck too, unless it can shoot from there
			const Real ax = step.at.x - m_steps[s].around.x, ay = step.at.y - m_steps[s].around.y;
			const Weapon *weapon = obj->getCurrentWeapon();
			const Object *victim = ai->getCurrentVictim();
			const Bool fights = weapon && victim && weapon->isWithinAttackRange( obj, victim );
			if (!fights && ax * ax + ay * ay < 120.0f * 120.0f)
			{
				step.around = m_steps[s].around;
				step.turns = m_steps[s].turns + 1;
			}
			step.stuck = shoots || x * x + y * y > 15.0f * 15.0f ? 0 : m_steps[s].stuck + 1;
			break;
		}

		Object *target = findTarget( obj->getPosition() );
		if (!target)
			return;
		const Real x = target->getPosition()->x - obj->getPosition()->x, y = target->getPosition()->y - obj->getPosition()->y;
		const Real distance = sqrtf( x * x + y * y );
		const Bool open = isOpenWay( *obj->getPosition(), *target->getPosition() );
		if ((step.stuck >= 5 || step.turns >= (open ? 9 : 5)) && moved < 5)	// not all at once: looking for a place takes time
		{
			// nothing helps: let it come in again from elsewhere
			std::vector<Coord3D> entries;
			if (findEntries( obj, entries ))
			{
				const Coord3D place = entries[ GameLogicRandomValue( 0, (Int)entries.size() - 1 ) ];
				ai->aiIdle( CMD_FROM_AI );
				obj->setPosition( &place );
				step.at.x = place.x;
				step.at.y = place.y;
				step.around = step.at;
				++moved;
				if (Object *next = findTarget( &place ))
					march( obj, next, TRUE );
			}
			step.stuck = step.turns = 0;
		}
		else if (step.stuck >= 2)
		{
			// four seconds without a step nor a shot, twice: another order, each time a different one
			++helped;
			if (distance < 400.0f && open)
			{
				ai->aiIdle( CMD_FROM_AI );
				ai->aiAttackObject( target, NO_MAX_SHOTS_LIMIT, CMD_FROM_AI );
			}
			else
				march( obj, target, open && step.stuck % 2 != 0 );
		}
		else if (ai->isIdle())
		{
			if (distance < 400.0f && open)
				ai->aiAttackObject( target, NO_MAX_SHOTS_LIMIT, CMD_FROM_AI );
			else
				march( obj, target, TRUE );
		}
		steps.push_back( step );
	}
	m_steps.swap( steps );
	if (helped || moved)
		fprintf( stderr, "SURVIE vague %d : %d ennemis, %d relances, %d replaces\n", m_wave, getEnemies(), helped, moved );
}

void Survival::finish()
{
	m_state = LOST;
	fprintf( stderr, "SURVIE perdue vague %d\n", m_wave );
	UnicodeString text;
	text.format( L"SURVIE TERMIN\u00c9E \u00e0 la vague %d", m_wave );
	announce( text );
}

void Survival::update()
{
	if (m_state != PAUSE && m_state != WAVE)
		return;
	if (countFighters() == 0)
	{
		finish();
		return;
	}

	// forget the dead, and those a player has taken
	const Player *owner = getEnemyPlayer();
	size_t kept = 0;
	for (size_t i = 0; i < m_enemies.size(); ++i)
	{
		const Object *obj = TheGameLogic->findObjectByID( m_enemies[i] );
		if (obj && !obj->isEffectivelyDead() && obj->getControllingPlayer() == owner)
			m_enemies[kept++] = m_enemies[i];
	}
	m_enemies.resize( kept );

	const UnsignedInt now = TheGameLogic->getFrame();
	if (m_test > 0 && now % (LOGICFRAMES_PER_SECOND / 2) == 0)
		for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
		{
			Player *player = ThePlayerList->getNthPlayer(i);
			if (isFighter( player ) && player->getMoney()->countMoney() < 500000)
				player->getMoney()->deposit( 1000000 - player->getMoney()->countMoney(), FALSE, FALSE );
		}
	if (m_state == WAVE)
	{
		// the others of the wave, in groups, as soon as there is room for them
		if (!m_reserve.empty() && now % (2 * LOGICFRAMES_PER_SECOND) == 0 && (m_enemies.size() < 20 || m_enemies.size() + 20 <= getMost()))
			bringIn();
		const Bool late = now >= m_nextFrame;
		// nobody looks for the last two all over the map, except on the waves with a boss
		const Bool repelled = m_reserve.empty() && (m_enemies.empty() || (m_enemies.size() <= 2 && m_waits.empty() && m_wave % 5 != 0));
		if (repelled || late)
		{
			if (repelled)
			{
				const Int reward = min( 8000, 1000 + 500 * m_wave );
				for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
				{
					Player *player = ThePlayerList->getNthPlayer(i);
					if (isFighter( player ) && player->hasAnyObjects())
						player->getMoney()->deposit( reward );
				}
				UnicodeString text;
				text.format( L"Vague %d repouss\u00e9e : +%d $ chacun", m_wave, reward );
				announce( text );
			}
			m_state = PAUSE;
			m_nextFrame = late && !repelled ? now : now + BREAK;
		}
	}
	if (m_state == PAUSE && now >= m_nextFrame)
		launchWave();
	if (!m_waits.empty() && now % (LOGICFRAMES_PER_SECOND / 2) == 0)
		leave();
	if (now % ORDERS_EVERY == 0)
		direct();
}

void Survival::xfer( Xfer *xfer )
{
	Int state = m_state;
	xfer->xferInt( &state );
	m_state = (State)state;
	xfer->xferInt( &m_wave );
	xfer->xferUnsignedInt( &m_nextFrame );
	xfer->xferUnsignedInt( &m_teamID );
	UnsignedShort count = (UnsignedShort)m_enemies.size();
	xfer->xferUnsignedShort( &count );
	m_enemies.resize( count );
	m_steps.clear();
	for (UnsignedShort i = 0; i < count; ++i)
		xfer->xferObjectID( &m_enemies[i] );
}

void Survival::xferTest( Xfer *xfer )
{
	xfer->xferInt( &m_test );
}
void Survival::xferReserve( Xfer *xfer )
{
	UnsignedShort count = (UnsignedShort)m_reserve.size();
	xfer->xferUnsignedShort( &count );
	m_reserve.resize( count );
	for (UnsignedShort i = 0; i < count; ++i)
		xfer->xferInt( &m_reserve[i] );
	count = (UnsignedShort)m_waits.size();
	xfer->xferUnsignedShort( &count );
	m_waits.resize( count );
	for (UnsignedShort i = 0; i < count; ++i)
	{
		xfer->xferObjectID( &m_waits[i].id );
		xfer->xferUnsignedInt( &m_waits[i].frame );
	}
}
