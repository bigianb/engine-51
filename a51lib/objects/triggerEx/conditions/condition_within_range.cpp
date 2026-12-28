#include "condition_within_range.h"
#include "../affecters/ConditionalAffecter.h"
#include "../../Object.h"
#include "../../../xfiles/xfs.h"
#include "../../../xfiles/x_plus.h"

condition_within_range::condition_within_range(conditional_affecter* pParent)
    : conditional_ex_base(pParent)
    , m_CheckCode(CODE_WITHIN_RANGE)
    , m_fDistance(400.0f)
{
}

bool condition_within_range::Execute(guid TriggerGuid)
{
    Object* pObject1 = m_Affecter1.GetObjectPtr(m_pParent->objectManager);
    Object* pObject2 = m_Affecter2.GetObjectPtr(m_pParent->objectManager);

    if (!pObject1 || !pObject2) {
        return false;
    }

    Vector3 vDistance = pObject1->GetBBox().GetCenter() - pObject2->GetBBox().GetCenter();

    switch (m_CheckCode) {
    case CODE_WITHIN_RANGE:
        if (vDistance.LengthSquared() < (m_fDistance * m_fDistance)) {
            return true;
        }
        break;
    case CODE_OUT_OF_RANGE:
        if (vDistance.LengthSquared() > (m_fDistance * m_fDistance)) {
            return true;
        }
        break;
    default:
        assert(0);
        break;
    }

    return false;
}

void condition_within_range::OnEnumProp(prop_enum& rPropList)
{
    //guid specific fields
    m_Affecter1.OnEnumProp(rPropList, "Object");

    rPropList.PropEnumInt("CheckCode", "", PROP_TYPE_DONT_SHOW);
    rPropList.PropEnumEnum("Operation", "In Range\0Out of Range\0", "Are we checking whether the object is in range of another object, or out of range.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM);
    rPropList.PropEnumFloat("Distance", "What range to compare? (based on bbox centers)", 0);

    m_Affecter2.OnEnumProp(rPropList, "Target");

    conditional_ex_base::OnEnumProp(rPropList);
}

bool condition_within_range::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    //guid specific fields
    if (m_Affecter1.OnProperty(rPropQuery, "Object")) {
        return true;
    }

    if (m_Affecter2.OnProperty(rPropQuery, "Target")) {
        return true;
    }

    if (conditional_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.VarInt("CheckCode", m_CheckCode)) {
        return true;
    }

    if (rPropQuery.VarFloat("Distance", m_fDistance)) {
        return true;
    }

    if (rPropQuery.IsVar("Operation")) {

        if (rPropQuery.IsRead()) {
            switch (m_CheckCode) {
            case CODE_WITHIN_RANGE:
                rPropQuery.SetVarEnum("In Range");
                break;
            case CODE_OUT_OF_RANGE:
                rPropQuery.SetVarEnum("Out of Range");
                break;
            default:
                assert(0);
                break;
            }

            return (true);
        } else {
            const char* pString = rPropQuery.GetVarEnum();
            if (x_stricmp(pString, "In Range") == 0) { m_CheckCode = CODE_WITHIN_RANGE; }
            if (x_stricmp(pString, "Out of Range") == 0) { m_CheckCode = CODE_OUT_OF_RANGE; }

            return (true);
        }
    }

    return false;
}

std::string condition_within_range::GetDescription()
{
    std::string info;

    switch (m_CheckCode) {
    case CODE_WITHIN_RANGE:
        info = xfs("If %s within %g cm of %s", m_Affecter1.GetObjectInfo(m_pParent->objectManager), m_fDistance, m_Affecter2.GetObjectInfo(m_pParent->objectManager));
        break;
    case CODE_OUT_OF_RANGE:
        info = xfs("If %s is %g cm away from %s", m_Affecter1.GetObjectInfo(m_pParent->objectManager), m_fDistance, m_Affecter2.GetObjectInfo(m_pParent->objectManager));
        break;
    default:
        assert(0);
        break;
    }

    return info;
}
