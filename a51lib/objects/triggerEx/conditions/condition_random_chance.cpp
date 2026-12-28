
#include "condition_random_chance.h"
#include "../../../xfiles/xfs.h"
#include "../../../math/Random.h"

condition_random_chance::condition_random_chance(conditional_affecter* pParent)
    : conditional_ex_base(pParent)
    , m_RandomPercent(0.0f)
{
}

bool condition_random_chance::Execute(guid TriggerGuid)
{
    return (x_frand(0.0f, 100.0f) < m_RandomPercent);
}

void condition_random_chance::OnEnumProp(prop_enum& rPropList)
{
    rPropList.PropEnumFloat("Random Percent", "The random chance of this condtion being true ( 0.0 - 100.0 ).", PROP_TYPE_MUST_ENUM);

    conditional_ex_base::OnEnumProp(rPropList);
}

bool condition_random_chance::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (conditional_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.VarFloat("Random Percent", m_RandomPercent, 0.0f, 100.0f)) {
        return true;
    }

    return false;
}

std::string condition_random_chance::GetDescription()
{
    return std::string(xfs("Random %g%% of Success", m_RandomPercent));
}
