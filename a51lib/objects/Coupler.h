#pragma once

#include "Object.h"

#define COUPLER_MAX_CHILDREN 4

class coupler : public Object
{
public:
    CREATE_RTTI(coupler, Object, Object)

    coupler(ObjectManager*);
    ~coupler();
    virtual BBox GetLocalBBox() const override { return BBox(Vector3(0, 0, 0), 100); }
    virtual int  GetMaterial() const override { return MAT_TYPE_FLESH; }
    virtual void OnEnumProp(prop_enum& List) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I) override;
    virtual void OnMove(const Vector3& NewPos) override;
    virtual void OnTransform(const Matrix4& L2W) override;

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();

    bool AddChild(guid        ChildGuid,
                  const char* AttachPoint = "BaseObject");
    bool RemoveChild(guid ChildGuid);
    void SnapAttachPoints(guid ChildGuid);
    void UpdateRelative(guid ChildGuid);

    void UpdateAllRelative();

protected:
    virtual void OnInit() override;
    virtual void OnAdvanceLogic(float DeltaTime) override;
    virtual void OnActivate(bool bFlag) override;

protected:
    void UpdateAttachPoints(void);
    void UpdateRelativeData(int iChild);
    void SnapAttachPoints(int iChild);
    int  GetChildIDByGuid(guid ChildGuid);

    void AdvancePhysics(float DeltaTime);

protected:
    struct child
    {
        void Reset();
        void SetAttachPoint(const char* pAttachPoint);

        guid    m_Guid;        // Guid
        int     m_AttachPtID;  // ID of attach point
        Vector3 m_RelativePos; //
        Radian3 m_RelativeRot; //
        int     m_AttachPointString;
        uint8_t m_bAttachPointDirty : 1,
            m_bApplyPosition : 1,
            m_bApplyRotation : 1;
    };

    struct child_phys
    {
        child_phys()
            : m_Mass(5.0f)
            , m_StrutLength(100.0f)
            , m_Dampening(0.98f)
            , m_LastVelocity(0, 0, 0)
        {
            m_RelativeTransform.Identity();
            m_FreeEnd.set(0, 0, 0);
        }

        float   m_Mass;
        float   m_StrutLength; // Dist between Parent AP and bbox center of child
        Vector3 m_FreeEnd;
        Matrix4 m_RelativeTransform;
        float   m_Dampening;
        Vector3 m_LastVelocity;
    };

    int         m_nChild;
    child       m_Child[COUPLER_MAX_CHILDREN];
    child_phys* m_pChildPhys;

    guid    m_ParentGuid; // Guid
    int     m_ParentID;   // ID of attach point
    int     m_ParentAttachPointString;
    Matrix4 m_LastParentL2W;
    uint8_t m_bParentAttachPointDirty : 1,
        m_bChildPhysics : 1,
        m_bFirstTimeThrough : 1;
};
