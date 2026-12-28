#pragma once

#include "../TriggerExActions.h"

class action_player_camera_shake : public actions_ex_base
{
public:
    action_player_camera_shake(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_PLAYER_CAMERA_SHAKE; }
    virtual const char*     GetTypeInfo() { return "Shake the player view."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    float m_ShakeTime;         // How long to shake the view.
    float m_CameraShakeAmount; // How much to shake the camera.
    float m_CameraShakeSpeed;  // How fast to shake the camera.
    float m_FeedbackDuration;  // Amount of force
    float m_FeedbackIntensity; // Amount of force
};
