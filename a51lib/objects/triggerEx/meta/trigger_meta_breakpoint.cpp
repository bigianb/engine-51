#include "trigger_meta_breakpoint.h"

trigger_meta_breakpoint::trigger_meta_breakpoint ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : trigger_meta_base( ParentGuid, om, rm ),
m_ConditionAffecter(om, false, 2)
{
}

bool trigger_meta_breakpoint::Execute ( float DeltaTime )
{    
    return true;
}

void trigger_meta_breakpoint::OnEnumProp	( prop_enum& rPropList )
{
    //order is important here
    m_ConditionAffecter.EnumPropConditionData( rPropList );
    m_ConditionAffecter.EnumPropConditions( rPropList );

    trigger_meta_base::OnEnumProp( rPropList );
}

bool trigger_meta_breakpoint::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if( trigger_meta_base::OnProperty(objectManager, rPropQuery) )
        return true;

    if ( m_ConditionAffecter.OnPropertyConditionData( rPropQuery ) )
        return true;

    if ( m_ConditionAffecter.OnPropertyConditions( rPropQuery ) )
        return true;

    return false;
}

std::string trigger_meta_breakpoint::GetDescription(  )
{
    std::string  Info;
    if (m_ConditionAffecter.GetConditionCount() > 0)
    {
        Info = "* BREAK if CONDITION";
    }
    else
    {
        Info = "* BREAK ALWAYS";
    }
    return Info;
}

