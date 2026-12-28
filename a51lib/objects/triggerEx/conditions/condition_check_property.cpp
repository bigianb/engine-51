
#include "condition_check_property.h"
#include "../../../GlobalDictionary.h"
#include "../affecters/ConditionalAffecter.h"
#include "../../Object.h"
#include "../../../objectManager/ObjectManager.h"
#include "../../../SimpleUtils.h"

typedef enum_pair<condition_check_property::property_compare_modes> code_pair;

static code_pair s_CodeTableFull[] =
    {
        code_pair("=", condition_check_property::PCOMP_CODE_EQUAL),
        code_pair("!=", condition_check_property::PCOMP_CODE_NOT_EQUAL),
        code_pair(">=", condition_check_property::PCOMP_CODE_GREATER_INCLUSIVE),
        code_pair("<=", condition_check_property::PCOMP_CODE_LESSER_INCLUSIVE),
        code_pair(">", condition_check_property::PCOMP_CODE_GREATER),
        code_pair("<", condition_check_property::PCOMP_CODE_LESSER),
        code_pair(k_EnumEndStringConst, condition_check_property::INVALID_PCOMP_CODES), //**MUST BE LAST**//
};

static code_pair s_CodeTableSmall[] =
    {
        code_pair("=", condition_check_property::PCOMP_CODE_EQUAL),
        code_pair("!=", condition_check_property::PCOMP_CODE_NOT_EQUAL),
        code_pair(k_EnumEndStringConst, condition_check_property::INVALID_PCOMP_CODES), //**MUST BE LAST**//
};

enum_table<condition_check_property::property_compare_modes> condition_check_property::m_CodeTableFull(s_CodeTableFull);
enum_table<condition_check_property::property_compare_modes> condition_check_property::m_CodeTableSmall(s_CodeTableSmall);

condition_check_property::condition_check_property(conditional_affecter* pParent)
    : conditional_ex_base(pParent)
    , m_VarRaw(0)
    , m_RawString(-1)
    , m_Code(PCOMP_CODE_EQUAL)
    , m_PropertyName(-1)
    , m_PropertyType(PROP_TYPE_NULL)
    , m_ObjectType(-1)
{
}

bool condition_check_property::Execute(guid TriggerGuid)
{
    if (m_PropertyName != -1) {
        Object* pObject = m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager);
        if (pObject) {
            switch (m_PropertyType & PROP_TYPE_BASIC_MASK) {
            case PROP_TYPE_ANGLE:
            {
                prop_query pqRead;
                Radian     RadianVal = 0.0f;
                pqRead.RQueryAngle(g_StringMgr.GetString(m_PropertyName).c_str(), RadianVal);
                if (pObject->OnProperty(m_pParent->objectManager, pqRead)) {
                    Radian& RadianCheck = *((float*)&m_VarRaw);

                    switch (m_Code) {
                    case PCOMP_CODE_GREATER_INCLUSIVE:
                        return RadianVal >= RadianCheck;
                    case PCOMP_CODE_LESSER_INCLUSIVE:
                        return RadianVal <= RadianCheck;
                    case PCOMP_CODE_GREATER:
                        return RadianVal > RadianCheck;
                    case PCOMP_CODE_LESSER:
                        return RadianVal < RadianCheck;
                    case PCOMP_CODE_EQUAL:
                        return RadianVal == RadianCheck;
                    case PCOMP_CODE_NOT_EQUAL:
                        return RadianVal != RadianCheck;
                    }
                }
            } break;
            case PROP_TYPE_FLOAT:
            {
                prop_query pqRead;
                float      FloatVal = 0.0f;
                pqRead.RQueryFloat(g_StringMgr.GetString(m_PropertyName).c_str(), FloatVal);
                if (pObject->OnProperty(m_pParent->objectManager, pqRead)) {
                    float& FloatCheck = *((float*)&m_VarRaw);

                    switch (m_Code) {
                    case PCOMP_CODE_GREATER_INCLUSIVE:
                        return FloatVal >= FloatCheck;
                    case PCOMP_CODE_LESSER_INCLUSIVE:
                        return FloatVal <= FloatCheck;
                    case PCOMP_CODE_GREATER:
                        return FloatVal > FloatCheck;
                    case PCOMP_CODE_LESSER:
                        return FloatVal < FloatCheck;
                    case PCOMP_CODE_EQUAL:
                        return FloatVal == FloatCheck;
                    case PCOMP_CODE_NOT_EQUAL:
                        return FloatVal != FloatCheck;
                    }
                }
            } break;
            case PROP_TYPE_INT:
            {
                prop_query pqRead;
                int        IntVal = 0;
                pqRead.RQueryInt(g_StringMgr.GetString(m_PropertyName).c_str(), IntVal);
                if (pObject->OnProperty(m_pParent->objectManager, pqRead)) {
                    int& IntCheck = *((int*)&m_VarRaw);

                    switch (m_Code) {
                    case PCOMP_CODE_GREATER_INCLUSIVE:
                        return IntVal >= IntCheck;
                    case PCOMP_CODE_LESSER_INCLUSIVE:
                        return IntVal <= IntCheck;
                    case PCOMP_CODE_GREATER:
                        return IntVal > IntCheck;
                    case PCOMP_CODE_LESSER:
                        return IntVal < IntCheck;
                    case PCOMP_CODE_EQUAL:
                        return IntVal == IntCheck;
                    case PCOMP_CODE_NOT_EQUAL:
                        return IntVal != IntCheck;
                    }
                }
            } break;
            case PROP_TYPE_BOOL:
            {
                prop_query pqRead;
                bool       BoolVal = false;
                pqRead.RQueryBool(g_StringMgr.GetString(m_PropertyName).c_str(), BoolVal);
                if (pObject->OnProperty(m_pParent->objectManager, pqRead)) {
                    bool& BoolCheck = *((bool*)&m_VarRaw);

                    switch (m_Code) {
                    case PCOMP_CODE_EQUAL:
                        return BoolVal == BoolCheck;
                    case PCOMP_CODE_NOT_EQUAL:
                        return BoolVal != BoolCheck;
                    }
                }
            } break;
            case PROP_TYPE_ENUM:
            {
                if (m_RawString != -1) {
                    prop_query pqRead;
                    char       strData[64]; // IJB fixme
                    pqRead.RQueryEnum(g_StringMgr.GetString(m_PropertyName).c_str(), strData);
                    if (pObject->OnProperty(m_pParent->objectManager, pqRead)) {
                        switch (m_Code) {
                        case PCOMP_CODE_EQUAL:
                            return (strcmp(g_StringMgr.GetString(m_RawString).c_str(), strData) == 0);
                        case PCOMP_CODE_NOT_EQUAL:
                            return (strcmp(g_StringMgr.GetString(m_RawString).c_str(), strData) != 0);
                        }
                    }
                }
            } break;
            }
        }
    }

    return false;
}

void condition_check_property::OnEnumProp(prop_enum& rPropList)
{
    //guid specific fields
    m_ObjectAffecter.OnEnumProp(rPropList, "Object");
    rPropList.PropEnumString("PropTypeS", "", PROP_TYPE_DONT_SHOW);

    bool bShowProp = false;
    if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_GLOBAL_GUID) {
        rPropList.PropEnumExternal("ObjType", "object_picker\0object_picker", "What kind of object are you planning to modify. This is required for variable guid objects.", PROP_TYPE_MUST_ENUM);

        if (m_ObjectType != -1) {
            bShowProp = true;
        }
    } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
        if (m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager)) {
            bShowProp = true;
        }
    }

    if (bShowProp) {
        char PropTag[256];
        GetExternalPropTag(PropTag);
        rPropList.PropEnumExternal("Property", PropTag, "Select the property to modify", PROP_TYPE_MUST_ENUM);
    }

    rPropList.PropEnumInt("Code", "", PROP_TYPE_DONT_SHOW);

    std::string strEnum;
    switch (m_PropertyType & PROP_TYPE_BASIC_MASK) {
    case PROP_TYPE_ANGLE:
        rPropList.PropEnumEnum("Operation", m_CodeTableFull.BuildString(), "Logic available to this condtional.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumAngle("Check Angle", "Angle value.", 0);
        break;
    case PROP_TYPE_FLOAT:
        rPropList.PropEnumEnum("Operation", m_CodeTableFull.BuildString(), "Logic available to this condtional.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumFloat("Check Float", "Floating point value.", 0);
        break;
    case PROP_TYPE_INT:
        rPropList.PropEnumEnum("Operation", m_CodeTableFull.BuildString(), "Logic available to this condtional.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumInt("Check Int", "Integer value.", 0);
        break;
    case PROP_TYPE_BOOL:
        rPropList.PropEnumEnum("Operation", m_CodeTableSmall.BuildString(), "Logic available to this condtional.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumBool("Check Bool", "Check this property against this Boolean value.", 0);
        break;
    case PROP_TYPE_ENUM:
        GetEnumForProperty(strEnum);
        rPropList.PropEnumEnum("Operation", m_CodeTableSmall.BuildString(), "Logic available to this condtional.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumEnum("Check Enum", strEnum.c_str(), "Check this property against this Enumeration.", 0);
        break;
    }

    conditional_ex_base::OnEnumProp(rPropList);
}

bool condition_check_property::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    //guid specific fields
    if (m_ObjectAffecter.OnProperty(rPropQuery, "Object")) {
        return true;
    }

    if (conditional_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.IsVar("Property")) {
        if (rPropQuery.IsRead()) {
            if (m_PropertyName >= 0) {
                rPropQuery.SetVarExternal(g_StringMgr.GetString(m_PropertyName));
            } else {
                rPropQuery.SetVarExternal("", 256);
            }
        } else {
            if (strlen(rPropQuery.GetVarExternal()) > 0) {
                m_PropertyName = g_StringMgr.Add(rPropQuery.GetVarExternal());
            }
        }
        return true;
    }

    if (rPropQuery.IsVar("ObjType")) {
        if (rPropQuery.IsRead()) {
            if (m_ObjectType >= 0) {
                rPropQuery.SetVarExternal(g_StringMgr.GetString(m_ObjectType));
            } else {
                rPropQuery.SetVarExternal("", 256);
            }
        } else {
            if (strlen(rPropQuery.GetVarExternal()) > 0) {
                m_ObjectType = g_StringMgr.Add(rPropQuery.GetVarExternal());
            }
        }
        return true;
    }

    if (rPropQuery.VarInt("Code", m_Code)) {
        return true;
    }

    // for backwards compatibility
    if (rPropQuery.VarInt("PropType", m_PropertyType)) {
        return true;
    }

    if (rPropQuery.IsVar("PropTypeS")) {
        if (rPropQuery.IsRead()) {
            switch (m_PropertyType & PROP_TYPE_BASIC_MASK) {
            case PROP_TYPE_ANGLE:
                rPropQuery.SetVarString("ANGLE", 256);
                break;
            case PROP_TYPE_FLOAT:
                rPropQuery.SetVarString("FLOAT", 256);
                break;
            case PROP_TYPE_INT:
                rPropQuery.SetVarString("INT", 256);
                break;
            case PROP_TYPE_BOOL:
                rPropQuery.SetVarString("BOOL", 256);
                break;
            case PROP_TYPE_GUID:
                rPropQuery.SetVarString("GUID", 256);
                break;
            case PROP_TYPE_ENUM:
                rPropQuery.SetVarString("ENUM", 256);
                break;
            }
        } else {
            if (strcmp(rPropQuery.GetVarString(), "ANGLE") == 0) {
                m_PropertyType = PROP_TYPE_ANGLE;
            } else if (strcmp(rPropQuery.GetVarString(), "FLOAT") == 0) {
                m_PropertyType = PROP_TYPE_FLOAT;
            } else if (strcmp(rPropQuery.GetVarString(), "INT") == 0) {
                m_PropertyType = PROP_TYPE_INT;
            } else if (strcmp(rPropQuery.GetVarString(), "BOOL") == 0) {
                m_PropertyType = PROP_TYPE_BOOL;
            } else if (strcmp(rPropQuery.GetVarString(), "GUID") == 0) {
                m_PropertyType = PROP_TYPE_GUID;
            } else if (strcmp(rPropQuery.GetVarString(), "ENUM") == 0) {
                m_PropertyType = PROP_TYPE_ENUM;
            }
        }
        return true;
    }

    if (rPropQuery.IsVar("Operation")) {
        switch (m_PropertyType & PROP_TYPE_BASIC_MASK) {
        case PROP_TYPE_ANGLE:
        case PROP_TYPE_FLOAT:
        case PROP_TYPE_INT:
            if (SMP_UTIL_IsEnumVar<int, property_compare_modes>(rPropQuery, "Operation", m_Code, m_CodeTableFull)) {
                return true;
            }
            break;
        case PROP_TYPE_BOOL:
        case PROP_TYPE_ENUM:
            if (SMP_UTIL_IsEnumVar<int, property_compare_modes>(rPropQuery, "Operation", m_Code, m_CodeTableSmall)) {
                return true;
            }
            break;
        default:
            break;
        }
    }

    if (rPropQuery.VarAngle("Check Angle", *((float*)&m_VarRaw))) {
        return true;
    }

    if (rPropQuery.VarFloat("Check Float", *((float*)&m_VarRaw))) {
        return true;
    }

    if (rPropQuery.VarInt("Check Int", m_VarRaw)) {
        return true;
    }

    if (rPropQuery.VarBool("Check Bool", *((bool*)&m_VarRaw))) {
        return true;
    }

    if (rPropQuery.IsVar("Check Enum")) {
        if (rPropQuery.IsRead()) {
            if (m_RawString != -1) {
                rPropQuery.SetVarEnum(g_StringMgr.GetString(m_RawString));
            } else {
                rPropQuery.SetVarEnum("");
            }
            return true;
        } else {
            if (strlen(rPropQuery.GetVarEnum()) > 0) {
                m_RawString = g_StringMgr.Add(rPropQuery.GetVarEnum());
                return true;
            }
        }
    }

    return false;
}

void condition_check_property::GetExternalPropTag(char* pTag)
{
    int CurrentIndex = 0;

    strcpy((char*)&pTag[CurrentIndex], "prop_chk");
    CurrentIndex += strlen("prop_chk");
    pTag[CurrentIndex] = 0;
    CurrentIndex++;

    strcpy((char*)&pTag[CurrentIndex], "prop_chk\\");
    CurrentIndex += strlen("prop_chk\\");

    if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_GLOBAL_GUID) {
        //variable guid
        if (m_ObjectType != -1) {
            int Len = strlen(g_StringMgr.GetString(m_ObjectType).c_str());
            if (Len > 0) {
                strcpy((char*)&pTag[CurrentIndex], g_StringMgr.GetString(m_ObjectType).c_str());
                CurrentIndex += Len;
                pTag[CurrentIndex] = 0;
                CurrentIndex++;
            }
        }
    } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
        if (m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager)) {
            //static guid
            const char* pTypeDesc = m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager)->GetTypeDesc().GetTypeName();
            strcpy((char*)&pTag[CurrentIndex], pTypeDesc);
            CurrentIndex += strlen(pTypeDesc);
            pTag[CurrentIndex] = 0;
            CurrentIndex++;
        } else {
            assert(false);
        }
    }

    pTag[CurrentIndex] = 0;
}

void condition_check_property::GetEnumForProperty(std::string& strEnum)
{
    if (m_PropertyName >= 0) {
        if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_GLOBAL_GUID) {
            if (m_ObjectType != -1) {
                guid      ObjGuid = m_pParent->objectManager->CreateObject(g_StringMgr.GetString(m_ObjectType));
                Object*   pObj = m_pParent->objectManager->GetObjectByGuid(ObjGuid);
                prop_enum List;
                pObj->OnEnumProp(List);
                for (int i = 0; i < List.GetCount(); i++) {
                    prop_enum::node& enData = List[i];
                    if (strcmp(enData.GetName(), g_StringMgr.GetString(m_PropertyName).c_str()) == 0) {
                        //found it
                        for (int j = 0; j < enData.GetEnumCount(); j++) {
                            const char* pString = enData.GetEnumType(j);
                            strEnum += pString;
                            strEnum += '\0';
                        }
                        break;
                    }
                }
                m_pParent->objectManager->DestroyObject(ObjGuid);
            }
        } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
            if (m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager)) {
                prop_enum List;
                m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager)->OnEnumProp(List);
                for (int i = 0; i < List.GetCount(); i++) {
                    prop_enum::node& enData = List[i];
                    if (strcmp(enData.GetName(), g_StringMgr.GetString(m_PropertyName).c_str()) == 0) {
                        //found it
                        for (int j = 0; j < enData.GetEnumCount(); j++) {
                            const char* pString = enData.GetEnumType(j);
                            strEnum += pString;
                            strEnum += '\0';
                        }
                        break;
                    }
                }
            }
        }
    }

    // Make sure there are 2 NULLs at the end of the string if it's an empty string
    if (strEnum.length() <= 0) {
        strEnum += '\0';
    }
    strEnum += '\0';
}

void condition_check_property::SetPropertyType()
{
    if (m_PropertyName == -1) {
        return;
    }

    if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_GLOBAL_GUID) {
        if (m_ObjectType != -1) {
            guid      ObjGuid = m_pParent->objectManager->CreateObject(g_StringMgr.GetString(m_ObjectType));
            Object*   pObj = m_pParent->objectManager->GetObjectByGuid(ObjGuid);
            prop_enum List;
            if (pObj) {
                pObj->OnEnumProp(List);
                for (int i = 0; i < List.GetCount(); i++) {
                    prop_enum::node& enData = List[i];
                    if (strcmp(enData.GetName(), g_StringMgr.GetString(m_PropertyName).c_str()) == 0) {
                        //found it
                        m_PropertyType = enData.GetType();
                        break;
                    }
                }
                m_pParent->objectManager->DestroyObject(ObjGuid);
            }
        }
    } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
        if (m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager)) {
            prop_enum List;
            m_ObjectAffecter.GetObjectPtr(m_pParent->objectManager)->OnEnumProp(List);
            for (int i = 0; i < List.GetCount(); i++) {
                prop_enum::node& enData = List[i];
                if (strcmp(enData.GetName(), g_StringMgr.GetString(m_PropertyName).c_str()) == 0) {
                    //found it
                    m_PropertyType = enData.GetType();
                    break;
                }
            }
        }
    }
}

std::string condition_check_property::GetDescription()
{
    assert(false);

    return "TODO";
    /* IJB
       static big_string   Info;
       static med_string   DataVal;

       switch ( m_PropertyType & PROP_TYPE_BASIC_MASK )
       {
       case PROP_TYPE_ANGLE:
           DataVal.Set(xfs("%g", RAD_TO_DEG(*((float*) &m_VarRaw))));
           break;
       case PROP_TYPE_FLOAT:
           DataVal.Set(xfs("%g", *((float*) &m_VarRaw)));
           break;
       case PROP_TYPE_INT:
           DataVal.Set(xfs("%d", m_VarRaw));
           break;
       case PROP_TYPE_BOOL:
           if (*((bool*) &m_VarRaw))
               DataVal.Set("true");
           else
               DataVal.Set("false");
           break;
       case PROP_TYPE_ENUM:
           if ( m_RawString != -1 )
               DataVal.Set( g_StringMgr.GetString(m_RawString) );
           else
               DataVal.Set( "???" );
           break;
       }

       if ((m_PropertyName != -1) && !DataVal.IsEmpty())
       {
           switch ( m_Code )
           {
           case PCOMP_CODE_EQUAL:               Info.Set(xfs("Is %s = %s on %s", g_StringMgr.GetString(m_PropertyName), DataVal.Get(), m_ObjectAffecter.GetObjectInfo() ));
               break;
           case PCOMP_CODE_NOT_EQUAL:           Info.Set(xfs("Is %s != %s on %s", g_StringMgr.GetString(m_PropertyName), DataVal.Get(), m_ObjectAffecter.GetObjectInfo() ));
               break;
           case PCOMP_CODE_GREATER_INCLUSIVE:   Info.Set(xfs("Is %s >= %s on %s", g_StringMgr.GetString(m_PropertyName), DataVal.Get(), m_ObjectAffecter.GetObjectInfo() ));
               break;
           case PCOMP_CODE_LESSER_INCLUSIVE:    Info.Set(xfs("Is %s <= %s on %s", g_StringMgr.GetString(m_PropertyName), DataVal.Get(), m_ObjectAffecter.GetObjectInfo() ));
               break;
           case PCOMP_CODE_GREATER:             Info.Set(xfs("Is %s > %s on %s", g_StringMgr.GetString(m_PropertyName), DataVal.Get(), m_ObjectAffecter.GetObjectInfo() ));
               break;
           case PCOMP_CODE_LESSER:              Info.Set(xfs("Is %s < %s on %s", g_StringMgr.GetString(m_PropertyName), DataVal.Get(), m_ObjectAffecter.GetObjectInfo() ));
               break;
           case INVALID_PCOMP_CODES:            Info.Set("Check Unknown Property");
               break;
           }
       }
       else
       {
           Info.Set("Check Unknown Property");
       }

       return Info.Get();
       */
}
