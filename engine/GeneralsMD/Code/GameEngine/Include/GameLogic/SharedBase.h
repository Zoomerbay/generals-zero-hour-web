// Shared base: several players command the same side, with one base, one purse and the same units.
// A guest enters the match as an observer, then joins the base of a player by a network command, so every
// machine links them on the same logic frame. Each one keeps his own selection and groups, in his own Player;
// everything else he orders is done as if the owner of the base had asked for it.
#pragma once

#include "Common/GameType.h"
#include "GameNetwork/NetworkDefs.h"

class Player;

class SharedBase
{
public:
	enum { MOST_GUESTS = 3 };

	SharedBase() { reset(); }
	void reset();

	// The same on every machine.
	Player *getOwner( Player *sender ) const;							///< the one whose units he commands: himself, unless he is a guest
	const Player *getOwner( const Player *sender ) const { return getOwner( const_cast<Player *>( sender ) ); }
	Bool mayJoin( const Player *guest, const Player *owner ) const;
	void join( Player *guest, Player *owner );
	Bool leave( Player *sender );													///< he quits or gives up. False: he shares nothing, the usual rules apply.
	Bool isGone( const Player *sender ) const;						///< he left his base to his guests: his orders no longer count

	// Only for this machine.
	Player *getSelf() const;															///< the player of this machine. The "local player" becomes the owner of the base he joins.
	Bool isGuest() const;																	///< does he play in the base of another?

private:
	Int countGuests( Int owner ) const;
	void show( Player *player );													///< what this machine shows and commands from now on

	Int m_owner[ MAX_PLAYER_COUNT ];											///< player index, or -1
	Bool m_gone[ MAX_PLAYER_COUNT ];
	Int m_self;																						///< player index, or -1 while it is the local player
};

extern SharedBase TheSharedBase;
