#include "trigger_meta_delay.h"
#include <format>

trigger_meta_delay::trigger_meta_delay(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : trigger_meta_base(ParentGuid, om, rm)
    , m_DelayTime(1.0f)
    , m_TimeDelayingSoFar(0.0f)
{
}

void trigger_meta_delay::OnActivate(bool Flag)
{
    m_TimeDelayingSoFar = 0.0f;
}

bool trigger_meta_delay::Execute(float DeltaTime)
{
    m_TimeDelayingSoFar += DeltaTime;

    if (m_TimeDelayingSoFar > m_DelayTime) {
        //done with delay
        m_TimeDelayingSoFar = 0.0f;
        return true;
    } else {
        //delay some more
        return false;
    }
}

void trigger_meta_delay::OnEnumProp(prop_enum& rPropList)
{
    rPropList.PropEnumFloat("Delay", "In Seconds, how much time to delay.", PROP_TYPE_MUST_ENUM);

    trigger_meta_base::OnEnumProp(rPropList);
}

bool trigger_meta_delay::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (trigger_meta_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.VarFloat("Delay", m_DelayTime)) {
        return true;
    }

    return false;
}

std::string trigger_meta_delay::GetDescription()
{
    return std::format("* DELAY {} seconds",  m_DelayTime);
}
