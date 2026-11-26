#pragma once

#include "factions.h"
#include "../math/Vector3.h"
#include "../Guid.h"
#include "../xfiles/x_time.h"

struct alert_package
{
    enum alert_type
    {
        ALERT_TYPE_NULL,
        ALERT_TYPE_PLAYER_PROXIMITY,
        ALERT_TYPE_NPC_SHOUT,
        ALERT_TYPE_EXPLOSION,
        ALERT_TYPE_GRENADE,
        ALERT_TYPE_SOUND,
        ALERT_TYPE_ACTOR_DIED,
        ALERT_TYPE_PLAYER_TURNED,
        ALERT_TYPE_REQUEST_COVER_FIRE_DIALOG_DONE,
    };

    enum alert_targets
    {
        ALERT_TARGET_NPC = 0
    };

    Vector3             m_Position; 
    float               m_AlertRadius;
    alert_type          m_Type;
    alert_targets       m_Target;
    guid                m_Origin;
    guid                m_Cause;
    factions            m_FactionsSpecific;
    xtick               m_Time;
    short               m_ZoneID;    
    
    alert_package       ( void )
    {
        m_Type = ALERT_TYPE_NULL;
    }
};
