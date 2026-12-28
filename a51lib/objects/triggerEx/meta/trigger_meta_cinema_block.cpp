#include "trigger_meta_cinema_block.h"
// IJB #include "..\..\Objects\Cinema.hpp"

trigger_meta_cinema_block::trigger_meta_cinema_block ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : trigger_meta_base( ParentGuid, om, rm ),
m_CinemaGUID(0)
{
    m_BlockingMarker[0] = 0;
}

bool trigger_meta_cinema_block::Execute ( float DeltaTime )
{
/* IJB
    object_ptr<cinema_object> CinemaObj(m_CinemaGUID) ;

    // Is it a cineam object?
    if (CinemaObj.IsValid())
    {
        return CinemaObj.m_pObject->IsPast( m_BlockingMarker );
    }
    // Opps, not a cinema object, so don't block.
    else
    {
        // Done blocking!
        return TRUE;
    }
        */
       return true;
}

void trigger_meta_cinema_block::OnEnumProp( prop_enum& I )
{
    const char *pEnumString = "\0";

    I.PropEnumGuid( "Cinema GUID", "GUID of the cinema to block on", PROP_TYPE_MUST_ENUM );
    I.PropEnumEnum( "Blocking Marker", pEnumString, "Name of blocking marker", PROP_TYPE_MUST_ENUM );

    trigger_meta_base::OnEnumProp( I );
}

bool trigger_meta_cinema_block::OnProperty(ObjectManager* objectManager, prop_query& I)
{

    if( trigger_meta_base::OnProperty(objectManager, I) )
        return true;

    if( I.VarGUID( "Cinema GUID", m_CinemaGUID ) )
    {
        return true;
    }

    if( I.VarEnum( "Blocking Marker", m_BlockingMarker ) )
    {
        return true;
    }

    return false;
}

std::string trigger_meta_cinema_block::GetDescription(  )
{
    if( m_BlockingMarker[0] )
    {
        return std::string("* BLOCK on Cinema(") +  m_BlockingMarker + ")";
    }
    else
    {
        return "* BLOCK on Cinema(Undefined)";
    }
}
