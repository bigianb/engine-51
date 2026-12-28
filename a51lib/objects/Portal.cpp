#include "Portal.h"
#include "../zoneManager/ZoneManager.h"

#define MAX_PORTAL_DIMENSION 250000

static struct zone_portal_desc : public object_desc
{
    zone_portal_desc()
        : object_desc(
              Object::TYPE_ZONE_PORTAL,
              "Portal",
              "SYSTEM",

              Object::ATTR_EDITOR_TEMP_OBJECT |
                  Object::ATTR_COLLIDABLE |
                  Object::ATTR_COLLISION_PERMEABLE |
                  Object::ATTR_BLOCKS_ALL_PROJECTILES |
                  Object::ATTR_BLOCKS_ALL_ACTORS |
                  Object::ATTR_BLOCKS_RAGDOLL |
                  Object::ATTR_BLOCKS_SMALL_DEBRIS |
                  Object::ATTR_TRANSPARENT |
                  Object::ATTR_SPACIAL_ENTRY |
                  Object::ATTR_RENDERABLE,

              FLAGS_NO_ALLOW_COPY |
                  FLAGS_IS_DYNAMIC)
    {
    }

    virtual Object* Create(ObjectManager* om, collision_mgr*, ResourceManager* rm) { return new zone_portal(om); }

} s_PortalObj_Desc;

const object_desc& zone_portal::GetTypeDesc() const
{
    return s_PortalObj_Desc;
}

const object_desc& zone_portal::GetObjectType()
{
    return s_PortalObj_Desc;
}
zone_portal::zone_portal(ObjectManager* om)
    : Object(om)
{
    m_Zone1 = 0;
    m_Zone2 = 0;
    m_Width = 400.0f;
    m_Height = 400.0f;
    m_SoundOcclusion = 1.0f;
}

//=========================================================================

BBox zone_portal::GetLocalBBox() const
{
    return BBox(Vector3(m_Width / 2, m_Height / 2, 1.0f), Vector3(-m_Width / 2, -m_Height / 2, -1.0f));
}

//=========================================================================

bool zone_portal::IsPortalValid()
{
    if (m_Zone1 == 0) {
        return false;
    }

    if (m_Zone2 == 0) {
        return false;
    }

    return true;
}

void zone_portal::OnEnumProp(prop_enum& List)
{
    Object::OnEnumProp(List);

    List.PropEnumHeader("Portal", "Portal Properties", 0);
    List.PropEnumInt("Portal\\Zone1", "Connection to 1st Zone", PROP_TYPE_DONT_SHOW);
    List.PropEnumInt("Portal\\Zone2", "Connection to 2nd Zone", PROP_TYPE_DONT_SHOW);
    List.PropEnumExternal("Portal\\1st Zone", "Zoning\0Zoning", "Which Zone to connect to...", PROP_TYPE_MUST_ENUM);
    List.PropEnumExternal("Portal\\2nd Zone", "Zoning\0Zoning", "Which Zone to connect to...", PROP_TYPE_MUST_ENUM);
    List.PropEnumFloat("Portal\\Width", "Portal Width.", 0);
    List.PropEnumFloat("Portal\\Height", "Portal Height.", 0);
}

//=============================================================================

bool zone_portal::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if (Object::OnProperty(objectManager, I)) {
    } else if (I.IsVar("Portal\\1st Zone")) {
    } else if (I.IsVar("Portal\\2nd Zone")) {
    } else if (I.IsVar("Portal\\Zone1")) {
        if (I.IsRead()) {
            I.SetVarInt(m_Zone1);
        } else {
            m_Zone1 = I.GetVarInt();
        }
    } else if (I.IsVar("Portal\\Zone2")) {
        if (I.IsRead()) {
            I.SetVarInt(m_Zone2);
        } else {
            m_Zone2 = I.GetVarInt();
        }
    } else if (I.VarFloat("Portal\\Width", m_Width)) {
        if (m_Width > MAX_PORTAL_DIMENSION) {
            m_Width = MAX_PORTAL_DIMENSION;
            return false;
        }

        // This is to force recompute the bbox
        OnMove(GetPosition());
    } else if (I.VarFloat("Portal\\Height", m_Height)) {
        if (m_Height > MAX_PORTAL_DIMENSION) {
            m_Height = MAX_PORTAL_DIMENSION;
            return false;
        }

        // This is to force recompute the bbox
        OnMove(GetPosition());
    } else {
        return false;
    }

    return true;
}
