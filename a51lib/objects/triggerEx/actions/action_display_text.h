#pragma once

#include "../TriggerExActions.h"

class action_display_text : public actions_ex_base
{
public:
    action_display_text(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_DISPLAY_TEXT; }
    virtual const char*     GetTypeInfo() { return "Display the text from the table."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    int  m_TableName;
    int  m_TitleName;
    bool m_Objective;
    bool m_RenderNow;
};
