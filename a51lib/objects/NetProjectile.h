#pragma once

#include "Object.h"
#include "../painManager/PainMgr.h"
#include "../collisionMgr/CollisionMgr.h"
#include "../zoneManager/ZoneManager.h"

class net_proj : public Object
{
public:
    CREATE_RTTI(net_proj, Object, Object)

    net_proj(ObjectManager* om);
    ~net_proj();

    void SetOrigin(guid OriginGuid,
                   int  OriginNetSlot);

    virtual void SetStart(const Vector3& Position,
                          const Radian3& Orientation,
                          const Vector3& Velocity,
                          int            Zone1,
                          int            Zone2,
                          float          Gravity = 0.0f);

    void SetOrientation(const Radian3& Orientation);
    void SetPosition(const Vector3& Position,
                     int            Zone1,
                     int            Zone2);

    void Setup(guid           OriginGuid,
               int            OriginNetSlot,
               const Vector3& Position,
               const Radian3& Orientation,
               const Vector3& Velocity,
               int            Zone1,
               int            Zone2,
               pain_handle    PainHandle);

    void SetSticky(bool IsSticky = true);

    const Vector3& GetStartVelocity();
    void           ComputePosAndVelAtTimeT(float T);

    void        SetPainHandle(pain_handle PainHandle);
    pain_handle GetPainHandle() { return m_PainHandle; }

    virtual BBox GetLocalBBox() const override;
    virtual int  GetMaterial()  const override;

    uint32_t     GetRenderMode();
    virtual void OnColCheck() override;
    virtual void OnMove(const Vector3& NewPos) override;
    void         UpdateZoneTrack();

    virtual void OnRender() override;
    virtual void OnRenderTransparent() override;
    virtual void OnAdvanceLogic(float DeltaTime) override;

    virtual bool GetDoCollisions() { return true; }
    virtual void OnImpact(collision_mgr::collision& Coll, Object* pTarget);
    virtual void OnAttachToObject(collision_mgr::collision& Coll, Object* pTarget);
    virtual void OnExplode();

    virtual bool CheckHitValidObject(Object* pObject);
    virtual bool CheckHitThreatObject(Object* pObject);

    guid GetOriginGuid() { return m_OriginGuid; }

protected:
    Matrix4 m_RenderL2W;

    guid              m_OriginGuid;
    int               m_OriginNetSlot;
    zone_mgr::tracker m_ZoneTracker;

    Vector3 m_StartPos;
    Vector3 m_StartVel;
    float   m_Gravity; // If 0, trajectory is linear.
    float   m_Age;     // Overall age.
    float   m_TimeT;   // Time t for movement from 'start'.

    Radian3 m_Orientation;

    static Vector3 m_OldPos;
    static Vector3 m_NewPos;
    static Vector3 m_Velocity;
    static float   m_DeltaTime;

    bool m_AtRest;

    bool  m_Exploded;      // The projectile has exploded and is waiting to time out
    float m_ExplodedTimer; // Cooldown timer after explode

    bool    m_Impact;
    int     m_ImpactCount;  // Number of impacts
    Vector3 m_ImpactPoint;  // Used for decal generation
    Vector3 m_ImpactNormal; // Used for decal generation

    Vector3 m_BlendVector;
    float   m_BlendTimer;
    float   m_BlendTotalTime;

    bool m_Finished; // Object is done, wait for FX.
    bool m_RenderGeom;
    bool m_RenderEffect;
    bool m_PlayAudio;

    pain_handle m_PainHandle;

    // Members for attaching projectiles to objects
    bool    m_bIsSticky;
    bool    m_bIsAttached;
    int     m_AttachedBoneIndex;
    Vector3 m_AttachedLocalPos;
    guid    m_AttachedObjectGuid;

    bool m_bIsLargeProjectile;

    float m_BounceFactorRise;
    float m_BounceFactorRun;

    bool m_bThroughGlass; // does this projectile destroy glass and continue on?

    enum
    {
        DIRTY_POSITION = 0x00000001, // Only used when at rest.
        DIRTY_START = 0x00000002,    // Only used when NOT at rest.
        DIRTY_TIME_T = 0x00000004,   // Only used when NOT at rest.
        DIRTY_ATTACH = 0x00000008,   // Only used when NOT at rest.
        DIRTY_EXPLODED = 0x00000010, // The projectile has exploded
        DIRTY_ALL = 0x0000001F,
    };
};
