#pragma once

#include "Object.h"
#include "Path.h"
#include "../zoneManager/ZoneManager.h"

class tracker : public Object
{
public:
    // Available play types
    enum play_type
    {
        PLAY_TYPE_ONCE,     // Play path once and stop at the end
        PLAY_TYPE_LOOP,     // Play to end, then jump to start
        PLAY_TYPE_PING_PONG // Ping-pong between start and end
    };

    CREATE_RTTI(tracker, Object, Object)

    tracker(ObjectManager*);
    virtual BBox GetLocalBBox() const override;
    virtual int  GetMaterial() const override { return MAT_TYPE_FLESH; }
    virtual void OnEnumProp(prop_enum& List) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I) override;
    virtual void OnMove(const Vector3& NewPos) override;
    virtual void OnTransform(const Matrix4& L2W) override;

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();

    virtual void OnActivate(bool bFlag) override;

protected:
    virtual void OnInit() override;
    virtual void OnAdvanceLogic(float DeltaTime) override;

public:
    virtual void            Update(bool bSendKeyEvents);
    path*                   GetPath();
    const path::key&        GetCurrentKey() const { return m_CurrentKey; }
    const zone_mgr::tracker GetZoneTracker() const { return m_ZoneTracker; }
    bool                    IsEditorSelected();
    void                    SetTime(float Time);
    float                   GetTime();
    void                    SetDirection(float Direction);
    void                    SetPath(guid gPath);

protected:
    zone_mgr::tracker m_ZoneTracker; // Current zone info
    guid              m_PathGuid;    // Guid of path to track
    play_type         m_PlayType;    // Play back type
    float             m_PrevTime;    // Previous time
    float             m_Time;        // Current time
    float             m_Speed;       // Speed along path
    float             m_Direction;   // Current direction
    path::key         m_CurrentKey;  // Current key
    float             m_SizeMult;    // BBox size multiplier
};
