#pragma once
#include "../TriggerExActions.h"
#include "../../../resourceManager/ResourceManager.h"

class action_music_intensity : public actions_ex_base
{
public:
    enum music_states
    {
        ONESHOT_MUSIC,
        AMBIENT_MUSIC,
        ALERT_MUSIC,
        COMBAT_MUSIC,
        NUM_MUSIC_STATES,
    };

    struct transition
    {
        ResourceHandle<char> AudioPackage;
        char                 TrackName[64];
        int                  TransitionMode;
        float                FadeInTime;
        float                FadeOutTime;
        float                DelayTime;
    };

    action_music_intensity(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_MUSIC_INTENSITY; }
    virtual const char*     GetTypeInfo() { return "Change Music Intensity."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    transition m_Transitions[NUM_MUSIC_STATES];
};
