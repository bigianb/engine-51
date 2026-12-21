
#include "action_player_inventory.h"
#include "../../Player.h"
#include "../../../SimpleUtils.h"
#include "../../../xfiles/x_plus.h"
#include "../../../xfiles/xfs.h"

action_player_inventory::action_player_inventory ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : actions_ex_base( ParentGuid, om, rm ), 
m_Code(PLAYER_ITEM_CODE_GIVE),
m_Item( INVEN_NULL ),
m_RemoveAllItem(true)
{
}

//=============================================================================

bool action_player_inventory::Execute ( float DeltaTime )
{
    player* pPlayer = SMP_UTIL_GetActivePlayer(objectManager);
    if (pPlayer )
    {
        switch (m_Code)
        {
        case PLAYER_ITEM_CODE_GIVE:
            {
                pPlayer->AddItemToInventory2( m_Item );
                return true;
            }
            break;
        case PLAYER_ITEM_CODE_TAKE:
            {
                pPlayer->RemoveItemFromInventory2( m_Item, m_RemoveAllItem );
                return true;
            }
            break;
        default:
            assert(0);
            break;
        }
    }

    m_bErrorInExecute = true;
    return (!RetryOnError());
}

//=============================================================================

void action_player_inventory::OnEnumProp	( prop_enum& rPropList )
{
    rPropList.PropEnumEnum( "Operation",         "Give\0Take\0", "Do we give or take the item.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM );
    rPropList.PropEnumInt ( "Code" ,             "",  PROP_TYPE_DONT_SHOW  );
    
    if( m_Code == PLAYER_ITEM_CODE_TAKE )
        rPropList.PropEnumBool( "Remove All", "Do you want to remove all of the item with that type or just one.", 0 );

    rPropList.PropEnumEnum(     "Item",     inventory2::GetEnumString().c_str(), "Item to remove.", PROP_TYPE_MUST_ENUM ) ;
    
    actions_ex_base::OnEnumProp( rPropList );
}

//=============================================================================

bool action_player_inventory::OnProperty	( prop_query& rPropQuery )
{ 
    if( rPropQuery.IsVar( "Item" ) )
    {
        if ( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarEnum( inventory2::ItemToName( m_Item ) );
        }
        else
        {
            m_Item = inventory2::NameToItem( rPropQuery.GetVarEnum() );
        }
        return true;
    }

    if ( rPropQuery.VarInt ( "Code"  , m_Code ) )
        return true;
    
    if ( rPropQuery.IsVar  ( "Operation" ) )
    {
        if( rPropQuery.IsRead() )
        {
            switch ( m_Code )
            {
            case PLAYER_ITEM_CODE_GIVE:   rPropQuery.SetVarEnum( "Give" );     break;
            case PLAYER_ITEM_CODE_TAKE:   rPropQuery.SetVarEnum( "Take" );     break;
            default:
                assert(0);
                break;
            }
            
            return( true );
        }
        else
        {
            const char* pString = rPropQuery.GetVarEnum();
            if( x_stricmp( pString, "Give" )==0)        { m_Code = PLAYER_ITEM_CODE_GIVE;}
            if( x_stricmp( pString, "Take" )==0)        { m_Code = PLAYER_ITEM_CODE_TAKE;}
            
            return( true );
        }
    }
    
    if( rPropQuery.VarBool( "Remove All", m_RemoveAllItem ) )
        return true;

    if( actions_ex_base::OnProperty( rPropQuery ) )
        return true;
  
    return false;
}

std::string action_player_inventory::GetDescription(  )
{
   std::string   info;

    switch (m_Code)
    {
    case PLAYER_ITEM_CODE_GIVE:
        info = xfs("Give %s to Player", inventory2::ItemToName( m_Item ) );
        break;
    case PLAYER_ITEM_CODE_TAKE:
        info = xfs("Take %s from Player", inventory2::ItemToName( m_Item ) );
        break;
    default:
        assert(0);
        break;
    }

    return info;
}
