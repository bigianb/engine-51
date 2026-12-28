#include "Coupler.h"
#include "Actor.h"
#include "AnimSurface.h"
#include "../objectManager/ObjectManager.h"
#include "../GlobalDictionary.h"
#include "../xfiles/xfs.h"
#include "../math/Radian3.h"

static struct coupler_desc : public object_desc
{
    coupler_desc()
        : object_desc(
              Object::TYPE_COUPLER,
              "Coupler",
              "SCRIPT",
              Object::ATTR_NEEDS_LOGIC_TIME,
              FLAGS_GENERIC_EDITOR_CREATE |
                  FLAGS_TARGETS_OBJS |
                  FLAGS_IS_DYNAMIC)
    {
        int i;
        i = 1;
    }

    virtual Object* Create(ObjectManager* om, collision_mgr*, ResourceManager* rm) { return new coupler(om); }

    virtual void OnEnumProp(prop_enum& List);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I);

} s_coupler_Desc;

void coupler_desc::OnEnumProp(prop_enum& List)
{
    object_desc::OnEnumProp(List);

    List.PropEnumHeader("Coupler", "Coupler Properties", 0);
    List.PropEnumButton("Coupler\\Update All Couplers", "Updates all relative data for all children of all couplers", 0);
}

bool coupler_desc::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if (object_desc::OnProperty(objectManager, I)) {
        return true;
    } else if (I.IsVar("Coupler\\Update All Couplers")) {
        if (I.IsRead()) {
            I.SetVarButton("Update All Couplers");
        } else {
            if (!objectManager) {
                return false;
            }

            slot_id SlotID = objectManager->GetFirst(Object::TYPE_COUPLER);
            while (SlotID != SLOT_NULL) {
                Object* pObj = objectManager->GetObjectBySlot(SlotID);
                if (!pObj) {
                    continue;
                }

                coupler& Coupler = coupler::GetSafeType(*pObj);
                Coupler.UpdateAllRelative();

                SlotID = objectManager->GetNext(SlotID);
            }
        }

        return true;
    }

    return false;
}

const object_desc& coupler::GetTypeDesc() const
{
    return s_coupler_Desc;
}

const object_desc& coupler::GetObjectType()
{
    return s_coupler_Desc;
}

void coupler::child::Reset()
{
    m_Guid = 0;
    m_AttachPtID = -1;
    m_AttachPointString = -1;
    m_bAttachPointDirty = false;
    m_bApplyPosition = true;
    m_bApplyRotation = true;

    m_RelativePos.Zero();
    m_RelativeRot.Zero();
}

void coupler::child::SetAttachPoint(const char* pAttachPoint)
{
    m_AttachPointString = g_StringMgr.Add(pAttachPoint);
    m_bAttachPointDirty = true;
}

coupler::coupler(ObjectManager* om)
    : Object(om)
{
    m_nChild = 0;

    int i;
    for (i = 0; i < COUPLER_MAX_CHILDREN; i++) {
        m_Child[i].Reset();
    }

    m_ParentGuid = 0;
    m_ParentID = -1;
    m_ParentAttachPointString = -1;
    m_bParentAttachPointDirty = true;
    m_pChildPhys = NULL;
    m_bChildPhysics = false;
    m_bFirstTimeThrough = false;

    m_LastParentL2W.Identity();
}

coupler::~coupler()
{
    if (m_pChildPhys) {
        delete[] m_pChildPhys;
    }
    m_pChildPhys = NULL;
}

void coupler::OnEnumProp(prop_enum& List)
{
    // Call base class
    Object::OnEnumProp(List);

    char* pDestEnum = (char*)malloc(256);
    memset(pDestEnum, 0, 256);
    snprintf(pDestEnum, 256, "attachpnt_picker~attachpnt_picker\\%s", guid_ToString(m_ParentGuid).c_str());
    int i;
    for (i = 0; i < 256; i++) {
        if (pDestEnum[i] == '~') {
            pDestEnum[i] = 0;
        }
    }

    // Add properties
    List.PropEnumHeader("Coupler", "Properties for the coupler object", 0);
    List.PropEnumBool("Coupler\\Active", "Is the coupler active?", PROP_TYPE_EXPOSE);

    List.PropEnumBool("Coupler\\Physics", "Should simple physics be applied to the children?", PROP_TYPE_MUST_ENUM);

    List.PropEnumGuid("Coupler\\Parent Object", "Guid of object to move the target to", PROP_TYPE_EXPOSE | PROP_TYPE_MUST_ENUM);
    List.PropEnumExternal("Coupler\\Parent Attach Point", pDestEnum, "Available attach points on the destination object.", PROP_TYPE_MUST_ENUM);

    List.PropEnumInt("Coupler\\Child Count", "Current number of targets.", PROP_TYPE_DONT_SHOW);

    List.PropEnumButton("Coupler\\Add Child",
                        "Press the button to add a new target.",
                        PROP_TYPE_MUST_ENUM);

    List.PropEnumButton("Coupler\\Update All Relative",
                        "Press the button to lock in the relative placement of all child objects.",
                        PROP_TYPE_MUST_ENUM | PROP_TYPE_EXPOSE);

    List.PropEnumGuid("Coupler\\Set Child 0", "", PROP_TYPE_DONT_SAVE | PROP_TYPE_DONT_SHOW | PROP_TYPE_EXPOSE);
    List.PropEnumGuid("Coupler\\Set Child 1", "", PROP_TYPE_DONT_SAVE | PROP_TYPE_DONT_SHOW | PROP_TYPE_EXPOSE);
    List.PropEnumGuid("Coupler\\Set Child 2", "", PROP_TYPE_DONT_SAVE | PROP_TYPE_DONT_SHOW | PROP_TYPE_EXPOSE);
    List.PropEnumGuid("Coupler\\Set Child 3", "", PROP_TYPE_DONT_SAVE | PROP_TYPE_DONT_SHOW | PROP_TYPE_EXPOSE);

    for (i = 0; i < m_nChild; i++) {
        char* pTargetEnum = (char*)malloc(256);
        memset(pTargetEnum, 0, 256);
        snprintf(pTargetEnum, 256, "attachpnt_picker~attachpnt_picker\\%s", guid_ToString(m_Child[i].m_Guid).c_str());

        int j;
        for (j = 0; j < 256; j++) {
            if (pTargetEnum[j] == '~') {
                pTargetEnum[j] = 0;
            }
        }

        std::string description = "unknown";

        if (m_Child[i].m_Guid != 0) {

            Object* pObject = objectManager->GetObjectByGuid(m_Child[i].m_Guid);
            if (pObject) {
                description = pObject->GetTypeDesc().GetTypeName();
            }
        }
        List.PropEnumString(xfs("Coupler\\Child [%d]", i), description.c_str(), PROP_TYPE_HEADER);

        int iHeader = List.PushPath(xfs("Coupler\\Child [%d]\\", i));

        List.PropEnumGuid("Object", "Guid of object to move", PROP_TYPE_EXPOSE | PROP_TYPE_MUST_ENUM);
        List.PropEnumExternal("Attach Point", pTargetEnum, "Available attach points on the target object.", PROP_TYPE_MUST_ENUM);
        List.PropEnumBool("Apply Position", "Update position as the parent object moves", 0);
        List.PropEnumBool("Apply Rotation", "Update rotation as the parent object rotates", 0);

        //List.PropEnumBool    ("Relative Placement", "true to keep the targets position and orientation relative to the destination attach point.  This must be set before setting the target GUID.  ** See the editor help for detailed information **" );

        List.PropEnumButton("Update Relative",
                            "Press the button to lock in the relative placement of the objects.",
                            PROP_TYPE_MUST_ENUM | PROP_TYPE_EXPOSE);

        List.PropEnumButton("Snap Attach Points",
                            "Press the button to lock in the relative placement of the objects.",
                            PROP_TYPE_MUST_ENUM);

        List.PropEnumVector3("Rel Position", "Relative Position Data.", 0);
        List.PropEnumRotation("Rel Rotation", "Relative Rotation Data.", 0);
        List.PropEnumButton("Remove",
                            "Press the button to remove this target.",
                            PROP_TYPE_MUST_ENUM);

        if (m_bChildPhysics) {
            List.PropEnumFloat("Mass", "Mass of child object", 0);
            List.PropEnumFloat("Dampening", "How fast velocity is lost", 0);

            List.PropEnumFloat("StrutLength", "", PROP_TYPE_DONT_SHOW);
            List.PropEnumVector3("StrutXFormCol1", "", PROP_TYPE_DONT_SHOW);
            List.PropEnumVector3("StrutXFormCol2", "", PROP_TYPE_DONT_SHOW);
            List.PropEnumVector3("StrutXFormCol3", "", PROP_TYPE_DONT_SHOW);
            List.PropEnumVector3("StrutXFormCol4", "", PROP_TYPE_DONT_SHOW);
            List.PropEnumVector3("StrutFreeEnd", "", PROP_TYPE_DONT_SHOW);
        }
        List.PopPath(iHeader);
        free(pTargetEnum);
    }

    free(pDestEnum);
}

bool coupler::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    // Call base class
    if (Object::OnProperty(objectManager, I)) {
        return true;
    }

    // Active?
    if (I.IsVar("Coupler\\Active")) {
        if (I.IsRead()) {
            I.SetVarBool((GetAttrBits() & Object::ATTR_NEEDS_LOGIC_TIME) != 0);
        } else {
            OnActivate(I.GetVarBool());
        }
        return true;
    } else if (I.IsVar("Coupler\\Update All Relative")) {
        if (I.IsRead()) {
            I.SetVarButton("Update All Relative");
        } else {
            UpdateAllRelative();
        }
        return true;
    } else if (I.IsVar("Coupler\\Set Child 0")) {
        if (I.IsRead()) {
            I.SetVarGUID(0);
        } else {
            if (m_nChild > 0) {
                m_Child[0].m_Guid = I.GetVarGUID();
            }
        }
        return true;
    } else if (I.IsVar("Coupler\\Set Child 1")) {
        if (I.IsRead()) {
            I.SetVarGUID(0);
        } else {
            if (m_nChild > 1) {
                m_Child[1].m_Guid = I.GetVarGUID();
            }
        }
        return true;
    } else if (I.IsVar("Coupler\\Set Child 2")) {
        if (I.IsRead()) {
            I.SetVarGUID(0);
        } else {
            if (m_nChild > 2) {
                m_Child[2].m_Guid = I.GetVarGUID();
            }
        }
        return true;
    } else if (I.IsVar("Coupler\\Set Child 3")) {
        if (I.IsRead()) {
            I.SetVarGUID(0);
        } else {
            if (m_nChild > 3) {
                m_Child[3].m_Guid = I.GetVarGUID();
            }
        }
        return true;
    } else if (I.IsVar("Coupler\\Add Child")) {
        if (I.IsRead()) {
            I.SetVarButton("Add Child");
        } else {
            if (m_nChild < COUPLER_MAX_CHILDREN) {
                m_nChild++;
            }
        }
        return true;
    } else if (I.VarInt("Coupler\\Child Count", m_nChild)) {
        return true;
    } else if (I.IsVar("Coupler\\Physics")) {
        if (I.IsRead()) {
            bool B = m_bChildPhysics;
            I.SetVarBool(B);
        } else {
            bool Old = m_bChildPhysics;
            m_bChildPhysics = I.GetVarBool();
            if (Old != m_bChildPhysics) {
                if (m_bChildPhysics) {
                    assert(nullptr == m_pChildPhys);
                    m_pChildPhys = new child_phys[COUPLER_MAX_CHILDREN];
                    assert(m_pChildPhys);
                } else {
                    delete[] m_pChildPhys;
                    m_pChildPhys = NULL;
                }
                UpdateAllRelative();
            }
        }
        return true;
    } else if (I.VarGUID("Coupler\\Parent Object", m_ParentGuid)) {
        m_bParentAttachPointDirty = true;
        UpdateAttachPoints();
        return true;
    } else if (I.IsVar("Coupler\\Parent Attach Point")) {
        if (I.IsRead()) {
            UpdateAttachPoints();

            std::string AP = "";
            if (m_ParentGuid != 0) {
                Object* pObj = objectManager->GetObjectByGuid(m_ParentGuid);
                if (pObj) {
                    AP = pObj->GetAttachPointNameByID(m_ParentID);
                }
            }
            I.SetVarExternal(AP);
        } else {
            m_ParentAttachPointString = g_StringMgr.Add(I.GetVarExternal());
            m_bParentAttachPointDirty = true;
        }
        return true;
    } else if (I.IsSimilarPath("Coupler\\Child")) {
        int i = I.GetIndex(0);
        if (i >= 0 && i < m_nChild) {
            if (I.IsVar("Coupler\\Child []")) {
                if (I.IsRead()) {
                    std::string description = "unknown";

                    if (m_Child[i].m_Guid != 0) {
                        Object* pObject = objectManager->GetObjectByGuid(m_Child[i].m_Guid);
                        if (pObject) {
                            {
                                description = pObject->GetTypeDesc().GetTypeName();
                            }
                        }
                    }
                    I.SetVarString(description, 256);
                }
                return true;
            } else if (I.IsVar("Coupler\\Child []\\Remove")) {
                if (I.IsRead()) {
                    I.SetVarButton("Remove Child");
                } else {
                    int j;
                    for (j = i; j < m_nChild - 1; j++) {
                        m_Child[j] = m_Child[j + 1];
                    }
                    m_nChild--;
                    for (j = m_nChild; j < COUPLER_MAX_CHILDREN; j++) {
                        m_Child[j].Reset();
                    }
                }
                return true;
            } else if (I.IsVar("Coupler\\Child []\\Update Relative")) {
                if (I.IsRead()) {
                    I.SetVarButton("Update Relative");
                } else {
                    UpdateRelativeData(i);
                }
                return true;
            }
            if (I.IsVar("Coupler\\Child []\\Snap Attach Points")) {
                if (I.IsRead()) {
                    I.SetVarButton("Snap Attach Points");
                } else {
                    if (m_nChild < COUPLER_MAX_CHILDREN) {
                        SnapAttachPoints(i);
                    }
                }
                return true;
            }
            if (I.VarGUID("Coupler\\Child []\\Object", m_Child[i].m_Guid)) {
                if (I.IsRead()) {
                } else {
                    // Zeroing out the relative data here is a bad thing.
                    // When blueprints are instantiated, the object gets reset as
                    // part of the guid fixup procedure.  This occurs after the
                    // coupler has been created and the relative data loaded.

                    //m_Child[i].m_RelativePos.Zero();
                    //m_Child[i].m_RelativeRot.Zero();
                }
                return true;
            } else if (I.VarVector3("Coupler\\Child []\\Rel Position", m_Child[i].m_RelativePos)) {
                return true;
            } else if (I.VarRotation("Coupler\\Child []\\Rel Rotation", m_Child[i].m_RelativeRot)) {
                return true;
            } else if (I.IsVar("Coupler\\Child []\\Attach Point")) {
                if (I.IsRead()) {
                    UpdateAttachPoints();

                    std::string AP = "";
                    if (m_Child[i].m_Guid != 0) {
                        Object* pObj = objectManager->GetObjectByGuid(m_Child[i].m_Guid);
                        if (pObj) {
                            AP = pObj->GetAttachPointNameByID(m_Child[i].m_AttachPtID);
                        }
                    }
                    I.SetVarExternal(AP);
                } else {
                    m_Child[i].m_AttachPointString = g_StringMgr.Add(I.GetVarExternal());
                    m_Child[i].m_bAttachPointDirty = true;
                }
                return true;
            } else if (I.IsVar("Coupler\\Child []\\Apply Position")) {
                if (I.IsRead()) {
                    bool B = m_Child[i].m_bApplyPosition;
                    I.SetVarBool(B);
                } else {
                    m_Child[i].m_bApplyPosition = I.GetVarBool();
                }
                return true;
            } else if (I.IsVar("Coupler\\Child []\\Apply Rotation")) {
                if (I.IsRead()) {
                    bool B = m_Child[i].m_bApplyRotation;
                    I.SetVarBool(B);
                } else {
                    m_Child[i].m_bApplyRotation = I.GetVarBool();
                }
                return true;
            } else if (I.IsVar("Coupler\\Child []\\Mass")) {
                if (I.IsRead()) {
                    if (m_bChildPhysics && m_pChildPhys) {
                        I.SetVarFloat(m_pChildPhys[i].m_Mass);
                    } else {
                        I.SetVarFloat(1);
                    }
                } else {
                    if (m_bChildPhysics && m_pChildPhys) {
                        m_pChildPhys[i].m_Mass = I.GetVarFloat();
                    }
                }
                return true;
            } else if (I.IsVar("Coupler\\Child []\\Dampening")) {
                if (I.IsRead()) {
                    if (m_bChildPhysics && m_pChildPhys) {
                        I.SetVarFloat(m_pChildPhys[i].m_Dampening);
                    } else {
                        I.SetVarFloat(1);
                    }
                } else {
                    if (m_bChildPhysics && m_pChildPhys) {
                        m_pChildPhys[i].m_Dampening = I.GetVarFloat();
                    }
                }
                return true;
            } else if (I.IsVar("Coupler\\Child []\\StrutXFormCol1")) {
                if (I.IsRead()) {
                    Vector3 Col, Dummy;
                    if (m_bChildPhysics && m_pChildPhys) {
                        m_pChildPhys[i].m_RelativeTransform.GetColumns(Col, Dummy, Dummy);
                    } else {
                        Col.set(0, 0, 0);
                    }
                    I.SetVarVector3(Col);
                } else {
                    Vector3 Col = I.GetVarVector3();
                    if (m_bChildPhysics && m_pChildPhys) {
                        Vector3 V1, V2, V3;
                        m_pChildPhys[i].m_RelativeTransform.GetColumns(V1, V2, V3);
                        m_pChildPhys[i].m_RelativeTransform.SetColumns(Col, V2, V3);
                    }
                }
            } else if (I.IsVar("Coupler\\Child []\\StrutXFormCol2")) {
                if (I.IsRead()) {
                    Vector3 Col, Dummy;
                    if (m_bChildPhysics && m_pChildPhys) {
                        m_pChildPhys[i].m_RelativeTransform.GetColumns(Dummy, Col, Dummy);
                    } else {
                        Col.set(0, 0, 0);
                    }
                    I.SetVarVector3(Col);
                } else {
                    Vector3 Col = I.GetVarVector3();
                    if (m_bChildPhysics && m_pChildPhys) {
                        Vector3 V1, V2, V3;
                        m_pChildPhys[i].m_RelativeTransform.GetColumns(V1, V2, V3);
                        m_pChildPhys[i].m_RelativeTransform.SetColumns(V1, Col, V3);
                    }
                }
            } else if (I.IsVar("Coupler\\Child []\\StrutXFormCol3")) {
                if (I.IsRead()) {
                    Vector3 Col, Dummy;
                    if (m_bChildPhysics && m_pChildPhys) {
                        m_pChildPhys[i].m_RelativeTransform.GetColumns(Dummy, Dummy, Col);
                    } else {
                        Col.set(0, 0, 0);
                    }
                    I.SetVarVector3(Col);
                } else {
                    Vector3 Col = I.GetVarVector3();
                    if (m_bChildPhysics && m_pChildPhys) {
                        Vector3 V1, V2, V3;
                        m_pChildPhys[i].m_RelativeTransform.GetColumns(V1, V2, V3);
                        m_pChildPhys[i].m_RelativeTransform.SetColumns(V1, V2, Col);
                    }
                }
            } else if (I.IsVar("Coupler\\Child []\\StrutXFormCol4")) {
                if (I.IsRead()) {
                    Vector3 Col;
                    if (m_bChildPhysics && m_pChildPhys) {
                        Col = m_pChildPhys[i].m_RelativeTransform.GetTranslation();
                    } else {
                        Col.set(0, 0, 0);
                    }
                    I.SetVarVector3(Col);
                } else {
                    Vector3 Col = I.GetVarVector3();
                    if (m_bChildPhysics && m_pChildPhys) {
                        m_pChildPhys[i].m_RelativeTransform.SetTranslation(Col);
                    }
                }
            } else if (I.VarVector3("Coupler\\Child []\\StrutFreeEnd", m_pChildPhys[i].m_FreeEnd)) {
                return true;
            } else if (I.VarFloat("Coupler\\Child []\\StrutLength", m_pChildPhys[i].m_StrutLength)) {
                return true;
            }
        }
    }

    return false;
}

void coupler::OnMove(const Vector3& NewPos)
{
    // Call base class
    Object::OnMove(NewPos);
}

void coupler::OnTransform(const Matrix4& L2W)
{
    // Call base class
    Object::OnTransform(L2W);
}


void coupler::OnInit(void)
{
}

void coupler::OnAdvanceLogic(float DeltaTime)
{

    if (m_ParentGuid == 0) {
        return;
    }

    Matrix4 ParentL2W;

    Object* pDestObj = objectManager->GetObjectByGuid(m_ParentGuid);
    if (NULL == pDestObj) {
        return;
    }

    if (m_bParentAttachPointDirty || (m_Child[0].m_bAttachPointDirty) ||
        (m_Child[1].m_bAttachPointDirty) ||
        (m_Child[2].m_bAttachPointDirty) ||
        (m_Child[3].m_bAttachPointDirty)) {
        UpdateAttachPoints();
    }

    if (m_bParentAttachPointDirty) {
        return;
    }

    if (!pDestObj->GetAttachPointData(m_ParentID, ParentL2W)) {
        return;
    }

    Vector3 ParentAP = ParentL2W.GetTranslation();
    Radian3 ParentRot = ParentL2W.GetRotation();
    Vector3 LastParentPos = m_LastParentL2W.GetTranslation();
    Radian3 LastParentRot = m_LastParentL2W.GetRotation();

    float ParentDelta = (LastParentPos - ParentAP).Length();
    float ParentRotDelta = LastParentRot.Difference(ParentRot);

    bool bSleep = false;
    if ((ParentDelta < 0.001f) && (ParentRotDelta < 0.001f)) {
        bSleep = true;
    }

    if (pDestObj->IsKindOf(anim_surface::GetRTTI()) ||
        pDestObj->IsKindOf(actor::GetRTTI())) {
        bSleep = false;
    }

    bool firstTimeFired = false;
    if (bSleep) {
        // The parent has essentially remained stationary.
        // If physics isn't on return.
        // If physics is on, and is at rest, return
        if (m_bChildPhysics && m_pChildPhys) {
            bool bRet = true;
            int   i;
            for (i = 0; i < m_nChild; i++) {
                if (m_pChildPhys[i].m_LastVelocity.LengthSquared() > 0.1f) {
                    bRet = false;
                    break;
                }
            }
            if (bRet) {
                return;
            }
        } else {
            return;
        }
    }

    int     i;
    Matrix4 ChildL2W;

    uint16_t NewZone1 = pDestObj->GetZone1();
    uint16_t NewZone2 = pDestObj->GetZone2();

    for (i = 0; i < m_nChild; i++) {
        if (m_bChildPhysics && m_pChildPhys) {
            AdvancePhysics(DeltaTime);

            Object* pTargetObj = objectManager->GetObjectByGuid(m_Child[i].m_Guid);
            if (NULL == pTargetObj) {
                continue;
            }

            child_phys& P = m_pChildPhys[i];

            Matrix4 ParentL2W_World;

            pDestObj->GetAttachPointData(m_ParentID, ParentL2W_World, Object::ATTACH_USE_WORLDSPACE);

            //Move the child
            Vector3 StrutDelta = ParentL2W_World.GetTranslation() - P.m_FreeEnd;

            Quaternion Q;

            StrutDelta.Normalize();

            Q.Setup(Vector3(0, 1, 0), StrutDelta);

            Matrix4 NewChildL2W = ParentL2W_World;

            NewChildL2W.Rotate(Q);

            NewChildL2W.SetTranslation(P.m_FreeEnd);

            NewChildL2W = NewChildL2W * P.m_RelativeTransform;

            pTargetObj->OnTransform(NewChildL2W);

            if (pTargetObj->IsKindOf(actor::GetRTTI())) {
                if (m_bFirstTimeThrough) {
                    firstTimeFired = true;
                    actor& pTargetActor = actor::GetSafeType(*pTargetObj);
                    pTargetActor.SetZone1(GetZone1());
                    pTargetActor.SetZone2(GetZone2());
                    pTargetActor.InitZoneTracking();
                }
            } else {
                pTargetObj->SetZone1(NewZone1);
                pTargetObj->SetZone2(NewZone2);
            }
        } else {
            if (m_Child[i].m_bAttachPointDirty) {
                continue;
            }

            Object* pTargetObj = objectManager->GetObjectByGuid(m_Child[i].m_Guid);
            if (NULL == pTargetObj) {
                continue;
            }

            if (!pTargetObj->GetAttachPointData(m_Child[i].m_AttachPtID, ChildL2W)) {
                continue;
            }

            ChildL2W.Identity();

            if (m_Child[i].m_bApplyPosition && m_Child[i].m_bApplyRotation) {
                ChildL2W.SetTranslation(m_Child[i].m_RelativePos);
                ChildL2W.SetRotation(m_Child[i].m_RelativeRot);
                ChildL2W = ParentL2W * ChildL2W;
            } else if (m_Child[i].m_bApplyPosition && !m_Child[i].m_bApplyRotation) {
                ChildL2W.SetTranslation(m_Child[i].m_RelativePos);
                ChildL2W = ParentL2W * ChildL2W;

                Radian3 ChildBaseRot = pTargetObj->GetL2W().GetRotation();

                ChildL2W.SetRotation(ChildBaseRot);
            } else if (!m_Child[i].m_bApplyPosition && m_Child[i].m_bApplyRotation) {
                ChildL2W.SetRotation(m_Child[i].m_RelativeRot);
                ChildL2W = ParentL2W * ChildL2W;

                Vector3 ChildBasePos = pTargetObj->GetL2W().GetTranslation();

                ChildL2W.SetTranslation(ChildBasePos);
            } else {
                continue;
            }

            //SH: If things start getting screwed up and matrices begin
            //    coming unglued (ie: non orthonormal), put this line in.
            //    First noticed with the turrets in the alamo level scaling
            //    outside the spatial database boundaries.
            //ChildL2W.Orthogonalize();

            pTargetObj->OnAttachedMove(m_Child[i].m_AttachPtID, ChildL2W);

            if (pTargetObj->IsKindOf(actor::GetRTTI())) {
                if (m_bFirstTimeThrough) {
                    firstTimeFired = true;
                    actor& pTargetActor = actor::GetSafeType(*pTargetObj);
                    pTargetActor.SetZone1(GetZone1());
                    pTargetActor.SetZone2(GetZone2());
                    pTargetActor.InitZoneTracking();
                }
            } else {
                pTargetObj->SetZone1(NewZone1);
                pTargetObj->SetZone2(NewZone2);
            }
        }
    }

    if (firstTimeFired) {
        m_bFirstTimeThrough = false;
    }

    m_LastParentL2W = ParentL2W;
}

void coupler::OnActivate(bool bFlag)
{
    m_bFirstTimeThrough = true;

    Object::OnActivate(bFlag);
}

void coupler::UpdateAttachPoints()
{
    if (m_bParentAttachPointDirty) {
        if (m_ParentGuid != 0) {
            Object* pObj = objectManager->GetObjectByGuid(m_ParentGuid);
            if (pObj && (m_ParentAttachPointString != -1)) {
                m_ParentID = pObj->GetAttachPointIDByName(g_StringMgr.GetString(m_ParentAttachPointString).c_str());
                m_bParentAttachPointDirty = false;

                Matrix4 ParentL2W;
                if (pObj->GetAttachPointData(m_ParentID, ParentL2W, Object::ATTACH_USE_WORLDSPACE)) {
                    m_LastParentL2W = ParentL2W;
                }
            }
        }
    }

    int i;
    for (i = 0; i < m_nChild; i++) {
        if (m_Child[i].m_bAttachPointDirty) {
            if (m_Child[i].m_Guid != 0) {
                Object* pObj = objectManager->GetObjectByGuid(m_Child[i].m_Guid);
                if (pObj) {
                    m_Child[i].m_AttachPtID = pObj->GetAttachPointIDByName(g_StringMgr.GetString(m_Child[i].m_AttachPointString).c_str());
                    m_Child[i].m_bAttachPointDirty = false;
                }
            }
        }
    }
}


void coupler::UpdateRelativeData(int iChild)
{

    if ((iChild < 0) || (iChild >= COUPLER_MAX_CHILDREN)) {
        return;
    }

    UpdateAttachPoints();

    if ((m_ParentGuid != 0) && (m_Child[iChild].m_Guid != 0)) {
        Object* pDestObj = objectManager->GetObjectByGuid(m_ParentGuid);
        Object* pTargetObj = objectManager->GetObjectByGuid(m_Child[iChild].m_Guid);

        if (pDestObj && pTargetObj) {
            Matrix4 ParentL2W, ChildL2W;

            bool bDestOk = pDestObj->GetAttachPointData(m_ParentID, ParentL2W);
            bool bTargetOk = pTargetObj->GetAttachPointData(m_Child[iChild].m_AttachPtID, ChildL2W);

            if (bDestOk && bTargetOk) {
                ParentL2W.InvertRT();

                Matrix4 Res = ParentL2W * ChildL2W;

                m_Child[iChild].m_RelativePos = Res.GetTranslation();
                m_Child[iChild].m_RelativeRot = Res.GetRotation();

                if (m_bChildPhysics && m_pChildPhys) {
                    // Get the strut length
                    pDestObj->GetAttachPointData(m_ParentID, ParentL2W, Object::ATTACH_USE_WORLDSPACE);

                    Vector3 ParentAP = ParentL2W.GetTranslation();
                    BBox    Box = pTargetObj->GetBBox();
                    Vector3 FreeEnd = Box.GetCenter();

                    m_pChildPhys[iChild].m_FreeEnd = FreeEnd;
                    m_pChildPhys[iChild].m_StrutLength = (FreeEnd - ParentAP).Length();
                    m_pChildPhys[iChild].m_LastVelocity.set(0, 0, 0);

                    Vector3 Strut = ParentAP - FreeEnd;

                    Matrix4 StrutL2W;

                    StrutL2W.Identity();

                    Vector3 StrutX, StrutY, StrutZ;
                    StrutY = Strut;
                    StrutY.Normalize();

                    StrutZ = Vector3(1, 0, 0).Cross(StrutY);
                    StrutX = StrutY.Cross(StrutZ);

                    StrutL2W.SetColumns(StrutX, StrutY, StrutZ);
                    StrutL2W.SetTranslation(FreeEnd);

                    StrutL2W.InvertRT();

                    pTargetObj->GetAttachPointData(m_Child[iChild].m_AttachPtID, ChildL2W, Object::ATTACH_USE_WORLDSPACE);

                    m_pChildPhys[iChild].m_RelativeTransform = StrutL2W * ChildL2W;
                }
            }
        }
    }
}

void coupler::SnapAttachPoints(int iChild)
{
    if ((iChild < 0) || (iChild >= COUPLER_MAX_CHILDREN)) {
        return;
    }

    if ((m_ParentGuid != 0) && (m_Child[iChild].m_Guid != 0)) {
        Object* pParentObj = objectManager->GetObjectByGuid(m_ParentGuid);
        Object* pChildObj = objectManager->GetObjectByGuid(m_Child[iChild].m_Guid);

        if (pParentObj && pChildObj) {
            Matrix4 ParentL2W, ChildL2W;

            bool bParentOk = pParentObj->GetAttachPointData(m_ParentID, ParentL2W, Object::ATTACH_USE_WORLDSPACE);
            bool bChildOk = pChildObj->GetAttachPointData(m_Child[iChild].m_AttachPtID, ChildL2W, Object::ATTACH_USE_WORLDSPACE);

            if (bParentOk && bChildOk) {
                Vector3 ParentAPPos = ParentL2W.GetTranslation();
                Vector3 ParentObjPos = pParentObj->GetL2W().GetTranslation();

                // Get the actual L2W
                pParentObj->GetAttachPointData(m_ParentID, ParentL2W);
                pChildObj->GetAttachPointData(m_Child[iChild].m_AttachPtID, ChildL2W);

                ParentL2W.InvertRT();

                Matrix4 Res = ParentL2W * ChildL2W;

                Vector3 ParentDelta = ParentAPPos - ParentObjPos;

                m_Child[iChild].m_RelativePos = ParentDelta;
                m_Child[iChild].m_RelativeRot = Res.GetRotation();
            }
        }
    }
}

bool coupler::AddChild(guid        ChildGuid,
                        const char* AttachPoint)
{
    int iChild = GetChildIDByGuid(ChildGuid);
    if (iChild != -1) {
        m_Child[iChild].SetAttachPoint(AttachPoint);
    } else {
        // No existing child by that guid
        if (m_nChild == COUPLER_MAX_CHILDREN) {
            iChild = -1;
        } else {
            iChild = m_nChild;
            m_Child[iChild].Reset();
            m_Child[iChild].m_Guid = ChildGuid;
            m_Child[iChild].SetAttachPoint(AttachPoint);
            m_nChild++;
        }
    }

    if (iChild != -1) {
        UpdateAttachPoints();
        return true;
    }

    return false;
}

bool coupler::RemoveChild(guid ChildGuid)
{
    int iChild = GetChildIDByGuid(ChildGuid);
    if (iChild == -1) {
        return false;
    }

    int j;
    for (j = iChild; j < m_nChild - 1; j++) {
        m_Child[j] = m_Child[j + 1];
    }
    m_nChild--;
    for (j = m_nChild; j < COUPLER_MAX_CHILDREN; j++) {
        m_Child[j].Reset();
    }

    return true;
}

void coupler::SnapAttachPoints(guid ChildGuid)
{
    int iChild = GetChildIDByGuid(ChildGuid);
    if (iChild != -1) {
        SnapAttachPoints(iChild);
    }
}

void coupler::UpdateRelative(guid ChildGuid)
{
    int iChild = GetChildIDByGuid(ChildGuid);
    if (iChild != -1) {
        UpdateRelativeData(iChild);
    }
}

void coupler::UpdateAllRelative()
{
    int i;
    for (i = 0; i < m_nChild; i++) {
        UpdateRelativeData(i);
    }
}


int coupler::GetChildIDByGuid(guid ChildGuid)
{
    int i;
    for (i = 0; i < m_nChild; i++) {
        if (m_Child[i].m_Guid == ChildGuid) {
            return i;
        }
    }
    return -1;
}


void coupler::AdvancePhysics(float DeltaTime)
{
    if (DeltaTime == 0) {
        return;
    }
    if (m_ParentGuid == 0) {
        return;
    }
    if (NULL == m_pChildPhys) {
        return;
    }

    Matrix4 ParentL2W;

    Object* pDestObj = objectManager->GetObjectByGuid(m_ParentGuid);
    if (NULL == pDestObj) {
        return;
    }

    if (m_bParentAttachPointDirty || (m_Child[0].m_bAttachPointDirty) ||
        (m_Child[1].m_bAttachPointDirty) ||
        (m_Child[2].m_bAttachPointDirty) ||
        (m_Child[3].m_bAttachPointDirty)) {
        UpdateAttachPoints();
    }

    if (m_bParentAttachPointDirty) {
        return;
    }

    if (!pDestObj->GetAttachPointData(m_ParentID, ParentL2W)) {
        return;
    }

    Vector3 ParentAP = ParentL2W.GetTranslation();

    Vector3 ParentDelta = ParentAP - m_LastParentL2W.GetTranslation();
    float   ParentDeltaSpeed;

    if (DeltaTime == 0) {
        ParentDeltaSpeed = 0;
    } else {
        ParentDeltaSpeed = ParentDelta.Length() / DeltaTime;
    }

    if (ParentDeltaSpeed > 5000.0f) {
        // Consider this a disjoint movement.
        // Don't apply normal physics.
        // Treat this as a teleport.
        int i;
        for (i = 0; i < m_nChild; i++) {
            child_phys& P = m_pChildPhys[i];
            child&      C = m_Child[i];

            Object* pChild = objectManager->GetObjectByGuid(C.m_Guid);
            if (NULL == pChild) {
                continue;
            }

            Vector3 Delta = P.m_FreeEnd - m_LastParentL2W.GetTranslation();
            ;

            P.m_FreeEnd = ParentAP + Delta;
        }

        m_LastParentL2W = ParentL2W;

        return;
    }

    m_LastParentL2W = ParentL2W;

    int i;
    for (i = 0; i < m_nChild; i++) {
        child_phys& P = m_pChildPhys[i];
        child&      C = m_Child[i];

        Object* pChild = objectManager->GetObjectByGuid(C.m_Guid);
        if (NULL == pChild) {
            continue;
        }

        P.m_LastVelocity *= (P.m_Dampening * DeltaTime);

        Vector3 OrigFreeEndPos = P.m_FreeEnd;

        // Apply simple forces
        Vector3 G(0, -981, 0);

        G *= (DeltaTime * DeltaTime) * P.m_Mass;

        P.m_FreeEnd += G;
        P.m_FreeEnd += P.m_LastVelocity;

        // Apply constraints
        Vector3 Delta = P.m_FreeEnd - ParentAP;

        Vector3 Correct = Delta;
        Correct.NormalizeAndScale(P.m_StrutLength);

        P.m_FreeEnd = ParentAP + Correct;

        P.m_LastVelocity = P.m_FreeEnd - OrigFreeEndPos;
        P.m_LastVelocity /= DeltaTime;
    }
}
