#include "trigger_meta_block.h"

trigger_meta_block::trigger_meta_block ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : trigger_meta_base( ParentGuid, om, rm ),
m_ConditionAffecter(om, false, 2)
{
}

//=============================================================================

bool trigger_meta_block::Execute ( float DeltaTime )
{
    if (m_ConditionAffecter.EvaluateConditions( m_TriggerGuid ) == conditional_affecter::EVAL_COMMIT_IF)
    {
        return true;
    }
    return false;
}

//=============================================================================

void trigger_meta_block::OnEnumProp	( prop_enum& rPropList )
{
    //order is important here
    m_ConditionAffecter.EnumPropConditionData( rPropList );
    m_ConditionAffecter.EnumPropConditions( rPropList );

    trigger_meta_base::OnEnumProp( rPropList );
}

//=============================================================================

bool trigger_meta_block::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if( trigger_meta_base::OnProperty(objectManager, rPropQuery) )
        return true;
  

    if ( m_ConditionAffecter.OnPropertyConditionData( rPropQuery ) )
        return true;

    if ( m_ConditionAffecter.OnPropertyConditions( rPropQuery ) )
        return true;

    return false;
}

//=============================================================================

std::string trigger_meta_block::GetDescription(  )
{
    std::string   Info;
    if (m_ConditionAffecter.GetConditionCount() > 0)
    {
        Info = "* BLOCK until CONDITION";
    }
    else
    {
        Info = "* BLOCK for 1 frame";
    }
    return Info;
}
