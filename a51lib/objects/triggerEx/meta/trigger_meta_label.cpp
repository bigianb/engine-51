#include "trigger_meta_label.h"
#include <format>

trigger_meta_label::trigger_meta_label ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : trigger_meta_base( ParentGuid, om, rm ),
m_Label(-1)
{
}

//=============================================================================

bool trigger_meta_label::Execute ( float DeltaTime )
{
    return true;
}

void trigger_meta_label::OnEnumProp	( prop_enum& rPropList )
{
    rPropList.PropEnumString	 ( "Label", "Name of this label.", PROP_TYPE_MUST_ENUM );

    trigger_meta_base::OnEnumProp( rPropList );
}

bool trigger_meta_label::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if( trigger_meta_base::OnProperty(objectManager, rPropQuery) )
        return true;

    if ( rPropQuery.IsVar  ( "Label" ))
    {
        if( rPropQuery.IsRead() )
        {
            if ( m_Label >= 0 )
                rPropQuery.SetVarString( g_StringMgr.GetString(m_Label), 256 );
            else
                rPropQuery.SetVarString("", 256);
            return true;
        }
        else
        {
            if (strlen(rPropQuery.GetVarString()) > 0)
            {
                m_Label = g_StringMgr.Add( rPropQuery.GetVarString() );
                return true;
            }
        }
    }

    return false;
}

std::string trigger_meta_label::GetDescription(  )
{
    return std::format("* LABEL::{}",GetLabel());
}
