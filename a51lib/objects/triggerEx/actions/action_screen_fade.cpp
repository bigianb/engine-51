
#include "action_screen_fade.h"
#include "../../../objectManager/ObjectManager.h"
//#include "Objects\Render\PostEffectMgr.hpp"

action_screen_fade::action_screen_fade( guid ParentGuid, ObjectManager* om, ResourceManager* rm ):
    actions_ex_base(  ParentGuid, om, rm ),
    m_FadeTime  ( 3.0f ),
    m_FadeColor (0,0,0,255),
    m_bFadeAudio( false )
{
}

bool action_screen_fade::Execute( float DeltaTime )
{    
    // IJB g_PostEffectMgr.StartScreenFade( m_FadeColor, m_FadeTime, m_bFadeAudio );
    return true;
}    

void action_screen_fade::OnEnumProp ( prop_enum& rPropList )
{ 
    actions_ex_base::OnEnumProp( rPropList );

    rPropList.PropEnumFloat( "FadeTime",  "Time it takes for the screen to fade (in seconds)", 0 );
    rPropList.PropEnumColor( "FadeColor", "Color that we are fading to (alpha is important!)", 0 );
    rPropList.PropEnumBool ( "FadeAudio", "Fade the audio based on the alpha value", 0 );
}

bool action_screen_fade::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if( actions_ex_base::OnProperty(objectManager, rPropQuery) )
        return true;

    if( rPropQuery.VarFloat( "FadeTime", m_FadeTime, 0.0f, FLT_MAX ) )
        return true;

    if( rPropQuery.VarColor( "FadeColor", m_FadeColor ) )
        return true;

    if( rPropQuery.VarBool( "FadeAudio", m_bFadeAudio ) )
        return true;

    return false;
}

std::string action_screen_fade::GetDescription(  )
{
    return "Screen Fade";
}
