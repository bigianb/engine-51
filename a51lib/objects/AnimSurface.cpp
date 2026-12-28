
#include "AnimSurface.h"
#include "../objectManager/ObjectManager.h"
#include "../objectManager/ObjectPtr.h"
#include "../dataUtil/TextIn.h"

#include "../collisionMgr/CollisionMgr.h"
#include "../collisionMgr/PolyCache.h"
#include "../RigidGeomCollision.h"
#include "../render/Render.h"
#include "../EventMgr.h"

#include "../GlobalDictionary.h"
#include "../xfiles/x_plus.h"

std::string g_AnimSurfaceStringList;

#define ANIMSURFACE_DATA_VERSION 100

static struct anim_surface_desc : public object_desc
{
    anim_surface_desc()
        : object_desc(
              Object::TYPE_ANIM_SURFACE,
              "Anim Surface",
              "PROPS",
              Object::ATTR_COLLIDABLE |
                  Object::ATTR_BLOCKS_ALL_PROJECTILES |
                  Object::ATTR_BLOCKS_ALL_ACTORS |
                  Object::ATTR_BLOCKS_RAGDOLL |
                  Object::ATTR_BLOCKS_CHARACTER_LOS |
                  Object::ATTR_BLOCKS_PLAYER_LOS |
                  Object::ATTR_BLOCKS_PAIN_LOS |
                  Object::ATTR_BLOCKS_SMALL_DEBRIS |
                  Object::ATTR_RENDERABLE |
                  Object::ATTR_NEEDS_LOGIC_TIME |
                  Object::ATTR_SPACIAL_ENTRY |
                  Object::ATTR_ACTOR_RIDEABLE,

              FLAGS_GENERIC_EDITOR_CREATE |
                  FLAGS_IS_DYNAMIC |
                  FLAGS_NO_ICON |
                  FLAGS_BURN_VERTEX_LIGHTING)
    {
    }

    Object* Create(ObjectManager* om, collision_mgr* cm, ResourceManager* rm) { return new anim_surface(om, rm); }

} s_AnimSurface_Desc;

const object_desc& anim_surface::GetTypeDesc() const
{
    return s_AnimSurface_Desc;
}

const object_desc& anim_surface::GetObjectType()
{
    return s_AnimSurface_Desc;
}

anim_surface::anim_surface(ObjectManager* om, ResourceManager* rm)
    : play_surface(om, rm), m_AnimPlayer(rm), m_hAudioPackage(rm), m_hAnimGroup(rm)
{
    m_iBackupAnimString = g_StringMgr.Add("None");
}

anim_surface::~anim_surface()
{
}

void anim_surface::UpdateZoneTrack()
{
    g_ZoneMgr.UpdateZoneTracking(*this, m_ZoneTracker, GetPosition());
}

void anim_surface::OnMove(const Vector3& NewPos)
{
    BBox bbox = GetBBox();

    Object::OnMove(NewPos);
    m_AnimPlayer.SetL2W(GetL2W());

    bbox += GetBBox();

    RigidGeom* pRigidGeom = m_Inst.GetRigidGeom();
    if (pRigidGeom && pRigidGeom->collision.numLowClusters > 0) {
        g_PolyCache.InvalidateCells(bbox, GetGuid());
    }

    // Make sure to track the object across zones
    UpdateZoneTrack();
}

void anim_surface::OnTransform(const Matrix4& L2W)
{
    BBox bbox = GetBBox();

    Object::OnTransform(L2W);
    m_AnimPlayer.SetL2W(GetL2W());

    bbox += GetBBox();
    RigidGeom* pRigidGeom = m_Inst.GetRigidGeom();
    if (pRigidGeom && pRigidGeom->collision.numLowClusters > 0) {
        g_PolyCache.InvalidateCells(bbox, GetGuid());
    }

    // Make sure to track the object across zones
    UpdateZoneTrack();
}

bool g_RunAnimSurfaceLogic = true;

void anim_surface::OnAdvanceLogic(float DeltaTime)
{
    if (!g_RunAnimSurfaceLogic) {
        return;
    }

    // Update animation?
    if (m_hAnimGroup.isLoaded()) {

        m_AnimPlayer.Advance(DeltaTime);
        g_EventMgr.HandleSuperEvents(m_AnimPlayer, this);

        //
        // Consider updating polycache
        //
        {
            if ((m_AnimPlayer.GetFrame() != m_AnimPlayer.GetPrevFrame()) ||
                (m_AnimPlayer.GetCycle() != m_AnimPlayer.GetPrevCycle())) {
                RigidGeom* pRigidGeom = m_Inst.GetRigidGeom();
                if (pRigidGeom && pRigidGeom->collision.numLowClusters > 0) {
                    g_PolyCache.InvalidateCells(GetBBox(), GetGuid());
                }
            }
        }
    }

    m_Inst.OnAdvanceLogic(DeltaTime);
}

void anim_surface::OnRender()
{
    RigidGeom* pRigidGeom = m_Inst.GetRigidGeom();

    if (pRigidGeom && (m_hAnimGroup.isLoaded() == true)) {
        // Compute bones
        const Matrix4* pBone = GetBoneL2Ws();
        if (!pBone) {
            return;
        }

        uint32_t Flags = (GetFlagBits() & Object::FLAG_CHECK_PLANES) ? render::CLIPPED : 0;

        m_Inst.Render(pBone, Flags | GetRenderMode());
    }
}

void anim_surface::OnColCheck()
{

    // Compute the bone matrices, then let the play_surface code handle it.

    if (m_Inst.GetRigidGeom() && (m_hAnimGroup.isLoaded() == true)) {
        // Compute bones
        const Matrix4* pBone = GetBoneL2Ws();
        if (!pBone) {
            return;
        }
        play_surface::DoColCheck(pBone);
    } else {
        g_CollisionMgr.StartApply(GetGuid());
        g_CollisionMgr.ApplyAABBox(GetBBox());
        g_CollisionMgr.EndApply();
    }
}

void anim_surface::OnPolyCacheGather()
{
    RigidGeom_GatherToPolyCache(GetGuid(),
                                GetBBox(),
                                m_Inst.GetLODMask(0xFFFF),
                                GetBoneL2Ws(),
                                m_Inst.GetRigidGeom());
}

const Matrix4* anim_surface::GetBoneL2Ws()
{
    return m_AnimPlayer.GetBoneL2Ws();
}

void anim_surface::OnEnumProp(prop_enum& List)
{
    play_surface::OnEnumProp(List);

    List.PropEnumExternal("RenderInst\\Anim", "Resource\0anim\0", "Resource File", PROP_TYPE_MUST_ENUM);

    List.PropEnumHeader("AnimSurface", "This is the properties that are unique for the anim surface", 0);

    List.PropEnumExternal("AnimSurface\\Audio Package", "Resource\0audiopkg\0", "The audio package associated with this anim surface.", 0);

    List.PropEnumBool("AnimSurface\\IsAnimDone", "Tells the system wether the animation is done playing or not", PROP_TYPE_EXPOSE | PROP_TYPE_READ_ONLY);
    List.PropEnumFloat("AnimSurface\\FrameCount", "Frame the current animation is on", PROP_TYPE_EXPOSE | PROP_TYPE_READ_ONLY | PROP_TYPE_DONT_SHOW);

    List.PropEnumBool("AnimSurface\\IsActive", "Tells whether an object is active or not. If you turn this off after loading the object will be not active. You can activate or deactivate an object any time.", PROP_TYPE_EXPOSE);

    if (m_hAnimGroup.getPointer()) {
        //
        // TODO: HACK: We need a better way to do this in the future
        //
        AnimGroup* pAnimGroup = m_hAnimGroup.getPointer();

        g_AnimSurfaceStringList = "";

        int i;
        for (i = 0; i < pAnimGroup->GetNAnims(); i++) {
            const AnimInfo& AnimInfo = pAnimGroup->GetAnimInfo(i);

            g_AnimSurfaceStringList += AnimInfo.GetName();
            g_AnimSurfaceStringList += "~";
        }

        for (i = 0; g_AnimSurfaceStringList[i]; i++) {
            if (g_AnimSurfaceStringList[i] == '~') {
                g_AnimSurfaceStringList[i] = 0;
            }
        }

        List.PropEnumEnum("AnimSurface\\PlayAnim", g_AnimSurfaceStringList.c_str(), "Only for triggers. Select an animation what you want the object to play", PROP_TYPE_EXPOSE);
    } else {
        List.PropEnumEnum("AnimSurface\\PlayAnim", "\0\0", "Only for triggers. Select an animation what you want the object to play", PROP_TYPE_EXPOSE);
    }
}

//=============================================================================

bool anim_surface::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if (play_surface::OnProperty(objectManager, I)) {
        // Iniitialize the tracker
        if (I.IsVar("Base\\Position")) {
            g_ZoneMgr.InitZoneTracking(*this, m_ZoneTracker);
        }

        return (true);
    }

    if (I.IsVar("RenderInst\\Anim")) {
        if (I.IsRead()) {
            I.SetVarExternal(m_hAnimGroup.getName());
        } else {
            // Get the FileName
            const char* pString = I.GetVarExternal();
            if (pString[0]) {
                m_hAnimGroup.setName(pString);
                AnimGroup* pAnimGroup = m_hAnimGroup.getPointer();

                if (pAnimGroup) {
                    m_AnimPlayer.SetAnimGroup(m_hAnimGroup);
                    m_AnimPlayer.SetAnim(0, true);
                }
            }
        }
        return (true);
    }

    if (I.IsVar("AnimSurface\\Audio Package")) {
        if (I.IsRead()) {
            I.SetVarExternal(m_hAudioPackage.getName());
        } else {
            // Get the FileName
            const char* pString = I.GetVarExternal();

            if (pString[0]) {
                if (std::string(pString) == "<null>") {
                    m_hAudioPackage.setName("");
                } else {
                    m_hAudioPackage.setName(pString);

                    // Load the audio package.
                    if (m_hAudioPackage.isLoaded() == false) {
                        m_hAudioPackage.getPointer();
                    }
                }
            }
        }
        return (true);
    }

    if (I.IsVar("AnimSurface\\PlayAnim")) {
        if (I.IsRead()) {
            if (m_hAnimGroup.getPointer()) {
                AnimGroup* pAnimGroup = m_hAnimGroup.getPointer();

                int Index = m_AnimPlayer.GetAnimIndex();
                if (Index != -1) {
                    I.SetVarEnum(pAnimGroup->GetAnimInfo(Index).GetName());
                } else {
                    I.SetVarEnum(g_StringMgr.GetString(m_iBackupAnimString));
                }
            } else {
                I.SetVarEnum(g_StringMgr.GetString(m_iBackupAnimString));
            }
        } else {
            if (m_hAnimGroup.getPointer()) {
                int Index = m_AnimPlayer.GetAnimIndex(I.GetVarEnum());
                if (Index != -1) {
                    m_iBackupAnimString = g_StringMgr.Add(I.GetVarEnum());
                    m_AnimPlayer.SetSimpleAnim(Index);
                }
                /*
                else
                {
                    LOG_ERROR( "GAMEPLAY", "No animation found with name (%s) in anim group (%s)",
                        I.GetVarEnum(), m_hAnimGroup.getName() );
                }*/
            } else {
                m_iBackupAnimString = g_StringMgr.Add(I.GetVarEnum());
            }
        }

        return true;
    }

    if (I.IsVar("AnimSurface\\IsAnimDone")) {
        if (I.IsRead()) {
            I.SetVarBool(m_AnimPlayer.IsAtEnd());
        } else {
            assert(false);
        }

        return true;
    }

    if (I.IsVar("AnimSurface\\FrameCount")) {
        if (I.IsRead()) {
            I.SetVarFloat(m_AnimPlayer.GetFrame());
        } else {
            assert(false);
        }

        return true;
    }

    if (I.IsVar("AnimSurface\\IsActive")) {
        if (I.IsRead()) {
            I.SetVarBool(IsActive());
        } else {
            OnActivate(I.GetVarBool());
        }

        return true;
    }

    return (false);
}

void anim_surface::GetBoneL2W(int iBone, Matrix4& L2W)
{
    const Matrix4* pBone = GetBoneL2Ws();

    if (pBone) {
        L2W = pBone[iBone];
    } else {
        L2W.Identity();
    }
}

BBox anim_surface::GetLocalBBox() const
{
    if (m_hAnimGroup.getPointer()) {
        return m_hAnimGroup.getPointer()->GetBBox();
    } else {
        return play_surface::GetLocalBBox();
    }
}

void anim_surface::EnumAttachPoints(std::string& String) const
{
    String = "BaseObject~";

    int i;

    if (m_hAnimGroup.isLoaded()) {
        const AnimGroup* pGroup = m_hAnimGroup.getPointer();
        if (NULL != pGroup) {
            int nBones = pGroup->GetNBones();

            for (i = 0; i < nBones; i++) {
                const AnimBone& Bone = pGroup->GetBone(i);

                String += Bone.name;
                String += "~";
            }
        }
    }

    for (i = 0; String[i]; i++) {
        if (String[i] == '~') {
            String[i] = 0;
        }
    }
}

int anim_surface::GetAttachPointIDByName(const char* pName) const
{
    if (x_stricmp(pName, "BaseObject") == 0) {
        return 0;
    }

    if (m_hAnimGroup.isLoaded()) {
        const AnimGroup* pGroup = m_hAnimGroup.getPointer();
        if (NULL != pGroup) {
            int nBones = pGroup->GetNBones();
            int i;
            for (i = 0; i < nBones; i++) {
                const AnimBone& Bone = pGroup->GetBone(i);

                if (x_stricmp(pName, Bone.name.c_str()) == 0) {
                    return i + 1;
                }
            }
        }
    }

    return -1;
}

std::string anim_surface::GetAttachPointNameByID(int iAttachPt) const
{
    if (iAttachPt == 0) {
        return std::string("BaseObject");
    }

    if (m_hAnimGroup.isLoaded()) {
        const AnimGroup* pGroup = m_hAnimGroup.getPointer();
        if (NULL != pGroup) {
            // Decrement by one to bring it into the range [0,nbones)
            iAttachPt -= 1;
            int nBones = pGroup->GetNBones();
            if ((iAttachPt >= 0) &&
                (iAttachPt < nBones)) {
                const AnimBone& Bone = pGroup->GetBone(iAttachPt);

                return Bone.name;
            }
        }
    }

    return std::string("INVALID\0");
}

void anim_surface::OnAttachedMove(int            iAttachPt,
                                  const Matrix4& L2W)
{
    if (iAttachPt == 0) {
        OnTransform(L2W);
    } else if (m_hAnimGroup.isLoaded()) {
        const AnimGroup* pGroup = m_hAnimGroup.getPointer();
        if (NULL != pGroup) {
            // Decrement by one to bring it into the range [0,nbones)
            iAttachPt -= 1;
            int nBones = pGroup->GetNBones();
            if ((iAttachPt >= 0) &&
                (iAttachPt < nBones)) {
                const Matrix4* pTempL2W = m_AnimPlayer.GetBoneL2W(iAttachPt);
                if (pTempL2W) {
                    Matrix4 BoneL2W = *pTempL2W;
                    BoneL2W.PreTranslate(m_AnimPlayer.GetBoneBindPosition(iAttachPt));

                    Vector3 BonePos = BoneL2W.GetTranslation();
                    BonePos -= GetPosition();

                    Matrix4 NewL2W = L2W;
                    NewL2W.Translate(-BonePos);

                    OnTransform(NewL2W);
                }
            }
        }
    }
}

bool anim_surface::GetAttachPointData(int      iAttachPt,
                                      Matrix4& L2W,
                                      uint32_t Flags)
{
    if (iAttachPt == 0) {
        L2W = GetL2W();
        return true;
    }

    if (m_hAnimGroup.isLoaded()) {
        const AnimGroup* pGroup = m_hAnimGroup.getPointer();
        if (NULL != pGroup) {
            // Decrement by one to bring it into the range [0,nbones)
            iAttachPt -= 1;
            int nBones = pGroup->GetNBones();
            if ((iAttachPt >= 0) &&
                (iAttachPt < nBones)) {
                const Matrix4* pL2W = m_AnimPlayer.GetBoneL2W(iAttachPt, true);

                if (NULL != pL2W) {
                    L2W = *pL2W;
                } else {
                    L2W.Identity();
                }

                if (Flags & ATTACH_USE_WORLDSPACE) {
                    L2W.PreTranslate(m_AnimPlayer.GetBoneBindPosition(iAttachPt));
                }

                return true;
            }
        }
    }

    return false;
}

void anim_surface::OnEvent(const event&)
{
}
