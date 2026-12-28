#pragma once

#include "../TriggerExActions.h"
#include "../affecters/ObjectAffecter.h"

class action_set_property : public actions_ex_base
{
public:
    action_set_property(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_AFFECT_PROPERTY; }
    virtual const char*     GetTypeInfo() { return "Change an exposed property on an object."; }
    virtual std::string     GetDescription();
    int                     GetCode() { return m_Code; }
    std::string             GetPropertyName();
    int                     GetPropertyType() { return m_PropertyType; }
    guid                    GetPropertyGuid() { return m_GuidVar.GetGuid(); }
    guid                    GetObjectAffecterGuid() { return m_ObjectAffecter.GetGuid(); }

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    void GetExternalPropTag(char* pTag);
    void GetEnumForProperty(std::string& strEnum);
    void SetPropertyType();
    bool RequiresObjectType();

    int BuildObjectList(Object**& ppObjectArray);

public:
    enum property_mod_codes
    {
        INVALID_PMOD_CODES = -1,
        PMOD_CODE_ADD,
        PMOD_CODE_SUBTRACT,
        PMOD_CODE_SET,
        PMOD_CODES_END
    };

protected:
    object_affecter m_ObjectAffecter;

    union
    {
        bool  m_Bool;
        float m_Float;
        int   m_Integer;
    } m_VarRaw;

    object_affecter m_GuidVar;
    int             m_RawString;
    int             m_Code; //Action code
    int             m_PropertyName;
    int             m_PropertyType;
    int             m_ObjectType;
};
