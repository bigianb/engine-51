#pragma once
#include "AnimSurface.h"
#include "Circuit.h"
#include "../resourceManager/ResourceManager.h"

class door : public anim_surface
{
public:
    CREATE_RTTI(door, anim_surface, Object)

    enum state
    {
        LOCKING,   // Playing closed -> locked animation.
        LOCKED,    // Has tight "Locked message" trigger.
        UNLOCKING, // Playing locked -> closed animation.
        CLOSING,   // Playing open   -> closed animation.
        CLOSED,    // Has generous "open" trigger.
        PRECLOSE,  // Delay before closing.  Still has "open" trigger.
        OPENING,   // Playing closed -> open   animation.
        OPEN,      // Has generous "open" trigger.  (Closed when empty.)

        STAY_OPEN,   // Used to override normal behavior.  No trigger.
        STAY_CLOSED, // Used to override normal behavior.  No trigger.

        MAX_STATE = STAY_CLOSED
    };

    //=========================================================================

    door();

    void OnEnumProp(prop_enum& rList) override;
    bool OnProperty(prop_query& rPropQuery) override;

    virtual BBox GetLocalBBox() const override;
    BBox         GetDoorBBox() const;

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();

    void SetTargetState(state TargetState);
    void OverRideLogic(bool bRunLogic);

    void  WakeUp();
    state GetState() { return m_CurrentState; }

    circuit& GetCircuit() { return m_Circuit; }

    bool UsesProxBox() { return m_bUseProximityBox; }

protected:
    //=========================================================================

    virtual void OnRender() override;
    virtual void OnColNotify(Object& Object) override;
    virtual void OnAdvanceLogic(float DelaTime) override;
    virtual void OnInit() override;
    virtual void OnColCheck() override;

    void SetAnimIndex();

    void UpdateState(float DeltaTime);
    void SwitchState(state State);
    bool CheckProximity();

protected:
    state m_InitialState; // Initial state of the door.
    state m_RestingState; // Resting state of the door.
    state m_CurrentState; // Current state that the door is in.
    state m_TargetState;  // The state that we want to get to.

    guid m_PortalGuid;           // Portal GUID
    int  m_AnimIndex[MAX_STATE]; // Anim group index for all the states.

    ResourceHandle<char> m_hAudioPackage;     // Audio resource associated with this object.
    char          m_DoorClosedSfx[64]; // When the door is closed.
    float         m_PreCloseWaitTime;  // Time to wait before shutting down the emitter.
    uint32_t      m_Flags;             // Flags for the door.

    int   m_DoorSoundID;    // Sound ID currently playing..
    float m_SoundOcclusion; // The sound occlusion factor for this door.
                            //    BBox                        m_ProximityBBox;        // This will determine when to activate the emitter.
                            //    BBox                        m_CloseProximityBBox;   // Used for closed state.
    Vector3 m_BBoxScale;    // Scale the Render BBox.
    BBox    m_RenderBBox;   // The rendering BBox.
    float   m_CurrentWaitTime;

    bool m_DoorBoneDebug;
    int  m_DoorCloseDelay;

    bool m_bUseProximityBox;
    BBox m_ProximityBox;

    circuit m_Circuit;
};
