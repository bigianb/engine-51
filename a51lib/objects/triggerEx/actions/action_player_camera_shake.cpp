#include "action_player_camera_shake.h"
#include "../../Player.h"
#include "../../../SimpleUtils.h"

action_player_camera_shake::action_player_camera_shake(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : actions_ex_base(ParentGuid, om, rm)
    , m_ShakeTime(3.f)
    , m_CameraShakeAmount(1.0f)
    , m_CameraShakeSpeed(1.0f)
    , m_FeedbackDuration(0.5f)
    , m_FeedbackIntensity(0.8f)
{
}

bool action_player_camera_shake::Execute(float DeltaTime)
{
    player* pPlayerObj = SMP_UTIL_GetActivePlayer(objectManager);
    if (pPlayerObj) {
        pPlayerObj->ShakeView(m_ShakeTime, m_CameraShakeAmount, m_CameraShakeSpeed);

        //force feedback
        pPlayerObj->DoFeedback(m_FeedbackDuration, m_FeedbackIntensity);

        return true;
    }

    m_bErrorInExecute = true;
    return (!RetryOnError());
}

void action_player_camera_shake::OnEnumProp(prop_enum& rPropList)
{
    rPropList.PropEnumFloat("Shake Time", "How long to shake the view", 0);
    rPropList.PropEnumFloat("Camera Shake Amount", "How much to shake the camera", 0);
    rPropList.PropEnumFloat("Camera Shake Speed", "How fast to shake the camera", 0);
    rPropList.PropEnumFloat("Feedback Intensity", "How much force feedback in controller", 0);
    rPropList.PropEnumFloat("Feedback Duration", "How long should force feedback last", 0);

    actions_ex_base::OnEnumProp(rPropList);
}

bool action_player_camera_shake::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (rPropQuery.VarFloat("Shake Time", m_ShakeTime)) {
        return true;
    }

    if (rPropQuery.VarFloat("Feedback Intensity", m_FeedbackIntensity)) {
        return true;
    }

    if (rPropQuery.VarFloat("Feedback Duration", m_FeedbackDuration)) {
        return true;
    }

    if (rPropQuery.VarFloat("Camera Shake Amount", m_CameraShakeAmount)) {
        m_CameraShakeAmount = std::max(0.0f, m_CameraShakeAmount);
        m_CameraShakeAmount = std::min(1.0f, m_CameraShakeAmount);
        return true;
    }

    if (rPropQuery.VarFloat("Camera Shake Speed", m_CameraShakeSpeed)) {
        m_CameraShakeSpeed = std::max(0.0f, m_CameraShakeSpeed);
        m_CameraShakeSpeed = std::min(1.0f, m_CameraShakeSpeed);
        return true;
    }

    if (actions_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    return false;
}

std::string action_player_camera_shake::GetDescription()
{
    return "Shake Player View";
}
