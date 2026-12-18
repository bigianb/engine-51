
#include "NetProjectile.h"
#include "Actor.h"
#include "Corpse.h"
#include "../characters/Character.h"

#define MAX_BOUNCES_PER_LOGIC 2

static float NET_PROJECTILE_CLOTH_IMPACT_FORCE = 1000.0f;

Vector3 net_proj::m_OldPos;
Vector3 net_proj::m_NewPos;
Vector3 net_proj::m_Velocity;
float   net_proj::m_DeltaTime;

net_proj::net_proj(ObjectManager* om)
    : Object(om)
    , m_ImpactNormal(0.0f, 1.0f, 0.0f)
    , m_BlendVector(0.0f, 0.0f, 0.0f)
    , m_BlendTimer(0.0f)
    , m_BlendTotalTime(8.0f / 30.0f)
{
    m_OriginGuid = 0;
    m_OriginNetSlot = -1;
    m_Finished = false;

    m_Orientation.Zero();

    m_Age = 0.0f;
    m_Gravity = 980.0f;

    m_AtRest = true;
    m_Exploded = false;
    m_ExplodedTimer = 3.0f;

    m_bIsSticky = false;
    m_bIsAttached = false;
    m_AttachedBoneIndex = -1;
    m_AttachedLocalPos.Zero();
    m_AttachedObjectGuid = 0;

    m_ImpactCount = 0;
    m_bIsLargeProjectile = false;
    m_BounceFactorRun = 0.75f;
    m_BounceFactorRise = -0.50f;

    m_bThroughGlass = true;
}

net_proj::~net_proj()
{
    // If there is an effect, get rid of it.
}

void net_proj::SetOrigin(guid OriginGuid, int OriginNetSlot)
{
    m_OriginGuid = OriginGuid;
    m_OriginNetSlot = OriginNetSlot;
}

void net_proj::SetStart(const Vector3& Position,
                        const Radian3& Orientation,
                        const Vector3& Velocity,
                        int            Zone1,
                        int            Zone2,
                        float          Gravity)
{
    m_StartPos = Position;
    m_StartVel = Velocity;
    m_Gravity = Gravity;

    m_TimeT = 0.0f;
    m_AtRest = false;

    SetOrientation(Orientation);
    SetPosition(Position, Zone1, Zone2);
}

void net_proj::SetOrientation(const Radian3& Orientation)
{
    m_Orientation = Orientation;
}

void net_proj::SetPosition(const Vector3& Position,
                           int            Zone1,
                           int            Zone2)
{
    Matrix4 L2W;

    L2W.Identity();
    L2W.Rotate(m_Orientation);
    L2W.Translate(Position);

    OnTransform(L2W);

    SetZone1(Zone1);
    SetZone2(Zone2);
    g_ZoneMgr.InitZoneTracking(*this, m_ZoneTracker);
}

void net_proj::Setup(guid           OriginGuid,
                     int            OriginNetSlot,
                     const Vector3& Position,
                     const Radian3& Orientation,
                     const Vector3& Velocity,
                     int            Zone1,
                     int            Zone2,
                     pain_handle    PainHandle)
{
    SetOrigin(OriginGuid, OriginNetSlot);
    SetStart(Position, Orientation, Velocity, Zone1, Zone2, m_Gravity);
    SetPainHandle(PainHandle);

    // Set flag to say broadcast alert when ready.
}

void net_proj::SetSticky(bool IsSticky)
{
    m_bIsSticky = IsSticky;
}

const Vector3& net_proj::GetStartVelocity()
{
    return m_StartVel;
}

void net_proj::ComputePosAndVelAtTimeT(float T)
{
    m_Velocity = m_StartVel;

    if (m_Gravity == 0.0f) {
        // Linear movement.
        m_NewPos = m_StartPos + m_StartVel * T;
    } else {
        // Arcing movement.

        float Factor = T * T * 0.5f;

        m_NewPos = m_StartPos;            // Start...
        m_NewPos += m_StartVel * T;       //  + Linear
        m_NewPos.y -= m_Gravity * Factor; //  - Gravity
        m_Velocity.y -= m_Gravity * T;
    }
}

void net_proj::SetPainHandle(pain_handle PainHandle)
{
    m_PainHandle = PainHandle;
}

BBox net_proj::GetLocalBBox() const
{
    // TO DO

    // Compute bbox which includes geometry and effect.
    BBox bb(Vector3(0, 0, 0), 25.0f);
    return (bb);
}

int net_proj::GetMaterial() const
{
    return (MAT_TYPE_NULL);
}

uint32_t net_proj::GetRenderMode()
{
    uint32_t Mode = render::WIREFRAME;

    if (GetAttrBits() & ATTR_EDITOR_PLACEMENT_OBJECT) {
        Mode = render::PULSED;
    } else if (GetAttrBits() & ATTR_EDITOR_SELECTED) {
        if (GetAttrBits() & ATTR_EDITOR_BLUE_PRINT) {
            Mode |= render::WIREFRAME2;
        } else {
            Mode |= render::WIREFRAME;
        }
    }

    return (Mode);
}

void net_proj::OnColCheck()
{
    // TO DO
}

void net_proj::OnMove(const Vector3& NewPos)
{
    // Move the geometry.
    // Move the effect.
    // Move the audio.
    // Update the spatial database.  Object::OnMove()?
    // Zoning?
    // Blending?
    Object::OnMove(NewPos);
    UpdateZoneTrack();
}

void net_proj::UpdateZoneTrack()
{
    g_ZoneMgr.UpdateZoneTracking(*this, m_ZoneTracker, GetPosition());
}

void net_proj::OnRender()
{
}

void net_proj::OnRenderTransparent()
{
}

void net_proj::OnAdvanceLogic(float DeltaTime)
{
    // Projectile has exploded and now just needs to time out and destroy itself
    if (m_Exploded) {
        {
            m_ExplodedTimer -= DeltaTime;
            if (m_ExplodedTimer <= 0.0f) {
                // LOG_MESSAGE( "net_proj::OnAdvanceLogic", "Destroyed after Exploded" );
                objectManager->DestroyObject(GetGuid());
            }
        }

        return;
    }

    // Age gracefully.
    m_Age += DeltaTime;
    m_TimeT += DeltaTime;

    // Age the blend
    m_BlendTimer -= DeltaTime;
    if (m_BlendTimer < 0.0f) {
        m_BlendTimer = 0.0f;
    }

    // Is the projectile attached to something
    if (m_bIsAttached) {
        // New Position
        Vector3 Position;

        Object* pTarget = objectManager->GetObjectByGuid(m_AttachedObjectGuid);
        if (pTarget) {
            if (pTarget->IsKindOf(actor::GetRTTI()) && (m_AttachedBoneIndex != -1)) {
                // m_CurrentPosition is now the hit location + offset from bone
                // follow the stuck object around
                // Update position
                actor*         pActor = (actor*)pTarget;
                const Matrix4& L2W = pActor->GetLocoPointer()->m_Player.GetBoneL2W(m_AttachedBoneIndex);
                Position = L2W * m_AttachedLocalPos;
            } else {
                // Just use the root of the object
                const Matrix4& L2W = pTarget->GetL2W();
                Position = L2W * m_AttachedLocalPos;
            }

            OnMove(Position);
        }

        return;
    }

    // Save off deltatime so we can consume it piece by piece
    m_DeltaTime = DeltaTime;

    // Is this... the end?  Maybe this should be in the descendant.
    //if( m_Finished && "effect is done" )
    //{
    //
    //}

    // Are we moving?  If not, bail.
    if (m_AtRest) {
        return;
    }

    int Iterations = 0;

    // Although we haven't impacted yet, setting this to true will simplify
    // the code needed to get us into the next loop.  m_Impact is set to false
    // early within the loop.
    m_Impact = true;

    m_OldPos = GetPosition();

    while ((!m_Finished) && (!m_AtRest) && (!m_bIsAttached) && (m_Impact) && (m_DeltaTime >= 0.0f) &&
           (Iterations < MAX_BOUNCES_PER_LOGIC) &&
           !(GetAttrBits() & ATTR_DESTROY)) {
        Iterations += 1;
        m_Impact = false;

        // Let's move!
        // Determine where we WANT to go.

        float NewT = m_TimeT + m_DeltaTime;

        // Now that we know where we want to go, attempt to move there.  If we
        // do hit something, we will rebound and attempt to consume any
        // remaining delta time.  If we hit too many times, we will just bail
        // out.

        ComputePosAndVelAtTimeT(NewT);
        /*
                CLOG_MESSAGE( ENABLE_LOGGING, "net_proj::OnAdvanceLogic",
                                              "Collide from (%4.2f,%4.2f,%4.2f) to (%4.2f,%4.2f,%4.2f).",
                                              m_OldPos.GetX(), m_OldPos.y, m_OldPos.GetZ(),
                                              m_NewPos.GetX(), m_NewPos.y, m_NewPos.GetZ() );
        */
        /* TODO: CJ: Projectiles should be spheres but the high poly sphere collision is too slow right now.
                g_CollisionMgr.SphereSetup( GetGuid(), m_OldPos, m_NewPos, 20.0f ); // TO DO - Get diameter from object.
                g_CollisionMgr.UseLowPoly();
        */
        if (GetDoCollisions()) {
            g_CollisionMgr.RaySetup(GetGuid(), m_OldPos, m_NewPos);

            g_CollisionMgr.SetMaxCollisions(10);
            g_CollisionMgr.AddToIgnoreList(m_OriginGuid);
            if (m_bIsLargeProjectile) {
                g_CollisionMgr.CheckCollisions(
                    Object::TYPE_ALL_TYPES,
                    Object::ATTR_BLOCKS_LARGE_PROJECTILES);
            } else {
                g_CollisionMgr.CheckCollisions(
                    Object::TYPE_ALL_TYPES,
                    Object::ATTR_BLOCKS_SMALL_PROJECTILES);
            }

            // No collision?  Then bail out of this loop.
            if (g_CollisionMgr.m_nCollisions == 0) {
                /*
                CLOG_MESSAGE( ENABLE_LOGGING, "net_proj::OnAdvanceLogic",
                                            "Clean move from (%4.2f,%4.2f,%4.2f) to (%4.2f,%4.2f,%4.2f).",
                                            m_OldPos.GetX(), m_OldPos.y, m_OldPos.GetZ(),
                                            m_NewPos.GetX(), m_NewPos.y, m_NewPos.GetZ() );
*/
                // Since m_Impact is false, the surrounding do/while loop will
                // terminate.
                break;
            }

            //
            // Backup collisions
            //
            int nCollisions = g_CollisionMgr.m_nCollisions;
            assert(nCollisions <= MAX_COLLISION_MGR_COLLISIONS);
            if (nCollisions > MAX_COLLISION_MGR_COLLISIONS) {
                nCollisions = MAX_COLLISION_MGR_COLLISIONS;
            }

            collision_mgr::collision CollBackup[MAX_COLLISION_MGR_COLLISIONS];
            memcpy(CollBackup, g_CollisionMgr.m_Collisions, sizeof(collision_mgr::collision) * nCollisions);

            // Process the collisions in order.
            for (int i = 0; i < nCollisions; i++) {
                collision_mgr::collision& Coll = CollBackup[i];

                // Skip over collisions with unidentifiable objects.
                if (Coll.ObjectHitGuid == 0) {
                    //LOG_WARNING( "net_proj::OnAdvanceLogic", "Collision with 'unidentifiable' object." );
                    continue;
                }

                // Let's start interacting with the object we have hit.
                Object* pObject = objectManager->GetObjectByGuid(Coll.ObjectHitGuid);
                if (!pObject) {
                    //LOG_WARNING( "net_proj::OnAdvanceLogic", "Collision with 'unretrievable' object." );
                    continue;
                }
                /* IJB
                                // Just go through cloth objects.
                                if( pObject->IsKindOf( cloth_object::GetRTTI() ) )
                                {
                                    // Notify the cloth of the impact.
                                    cloth_object* pClothObject = (cloth_object*)pObject;
                                    pClothObject->OnProjectileImpact( *this,
                                                                    m_Velocity,
                                                                    Coll.PrimitiveKey,
                                                                    Coll.Point, false, NET_PROJECTILE_CLOTH_IMPACT_FORCE );

                                    // Do NOT alter the trajectory as a result of the cloth.
                                    // Doing so would screw up the networking.
                                    continue;
                                }

                                // Just go through flag objects.
                                if( pObject->IsKindOf( flag::GetRTTI() ) )
                                {
                                    // Notify the cloth of the impact.
                                    flag* pFlag = (flag*)pObject;
                                    pFlag->OnProjectileImpact( *this,
                                                                m_Velocity,
                                                                Coll.PrimitiveKey,
                                                                Coll.Point, false, NET_PROJECTILE_CLOTH_IMPACT_FORCE );

                                    // Do NOT alter the trajectory as a result of the cloth.
                                    // Doing so would screw up the networking.
                                    continue;
                                }
                */
                //
                // Is this a piece of glass
                //
                if (m_bThroughGlass && (Coll.Flags == Object::MAT_TYPE_GLASS)) {
                    //x_DebugMsg("PROJECTILE HIT GLASS!!! %d of %d\n",i,nCollisions);

                    // IJB particle_emitter::CreateProjectileCollisionEffect(Coll, m_OriginGuid);

                    pain Pain(objectManager);
                    Pain.Setup(m_PainHandle, m_OriginGuid, Coll.Point);
                    Pain.SetDirection(m_Velocity);
                    Pain.SetDirectHitGuid(pObject->GetGuid());
                    Pain.SetCollisionInfo(Coll);
                    //Pain.SetCustomScalar( CalcDamageDegradation(Coll.Point) );
                    Pain.ApplyToObject(pObject);

                    // Don't stop processing other collisions.  We're going to
                    // go right through the glass.
                    continue;
                }

                // Just go through permeable objects.
                if (pObject->GetAttrBits() & Object::ATTR_COLLISION_PERMEABLE) {
                    pObject->OnColNotify(*this);
                    continue;
                }

                // If we are here, then we have hit something worth a reaction.  The
                // object (which descends from this class and implements function
                // OnCollision) can react how it sees fit.
                OnImpact(Coll, pObject);

                // What are our options now?  And how does OnImpact signal this?
                //  + Object has come to a stop.
                //      - Set m_AtRest to true.
                //      - Set m_Impact to true to break out of this loop.
                //  + Object has blown up!
                //      - Set m_AtRest to true.
                //      - Set m_Finished to true.
                //      - Set m_RenderEffect as appropriate.
                //      - Set m_Impact to true to break out of this loop.
                //  + Object has bounced.
                //      - Determine new starting point and velocity.
                //      - Leave m_AtRest at false.
                //      - Set the DIRTY_START dirty bit.
                //      - Set m_Impact to true to break out of this loop.
                //  + Object has decided to ignore this collision.
                //      - Leave m_Impact at false to stay in this loop.

                if (m_Impact) {
                    break;
                    // This will break out of the 'for' loop and then iterate again
                    // within the surrounding 'do/while' loop as long as we haven't
                    // exceeded the iteration limit.
                }
            }
        }
    }

    //
    // For better or worse, we have a new position.  Put the object there.
    //
    /*
        CLOG_MESSAGE( ENABLE_LOGGING,
                      "net_proj::OnAdvanceLogic",
                      "TimeT:%4.2f - Position:(%4.2f,%4.2f,%4.2f) - Velocity:(%4.2f,%4.2f,%4.2f)",
                      m_TimeT,
                      m_NewPos.GetX(),   m_NewPos.y,   m_NewPos.GetZ(),
                      m_Velocity.GetX(), m_Velocity.y, m_Velocity.GetZ() );
    */
    // Don't move objects marked for destroy
    if (!(GetAttrBits() & Object::ATTR_DESTROY)) {
        OnMove(m_NewPos);
    }
}

bool net_proj::CheckHitValidObject(Object* pObject)
{
    if ((pObject->IsKindOf(actor::GetRTTI()) ||
//         pObject->IsKindOf(destructible_obj::GetRTTI()) ||
//         pObject->IsKindOf(super_destructible_obj::GetRTTI()) ||
//         pObject->IsKindOf(turret::GetRTTI()) ||
//         pObject->IsKindOf(alien_glob::GetRTTI()) ||
//         pObject->IsKindOf(alien_shield::GetRTTI()) ||
         pObject->IsKindOf(corpse::GetRTTI()))) {
        return true;
    }

    return false;
}

bool net_proj::CheckHitThreatObject(Object* pObject)
{
    if (pObject->IsKindOf(actor::GetRTTI()) // ||
//        pObject->IsKindOf(turret::GetRTTI()) ||
//        pObject->IsKindOf(alien_glob::GetRTTI()) ||
//        pObject->IsKindOf(alien_shield::GetRTTI()))
    )
    {
        return true;
    }

    return false;
}

void net_proj::OnImpact(collision_mgr::collision& Coll, Object* pTarget)
{
    // Are we sticky and did we hit a sticky type target
    if (m_bIsSticky && CheckHitValidObject(pTarget)) {
        // Attach to target
        OnAttachToObject(Coll, pTarget);
        m_Impact = true;
        return;
    }

    // Save impact information for decal generation, etc.
    m_ImpactPoint = Coll.Point;
    m_ImpactNormal = Coll.Plane.Normal;
    m_ImpactCount++;

    // We want to back off by 1cm, but we can't back up beyond T=0.
    assert((Coll.T >= 0.0f) && (Coll.T <= 1.0f));

    // Consume some of the delta time
    m_DeltaTime -= m_DeltaTime * Coll.T;

    Vector3 ToImpact = (m_NewPos - m_OldPos) * Coll.T;
    Vector3 Movement = m_NewPos - m_OldPos;
    float   Travel = ToImpact.Length();
    /*
        CLOG_MESSAGE( ENABLE_LOGGING, "net_proj::OnImpact",
                                      "TimeT:%4.2f - CollT:%4.2f - Pos:(%4.2f,%4.2f,%4.2f) - SurfaceNormal:(%4.2f,%4.2f,%4.2f)",
                                      m_TimeT, Coll.T,
                                      Coll.Point.GetX(),
                                      Coll.Point.y,
                                      Coll.Point.GetZ(),
                                      Coll.Plane.Normal.GetX(),
                                      Coll.Plane.Normal.y,
                                      Coll.Plane.Normal.GetZ() );
    */
    // TODO: CJ: Adjust backoff of ray if we can't move to sphere

    if (Travel < 1.0f) {
        // Travel distance was too short to be able to back off a full 1cm.
        m_NewPos = m_OldPos;
    } else {
        Vector3 AdjustedMovement = Movement;
        AdjustedMovement.NormalizeAndScale(Travel - 1.0f);
        m_NewPos = m_OldPos + AdjustedMovement;
    }

    // Should we come to rest?  Only if:
    //  - Velocity is less than 100cm/sec, and
    //  - Surface isn't too steep.

    if ((m_Velocity.LengthSquared() < 100.0 * 100.0) &&
        (Coll.Plane.Normal.y > 0.5f)) {
        // Come to a stop.
        m_AtRest = true;
        m_Impact = true;

        //CLOG_MESSAGE( ENABLE_LOGGING, "net_proj::OnImpact", "At Rest" );
    } else {
        // Rebound!

        Vector3 Rise;
        Vector3 Run;

        Coll.Plane.GetComponents(m_Velocity, Run, Rise);

        m_Impact = true;
        m_TimeT = 0.0f;
        m_StartPos = m_NewPos;
        m_OldPos = m_NewPos;
        m_StartVel = (Run * m_BounceFactorRun) + (Rise * m_BounceFactorRise);
        /*
                CLOG_MESSAGE( ENABLE_LOGGING, "net_proj::OnImpact",
                                              "Rebound - OldVel (%4.2f,%4.2f,%4.2f) - NewVel(%4.2f,%4.2f,%4.2f)",
                                              m_Velocity.GetX(), m_Velocity.y, m_Velocity.GetZ(),
                                              m_StartVel.GetX(), m_StartVel.y, m_StartVel.GetZ() );
        */
    }
}

void net_proj::OnAttachToObject(collision_mgr::collision& Coll, Object* pTarget)
{
    // TODO: CJ: This position may not be correct, may need to recompute position based on collT, etc.
    Vector3 Position = Coll.Point;

    // look for bone to stick to
    if (pTarget) {
        // Flag attached
        m_bIsAttached = true;
        m_AttachedObjectGuid = Coll.ObjectHitGuid;

        // Clear attach info in-case it's attached to root of object
        m_AttachedBoneIndex = -1;
        m_AttachedLocalPos.Zero();

        // KSS -- FIXME -- Hack to fixup character firing weapons because they only using BBoxes
        Object* pObj = objectManager->GetObjectByGuid(m_OriginGuid);
        if (pObj && pObj->IsKindOf(character::GetRTTI())) {
            return;
        }

        if (pTarget) {
            if (pTarget->IsKindOf(actor::GetRTTI())) //&& BoneCollisionWasUsed....)
            {
                // Get L2W matrices
                actor* pActor = (actor*)pTarget;

                // If this is a player, just stick the projectile to their position
                if (pActor->IsPlayer()) {
                    // Attach to root of object
                    const Matrix4& L2W = pTarget->GetL2W();
                    Matrix4        W2L = m4_InvertRT(L2W);
                    m_AttachedLocalPos = W2L * Position;
                    m_AttachedBoneIndex = -1;
                } else {
                    // Get W2L for bone
                    m_AttachedBoneIndex = Coll.PrimitiveKey & 0xFF; // Get bone that was hit
                    const Matrix4& L2W = pActor->GetLocoPointer()->m_Player.GetBoneL2W(m_AttachedBoneIndex);

                    Matrix4 W2L = m4_InvertRT(L2W);
                    m_AttachedLocalPos = W2L * Position;

                    if (pActor->IsCharacter()) {
                        character& attachedCharacter = character::GetSafeType(*pActor);
                        attachedCharacter.SetProjectileAttached();
                    }
                }
            } else {
                // Attach to root of object
                const Matrix4& L2W = pTarget->GetL2W();
                Matrix4        W2L = m4_InvertRT(L2W);
                m_AttachedLocalPos = W2L * Position;
            }
        }
    }
}

void net_proj::OnExplode()
{
    m_Exploded = true;
    /*
        CLOG_MESSAGE( ENABLE_LOGGING,
                      "net_proj::OnExplode",
                      "Position:(%4.2f,%4.2f,%4.2f)",
                      GetPosition().GetX(), GetPosition().y, GetPosition().GetZ() );
                    */
}
