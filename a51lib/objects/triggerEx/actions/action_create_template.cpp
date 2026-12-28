#include "action_create_template.h"
#include "../../../objectManager/ObjectManager.h"
#include "../../../characters/Character.h"
#include "../../Player.h"
#include "../../Group.h"
#include "../../../GlobalDictionary.h"
#include "../../../GlobalVariablesManager.h"

static const Colour s_CreateTemplateColor   (255,255,255);

action_create_template::action_create_template ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : actions_ex_base( ParentGuid, om, rm ),
m_StorageIndex(-1),
m_TemplateIndex(-1)
{
    m_Group  = NULL_GUID;
    m_Marker = NULL_GUID;
}

bool action_create_template::Execute ( float DeltaTime )
{
    (void) DeltaTime;

    if ( (m_TemplateIndex >= 0) && (m_Marker != 0) )
    {
        Object *pMarker = objectManager->GetObjectByGuid(m_Marker);
        if (pMarker)
        {
            if (m_StorageIndex >= 0)
            {
                /* IJB
                guid GuidID = g_TemplateMgr.CreateSingleTemplate( 
                    g_TemplateStringMgr.GetString(m_TemplateIndex), 
                    pMarker->GetPosition(), 
                    pMarker->GetL2W().GetRotation(), 
                    pMarker->GetZone1(), 
                    pMarker->GetZone2() );

                xhandle rHandle;
                if ( g_VarMgr.GetGuidHandle( g_StringMgr.GetString(m_StorageIndex), &rHandle ) )
                {
                    g_VarMgr.SetGuid(rHandle, GuidID);

                    if (AddGuidToGroup( GuidID ))
                    {
                        if (GuidID != 0)
                            return true;
                    }
                }
                    */
            }
            else
            {
                std::string pName = g_TemplateStringMgr.GetString(m_TemplateIndex);
/* IJB
                if (g_TemplateMgr.IsSingleTemplate( pName ))
                {
                    guid GuidID = g_TemplateMgr.CreateSingleTemplate(   pName, 
                                                                        pMarker->GetPosition(), 
                                                                        pMarker->GetL2W().GetRotation(), 
                                                                        pMarker->GetZone1(), 
                                                                        pMarker->GetZone2() );

                    if (AddGuidToGroup( GuidID ))
                    {
                        return true;
                    }
                }
                else
                if (g_TemplateMgr.CreateTemplate( g_TemplateStringMgr.GetString(m_TemplateIndex), 
                                                  pMarker->GetPosition(), 
                                                  pMarker->GetL2W().GetRotation(), 
                                                  pMarker->GetZone1(), 
                                                  pMarker->GetZone2() ))
                {                    
                    return true;
                }
    */
            }
        }
    }

    m_bErrorInExecute = true;
    return (!RetryOnError());
}

void action_create_template::OnEnumProp	( prop_enum& rPropList )
{
    rPropList.PropEnumFileName(  "TemplateBPX" ,  "template blueprints (*.bpx)|*.bpx|All Files (*.*)|*.*||", "Template Name, to determine what type of object to create.", 0 );  
    rPropList.PropEnumGuid    (  "Marker" ,       "Use a marker to place this object, gets position, rotation, and zone.", 0 );
    rPropList.PropEnumGuid    (  "Group",         "Group to place the spawned object into", 0 );

    rPropList.PropEnumExternal( "Storage Var", "global\0global_guid", 
                                "(Optional) You can store the guid of the object created in this global variable.", PROP_TYPE_MUST_ENUM );
    
    actions_ex_base::OnEnumProp( rPropList );
}

bool action_create_template::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{ 
    if ( rPropQuery.IsVar( "TemplateBPX" ) )
    {
        if( rPropQuery.IsRead() )
        {
            if ( m_TemplateIndex < 0 )
            {
                rPropQuery.SetVarFileName( "", 256 );
            }
            else
            {
                rPropQuery.SetVarFileName( g_TemplateStringMgr.GetString( m_TemplateIndex ).c_str(), 256 );
            }
        }
        else
        {
            if ( strlen( rPropQuery.GetVarFileName() ) > 0 )
            {
                m_TemplateIndex = g_TemplateStringMgr.Add( rPropQuery.GetVarFileName() );
            }
        }

        return true;
    }

    if ( rPropQuery.IsVar( "Storage Var" ) )
    {
        if( rPropQuery.IsRead() )
        {
            if ( m_StorageIndex < 0 )
            {
                rPropQuery.SetVarExternal( "", 256 );
            }
            else
            {
                rPropQuery.SetVarExternal( g_StringMgr.GetString( m_StorageIndex ) );
            }
        }
        else
        {
            if ( strlen( rPropQuery.GetVarExternal() ) > 0 )
            {
                m_StorageIndex = g_StringMgr.Add( rPropQuery.GetVarExternal() );
            }
        }

        return true;
    }

    if ( rPropQuery.VarGUID ( "Marker", m_Marker ) )
        return true;

    if ( rPropQuery.VarGUID( "Group", m_Group ))
    {
        return true;
    }
    
    if( actions_ex_base::OnProperty(objectManager, rPropQuery) )
        return true;
  
    return false;
}


std::string action_create_template::GetDescription(  )
{
    assert(false);
    return "TODO";
    
    /* IJB
    if ( m_TemplateIndex < 0 )
    {
        Info.Set("Create Unspecified Template");
    }
    else if ( m_Marker == 0 )
    {
        Info.Set("Create Template Where?");
    }   
    else
    {
        xstring templateString = g_TemplateStringMgr.GetString( m_TemplateIndex );
        int nStart = 0;
        int nNext = 0;
        while (nNext != -1)
        {
            //find the last slash
            nStart = nNext;
            nNext = templateString.Find('\\', nStart+1);
        }
        Data.Set(templateString.Right(templateString.GetLength() - nStart - 1));

        if ( m_StorageIndex < 0 )   
        {
            Info.Set(xfs("Create \"%s\"", Data.Get()));
        }
        else
        {
            Info.Set(xfs("Create \"%s\" as [%s]", Data.Get(), g_StringMgr.GetString( m_StorageIndex )));
        }
    }

    return Info.Get();
    */
}

bool action_create_template::AddGuidToGroup( const guid& Guid )
{
    if (NULL_GUID == m_Group)
        return true;

    Object* pObj = objectManager->GetObjectByGuid( m_Group );
    if (nullptr == pObj)
        return false;

    if (!pObj->IsKindOf( group::GetRTTI() ))
        return false;

    group& Group = group::GetSafeType( *pObj );

    Group.AddGuid( Guid );

    return true;
}
