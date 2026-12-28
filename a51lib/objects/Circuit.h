#pragma once

#include "../objectManager/ObjectManager.h"

class circuit
{

public:
    circuit();
    ~circuit();

    void OnEnumProp(prop_enum& List);
    bool OnProperty(ObjectManager* objectManager, prop_query& List);

    uint32_t GetTeamBits() const;
    int      GetCircuit() const;
    void     SetCircuit(int Circuit);

protected:
    int m_CircuitInit[2]; // 4 bits per 16 game types
    int m_Circuit;

    // NOTE: I've gone ahead and simply hard coded m_CircuitInit to have 2
    // elements.  This is log2(MAX_CIRCUITS) * MAX_CIRCUIT_GAMES / bits(int).
    // If this code were to have a longer expected life cycle, I'd be a bit more
    // rigorous about this...  But its not, so I'm not.
};
