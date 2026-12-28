
#include "Group.h"
#include "../dataUtil/TextIn.h"

#include "../GlobalDictionary.h"
#include "Actor.h"
#include "triggerEx/TriggerExObject.h"

#include "../xfiles/xfs.h"

class group_desc : public object_desc
{
public:
    group_desc()
        : object_desc(
              Object::TYPE_GROUP,
              "Group",
              "SCRIPT",
              Object::ATTR_NULL,
              FLAGS_GENERIC_EDITOR_CREATE |
                  FLAGS_TARGETS_OBJS |
                  FLAGS_IS_DYNAMIC)
    {
    }

    Object* Create(ObjectManager* om, collision_mgr* cm, ResourceManager*) { return new group(om); }
};

static group_desc s_Group_Desc;

const object_desc& group::GetObjectType()
{
    return s_Group_Desc;
}

const object_desc& group::GetTypeDesc() const
{
    return s_Group_Desc;
}

group::group(ObjectManager* om)
    : Object(om)
{
}

group::~group()
{
}

//=============================================================================

void group::OnEnumProp(prop_enum& List)
{
    Object::OnEnumProp(List);

    List.PropEnumHeader("Group", "Group Object Properties", 0);

    int i;
    int nChildren = m_Child.size();

    List.PropEnumButton("Group\\Refresh", "Refresh the child list", PROP_TYPE_DONT_SHOW | PROP_TYPE_DONT_SAVE | PROP_TYPE_DONT_EXPORT | PROP_TYPE_DONT_SAVE_MEMCARD);

    List.PropEnumButton("Group\\Add Child",
                        "Press the button to add a new target.",
                        PROP_TYPE_MUST_ENUM);

    uint32_t ScriptingProperties = PROP_TYPE_MUST_ENUM |
                                   PROP_TYPE_DONT_SHOW |
                                   PROP_TYPE_DONT_SAVE |
                                   PROP_TYPE_DONT_SAVE_MEMCARD |
                                   PROP_TYPE_DONT_EXPORT |
                                   PROP_TYPE_EXPOSE;
    List.PropEnumGuid("Group\\Insert Child", "", ScriptingProperties);

    List.PropEnumGuid("Group\\Delete Child", "", ScriptingProperties);

    List.PropEnumBool("Group\\Destroy All", "", ScriptingProperties);

    List.PropEnumBool("Group\\Is Empty", "", ScriptingProperties);

    List.PropEnumBool("Group\\Has Living Actors", "", ScriptingProperties);

    List.PropEnumInt("Group\\Child Count", "", ScriptingProperties);

    for (i = 0; i < nChildren; i++) {
        const char* pTypeName = GetObjectName(m_Child[i].m_Object.GetGuid());
        std::string description = "unknown";
        if (m_Child[i].m_Object.GetGuid() != 0) {
            Object* pObject = objectManager->GetObjectByGuid(m_Child[i].m_Object.GetGuid());
            if (pObject) {
                description = pObject->GetTypeDesc().GetTypeName();
            }
        }

        List.PropEnumString(xfs("Group\\Child [%d] - %s", i, pTypeName), description.c_str(), PROP_TYPE_HEADER);
        int iHeader = List.PushPath(xfs("Group\\Child [%d] - %s\\", i, pTypeName));

        m_Child[i].m_Object.OnEnumProp(List, "Object");

        List.PropEnumButton("Remove", "Remove child from group", PROP_TYPE_MUST_ENUM);

        List.PopPath(iHeader);
    }
}

//=============================================================================

bool group::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    // Call base class
    if (Object::OnProperty(objectManager, I)) {
        return true;
    } else if (I.IsVar("Group\\Child Count")) {
        if (I.IsRead()) {
            I.SetVarInt(GetNumChildren());
        }
        return true;
    } else if (I.IsVar("Group\\Has Living Actors")) {
        if (I.IsRead()) {
            I.SetVarBool(HasLivingActors());
        }
        return true;
    } else if (I.IsVar("Group\\Is Empty")) {
        if (I.IsRead()) {
            if (GetNumChildren() == 0) {
                I.SetVarBool(true);
            } else {
                I.SetVarBool(false);
            }
        }
        return true;
    } else if (I.IsVar("Group\\Destroy All")) {
        if (I.IsRead()) {
            I.SetVarBool(false);
        } else {
            DestroyAll();
        }
        return true;
    } else if (I.IsVar("Group\\Insert Child")) {
        if (I.IsRead()) {
            I.SetVarGUID(NULL_GUID);
        } else {
            AddGuid(I.GetVarGUID());
        }
        return true;
    } else if (I.IsVar("Group\\Delete Child")) {
        if (I.IsRead()) {
            I.SetVarGUID(NULL_GUID);
        } else {
            RemoveGuid(I.GetVarGUID());
        }
        return true;
    } else if (I.IsVar("Group\\Refresh")) {
        if (I.IsRead()) {
            I.SetVarButton("Refresh");
        } else {
            ValidateChildren();
        }
        return true;
    } else if (I.IsVar("Group\\Add Child")) {
        if (I.IsRead()) {
            I.SetVarButton("Add Child");
        } else {
            if (m_Child.size() < GROUP_MAX_CHILDREN) {
                m_Child.push_back(child());
                child& C = m_Child.back();
                C.m_Type = Object::TYPE_NULL;
                C.m_Object.SetStaticGuid(NULL_GUID);
            }
        }
        return true;
    } else if (I.IsSimilarPath("Group\\Child")) {
        int i = I.GetIndex(0);
        if (i >= 0) {
            const char* pTypeName = GetObjectName(m_Child[i].m_Object.GetGuid());
            if (I.IsVar(xfs("Group\\Child [] - %s", pTypeName))) {
                if (I.IsRead()) {
                    std::string description = "unknown";

                    if (m_Child[i].m_Object.GetGuid() != 0) {
                        Object* pObject = objectManager->GetObjectByGuid(m_Child[i].m_Object.GetGuid());
                        if (pObject) {

                            description = pObject->GetTypeDesc().GetTypeName();
                        }
                    }
                    I.SetVarString(description.c_str(), 255);
                }
                return true;
            }

            // Can these xfs calls be removed by using push/pop path inside the onproperty function?
            else if (I.IsSimilarPath(xfs("Group\\Child [] - %s\\Object", pTypeName))) {
                int iPath = I.PushPath(xfs("Group\\Child [] - %s\\", pTypeName));
                if (m_Child[i].m_Object.OnProperty(I, "Object")) {
                    if (!I.IsRead()) {
                        // Update object type for all static guids
                        if (m_Child[i].m_Object.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_STATIC_GUID) {
                            m_Child[i].m_Type = Object::TYPE_NULL;
                            guid gObj = m_Child[i].m_Object.GetGuid();
                            if (NULL_GUID != gObj) {
                                Object* pObj = objectManager->GetObjectByGuid(gObj);
                                if (NULL != pObj) {
                                    m_Child[i].m_Type = pObj->GetType();
                                }
                            }
                        }
                    }

                    I.PopPath(iPath);
                    return true;
                }
                I.PopPath(iPath);
            } else if (I.IsVar(xfs("Group\\Child [] - %s\\Remove", pTypeName))) {
                if (I.IsRead()) {
                    I.SetVarButton("Remove");
                } else {
                    m_Child.erase(m_Child.begin() + i);
                }
                return true;
            }
        }
    }

    return false;
}

void group::OnInit()
{
    Object::OnInit();
}

//=============================================================================

const char* group::GetObjectName(guid gObj)
{
    // FOR NOW, I'm removing the name display.  It screws up the property load/save
    // There is also potential for data disconnection if they change the name of an object
    // and then load a lyer with a group in it.   This all came up when I realized
    // that the name of the object has to be known at load time in order for the
    // onProperty call to operate correctly.
    return nullptr;
}

//=============================================================================

void group::ValidateChildren(void)
{
    int  iCur = 0;
    bool bAdvance;

    while (iCur < m_Child.size()) {
        bAdvance = true;

        guid gObj = m_Child[iCur].m_Object.GetGuid();
        if (NULL_GUID != gObj) {
            Object* pObj = objectManager->GetObjectByGuid(gObj);
            if (nullptr == pObj) {
                m_Child.erase(m_Child.begin() + iCur);
                bAdvance = false;
            } else {
                bool bIsGlobal = !!(m_Child[iCur].m_Object.GetObjectCode() == object_affecter::OBJECT_CODE_CHECK_BY_GLOBAL_GUID);

                if (bIsGlobal || (m_Child[iCur].m_Type == Object::TYPE_NULL)) {
                    // Grab the type
                    m_Child[iCur].m_Type = pObj->GetType();
                }
            }
        }

        if (bAdvance) {
            iCur++;
        }
    }
}

//=============================================================================

bool group::AddGuid(guid ChildGuid)
{
    ValidateChildren();

    int  i;
    bool bAdd = true;
    for (i = 0; i < m_Child.size(); i++) {
        if (m_Child[i].m_Object.GetGuid() == ChildGuid) {
            bAdd = false;
            break;
        }
    }
    if (bAdd) {
        if (m_Child.size() == GROUP_MAX_CHILDREN) {
            return false;
        }

        Object* pObj = objectManager->GetObjectByGuid(ChildGuid);
        if (nullptr == pObj) {
            // no object
            return false;
        }
        m_Child.push_back(child());
        child& C = m_Child.back();
        C.m_Object.SetStaticGuid(ChildGuid);
        C.m_Type = pObj->GetType();

        pObj->OnAddedToGroup(GetGuid());
    }
    return true;
}

//=============================================================================

bool group::RemoveGuid(guid ChildGuid)
{
    ValidateChildren();
    int i;
    for (i = 0; i < m_Child.size(); i++) {
        if (m_Child[i].m_Object.GetGuid() == ChildGuid) {
            m_Child.erase(m_Child.begin() + i);
            return true;
        }
    }
    return false;
}

//=============================================================================

bool group::ContainsGuid(guid ChildGuid)
{
    ValidateChildren();
    int i;
    for (i = 0; i < m_Child.size(); i++) {
        if (m_Child[i].m_Object.GetGuid() == ChildGuid) {
            return true;
        }
    }
    return false;
}

//=============================================================================

int group::GetNumChildren(Object::type Type)
{
    ValidateChildren();
    if (Type == Object::TYPE_NULL) {
        return m_Child.size();
    }

    int iCount = 0;
    int i;
    for (i = 0; i < m_Child.size(); i++) {
        if (m_Child[i].m_Type == Type) {
            iCount++;
        }
    }

    return iCount;
}

//=============================================================================

guid group::GetChild(int iChild, Object::type Type)
{
    ValidateChildren();

    if ((iChild < 0) || (iChild > m_Child.size())) {
        return NULL_GUID;
    }

    if (Type == Object::TYPE_NULL) {
        return m_Child[iChild].m_Object.GetGuid();
    }

    int  iCount = 0;
    int  i;
    guid gRet = NULL_GUID;

    for (i = 0; i < m_Child.size(); i++) {
        if (m_Child[i].m_Type == Type) {
            if (iCount == iChild) {
                gRet = m_Child[i].m_Object.GetGuid();
                break;
            }
            iCount++;
        }
    }

    return gRet;
}

//=============================================================================

guid group::GetRandomChild(Object::type Type)
{
    ValidateChildren();

    int Max = GetNumChildren(Type);
    int Idx = x_irand(0, Max - 1);

    return GetChild(Idx, Type);
}

//=============================================================================

void group::OnActivate(bool Flag)
{
    int i;
    for (i = 0; i < m_Child.size(); i++) {
        guid gObj = m_Child[i].m_Object.GetGuid();
        if (NULL_GUID == gObj) {
            continue;
        }

        Object* pObj = objectManager->GetObjectByGuid(gObj);
        if (NULL == pObj) {
            continue;
        }

        pObj->OnActivate(Flag);
    }
}

//=============================================================================

void group::OnPain(const pain& Pain)
{
    int i;
    for (i = 0; i < m_Child.size(); i++) {
        guid gObj = m_Child[i].m_Object.GetGuid();
        if (NULL_GUID == gObj) {
            continue;
        }

        Object* pObj = objectManager->GetObjectByGuid(gObj);
        if (NULL == pObj) {
            continue;
        }

        (const_cast<pain&>(Pain)).SetDirectHitGuid(gObj);

        pObj->OnPain(Pain);
    }
}

//=============================================================================

void group::DestroyAll(void)
{
    int i;
    for (i = 0; i < m_Child.size(); i++) {
        guid gObj = m_Child[i].m_Object.GetGuid();
        if (NULL_GUID == gObj) {
            continue;
        }

        Object* pObj = objectManager->GetObjectByGuid(gObj);
        if (NULL == pObj) {
            continue;
        }

        objectManager->DestroyObject(gObj);
    }
}

//=============================================================================

bool group::HasLivingActors(void)
{
    int nChildren = GetNumChildren();
    int i;
    for (i = 0; i < nChildren; i++) {
        guid gObj = m_Child[i].m_Object.GetGuid();
        if (NULL_GUID == gObj) {
            continue;
        }

        Object* pObj = objectManager->GetObjectByGuid(gObj);
        if (NULL == pObj) {
            continue;
        }

        if (!(pObj->IsKindOf(actor::GetRTTI()))) {
            continue;
        }

        actor& Actor = actor::GetSafeType(*pObj);

        if (Actor.IsAlive()) {
            return true;
        }
    }
    return false;
}
