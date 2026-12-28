#pragma once
#include "../objectManager/ObjectManager.h"

class input_setting : public Object
{
public:
    CREATE_RTTI(input_setting, Object, Object)

    input_setting(ObjectManager* om);
    ~input_setting();

    virtual void OnInit() override;

    virtual BBox GetLocalBBox() const override;
    virtual int  GetMaterial() const override;
    virtual void OnEnumProp(prop_enum& List) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I) override;

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();
};

inline BBox input_setting::GetLocalBBox() const
{
    return BBox(Vector3(0.0f, 0.0f, 0.0f), 50.0f);
}
inline int input_setting::GetMaterial() const
{
    return MAT_TYPE_NULL;
}
