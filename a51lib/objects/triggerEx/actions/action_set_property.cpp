
#include "action_set_property.h"
#include "../../Group.h"
#include "../../../objectManager/ObjectManager.h"
#include "../../../GlobalDictionary.h"
#include "../../../xfiles/x_plus.h"
#include "../../../xfiles/xfs.h"
#include "../../../Guid.h"

action_set_property::action_set_property(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : actions_ex_base(ParentGuid, om, rm)
    , m_RawString(-1)
    , m_Code(PMOD_CODE_SET)
    , m_PropertyName(-1)
    , m_PropertyType(PROP_TYPE_NULL)
    , m_ObjectType(-1)
{
    memset(&m_VarRaw, 0, sizeof(m_VarRaw));
}

//=============================================================================

std::string action_set_property::GetPropertyName()
{
    if (m_PropertyName == -1) {
        return "";
    } else {
        return g_StringMgr.GetString(m_PropertyName);
    }
}

//=============================================================================

bool action_set_property::Execute(float DeltaTime)
{
    if (m_PropertyName != -1) {
        Object** pObjectArray;
        int      nObjects = BuildObjectList(pObjectArray);
        int      iCurObject = 0;
        bool     bRet = false;

        //TODO: HANDLE RETURN, BREAK, and ERROR CASES

        while (iCurObject < nObjects) {
            Object* pObject = pObjectArray[iCurObject];
            iCurObject++;

            if (nullptr == pObject) {
                continue;
            }

            switch (m_PropertyType & PROP_TYPE_BASIC_MASK) {
            case PROP_TYPE_ANGLE:
            {
                prop_query pqRead;
                Radian     RadianVal = 0.0f;
                pqRead.RQueryAngle(g_StringMgr.GetString(m_PropertyName).c_str(), RadianVal);
                if (pObject->OnProperty(objectManager, pqRead)) {
                    Radian& RadianMod = m_VarRaw.m_Float;

                    switch (m_Code) {
                    case PMOD_CODE_ADD:
                        RadianVal += RadianMod;
                        break;
                    case PMOD_CODE_SUBTRACT:
                        RadianVal -= RadianMod;
                        break;
                    case PMOD_CODE_SET:
                        RadianVal = RadianMod;
                        break;
                    default:
                        m_bErrorInExecute = true;
                        return (!RetryOnError());
                        break;
                    }

                    prop_query pqWrite;
                    pqWrite.WQueryAngle(g_StringMgr.GetString(m_PropertyName).c_str(), RadianVal);
                    if (pObject->OnProperty(objectManager, pqWrite)) {
                        return true;
                    }
                }
            } break;
            case PROP_TYPE_FLOAT:
            {
                prop_query pqRead;
                float      FloatVal = 0.0f;
                pqRead.RQueryFloat(g_StringMgr.GetString(m_PropertyName).c_str(), FloatVal);
                if (pObject->OnProperty(objectManager, pqRead)) {
                    float& FloatMod = m_VarRaw.m_Float;

                    switch (m_Code) {
                    case PMOD_CODE_ADD:
                        FloatVal += FloatMod;
                        break;
                    case PMOD_CODE_SUBTRACT:
                        FloatVal -= FloatMod;
                        break;
                    case PMOD_CODE_SET:
                        FloatVal = FloatMod;
                        break;
                    default:
                        m_bErrorInExecute = true;
                        return (!RetryOnError());
                        break;
                    }

                    prop_query pqWrite;
                    pqWrite.WQueryFloat(g_StringMgr.GetString(m_PropertyName).c_str(), FloatVal);
                    if (pObject->OnProperty(objectManager, pqWrite)) {
                        bRet = true;
                        continue;
                    }
                }
            } break;
            case PROP_TYPE_INT:
            {
                prop_query pqRead;
                int        IntVal = 0;
                pqRead.RQueryInt(g_StringMgr.GetString(m_PropertyName).c_str(), IntVal);
                if (pObject->OnProperty(objectManager, pqRead)) {
                    int& IntMod = m_VarRaw.m_Integer;

                    switch (m_Code) {
                    case PMOD_CODE_ADD:
                        IntVal += IntMod;
                        break;
                    case PMOD_CODE_SUBTRACT:
                        IntVal -= IntMod;
                        break;
                    case PMOD_CODE_SET:
                        IntVal = IntMod;
                        break;
                    default:
                        m_bErrorInExecute = true;
                        return (!RetryOnError());
                        break;
                    }

                    prop_query pqWrite;
                    pqWrite.WQueryInt(g_StringMgr.GetString(m_PropertyName).c_str(), IntVal);
                    if (pObject->OnProperty(objectManager, pqWrite)) {
                        bRet = true;
                        continue;
                    }
                }
            } break;
            case PROP_TYPE_BOOL:
            {
                bool&      BoolValue = m_VarRaw.m_Bool;
                prop_query pqWrite;
                pqWrite.WQueryBool(g_StringMgr.GetString(m_PropertyName).c_str(), BoolValue);
                if (pObject->OnProperty(objectManager, pqWrite)) {
                    bRet = true;
                    continue;
                }
            } break;
            case PROP_TYPE_GUID:
            {
                guid       GuidValue = m_GuidVar.GetGuid();
                prop_query pqWrite;
                pqWrite.WQueryGUID(g_StringMgr.GetString(m_PropertyName).c_str(), GuidValue);
                if (pObject->OnProperty(objectManager, pqWrite)) {
                    bRet = true;
                    continue;
                }
            } break;
            case PROP_TYPE_ENUM:
            {
                if (m_RawString != -1) {
                    prop_query pqWrite;
                    pqWrite.WQueryEnum(g_StringMgr.GetString(m_PropertyName).c_str(), g_StringMgr.GetString(m_RawString).c_str());
                    if (pObject->OnProperty(objectManager, pqWrite)) {
                        bRet = true;
                        continue;
                    }
                }
            } break;
            case PROP_TYPE_BUTTON:
            {
                prop_query pqWrite;
                pqWrite.WQueryButton(g_StringMgr.GetString(m_PropertyName).c_str(), g_StringMgr.GetString(m_PropertyName).c_str());
                if (pObject->OnProperty(objectManager, pqWrite)) {
                    bRet = true;
                    continue;
                }
            } break;
            }
        }

        if (bRet) {
            return true;
        }
    }

    //failure
    m_bErrorInExecute = true;
    return (!RetryOnError());
}

void action_set_property::OnEnumProp(prop_enum& rPropList)
{
    //guid specific fields
    m_ObjectAffecter.OnEnumProp(rPropList, "Object");
    rPropList.PropEnumString("PropTypeS", "", PROP_TYPE_DONT_SHOW);

    bool bShowProp = false;
    if (RequiresObjectType()) {
        rPropList.PropEnumExternal("ObjType", "object_picker\0object_picker", "What kind of object are you planning to modify. This is required for variable guid objects.", PROP_TYPE_MUST_ENUM);

        if (m_ObjectType != -1) {
            bShowProp = true;
        }
    } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
        if (m_ObjectAffecter.GetObjectPtr(objectManager)) {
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
        rPropList.PropEnumEnum("Operation", "Add\0Subtract\0Set To\0", "Options available to this action.", PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumAngle("Angle Op", "Angle value.", 0);
        break;
    case PROP_TYPE_FLOAT:
        rPropList.PropEnumEnum("Operation", "Add\0Subtract\0Set To\0", "Options available to this action.", PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumFloat("Float Op", "Floating point value.", 0);
        break;
    case PROP_TYPE_INT:
        rPropList.PropEnumEnum("Operation", "Add\0Subtract\0Set To\0", "Options available to this action.", PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumInt("Int Op", "Integer value.", 0);
        break;
    case PROP_TYPE_BOOL:
        rPropList.PropEnumBool("Set Bool", "Set this property to this Boolean value.", 0);
        break;
    case PROP_TYPE_GUID:
        // Since this prop was never exposed via PROP_TYPE_EXPOSE, we don't have to
        // worry about breaking any scripting.
        //rPropList.AddGuid   ( "Set Guid",   "Set this property to this Guid value."  );
        m_GuidVar.OnEnumProp(rPropList, "Source");
        break;
    case PROP_TYPE_ENUM:
        GetEnumForProperty(strEnum);
        rPropList.PropEnumEnum("Set Enum", strEnum.c_str(), "Set this property to this Enumeration.", 0);
        break;
    case PROP_TYPE_BUTTON:
        break;
    }

    actions_ex_base::OnEnumProp(rPropList);
}

//=============================================================================

bool action_set_property::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    //guid specific fields
    if (m_ObjectAffecter.OnProperty(rPropQuery, "Object")) {
        return true;
    }

    if (actions_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.IsVar("Property")) {
        if (rPropQuery.IsRead()) {
            if (m_PropertyName >= 0) {
                rPropQuery.SetVarExternal(g_StringMgr.GetString(m_PropertyName).c_str(), 256);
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
                rPropQuery.SetVarExternal(g_StringMgr.GetString(m_ObjectType).c_str(), 256);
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
            case PROP_TYPE_BUTTON:
                rPropQuery.SetVarString("BTN", 256);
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
            } else if (strcmp(rPropQuery.GetVarString(), "BTN") == 0) {
                m_PropertyType = PROP_TYPE_BUTTON;
            }
        }
        return true;
    }

    if (rPropQuery.IsVar("Operation")) {
        if (rPropQuery.IsRead()) {
            switch (m_Code) {
            case PMOD_CODE_ADD:
                rPropQuery.SetVarEnum("Add");
                break;
            case PMOD_CODE_SUBTRACT:
                rPropQuery.SetVarEnum("Subtract");
                break;
            case PMOD_CODE_SET:
                rPropQuery.SetVarEnum("Set To");
                break;
            default:
                rPropQuery.SetVarEnum("INVALID");
                break;
            }

            return true;
        } else {
            const char* pString = rPropQuery.GetVarEnum();

            if (x_stricmp(pString, "Add") == 0) {
                m_Code = PMOD_CODE_ADD;
            } else if (x_stricmp(pString, "Subtract") == 0) {
                m_Code = PMOD_CODE_SUBTRACT;
            } else if (x_stricmp(pString, "Set To") == 0) {
                m_Code = PMOD_CODE_SET;
            }

            return true;
        }
    }

    if (rPropQuery.VarAngle("Angle Op", m_VarRaw.m_Float)) {
        return true;
    }

    if (rPropQuery.VarFloat("Float Op", m_VarRaw.m_Float)) {
        return true;
    }

    if (rPropQuery.VarInt("Int Op", m_VarRaw.m_Integer)) {
        return true;
    }

    if (rPropQuery.VarBool("Set Bool", m_VarRaw.m_Bool)) {
        return true;
    }

    if (m_GuidVar.OnProperty(rPropQuery, "Source")) {
        return true;
    }
    if (rPropQuery.IsVar("Set Guid")) {
        // Handle old guid var
        if (rPropQuery.IsRead()) {
            rPropQuery.SetVarGUID(m_GuidVar.GetGuid());
        } else {
            m_GuidVar.SetStaticGuid(rPropQuery.GetVarGUID());
        }
        return true;
    }

    if (rPropQuery.IsVar("Set Enum")) {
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

//=============================================================================

void action_set_property::GetExternalPropTag(char* pTag)
{
    int CurrentIndex = 0;

    strcpy((char*)&pTag[CurrentIndex], "prop_mod");
    CurrentIndex += strlen("prop_mod");
    pTag[CurrentIndex] = 0;
    CurrentIndex++;

    strcpy((char*)&pTag[CurrentIndex], "prop_mod\\");
    CurrentIndex += strlen("prop_mod\\");

    if (RequiresObjectType()) {
        //variable guid or group object
        if (m_ObjectType != -1) {
            int Len = g_StringMgr.GetString(m_ObjectType).length();
            if (Len > 0) {
                strcpy((char*)&pTag[CurrentIndex], g_StringMgr.GetString(m_ObjectType).c_str());
                CurrentIndex += Len;
                pTag[CurrentIndex] = 0;
                CurrentIndex++;
            }
        }
    } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
        if (m_ObjectAffecter.GetObjectPtr(objectManager)) {
            //static guid
            const char* pTypeDesc = m_ObjectAffecter.GetObjectPtr(objectManager)->GetTypeDesc().GetTypeName();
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

//=============================================================================

void action_set_property::GetEnumForProperty(std::string& strEnum)
{
    if (m_PropertyName >= 0) {
        if (RequiresObjectType()) {
            if (m_ObjectType != -1) {
                guid    ObjGuid = objectManager->CreateObject(g_StringMgr.GetString(m_ObjectType));
                Object* pObj = objectManager->GetObjectByGuid(ObjGuid);

                // Count the number of properties
                prop_enum_counter Counter;
                pObj->OnEnumProp(Counter);

                // Now enumerate the properties
                prop_enum List;
                pObj->OnEnumProp(List);

                // Iterate over the properties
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
                objectManager->DestroyObjectEx(ObjGuid, true);
            }
        } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
            if (m_ObjectAffecter.GetObjectPtr(objectManager)) {
                // Count the number of properties
                prop_enum_counter Counter;
                m_ObjectAffecter.GetObjectPtr(objectManager)->OnEnumProp(Counter);

                // Now enumerate the properties
                prop_enum List;
                m_ObjectAffecter.GetObjectPtr(objectManager)->OnEnumProp(List);

                // Iterate over the properties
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

//=============================================================================

void action_set_property::SetPropertyType(void)
{
    if (m_PropertyName == -1) {
        return;
    }

    if (RequiresObjectType()) {
        if (m_ObjectType != -1) {
            guid      ObjGuid = objectManager->CreateObject(g_StringMgr.GetString(m_ObjectType));
            Object*   pObj = objectManager->GetObjectByGuid(ObjGuid);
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
                objectManager->DestroyObjectEx(ObjGuid, true);
            }
        }
    } else if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
        if (m_ObjectAffecter.GetObjectPtr(objectManager)) {
            prop_enum List;
            m_ObjectAffecter.GetObjectPtr(objectManager)->OnEnumProp(List);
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

//=============================================================================

std::string action_set_property::GetDescription(void)
{
    std::string Info;
    std::string DataVal;

    switch (m_PropertyType & PROP_TYPE_BASIC_MASK) {
    case PROP_TYPE_ANGLE:
        DataVal = std::string(xfs("%g", RAD_TO_DEG(m_VarRaw.m_Float)));
        break;
    case PROP_TYPE_FLOAT:
        DataVal = std::string(xfs("%g", m_VarRaw.m_Float));
        break;
    case PROP_TYPE_INT:
        DataVal = std::string(xfs("%d", m_VarRaw.m_Integer));
        break;
    case PROP_TYPE_BOOL:
        if (m_VarRaw.m_Bool) {
            DataVal = std::string("true");
        } else {
            DataVal = std::string("false");
        }
        break;
    case PROP_TYPE_GUID:
        //DataVal.Set(guid_ToString(m_VarRaw.m_Guid)) ;
        DataVal = std::string(guid_ToString(m_GuidVar.GetGuid()));
        break;
    case PROP_TYPE_ENUM:
        if (m_RawString != -1) {
            DataVal = std::string   (g_StringMgr.GetString(m_RawString));
        } else {
            DataVal = std::string("???");
        }
        break;
    case PROP_TYPE_BUTTON:
        DataVal = std::string("Clicked");
        break;
    }

    if ((m_PropertyName != -1) && !DataVal.empty()) {
        switch (m_Code) {
        case PMOD_CODE_ADD:
            Info = std::string(xfs("Add %s to \"%s\" on %s", DataVal.c_str(), g_StringMgr.GetString(m_PropertyName).c_str(), m_ObjectAffecter.GetObjectInfo(objectManager)));
            break;
        case PMOD_CODE_SUBTRACT:
            Info = std::string(xfs("Subtract %s from \"%s\" on %s", DataVal.c_str(), g_StringMgr.GetString(m_PropertyName).c_str(), m_ObjectAffecter.GetObjectInfo(objectManager)));
            break;
        case PMOD_CODE_SET:
            Info = std::string(xfs("Set \"%s\" to %s on %s", g_StringMgr.GetString(m_PropertyName).c_str(), DataVal.c_str(), m_ObjectAffecter.GetObjectInfo(objectManager)));
            break;
        case INVALID_PMOD_CODES:
            Info = std::string("Set ??? Property");
            break;
        }
    } else {
        Info = std::string("Set Unknown Property");
    }

    return Info;
}

//=============================================================================

bool action_set_property::RequiresObjectType(void)
{
    bool bRet = false;

    if (m_ObjectAffecter.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_GLOBAL_GUID) {
        bRet = true;
    }

    guid gObj = m_ObjectAffecter.GetGuid();
    if (NULL_GUID != gObj) {
        Object* pObj = objectManager->GetObjectByGuid(gObj);
        if (nullptr != pObj) {
            if (pObj->IsKindOf(group::GetRTTI())) {
                bRet = true;
            }
        }
    }

    return bRet;
}

//=============================================================================

int action_set_property::BuildObjectList(Object**& ppObjectArray)
{
    bool bGatherFromGroup = false;

    // We will gather object pointers from a group iff:
    // 1) the source object is indeed a group object
    // 2) the object type is not a group object (indicating a specific object type contained with the group)

    guid gObj = m_ObjectAffecter.GetGuid();
    if (NULL_GUID != gObj) {
        Object* pObj = objectManager->GetObjectByGuid(gObj);
        if (nullptr != pObj) {
            if (pObj->IsKindOf(group::GetRTTI())) {
                // Source object is a group object.
                // Check the manually specified type now.
                if (m_ObjectType != -1) {
                    std::string pTypeName = g_StringMgr.GetString(m_ObjectType);
                    if (x_stricmp(pTypeName.c_str(), "Group") != 0) {
                        // We are referring to the objects within a group
                        bGatherFromGroup = true;

                        group& Group = group::GetSafeType(*pObj);

                        // Rather than iterate twice to count and build, we will
                        // allocate the array large enough for all the children in the group
                        int nSourceObjects = Group.GetNumChildren();

                        ppObjectArray = (Object**)malloc(sizeof(Object*) * nSourceObjects);
                        assert(ppObjectArray);
                        if (nullptr == ppObjectArray) {
                            return 0;
                        }

                        int nOutputObjects = 0;
                        int i;
                        for (i = 0; i < nSourceObjects; i++) {
                            guid gChild = Group.GetChild(i);
                            if (NULL_GUID == gChild) {
                                continue;
                            }

                            Object* pObj = objectManager->GetObjectByGuid(gChild);
                            if (nullptr == pObj) {
                                continue;
                            }

                            ppObjectArray[nOutputObjects] = pObj;
                            nOutputObjects++;
                        }

                        return nOutputObjects;
                    }
                }
            }
        }

        ppObjectArray = (Object**)malloc(sizeof(Object*) * 1);
        assert(ppObjectArray);
        if (nullptr == ppObjectArray) {
            return 0;
        }

        ppObjectArray[0] = pObj;
        return 1;
    }

    return 0;
}
