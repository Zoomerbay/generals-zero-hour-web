// Patrol: units go back and forth along a route drawn by the player, until they get another order.
// Also carries the orders of a player who drives one unit himself. Both come from the web page as
// network commands, so every machine does the same thing on the same logic frame.
#pragma once

// What the unit seen from can do besides driving and shooting. The page knows these numbers.
enum DriveAction { DRIVE_ACT_NONE = 0, DRIVE_ACT_LOAD, DRIVE_ACT_UNLOAD, DRIVE_ACT_REPAIRED, DRIVE_ACT_HEALED, DRIVE_ACT_ENTER,
	DRIVE_ACT_REPAIR, DRIVE_ACT_BUILD, DRIVE_ACT_CAPTURE, DRIVE_ACT_EVACUATE, DRIVE_ACT_EXIT, DRIVE_ACT_COUNT };

// What becomes of a shot at a target from where the unit is. The page knows these numbers.
enum HitState { HIT_NEVER = 0, HIT_NOW, HIT_BEHIND, HIT_TOO_NEAR, HIT_TOO_FAR, HIT_EMPTY };

#include "Common/GameType.h"

#include <vector>

class GameMessage;
class Player;
class Weapon;
class Xfer;

class Patrol
{
public:
	enum { MOST_POINTS = 12, MOST_WALKERS = 400 };

	void reset() { m_walkers.clear(); m_gunners.clear(); m_pilots.clear(); }
	void update();									///< once per logic frame
	/// An aircraft in the air whose player shoots himself: it fires while it flies, and from farther. A vehicle he drives: it fires while it goes on, no farther.
	static Bool firesFreely( const Object *obj );
	/// The trigger of this aircraft is held, or it shoots from inside one: farther, and as close and as steep as its pilot wants.
	Bool isGunner( const Object *obj ) const;
	static Bool flies( const Object *obj );		///< it is an aircraft, or inside one
	Real getReach( const Object *obj, Real range ) const { return isGunner( obj ) ? mostReach( range ) : 1.0f; }	///< how many times farther a weapon of this range reaches now: 1 for all the others
	/// Never less than 320: a pilot flying forward would be over his target before he could shoot at it.
	static Real mostReach( Real range ) { return range < 60.0f ? 1.75f : max( 1.75f, min( 3.2f, 320.0f / range ) ); }
	static Real freeRange( const Object *obj, const Weapon *weapon );	///< of a weapon of an aircraft that fires freely, trigger held or not
	/// Best of what its weapons and its passengers can do to this target. freely: it shoots while it flies.
	static HitState canHit( const Object *obj, const Object *target, Bool freely, Int *slot = nullptr );
	static Bool mayAim( const Object *obj, const Object *target, Bool freely );	///< this enemy can be chosen as a target
	/// The player drives this unit, or the one that carries it: it only shoots when he says so.
	Bool isPiloted( const Object *obj ) const;
	void command( const Player *player, const std::vector<ObjectID> &units, const GameMessage *msg );	///< (location, ...) the route
	void drive( const Player *player, const GameMessage *msg );	///< (object id, location[, height]): go there; (object id, height): climb or go down; (object id, boolean): the player takes it, or leaves it; (object id) alone: stop
	void fire( const Player *player, const GameMessage *msg );	///< (object id, object id) or (object id, location): shoot at this; (object id) alone: cease fire; (object id, integer): shoot with this weapon only, -1: any
	Bool isEmpty() const { return m_walkers.empty(); }
	const std::vector<Coord3D> *getRoute( ObjectID id ) const;
	void xfer( Xfer *xfer );

private:
	struct Walker
	{
		ObjectID id;
		std::vector<Coord3D> route;
		Coord2D offset;								///< keeps its place in the group
		Int next;
		Int step;											///< 1: forth, -1: back
	};
	static void go( const Walker &walker );

	// The trigger is held. Said again by the page several times a second, so never kept for long, nor saved.
	struct Gunner
	{
		ObjectID id;
		ObjectID target;							///< or INVALID_ID: the place
		Coord3D place;
		UnsignedInt until;						///< logic frame
	};
	static Bool shoot( Object *obj, const Gunner &gunner );
	void updateGunners();
	void holdTrigger( const Object *obj, ObjectID target, const Coord3D &place );	///< puts it at the end of the list
	void release( ObjectID id );

	// Units driven by a player. Said again by the page every second, so never kept for long, nor saved.
	struct Pilot
	{
		ObjectID id;
		UnsignedInt until;						///< logic frame
		Bool chose;										///< its player chose the weapon
	};
	void pilot( Object *obj, Bool holds );
	void leave( size_t index );
	void pickWeapon( Object *obj, Int slot );

	std::vector<Walker> m_walkers;
	std::vector<Pilot> m_pilots;
	std::vector<Gunner> m_gunners;
};

extern Patrol ThePatrol;
