#pragma once

#include "../TriggerExActions.h"

class trigger_meta_base : public actions_ex_base
{
public:
    CREATE_RTTI(trigger_meta_base, actions_ex_base, actions_ex_base)

    trigger_meta_base(guid ParentGuid, ObjectManager* om, ResourceManager* rm);
};
