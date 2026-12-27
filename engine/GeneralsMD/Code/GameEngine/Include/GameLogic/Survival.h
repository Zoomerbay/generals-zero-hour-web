// Survival: all the human players of a match hold out together against waves of enemies, without end:
// each wave is larger and stronger than the one before, until no player is left.
// Started from the web page by a network command, so every machine starts it on the same logic frame.
#pragma once

#include "Common/GameType.h"
#include "GameLogic/GameLogic.h"

#include <vector>

class Player;
class Team;
class Xfer;

class Survival
{
public:
	enum State { OFF, PAUSE, WAVE, WON, LOST };	///< WON is only found in old saved games

	void reset();
	void update();									///< once per logic frame
	Bool canStart() const;					///< may this match become a survival match?
	void command( Player *player );	///< a player asks to start, or to have the next wave now
	void commandTest( Player *player, Int wave, Int most );	///< stress test: a match of its own, never a survival match under way
	void xfer( Xfer *xfer );
	void xferReserve( Xfer *xfer );
	void xferTest( Xfer *xfer );
	Int getTest() const { return m_test; }	///< 0, or for a stress test the most enemies at the same time
	void forgetReserve() { m_reserve.clear(); m_waits.clear(); }

	State getState() const { return m_state; }
	Int getWave() const { return m_wave; }
	Int getEnemies() const { return (Int)(m_enemies.size() + m_reserve.size()); }
	Bool isEnemy( ObjectID id ) const { for (size_t i = 0; i < m_enemies.size(); ++i) if (m_enemies[i] == id) return TRUE; return FALSE; }
	Int getSeconds() const;					///< before the next wave

private:
	void start();
	size_t getMost() const;					///< enemies at the same time
	void launchWave();
	Bool bringIn();									///< the enemies of the reserve, as many as the map may hold
	void direct();									///< give idle enemies something to attack
	void leave();										///< those whose time has come begin to march
	void finish();
	Team *getTeam();
	Bool findEntries( const Object *unit, std::vector<Coord3D> &entries ) const;
	void march( Object *obj, Object *target, Bool fight );

	State m_state = OFF;
	Int m_test = 0;
	Int m_wave = 0;									///< last wave launched
	UnsignedInt m_nextFrame = 0;		///< when the next wave comes, or when the last one is over whatever is left
	UnsignedInt m_teamID = 0;
	std::vector<ObjectID> m_enemies;
	struct Step { ObjectID id; Coord2D at; Int stuck; Coord2D around; Int turns; };	///< around, turns: how many times seen near the same place
	struct Wait { ObjectID id; UnsignedInt frame; };
	std::vector<Wait> m_waits;			///< the fast ones leave later, so that all arrive together
	std::vector<Int> m_reserve;			///< lines of the table of units, still to come in this wave
	std::vector<Step> m_steps;			///< where each enemy was, to help those that no longer advance
};

extern Survival TheSurvival;
