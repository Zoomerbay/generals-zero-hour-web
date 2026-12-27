// Shared base: see SharedBase.h.
#include "PreRTS.h"

#include "Common/AudioEventRTS.h"
#include "Common/GameAudio.h"
#include "Common/GameUtility.h"
#include "Common/MessageStream.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameClient/InGameUI.h"
#include "GameLogic/SharedBase.h"
#include "GameLogic/VictoryConditions.h"

SharedBase TheSharedBase;

static Bool isValid( Int index )
{
	return index >= 0 && index < MAX_PLAYER_COUNT;
}

static void announce( const WideChar *format, Player *who, Player *owner )
{
	UnicodeString text;
	text.format( format, who->getPlayerDisplayName().str(), owner->getPlayerDisplayName().str() );
	TheInGameUI->messageNoFormat( text );
	static AudioEventRTS sound("GUIMessageReceived");
	TheAudio->addAudioEvent( &sound );
}

void SharedBase::reset()
{
	for (Int i = 0; i < MAX_PLAYER_COUNT; ++i)
	{
		m_owner[i] = -1;
		m_gone[i] = FALSE;
	}
	m_self = -1;
}

Player *SharedBase::getOwner( Player *sender ) const
{
	const Int index = sender ? sender->getPlayerIndex() : -1;
	return isValid( index ) && m_owner[index] >= 0 ? ThePlayerList->getNthPlayer( m_owner[index] ) : sender;
}

Int SharedBase::countGuests( Int owner ) const
{
	Int count = 0;
	for (Int i = 0; i < MAX_PLAYER_COUNT; ++i)
		if (m_owner[i] == owner)
			++count;
	return count;
}

Bool SharedBase::mayJoin( const Player *guest, const Player *owner ) const
{
	if (!guest || !owner || guest == owner || !isValid( guest->getPlayerIndex() ) || !isValid( owner->getPlayerIndex() ))
		return FALSE;
	// only the players of the match have a slot: neither the civilians, nor the observer of the replays
	return ThePlayerList->getSlotIndex( guest->getPlayerIndex() ) >= 0 && guest->isPlayerObserver() && m_owner[ guest->getPlayerIndex() ] < 0
		&& ThePlayerList->getSlotIndex( owner->getPlayerIndex() ) >= 0 && owner->getPlayerType() == PLAYER_HUMAN && owner->isPlayerActive()
		&& countGuests( owner->getPlayerIndex() ) < MOST_GUESTS;
}

void SharedBase::join( Player *guest, Player *owner )
{
	if (!mayJoin( guest, owner ))
		return;
	const Bool here = guest == getSelf() && guest == ThePlayerList->getLocalPlayer();
	guest->setCurrentlySelectedAIGroup( nullptr );
	m_owner[ guest->getPlayerIndex() ] = owner->getPlayerIndex();
	if (here)
	{
		show( owner );
		TheMessageStream->appendMessage( GameMessage::MSG_META_VIEW_COMMAND_CENTER );
	}
	announce( L"%ls rejoint la base de %ls", guest, owner );
	fprintf( stderr, "BASE joueur %d chez joueur %d%s\n", guest->getPlayerIndex(), owner->getPlayerIndex(), here ? " (ici)" : "" );
}

Bool SharedBase::leave( Player *sender )
{
	const Int index = sender->getPlayerIndex();
	if (!isValid( index ))
		return FALSE;
	const Bool here = sender == getSelf();
	const Int owner = m_owner[index];
	if (owner >= 0)
	{
		Player *base = ThePlayerList->getNthPlayer( owner );
		sender->setCurrentlySelectedAIGroup( nullptr );
		m_owner[index] = -1;
		if (here && base == ThePlayerList->getLocalPlayer())
			show( sender );
		announce( L"%ls quitte la base de %ls", sender, base );
		if (m_gone[owner] && countGuests( owner ) == 0)
			base->killPlayer();		// nobody is left to command it
		return TRUE;
	}
	if (countGuests( index ) == 0)
		return FALSE;
	if (m_gone[index])
		return TRUE;
	// the base goes on with the guests
	m_gone[index] = TRUE;
	sender->setCurrentlySelectedAIGroup( nullptr );
	announce( L"%ls laisse sa base \u00e0 son \u00e9quipe", sender, sender );
	if (here && sender == ThePlayerList->getLocalPlayer())
		if (Player *observer = ThePlayerList->findPlayerWithNameKey( NAMEKEY("ReplayObserver") ))
			show( observer );
	return TRUE;
}

Bool SharedBase::isGone( const Player *sender ) const
{
	return sender && isValid( sender->getPlayerIndex() ) && m_gone[ sender->getPlayerIndex() ];
}

Player *SharedBase::getSelf() const
{
	return m_self >= 0 ? ThePlayerList->getNthPlayer( m_self ) : ThePlayerList->getLocalPlayer();
}

Bool SharedBase::isGuest() const
{
	return m_self >= 0 && ThePlayerList->getNthPlayer( m_self ) != ThePlayerList->getLocalPlayer();
}

void SharedBase::show( Player *player )
{
	m_self = getSelf()->getPlayerIndex();
	rts::changeLocalPlayer( player );
	TheVictoryConditions->followLocalPlayer();
}
