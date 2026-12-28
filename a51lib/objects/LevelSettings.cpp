#include "LevelSettings.h"

static struct level_settings_desc : public object_desc
{
    level_settings_desc(  ) : object_desc( 
        Object::TYPE_LEVEL_SETTINGS, 
        "Level Settings", 
        "SYSTEM",

        Object::ATTR_NULL,

        FLAGS_GENERIC_EDITOR_CREATE ) {}         

        virtual Object* Create(ObjectManager* om, collision_mgr*, ResourceManager* rm) { return new level_settings(om, rm); }


} s_LevelSettings_Desc;

const object_desc& level_settings::GetTypeDesc(  ) const
{
    return s_LevelSettings_Desc;
}

const object_desc& level_settings::GetObjectType(  )
{
    return s_LevelSettings_Desc;
}


void level_settings::slideshow_slide::Reset(  )
{
    TextureName[0]  = 0;
    SlideColor      = COLOR_WHITE;
    StartFadeIn     = 0;
    EndFadeIn       = 0;
    StartFadeOut    = 0;
    EndFadeOut      = 0;
}

level_settings::level_settings ( ObjectManager* om, ResourceManager* rm ) : Object(om), m_hFogPalette(rm)
{
}

level_settings::~level_settings(  )
{
}
                                                    
void level_settings::OnInit(  )
{
    m_hFogPalette.setName("");
    m_NearPlane              = 10.0f;
    m_FarPlane               = 8000.0f;
    m_StartUpTrigger         = NULL_GUID;
}

void level_settings::OnEnumProp( prop_enum& List )
{
    Object::OnEnumProp( List );

    List.PropEnumHeader  ( "LevelSettings",                "Level Settings", 0 );
    List.PropEnumFloat   ( "LevelSettings\\NearPlane",     "Camera distance where near objects clip out", 0 );
    List.PropEnumFloat   ( "LevelSettings\\FarPlane",      "Camera distance where far objects clip out", 0 );
    List.PropEnumExternal( "LevelSettings\\FogPalette",    "Resource\0xbmp", "Resource File", 0 );
    List.PropEnumGuid    ( "LevelSettings\\StartUpTrigger","Trigger to execute prior to level start", 0 );
}

//==============================================================================

bool level_settings::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if( Object::OnProperty(objectManager, I) )
    {
    }
    else if( I.VarFloat( "LevelSettings\\NearPlane", m_NearPlane, 1.0f, 100000.0f ) )
    {
    }
    else if( I.VarFloat( "LevelSettings\\FarPlane", m_FarPlane, 1.0f, 100000.0f ) )
    {
    }
    else if( I.IsVar( "LevelSettings\\FogPalette" ) )
    {
        // External
        if( I.IsRead() )
        {
            I.SetVarExternal( m_hFogPalette.getName() );
        }
        else
        {
            // Get the FileName
            std::string String = I.GetVarExternal();
            if ( !String.empty() )
            {
                m_hFogPalette.setName( String );
            }
        }
    }
    else if( I.IsVar( "LevelSettings\\StartUpTrigger" ) )
    {
        if( I.IsRead() )
        {
            I.SetVarGUID( m_StartUpTrigger );
        }
        else
        {
            m_StartUpTrigger = I.GetVarGUID();
        }
    }
    
    else
    {
        return false;
    }

    return true;
}

