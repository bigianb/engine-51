#pragma once
#include "Object.h"
#include "../objectManager/ObjectManager.h"
#include "triggerEx/affecters/ObjectAffecter.h"

#include <vector>

#define GROUP_MAX_CHILDREN 100

class group : public Object
{
public:
    CREATE_RTTI(group, Object, Object)

    group(ObjectManager* om);
    virtual ~group();

    virtual BBox GetLocalBBox() const override { return BBox(Vector3(0, 0, 0), 100); }
    virtual int  GetMaterial() const override { return MAT_TYPE_NULL; }
    virtual void OnEnumProp(prop_enum& List) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I) override;

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();

    //=====================================================================
    // PUBLIC INTERNAL FUNCTIONS
    //
    //  AddGuid - returns TRUE if guid was either added, or already existed
    //            returns FALSE if the guid needed to be added, but the group is full
    //
    //  RemoveGuid - returns TRUE if the guid was removed
    //               returns FALSE if the guid was not in the group
    //
    //=====================================================================
public:
    bool AddGuid(guid ChildGuid);
    bool RemoveGuid(guid ChildGuid);
    bool ContainsGuid(guid ChileGuid);

    int  GetNumChildren(Object::type Type = Object::TYPE_NULL);
    guid GetChild(int iChild, Object::type Type = Object::TYPE_NULL);
    guid GetRandomChild(Object::type Type = Object::TYPE_NULL);

    virtual void OnActivate(bool Flag) override;
    virtual void OnPain(const pain& Pain) override; // Tells Object to recieve pain

protected:
    virtual void OnInit() override;

    const char* GetObjectName(guid gObj);
    void        ValidateChildren();
    void        DestroyAll();
    bool        HasLivingActors();

protected:
    struct child
    {
        // A child can be referred to by either a global variable
        // or a static variable
        //
        //  This is the hastily written v1.0, so we'll cache the
        //  Object type in the child struct to make the brute-force
        //  type sensitive inquiries a little less brute.
        //
        object_affecter m_Object;
        Object::type    m_Type;
    };

    std::vector<child> m_Child;
};
