#include "action_load_level.h"
#include "../../../GlobalDictionary.h"

static const Colour s_LoadLevelColor   (255,255,255);

action_load_level::action_load_level ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : actions_ex_base( ParentGuid, om, rm ),
m_StorageIndex(-1)
{
}

bool action_load_level::Execute ( float DeltaTime )
{  
    // IJB GameMgr.EndGame();  
    return true;
}

void action_load_level::OnEnumProp	( prop_enum& rPropList )
{
    actions_ex_base::OnEnumProp( rPropList );
}

bool action_load_level::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{ 
    if( actions_ex_base::OnProperty(objectManager, rPropQuery) )
        return true;
  
    return false;
}

std::string action_load_level::GetDescription(  )
{
    std::string   Info;
    
    if ( m_StorageIndex < 0 )
    {
        Info = "Load Unspecified Level";
    }
    else
    {
        Info = std::string("Load \"") + g_StringMgr.GetString( m_StorageIndex ) + "\"'";
    }   

    return Info;
}
