#pragma once

#include "objectManager/ObjectManager.h"
#include "PropertyEnum.h"

//=========================================================================
// enum_type is the enumeration type you want to pass in, it is the same type the table uses
// data_type is the data type of the Enum which may or may not be the same as the enum_Type
//=========================================================================

template <class data_type, class enum_type>
bool SMP_UTIL_IsEnumVar(prop_query& rPropQuery, const char* pLabel, data_type& rEnumData, enum_table<enum_type>& rEnumTable)
{
    if (rPropQuery.IsVar(pLabel)) {
        if (rPropQuery.IsRead()) {
            if (rEnumTable.DoesValueExist((enum_type)rEnumData)) {
                rPropQuery.SetVarEnum(rEnumTable.GetString(((enum_type)rEnumData)));
            } else {
                rPropQuery.SetVarEnum("INVALID");
            }
        } else {
            enum_type TmpVal;

            if (rEnumTable.GetValue(rPropQuery.GetVarEnum(), TmpVal)) {
                rEnumData = (data_type)TmpVal;
            }
        }

        return true;
    }
    return false;
}

//=========================================================================
// templated string_type class must be one of the simple_string variants, or
// support the Get, Set and MaxLen functions...
//=========================================================================

template <class string_type>
bool SMP_UTIL_IsExternalVar(prop_query& rPropQuery, const char* pLabel, string_type& rString, bool& IsRead)
{
    IsRead = false;

    if (rPropQuery.IsVar(pLabel)) {
        IsRead = rPropQuery.IsRead();

        if (IsRead) {
            rPropQuery.SetVarExternal(rString.Get(), rString.MaxLen());
        } else {
            if (rPropQuery.GetVarExternal()[0]) {
                rString.Set(rPropQuery.GetVarExternal());
            }
        }

        return true;
    }

    return false;
}

class God;
God* SMP_UTIL_Get_God(ObjectManager* om);

class player;
player* SMP_UTIL_GetActivePlayer(ObjectManager* om);

inline bool SMP_UTIL_IsGuidOfType(ObjectManager* om, Object** ppObject, const guid& rGuid, const rtti& rRunTimeInfo)
{
    if (ppObject == nullptr || rGuid == NULL_GUID) {
        return false;
    }

    *ppObject = om->GetObjectByGuid(rGuid);

    if (*ppObject == nullptr || (*ppObject)->IsKindOf(rRunTimeInfo) == false) {
        return false;
    }

    return true;
}

BBox SMP_UTIL_GetUntransformedBBox( const Matrix4& M, const BBox& TransBBox );
void SMP_UTIL_PointObjectAt       ( Object*  pObject, const Vector3& rDir,const Vector3& rPos, const float Roll );
