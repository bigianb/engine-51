
#include "action_display_text.h"
#include "../../../Colour.h"
#include "../../../objectManager/ObjectManager.h"
#include "../../../GlobalDictionary.h"
#include "../../HudObject.h"

static const Colour s_LogicColor          (100,100,0);

action_display_text::action_display_text ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : actions_ex_base( ParentGuid, om, rm )
{
    m_TableName = -1;
    m_TitleName = -1;
    m_Objective = false;
    m_RenderNow = true;
}

bool action_display_text::Execute ( float DeltaTime )
{             
    if( (m_TitleName >= 0) && (m_TableName >= 0) )
    {
        /* IJB
        if( m_RenderNow )        
            g_GameTextMgr.DisplayMessage( g_StringMgr.GetString( m_TableName ), g_StringMgr.GetString( m_TitleName ) );   
        */
        if( m_Objective )
        {
            // setup in HudObject that this is the current objective.
            slot_id SlotID  = objectManager->GetFirst( Object::TYPE_HUD_OBJECT );

            if( SlotID != SLOT_NULL )
            {
                Object* pObj    = objectManager->GetObjectBySlot( SlotID );
                HudObject& Hud = HudObject::GetSafeType( *pObj );

                Hud.SetObjectiveText(m_TableName, m_TitleName );
            }
        }
    }

    return true;
}

void action_display_text::OnEnumProp ( prop_enum& List )
{
    try {
        slot_id SlotID = objectManager->GetFirst( Object::TYPE_HUD_OBJECT );

        if( SlotID == SLOT_NULL )
           throw( "No Hud Object specified in this project." );

        std::string TableString;
        HudObject& Hud = HudObject::GetSafeType( *objectManager->GetObjectBySlot( SlotID ) );
        Hud.GetBinaryResourceName(TableString);

        List.PropEnumEnum    ( "Table Name", TableString.c_str(), "Which table to get the string from.", 0 );
        List.PropEnumString  ( "Title Name", "The name of the title from which to get the string out of.", 0 );
        List.PropEnumBool    ( "Objective",  "Is this string our current objective?",0 );
        List.PropEnumBool    ( "Render",     "When set do you want it to be rendered to the text box?",0 );

        //object info
        actions_ex_base::OnEnumProp( List );
    } catch (...){}
}

bool action_display_text::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{

    if( rPropQuery.IsVar( "Table Name" ) )
    {
        if( rPropQuery.IsRead() )
        {
            if( m_TableName >= 0 )
                rPropQuery.SetVarEnum( g_StringMgr.GetString( m_TableName ) );
            else
                rPropQuery.SetVarEnum( "" );
        }
        else
        {

            m_TableName = g_StringMgr.Add( rPropQuery.GetVarEnum() );
        }

        return true;
    }
    
    if( rPropQuery.IsVar( "Title Name" ) )
    {
        if( rPropQuery.IsRead() )
        {
            if( m_TitleName >= 0 )
            {
                std::string pString = g_StringMgr.GetString( m_TitleName );
                rPropQuery.SetVarString( pString, pString.length() + 1 );
            }
            else
            {
                rPropQuery.SetVarString( "", 1 );
            }
        }
        else
        {
            m_TitleName = g_StringMgr.Add( rPropQuery.GetVarString() );
        }

        return true;
    }

    if( rPropQuery.VarBool( "Objective", m_Objective ) )
        return true;

    if( rPropQuery.VarBool( "Render", m_RenderNow) )
        return true;


    if( actions_ex_base::OnProperty(objectManager, rPropQuery) )
        return true;

    return false;

}

std::string action_display_text::GetDescription(  )
{
    return "Display the text from the localized tables.";
}

