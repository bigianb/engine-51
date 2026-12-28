#pragma once

#include "../TriggerExActions.h"

class action_screen_fade : public actions_ex_base
{
public:
    action_screen_fade(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_SCREEN_FADE; }
    virtual const char*     GetTypeInfo() { return "Full Screen Fading"; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    float  m_FadeTime;
    Colour m_FadeColor;
    bool   m_bFadeAudio;
};
