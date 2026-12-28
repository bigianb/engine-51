/*
EXPORT  SAVE    SHOW
Circuit\\Init(0)                                yes     no      no  
Circuit\\DM             = 02 - OMEGA            no      yes     no
Circuit\\TDM            = 05 - NONE             no      yes     no
Circuit\\+DM+Tag+INF+   = 00 - NONE             no      no      yes

*/

#include "Circuit.h"

circuit::circuit()
{
    m_CircuitInit[0] = 0;
    m_CircuitInit[1] = 0;
    m_Circuit        = 0;
}

circuit::~circuit()
{
}

uint32_t circuit::GetTeamBits() const
{
    return 0; // IJB ( GameMgr.GetCircuitBits( m_Circuit ) );
}


void circuit::SetCircuit( int Circuit )
{
    assert( IN_RANGE( 0, Circuit, 15 ) );
    
    // This is called by the GameMgr when it is sending initial circuit values
    // over the wire.  Set the circuit and be done.
    m_Circuit = Circuit;
}

int circuit::GetCircuit( ) const
{
    return( m_Circuit );
}

void circuit::OnEnumProp( prop_enum& List )
{   
    List.PropEnumString( "Circuit", 
                         "Circuits for each game type.", 
                         PROP_TYPE_HEADER | 
                         PROP_TYPE_DONT_SAVE | 
                         PROP_TYPE_DONT_EXPORT | 
                         PROP_TYPE_DONT_SAVE_MEMCARD );

    uint32_t Flags = PROP_TYPE_DONT_SHOW | PROP_TYPE_DONT_SAVE | PROP_TYPE_DONT_SAVE_MEMCARD;
    List.PropEnumInt( "Circuit\\Init(0)", "Startup values.", Flags );
    List.PropEnumInt( "Circuit\\Init(1)", "Startup values.", Flags );
}

bool circuit::OnProperty(ObjectManager* objectManager, prop_query& Query)
{
    if( Query.VarInt( "Circuit\\Init(0)", m_CircuitInit[0] ) ||
        Query.VarInt( "Circuit\\Init(1)", m_CircuitInit[1] ) )
    {
        int GType = -2; // IJB GAME_CAMPAIGN GameMgr.GetGameType();
        int Shift = (GType < 8) ? GType*4 : (GType-8)*4;
        int Index = (GType < 8) ?       0 :           1;
        m_Circuit = (m_CircuitInit[Index] >> Shift) & 0x0F;

        return true;
    }

    return false;
}

