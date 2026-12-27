// Patrol: see Patrol.h. Everything here is part of the simulation: it must do exactly the same on every machine.
#include "PreRTS.h"

#include "Common/ActionManager.h"
#include "Common/MessageStream.h"
#include "Common/Player.h"
#include "Common/Xfer.h"
#include "GameLogic/AI.h"
#include "GameLogic/AIPathfind.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Module/JetAIUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameLogic/Patrol.h"
#include "GameLogic/TerrainLogic.h"
#include "GameLogic/Weapon.h"

#include <algorithm>

Patrol ThePatrol;

static const UnsignedInt LOOK_EVERY = 10;		// logic frames
static const Real WIDEST = 60.0f;						// how far from the route a unit of a group may walk

// Planes: they need a runway, circle when they have nothing to do, and land by themselves to load their missiles.
static JetAIUpdate *asPlane( const Object *obj )
{
	return obj->isKindOf( KINDOF_PRODUCED_AT_HELIPAD ) ? nullptr : const_cast<Object *>( obj )->getAI()->getJetAIUpdate();
}

static Bool canBeSent( const Object *obj, const Player *player )
{
	return obj && player && obj->getControllingPlayer() == player && !obj->isEffectivelyDead() && !obj->isContained()
		&& (obj->isKindOf( KINDOF_INFANTRY ) || obj->isKindOf( KINDOF_VEHICLE ))
		&& obj->getAI() && obj->isMobile();
}

// Helicopters obey like any vehicle, planes cannot be driven.
static Bool canBeDriven( const Object *obj, const Player *player )
{
	return canBeSent( obj, player ) && !asPlane( obj );
}

// What a plane on patrol meets: first what moves or shoots, then the rest.
static Object *enemyNear( const Object *obj )
{
	const Weapon *weapon = obj->getCurrentWeapon();
	const Real range = max( obj->getVisionRange(), weapon ? weapon->getAttackRange( obj ) : 0.0f ) + 50.0f;
	PartitionFilterRelationship enemies( obj, PartitionFilterRelationship::ALLOW_ENEMIES );
	PartitionFilterPossibleToAttack possible( ATTACK_NEW_TARGET, obj, CMD_FROM_PLAYER );
	PartitionFilterSameMapStatus sameMap( obj );
	PartitionFilterFreeOfFog seen( obj->getControllingPlayer()->getPlayerIndex() );
	PartitionFilterRejectBuildings harmless( obj );
	PartitionFilter *first[] = { &enemies, &sameMap, &seen, &harmless, &possible, nullptr };
	PartitionFilter *then[] = { &enemies, &sameMap, &seen, &possible, nullptr };
	Object *found = ThePartitionManager->getClosestObject( obj->getPosition(), range, FROM_CENTER_2D, first );
	return found ? found : ThePartitionManager->getClosestObject( obj->getPosition(), range, FROM_CENTER_2D, then );
}

static Bool isPlace( const Coord3D &place )
{
	Region3D extent;
	TheTerrainLogic->getExtent( &extent );
	return place.x >= extent.lo.x && place.x <= extent.hi.x && place.y >= extent.lo.y && place.y <= extent.hi.y;
}

void Patrol::go( const Walker &walker )
{
	Object *obj = TheGameLogic->findObjectByID( walker.id );
	AIUpdateInterface *ai = obj->getAI();
	const Coord3D &point = walker.route[ walker.next ];
	Coord3D place = point;
	place.x += walker.offset.x;
	place.y += walker.offset.y;
	if (!isPlace( place ))
		place = point;
	place.z = TheTerrainLogic->getGroundHeight( place.x, place.y );
	if (JetAIUpdate *plane = asPlane( obj ))
	{
		// on the ground without missiles: update() sends it once they are loaded
		if (plane->isOutOfSpecialReloadAmmo())
			plane->friend_setLastCommandSource( CMD_FROM_SCRIPT );
		else
			ai->aiMoveToPosition( &place, CMD_FROM_SCRIPT );
		return;
	}
	TheAI->pathfinder()->adjustDestination( obj, ai->getLocomotorSet(), &place );
	// The source tells a patrol from an order of the player, which ends it.
	if (obj->isAbleToAttack())
		ai->aiAttackMoveToPosition( &place, NO_MAX_SHOTS_LIMIT, CMD_FROM_AI );
	else
		ai->aiMoveToPosition( &place, CMD_FROM_AI );
}

void Patrol::command( const Player *player, const std::vector<ObjectID> &units, const GameMessage *msg )
{
	std::vector<Coord3D> route;
	for (Int i = 0; i < msg->getArgumentCount() && route.size() < MOST_POINTS; ++i)
		if (msg->getArgumentDataType( i ) == ARGUMENTDATATYPE_LOCATION && isPlace( msg->getArgument( i )->location ))
			route.push_back( msg->getArgument( i )->location );
	if (route.size() < 2)
		return;

	std::vector<Object *> chosen;
	Real x = 0.0f, y = 0.0f;
	for (size_t i = 0; i < units.size(); ++i)
	{
		Object *obj = TheGameLogic->findObjectByID( units[i] );
		if (!canBeSent( obj, player ))
			continue;
		chosen.push_back( obj );
		x += obj->getPosition()->x;
		y += obj->getPosition()->y;
	}
	if (chosen.empty())
		return;
	x /= chosen.size();
	y /= chosen.size();

	// begin at the nearest end
	const Coord3D &a = route.front(), &b = route.back();
	const Bool fromEnd = (b.x - x) * (b.x - x) + (b.y - y) * (b.y - y) < (a.x - x) * (a.x - x) + (a.y - y) * (a.y - y);
	for (size_t i = 0; i < chosen.size(); ++i)
	{
		Walker walker;
		walker.id = chosen[i]->getID();
		walker.route = route;
		walker.offset.x = max( -WIDEST, min( WIDEST, chosen[i]->getPosition()->x - x ) );
		walker.offset.y = max( -WIDEST, min( WIDEST, chosen[i]->getPosition()->y - y ) );
		walker.next = fromEnd ? (Int)route.size() - 1 : 0;
		walker.step = fromEnd ? -1 : 1;
		size_t at = 0;
		while (at < m_walkers.size() && m_walkers[at].id != walker.id)
			++at;
		if (at < m_walkers.size())
			m_walkers[at] = walker;
		else if (m_walkers.size() < MOST_WALKERS)
			m_walkers.push_back( walker );
		else
			break;
		// forget the order under way: it would come back, and end the patrol
		if (!asPlane( chosen[i] ))
			chosen[i]->getAI()->aiIdle( CMD_FROM_AI );
		go( walker );
	}
	fprintf( stderr, "RONDE %d unites, %d points\n", (Int)chosen.size(), (Int)route.size() );
}

Bool Patrol::firesFreely( const Object *obj )
{
	if (!obj || !obj->getAI())
		return FALSE;
	if (!obj->isKindOf( KINDOF_AIRCRAFT ))
	{
		if (!obj->isKindOf( KINDOF_VEHICLE ) || obj->getAI()->getAssaultTransportAIInterface() || !ThePatrol.isPiloted( obj ))
			return FALSE;
		// not what must stop, unfold or touch its target first
		if (obj->findUpdateModule( NAMEKEY( "DeployStyleAIUpdate" ) ))
			return FALSE;
		for (Int i = 0; i < WEAPONSLOT_COUNT; ++i)
		{
			const Weapon *weapon = obj->getWeaponInWeaponSlot( (WeaponSlotType)i );
			if (weapon && (weapon->isContactWeapon() || weapon->getDamageType() == DAMAGE_DEPLOY || weapon->getDamageType() == DAMAGE_DISARM || weapon->getDamageType() == DAMAGE_HACK ||
				weapon->getPreAttackDelay( obj, nullptr ) > 0))
				return FALSE;
		}
		return obj->getCurrentWeapon() != nullptr;
	}
	if (!obj->isSignificantlyAboveTerrain())
		return FALSE;
	if (!obj->getCurrentWeapon())
		return obj->getContain() && obj->getContain()->isPassengerAllowedToFire() && obj->getContain()->getContainCount() > 0;
	JetAIUpdate *plane = asPlane( obj );
	if (!plane)
		return TRUE;
	if (plane->friend_isTakeoffOrLandingInProgress())
		return FALSE;
	// a bomber must pass right over its target: it does it better by itself
	for (Int i = 0; i < WEAPONSLOT_COUNT; ++i)
	{
		const Weapon *weapon = obj->getWeaponInWeaponSlot( (WeaponSlotType)i );
		if (weapon && weapon->getUnmodifiedAttackRange() >= 150.0f)
			return TRUE;
	}
	return FALSE;
}

// Which of the weapons of the game can harm this, as in WeaponSet::chooseBestWeaponForTarget, but one at a time.
static Int antiMaskOf( const Object *target )
{
	if (target->isKindOf( KINDOF_MINE ) || target->isKindOf( KINDOF_DEMOTRAP ))
		return WEAPON_ANTI_MINE | WEAPON_ANTI_GROUND;
	if (!target->isAirborneTarget())
		return WEAPON_ANTI_GROUND;
	return target->isKindOf( KINDOF_VEHICLE ) ? WEAPON_ANTI_AIRBORNE_VEHICLE : target->isKindOf( KINDOF_INFANTRY ) ? WEAPON_ANTI_AIRBORNE_INFANTRY :
		target->isKindOf( KINDOF_PARACHUTE ) ? WEAPON_ANTI_PARACHUTE : 0;
}

static Bool mayUse( const Object *shooter, Int i, const Object *target )
{
	Weapon *weapon = shooter->getWeaponInWeaponSlot( (WeaponSlotType)i );
	if (!weapon || !(weapon->getAntiMask() & antiMaskOf( target )))
		return FALSE;
	const UnsignedInt sources = shooter->getWeaponInWeaponSlotCommandSourceMask( (WeaponSlotType)i );
	return (sources & (1 << CMD_FROM_PLAYER)) || (sources & CMD_DEFAULT_SWITCH_WEAPON);
}

// A missile for a soldier, when a gun would do.
static Bool isWasted( const Object *shooter, Int i, const Object *target )
{
	if (!target->isKindOf( KINDOF_INFANTRY ) || !shooter->getWeaponInWeaponSlot( (WeaponSlotType)i )->firesProjectiles())
		return FALSE;
	for (Int other = 0; other < WEAPONSLOT_COUNT; ++other)
	{
		Weapon *gun = shooter->getWeaponInWeaponSlot( (WeaponSlotType)other );
		if (gun && !gun->firesProjectiles() && mayUse( shooter, other, target ) && gun->estimateWeaponDamage( shooter, target ) > 0.0f &&
			(gun->getStatus() != OUT_OF_AMMO || gun->getAutoReloadsClip()))
			return TRUE;
	}
	return FALSE;
}

// from: the unit itself, or the one it shoots from. The angle to the target does not count for a weapon that turns.
static HitState slotHits( const Object *shooter, const Object *from, Int i, const Object *target, Bool freely, Real &damage )
{
	Weapon *weapon = shooter->getWeaponInWeaponSlot( (WeaponSlotType)i );
	if (!weapon || !(weapon->getAntiMask() & antiMaskOf( target )))
		return HIT_NEVER;
	if (shooter->isCurWeaponLocked())
	{
		if (weapon != shooter->getCurrentWeapon())
			return HIT_NEVER;
	}
	else
	{
		if (!mayUse( shooter, i, target ) || (freely && isWasted( shooter, i, target )))
			return HIT_NEVER;
	}
	damage = weapon->estimateWeaponDamage( shooter, target );
	if (damage <= 0.0f && weapon->getDamageType() != DAMAGE_UNRESISTABLE)
		return HIT_NEVER;
	if (weapon->getStatus() == OUT_OF_AMMO && !weapon->getAutoReloadsClip())
		return HIT_EMPTY;
	const Real range = freely ? Patrol::freeRange( shooter, weapon ) : weapon->getAttackRange( shooter );
	const Real away = ThePartitionManager->getDistanceSquared( from, target, FROM_BOUNDINGSPHERE_2D );
	if (away > sqr( range * 0.995f ))
		return HIT_TOO_FAR;
	const Bool flying = Patrol::flies( from );
	if (!(freely && flying) && away < sqr( weapon->getMinimumAttackRange() * 1.005f ))
		return HIT_TOO_NEAR;
	if (freely && shooter == from)
	{
		Real turned;
		const Real most = !flying || asPlane( from ) ? PI / 3.0f : PI * 0.6f;
		// almost below, the side does not count
		if ((!flying || away > sqr( 60.0f )) && shooter->getAI()->getWhichTurretForWeaponSlot( (WeaponSlotType)i, &turned ) == TURRET_INVALID && fabs( ThePartitionManager->getRelativeAngle2D( from, target ) ) > most)
			return HIT_BEHIND;
	}
	return HIT_NOW;
}

static HitState bestHit( const Object *shooter, const Object *from, const Object *target, Bool freely, Int *slot )
{
	HitState best = HIT_NEVER;
	Real most = 0.0f;
	Bool ready = FALSE;
	for (Int i = 0; i < WEAPONSLOT_COUNT; ++i)
	{
		Real damage = 0.0f;
		const HitState state = slotHits( shooter, from, i, target, freely, damage );
		if (state == HIT_NEVER)
			continue;
		const Bool loaded = shooter->getWeaponInWeaponSlot( (WeaponSlotType)i )->getStatus() == READY_TO_FIRE;
		if (best != HIT_NEVER && (state > best || (state == best && (loaded < ready || (loaded == ready && damage <= most)))))
			continue;
		best = state;
		most = damage;
		ready = loaded;
		if (slot)
			*slot = i;
	}
	return best;
}

// Those who shoot from inside, or from the top.
static void gunnersAboard( const Object *obj, std::vector<Object *> &aboard )
{
	const ContainModuleInterface *contain = obj->getContain();
	if (!contain)
		return;
	if (const ContainedItemsList *items = contain->getContainedItemsList())
		for (ContainedItemsList::const_iterator it = items->begin(); it != items->end(); ++it)
			if (*it && (*it)->getAI() && (*it)->hasAnyWeapon() && !(*it)->isEffectivelyDead() && contain->isPassengerAllowedToFire( (*it)->getID() ))
				aboard.push_back( *it );
	Object *rider = const_cast<Object *>( contain->friend_getRider() );
	if (rider && rider->getAI() && rider->hasAnyWeapon() && rider->isKindOf( KINDOF_PORTABLE_STRUCTURE ) && std::find( aboard.begin(), aboard.end(), rider ) == aboard.end())
		aboard.push_back( rider );
}

HitState Patrol::canHit( const Object *obj, const Object *target, Bool freely, Int *slot )
{
	HitState best = bestHit( obj, obj, target, freely, slot );
	if (best == HIT_NOW)
		return best;
	std::vector<Object *> aboard;
	gunnersAboard( obj, aboard );
	for (size_t i = 0; i < aboard.size(); ++i)
	{
		const HitState state = bestHit( aboard[i], obj, target, freely, nullptr );
		if (state != HIT_NEVER && (best == HIT_NEVER || state < best))
			best = state;
	}
	return best;
}

Bool Patrol::mayAim( const Object *obj, const Object *target, Bool freely )
{
	const CanAttackResult can = obj->getAbleToAttackSpecificObject( ATTACK_NEW_TARGET, target, CMD_FROM_PLAYER );
	if (can == ATTACKRESULT_POSSIBLE || can == ATTACKRESULT_POSSIBLE_AFTER_MOVING)
		return TRUE;
	// the ordinary rule also refuses what is too steep below a helicopter: its pilot may shoot there
	return freely && !target->isKindOf( KINDOF_UNATTACKABLE ) && !target->testStatus( OBJECT_STATUS_MASKED ) && canHit( obj, target, freely ) == HIT_NOW;
}

Bool Patrol::isPiloted( const Object *obj ) const
{
	for (Int deep = 0; obj && deep < 4 && !m_pilots.empty(); ++deep, obj = obj->getContainedBy())
		for (size_t i = 0; i < m_pilots.size(); ++i)
			if (m_pilots[i].id == obj->getID())
				return TRUE;
	return FALSE;
}

// What a unit does by itself. Not a plane: told to stop, it goes back to land.
static void stopShooting( Object *obj )
{
	AIUpdateInterface *ai = obj->getAI();
	if (!ai || asPlane( obj ) || ai->getLastCommandSource() == CMD_FROM_PLAYER)
		return;
	if (ai->isAttacking() || ai->getCurrentStateID() == AI_GUARD_RETALIATE)
		ai->aiIdle( CMD_FROM_PLAYER );
	for (Int t = 0; t < MAX_TURRETS; ++t)
		ai->setTurretTargetObject( (WhichTurretType)t, nullptr );
}

void Patrol::leave( size_t index )
{
	const Pilot pilot = m_pilots[index];
	m_pilots.erase( m_pilots.begin() + index );
	Object *obj = TheGameLogic->findObjectByID( pilot.id );
	if (obj && pilot.chose)
		obj->releaseWeaponLock( LOCKED_PERMANENTLY );
}

void Patrol::pickWeapon( Object *obj, Int slot )
{
	for (size_t i = 0; i < m_pilots.size(); ++i)
	{
		if (m_pilots[i].id != obj->getID())
			continue;
		if (slot >= 0 && slot < WEAPONSLOT_COUNT && obj->getWeaponInWeaponSlot( (WeaponSlotType)slot ))
		{
			obj->releaseWeaponLock( LOCKED_PERMANENTLY );
			obj->setWeaponLock( (WeaponSlotType)slot, LOCKED_PERMANENTLY );
			m_pilots[i].chose = TRUE;
		}
		else if (slot == -1)
		{
			obj->releaseWeaponLock( LOCKED_PERMANENTLY );
			m_pilots[i].chose = FALSE;
		}
		// aim again: the turret may not be the same
		if (!obj->getAI()->isAttacking())
			for (Int t = 0; t < MAX_TURRETS; ++t)
				obj->getAI()->setTurretTargetObject( (WhichTurretType)t, nullptr );
		return;
	}
}

void Patrol::pilot( Object *obj, Bool holds )
{
	const UnsignedInt until = TheGameLogic->getFrame() + 90;
	for (size_t i = 0; i < m_pilots.size(); ++i)
		if (m_pilots[i].id == obj->getID())
		{
			if (holds)
				m_pilots[i].until = until;
			else
				leave( i );
			return;
		}
	if (!holds)
		return;
	Pilot pilot;
	pilot.id = obj->getID();
	pilot.until = until;
	pilot.chose = FALSE;
	m_pilots.push_back( pilot );
	stopShooting( obj );
	std::vector<Object *> aboard;
	gunnersAboard( obj, aboard );
	for (size_t i = 0; i < aboard.size(); ++i)
		stopShooting( aboard[i] );
}

Bool Patrol::flies( const Object *obj )
{
	for (Int deep = 0; obj && deep < 4; ++deep, obj = obj->getContainedBy())
		if (obj->isKindOf( KINDOF_AIRCRAFT ))
			return TRUE;
	return FALSE;
}

Bool Patrol::isGunner( const Object *obj ) const
{
	if (m_gunners.empty() || !flies( obj ))
		return FALSE;
	for (Int deep = 0; obj && deep < 4 && !m_gunners.empty(); ++deep, obj = obj->getContainedBy())
		for (size_t i = 0; i < m_gunners.size(); ++i)
			if (m_gunners[i].id == obj->getID())
				return TRUE;
	return FALSE;
}

Real Patrol::freeRange( const Object *obj, const Weapon *weapon )
{
	if (!flies( obj ))
		return weapon->getAttackRange( obj );
	const Real range = weapon->getUnmodifiedAttackRange();
	return weapon->getAttackRange( obj ) * mostReach( range ) / ThePatrol.getReach( obj, range );
}

void Patrol::release( ObjectID id )
{
	for (size_t i = 0; i < m_gunners.size(); )
	{
		if (m_gunners[i].id != id)
		{
			++i;
			continue;
		}
		m_gunners.erase( m_gunners.begin() + i );
		Object *obj = TheGameLogic->findObjectByID( id );
		if (obj && obj->getAI())
		{
			std::vector<Object *> aboard;
			gunnersAboard( obj, aboard );
			for (size_t a = 0; a < aboard.size(); ++a)
				if (aboard[a]->getAI()->isAttacking())
					aboard[a]->getAI()->aiIdle( CMD_FROM_PLAYER );
		}
		if (obj && obj->getAI() && !obj->getAI()->isAttacking())
		{
			obj->clearStatus( MAKE_OBJECT_STATUS_MASK( OBJECT_STATUS_IS_FIRING_WEAPON ) );
			for (Int t = 0; t < MAX_TURRETS; ++t)
				obj->getAI()->setTurretTargetObject( (WhichTurretType)t, nullptr );
			obj->getAI()->setCurrentVictim( nullptr );
		}
	}
}

// One frame of a held trigger, without stopping nor turning. False: it cannot reach from where it is.
Bool Patrol::shoot( Object *obj, const Gunner &gunner )
{
	AIUpdateInterface *ai = obj->getAI();
	Object *target = gunner.target != INVALID_ID ? TheGameLogic->findObjectByID( gunner.target ) : nullptr;
	if (gunner.target != INVALID_ID && (!target || target->isEffectivelyDead()))
		return TRUE;
	Bool helped = FALSE;
	if (target)
	{
		std::vector<Object *> aboard;
		gunnersAboard( obj, aboard );
		for (size_t i = 0; i < aboard.size(); ++i)
		{
			if (bestHit( aboard[i], obj, target, TRUE, nullptr ) != HIT_NOW)
				continue;
			helped = TRUE;
			AIUpdateInterface *mate = aboard[i]->getAI();
			if ((TheGameLogic->getFrame() + aboard[i]->getID()) % 10 == 0 && !(mate->isAttacking() && mate->getGoalObject() == target))
				mate->aiAttackObject( target, NO_MAX_SHOTS_LIMIT, CMD_FROM_PLAYER );
		}
		// the weapon the game would choose if it reaches, else any other that does
		Int slot = 0;
		if (bestHit( obj, obj, target, TRUE, &slot ) != HIT_NOW)
			return helped;
		WeaponSlotType chosen = PRIMARY_WEAPON;
		Real damage = 0.0f;
		if (!obj->chooseBestWeaponForTarget( target, PREFER_MOST_DAMAGE, CMD_FROM_PLAYER ) || !obj->getCurrentWeapon( &chosen ) ||
			slotHits( obj, obj, chosen, target, TRUE, damage ) != HIT_NOW)
		{
			if (obj->isCurWeaponLocked())
				return helped;
			obj->setWeaponLock( (WeaponSlotType)slot, LOCKED_TEMPORARILY );
			obj->releaseWeaponLock( LOCKED_TEMPORARILY );
		}
	}
	else if (!obj->chooseBestWeaponForTarget( nullptr, PREFER_MOST_DAMAGE, CMD_FROM_PLAYER ))
		return FALSE;
	Weapon *weapon = obj->getCurrentWeapon();
	if (!weapon || (!target && !(weapon->getAntiMask() & WEAPON_ANTI_GROUND)))
		return helped;
	if (!target && !weapon->isWithinAttackRange( obj, &gunner.place ))
		return FALSE;
	const WhichTurretType turret = ai->getWhichTurretForCurWeapon();
	if (turret != TURRET_INVALID)
	{
		// The turret aims by itself. At a target it does not wait for it: it lost it again and again in flight.
		weapon->setMaxShotCount( NO_MAX_SHOTS_LIMIT );
		ai->setCurrentVictim( target );	// else the turret forgets it after each shot
		if (target)
			ai->setTurretTargetObject( turret, target );
		else
			ai->setTurretTargetPosition( turret, &gunner.place );
		if (!target || !flies( obj ))
			return TRUE;
	}
	else if (!target && fabs( ThePartitionManager->getRelativeAngle2D( obj, &gunner.place ) ) > PI / 3.0f)
		return FALSE;
	if (weapon->getStatus() != READY_TO_FIRE)
		return TRUE;
	weapon->setMaxShotCount( NO_MAX_SHOTS_LIMIT );
	obj->setStatus( MAKE_OBJECT_STATUS_MASK( OBJECT_STATUS_IS_FIRING_WEAPON ) );	// a hidden one shows itself
	obj->setFiringConditionForCurrentWeapon();
	if (target)
		obj->fireCurrentWeapon( target );
	else
		obj->fireCurrentWeapon( &gunner.place );
	weapon->setLeechRangeActive( FALSE );
	return TRUE;
}

void Patrol::updateGunners()
{
	const UnsignedInt now = TheGameLogic->getFrame();
	for (size_t i = 0; i < m_gunners.size(); )
	{
		const Gunner gunner = m_gunners[i];
		Object *obj = TheGameLogic->findObjectByID( gunner.id );
		if (now >= gunner.until || !obj || !canBeSent( obj, obj->getControllingPlayer() ) || !obj->isAbleToAttack() || !firesFreely( obj ))
		{
			release( gunner.id );
			continue;
		}
		if (!obj->getAI()->isAttacking() || gunner.target != INVALID_ID)
			shoot( obj, gunner );
		++i;
	}
}

void Patrol::update()
{
	if (!m_gunners.empty())
		updateGunners();
	for (size_t i = 0; i < m_pilots.size(); )
		if (TheGameLogic->getFrame() >= m_pilots[i].until || !TheGameLogic->findObjectByID( m_pilots[i].id ))
			leave( i );
		else
			++i;
	if (m_walkers.empty() || TheGameLogic->getFrame() % LOOK_EVERY != 0)
		return;
	for (size_t i = 0; i < m_walkers.size(); )
	{
		Walker &walker = m_walkers[i];
		const Object *obj = TheGameLogic->findObjectByID( walker.id );
		if (!obj || !canBeSent( obj, obj->getControllingPlayer() ) || obj->getAI()->getLastCommandSource() == CMD_FROM_PLAYER)
		{
			m_walkers.erase( m_walkers.begin() + i );
			continue;
		}
		Bool next = obj->getAI()->isIdle();
		if (JetAIUpdate *plane = asPlane( obj ))
		{
			if (plane->isOutOfSpecialReloadAmmo())
				next = false;		// it goes to load them by itself
			else if (plane->getCurrentStateID() == AI_MOVE_TO && obj->isSignificantlyAboveTerrain())
			{
				Object *enemy = obj->isAbleToAttack() ? enemyNear( obj ) : nullptr;
				if (enemy)
				{
					plane->aiAttackObject( enemy, NO_MAX_SHOTS_LIMIT, CMD_FROM_SCRIPT );
					++i;
					continue;
				}
				// go on before the end, else it circles there
				const Coord3D *goal = plane->getGoalPosition();
				next = sqr( goal->x - obj->getPosition()->x ) + sqr( goal->y - obj->getPosition()->y ) < sqr( 120.0f );
			}
		}
		if (next)
		{
			if (walker.next + walker.step < 0 || walker.next + walker.step >= (Int)walker.route.size())
				walker.step = -walker.step;
			walker.next += walker.step;
			go( walker );
		}
		++i;
	}
}

// Height of a driven helicopter: part, from 0 to 1, of the way from the lowest flight to its ordinary height, never above.
// It stays a target in the air for the enemies, and passes over the buildings ahead.
static void setHeight( Object *obj, Real part, const Coord3D *ahead )
{
	Locomotor *loco = obj->getAI()->getCurLocomotor();
	if (!loco || !obj->isKindOf( KINDOF_AIRCRAFT ))
		return;
	const Real now = loco->getPreferredHeight();
	loco->restorePreferredHeightFromTemplate();
	const Real most = loco->getPreferredHeight();
	if (most <= 0.0f)
	{
		loco->setPreferredHeight( now );
		return;
	}
	Real least = most * 0.35f;
	const Real target = (Real)loco->getAirborneTargetingHeight();
	if (target < most)
		least = max( least, min( most, target + 8.0f ) );
	Real height = least + (most - least) * max( 0.0f, min( 1.0f, part ) );
	const Coord3D from = *obj->getPosition();
	const Real dx = ahead ? ahead->x - from.x : 0.0f, dy = ahead ? ahead->y - from.y : 0.0f;
	const Real length = max( 1.0f, sqrtf( dx * dx + dy * dy ) );
	for (Real far = 0.0f; height < most && far <= (ahead ? 200.0f : 0.0f); far += 20.0f)
	{
		const Real x = from.x + dx / length * far, y = from.y + dy / length * far;
		const Real building = ThePartitionManager->getGroundOrStructureHeight( x, y ) - TheTerrainLogic->getGroundHeight( x, y );
		if (building > 1.0f)
			height = max( height, min( most, building + 15.0f ) );
	}
	loco->setPreferredHeight( height );
}

// The unit seen from is sent to do something: the same orders as those of a click, for it alone.
static void act( Object *obj, Object *target, Int action )
{
	AIUpdateInterface *ai = obj->getAI();
	switch (action)
	{
		case DRIVE_ACT_LOAD:
		case DRIVE_ACT_UNLOAD:
			if (TheActionManager->canDockAt( obj, target, CMD_FROM_PLAYER ))
				ai->aiDock( target, CMD_FROM_PLAYER );
			break;
		case DRIVE_ACT_REPAIRED:
			if (TheActionManager->canGetRepairedAt( obj, target, CMD_FROM_PLAYER ))
				ai->aiGetRepaired( target, CMD_FROM_PLAYER );
			break;
		case DRIVE_ACT_HEALED:
			if (TheActionManager->canGetHealedAt( obj, target, CMD_FROM_PLAYER ))
				ai->aiGetHealed( target, CMD_FROM_PLAYER );
			break;
		case DRIVE_ACT_ENTER:
			if (TheActionManager->canEnterObject( obj, target, CMD_FROM_PLAYER, CHECK_CAPACITY ))
				ai->aiEnter( target, CMD_FROM_PLAYER );
			break;
		case DRIVE_ACT_REPAIR:
			if (TheActionManager->canRepairObject( obj, target, CMD_FROM_PLAYER ))
				ai->aiRepair( target, CMD_FROM_PLAYER );
			break;
		case DRIVE_ACT_BUILD:
			if (TheActionManager->canResumeConstructionOf( obj, target, CMD_FROM_PLAYER ))
				ai->aiResumeConstruction( target, CMD_FROM_PLAYER );
			break;
		case DRIVE_ACT_EVACUATE:
			if (!obj->getContain() || obj->getContain()->getContainCount() == 0)
				break;
			if (obj->isKindOf( KINDOF_AIRCRAFT ) && obj->isAirborneTarget())
			{
				Coord3D pos = *obj->getPosition();
				pos.z = TheTerrainLogic->getLayerHeight( pos.x, pos.y, TheTerrainLogic->getHighestLayerForDestination( &pos ) );
				ai->aiMoveToAndEvacuate( &pos, CMD_FROM_PLAYER );
			}
			else
				ai->aiEvacuate( FALSE, CMD_FROM_PLAYER );
			break;
	}
}

void Patrol::drive( const Player *player, const GameMessage *msg )
{
	if (msg->getArgumentCount() < 1 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_OBJECTID)
		return;
	Object *obj = TheGameLogic->findObjectByID( msg->getArgument( 0 )->objectID );
	if (msg->getArgumentCount() > 2 && msg->getArgumentDataType( 1 ) == ARGUMENTDATATYPE_OBJECTID && msg->getArgumentDataType( 2 ) == ARGUMENTDATATYPE_INTEGER)
	{
		Object *target = TheGameLogic->findObjectByID( msg->getArgument( 1 )->objectID );
		const Int action = msg->getArgument( 2 )->integer;
		if (!obj || !target)
			return;
		if (action == DRIVE_ACT_EXIT)
		{
			if (obj->getControllingPlayer() == player && !obj->isEffectivelyDead() && obj->getAI() && obj->getContainedBy() == target)
				obj->getAI()->aiExit( target, CMD_FROM_PLAYER );
		}
		else if (canBeDriven( obj, player ))
		{
			obj->releaseWeaponLock( LOCKED_TEMPORARILY );
			act( obj, target, action );
		}
		return;
	}
	// a plane too: it takes off by itself, flies ahead, and comes back to land when let go
	if (!canBeSent( obj, player ))
		return;
	if (msg->getArgumentCount() > 1 && msg->getArgumentDataType( 1 ) == ARGUMENTDATATYPE_BOOLEAN)
	{
		pilot( obj, msg->getArgument( 1 )->boolean );
		return;
	}
	const Bool plane = asPlane( obj ) != nullptr;
	if (msg->getArgumentCount() < 2)
	{
		obj->getAI()->aiIdle( CMD_FROM_PLAYER );
		return;
	}
	if (msg->getArgumentDataType( 1 ) == ARGUMENTDATATYPE_REAL)
	{
		if (plane)
			return;
		setHeight( obj, msg->getArgument( 1 )->real, nullptr );
		return;
	}
	if (msg->getArgumentDataType( 1 ) != ARGUMENTDATATYPE_LOCATION)
		return;
	Coord3D place = msg->getArgument( 1 )->location;
	if (!isPlace( place ))
		return;
	place.z = TheTerrainLogic->getGroundHeight( place.x, place.y );
	if (!plane && msg->getArgumentCount() > 2 && msg->getArgumentDataType( 2 ) == ARGUMENTDATATYPE_REAL)
		setHeight( obj, msg->getArgument( 2 )->real, &place );
	// Already on its way: turn the wheel. A new order at each turn made it brake, wait for a path, and start again.
	AIUpdateInterface *ai = obj->getAI();
	const Coord3D from = *obj->getPosition();
	for (Real part = 1.0f; part > 0.3f; part -= 0.3f)
	{
		Coord3D nearer = place;
		nearer.x = from.x + (place.x - from.x) * part;
		nearer.y = from.y + (place.y - from.y) * part;
		nearer.z = TheTerrainLogic->getGroundHeight( nearer.x, nearer.y );
		if (ai->steer( nearer ))
			return;
	}
	if (ai->isMoving() && ai->isWaitingForPath() && ai->getCurrentStateID() == AI_MOVE_TO)
		return;
	ai->aiMoveToPosition( &place, CMD_FROM_PLAYER );
}

void Patrol::holdTrigger( const Object *obj, ObjectID target, const Coord3D &place )
{
	for (size_t i = 0; i < m_gunners.size(); ++i)
		if (m_gunners[i].id == obj->getID())
		{
			m_gunners.erase( m_gunners.begin() + i );
			break;
		}
	Gunner gunner;
	gunner.id = obj->getID();
	gunner.target = target;
	gunner.place = place;
	gunner.until = TheGameLogic->getFrame() + 60;
	m_gunners.push_back( gunner );
}

void Patrol::fire( const Player *player, const GameMessage *msg )
{
	if (msg->getArgumentCount() < 1 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_OBJECTID)
		return;
	Object *obj = TheGameLogic->findObjectByID( msg->getArgument( 0 )->objectID );
	if (!canBeSent( obj, player ) || !obj->isAbleToAttack())
		return;
	if (msg->getArgumentCount() > 1 && msg->getArgumentDataType( 1 ) == ARGUMENTDATATYPE_INTEGER)
	{
		pickWeapon( obj, msg->getArgument( 1 )->integer );
		return;
	}
	AIUpdateInterface *ai = obj->getAI();
	const Bool freely = firesFreely( obj );
	if (msg->getArgumentCount() < 2 || !freely)
		release( obj->getID() );
	// a plane makes its attack run to the end, on a target only
	if (asPlane( obj ) && (msg->getArgumentCount() < 2 || msg->getArgumentDataType( 1 ) != ARGUMENTDATATYPE_OBJECTID))
		return;
	if (msg->getArgumentCount() < 2)
	{
		// trigger let go
		if (ai->isAttacking())
			ai->aiIdle( CMD_FROM_PLAYER );
		for (Int i = 0; i < MAX_TURRETS; ++i)
			ai->setTurretTargetObject( (WhichTurretType)i, nullptr );
		ai->setCurrentVictim( nullptr );
		return;
	}
	// The same order comes again and again while the trigger is held: go on, do not begin anew.
	Weapon *weapon = obj->getCurrentWeapon();
	if (msg->getArgumentDataType( 1 ) == ARGUMENTDATATYPE_LOCATION)
	{
		Coord3D place = msg->getArgument( 1 )->location;
		if (!isPlace( place ))
			return;
		if (freely && !ai->isAttacking())
		{
			holdTrigger( obj, INVALID_ID, place );
			if (ai->isMoving() || shoot( obj, m_gunners.back() ))
				return;
		}
		if (ai->isMoving() && !ai->isAttacking())
		{
			const WhichTurretType turret = ai->getWhichTurretForCurWeapon();
			if (turret == TURRET_INVALID || !weapon)
				return;
			weapon->setMaxShotCount( NO_MAX_SHOTS_LIMIT );
			ai->setCurrentVictim( nullptr );
			ai->setTurretTargetPosition( turret, &place );
			return;
		}
		const Coord3D *old = ai->getCurrentStateID() == AI_ATTACK_POSITION ? ai->getGoalPosition() : nullptr;
		if (!old || sqr( old->x - place.x ) + sqr( old->y - place.y ) > sqr( 20.0f ))
			ai->aiAttackPosition( &place, NO_MAX_SHOTS_LIMIT, CMD_FROM_PLAYER );
		return;
	}
	if (msg->getArgumentDataType( 1 ) != ARGUMENTDATATYPE_OBJECTID)
		return;
	Object *target = TheGameLogic->findObjectByID( msg->getArgument( 1 )->objectID );
	if (!target || target->isEffectivelyDead() || player->getRelationship( target->getTeam() ) != ENEMIES)
		return;
	if (!mayAim( obj, target, freely ))
		return;
	if (freely)
		holdTrigger( obj, target->getID(), *target->getPosition() );
	if (ai->isAttacking() && ai->getCurrentStateID() == AI_ATTACK_OBJECT && ai->getGoalObject() == target)
		return;
	if (freely)
	{
		if (ai->isAttacking() && !asPlane( obj ))
			ai->aiIdle( CMD_FROM_PLAYER );	// another target than the one it was going to
		// Too far or on the side: the player goes there himself. One that waits in the air goes by itself, as usual.
		if (asPlane( obj ) || shoot( obj, m_gunners.back() ) || (ai->isMoving() && !ai->isAttacking()))
			return;
	}
	// A turret shoots while its vehicle goes on; the others stop to shoot.
	obj->chooseBestWeaponForTarget( target, PREFER_MOST_DAMAGE, CMD_FROM_PLAYER );
	const WhichTurretType turret = ai->getWhichTurretForCurWeapon();
	if (ai->isMoving() && !ai->isAttacking() && turret != TURRET_INVALID)
	{
		weapon = obj->getCurrentWeapon();
		if (weapon)
			weapon->setMaxShotCount( NO_MAX_SHOTS_LIMIT );
		ai->setCurrentVictim( target );	// else the turret forgets it after each shot
		ai->setTurretTargetObject( turret, target );
	}
	else
		ai->aiAttackObject( target, NO_MAX_SHOTS_LIMIT, CMD_FROM_PLAYER );
}

const std::vector<Coord3D> *Patrol::getRoute( ObjectID id ) const
{
	for (size_t i = 0; i < m_walkers.size(); ++i)
		if (m_walkers[i].id == id)
			return &m_walkers[i].route;
	return nullptr;
}

void Patrol::xfer( Xfer *xfer )
{
	UnsignedShort count = (UnsignedShort)m_walkers.size();
	xfer->xferUnsignedShort( &count );
	m_walkers.resize( count );
	for (UnsignedShort i = 0; i < count; ++i)
	{
		Walker &walker = m_walkers[i];
		xfer->xferObjectID( &walker.id );
		UnsignedShort points = (UnsignedShort)walker.route.size();
		xfer->xferUnsignedShort( &points );
		walker.route.resize( points );
		for (UnsignedShort p = 0; p < points; ++p)
			xfer->xferCoord3D( &walker.route[p] );
		xfer->xferCoord2D( &walker.offset );
		xfer->xferInt( &walker.next );
		xfer->xferInt( &walker.step );
	}
}
