#include "Tracker.h"
#include "../objectManager/ObjectManager.h"
#include "../objectManager/ObjectPtr.h"
#include "../xfiles/x_plus.h"

static struct tracker_desc : public object_desc
{
    tracker_desc(void)
        : object_desc(
              Object::TYPE_TRACKER,
              "Tracker",
              "SCRIPT",
              Object::ATTR_NEEDS_LOGIC_TIME,

              FLAGS_GENERIC_EDITOR_CREATE | FLAGS_TARGETS_OBJS |
                  FLAGS_IS_DYNAMIC)
    {
    }

    virtual Object* Create(ObjectManager* om, collision_mgr*, ResourceManager* rm) { return new tracker(om); }

} s_tracker_Desc;

const object_desc& tracker::GetTypeDesc() const
{
    return s_tracker_Desc;
}

const object_desc& tracker::GetObjectType()
{
    return s_tracker_Desc;
}

tracker::tracker(ObjectManager* om)
    : Object(om)
{
    // Init playback
    m_PlayType = PLAY_TYPE_PING_PONG;
    m_PrevTime = 0.0f;
    m_Time = 0.0f;
    m_Speed = 1.0f;
    m_Direction = 1.0f;
    m_PathGuid = 0;
    m_CurrentKey.SetDefaults();
    m_SizeMult = 1.0f;
}

BBox tracker::GetLocalBBox() const
{
    return BBox(Vector3(0, 0, 0), 100 * m_SizeMult);
}

void tracker::OnEnumProp(prop_enum& List)
{
    // Call base class
    Object::OnEnumProp(List);

    // Add properties
    List.PropEnumHeader("Tracker", "Properties for the tracker object", 0);
    List.PropEnumBool("Tracker\\Active", "Does this tracker start active (ie.moving?)", PROP_TYPE_EXPOSE);
    List.PropEnumGuid("Tracker\\PathGuid", "Guid of path to track", PROP_TYPE_EXPOSE);
    List.PropEnumEnum("Tracker\\PlayType", "ONCE\0LOOP\0PING_PONG\0", "Playback type.", PROP_TYPE_EXPOSE);
    List.PropEnumFloat("Tracker\\Time", "Time along path.", PROP_TYPE_EXPOSE);
    List.PropEnumFloat("Tracker\\Speed", "Speed along path. 1 = normal.", PROP_TYPE_EXPOSE);
    List.PropEnumEnum("Tracker\\Direction", "FORWARDS\0BACKWARDS\0", "Direction along the path.", PROP_TYPE_EXPOSE);
    List.PropEnumFloat("Tracker\\SizeMult", "Increases BBox Size to encompass attached objects. This can be used to help move large coupled objects through zones properly", 0);
}

bool tracker::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    // Call base class
    if (Object::OnProperty(objectManager, I)) {
        // Initialize the zone tracker
        if (I.IsVar("Base\\Position")) {
            g_ZoneMgr.InitZoneTracking(*this, m_ZoneTracker);
        }

        return true;
    }

    // Active?
    if (I.IsVar("Tracker\\Active")) {
        if (I.IsRead()) {
            I.SetVarBool((GetAttrBits() & Object::ATTR_NEEDS_LOGIC_TIME) != 0);
        } else {
            OnActivate(I.GetVarBool());
        }
        return true;
    }

    // Path guid?
    if (I.VarGUID("Tracker\\PathGuid", m_PathGuid)) {
        return true;
    }

    // Play type?
    if (I.IsVar("Tracker\\PlayType")) {
        if (I.IsRead()) {
            switch (m_PlayType) {
            case PLAY_TYPE_ONCE:
                I.SetVarEnum("ONCE");
                break;
            case PLAY_TYPE_LOOP:
                I.SetVarEnum("LOOP");
                break;
            case PLAY_TYPE_PING_PONG:
                I.SetVarEnum("PING_PONG");
                break;
            }
        } else {
            if (!x_stricmp(I.GetVarEnum(), "ONCE")) {
                m_PlayType = PLAY_TYPE_ONCE;
            } else if (!x_stricmp(I.GetVarEnum(), "LOOP")) {
                m_PlayType = PLAY_TYPE_LOOP;
            } else if (!x_stricmp(I.GetVarEnum(), "PING_PONG")) {
                m_PlayType = PLAY_TYPE_PING_PONG;
            }
        }
        return true;
    }

    // Time?
    if (I.VarFloat("Tracker\\Time", m_Time, 0.0f, FLT_MAX)) {
        // Update previous time also
        m_PrevTime = m_Time;

        // Update position if user has entered a value
        if (I.IsRead() == false) {
            OnAdvanceLogic(0);
        }

        return true;
    }

    // Speed?
    if (I.VarFloat("Tracker\\Speed", m_Speed, 0.0f, 100.0f)) {
        return true;
    }

    // Direction?
    if (I.IsVar("Tracker\\Direction")) {
        if (I.IsRead()) {
            if (m_Direction > 0) {
                I.SetVarEnum("FORWARDS");
            } else {
                I.SetVarEnum("BACKWARDS");
            }
        } else {
            if (!x_stricmp(I.GetVarEnum(), "FORWARDS")) {
                m_Direction = 1.0f;
            } else if (!x_stricmp(I.GetVarEnum(), "BACKWARDS")) {
                m_Direction = -1.0f;
            } else {
                m_Direction = 1.0f;
            }
        }
        return true;
    }

    if (I.VarFloat("Tracker\\SizeMult", m_SizeMult, 0.1f, 100.0f)) {
        if (!I.IsRead()) {
            OnTransform(GetL2W());
        }
        return true;
    }

    return false;
}

void tracker::OnMove(const Vector3& NewPos)
{
    // Call base class
    Object::OnMove(NewPos);

    // Update zone tracking
    g_ZoneMgr.UpdateZoneTracking(*this, m_ZoneTracker, NewPos);
}

void tracker::OnTransform(const Matrix4& L2W)
{
    // Call base class
    Object::OnTransform(L2W);

    // Update zone tracking
    g_ZoneMgr.UpdateZoneTracking(*this, m_ZoneTracker, L2W.GetTranslation());
}

void tracker::OnInit()
{
}

void tracker::OnAdvanceLogic(float DeltaTime)
{
    // Keep previous time
    m_PrevTime = m_Time;

    //
    bool bUsePathZones = false;

    // Get path
    object_ptr<path> pPath(m_PathGuid, objectManager);
    if (pPath && pPath->IsPathOn()) {
        // Lookup total time
        float TotalTime = pPath->GetTotalTime(false);

        // Update tracker time
        m_Time += DeltaTime * m_Direction * m_Speed;
        if (m_Time < 0) {
            switch (m_PlayType) {
            default:
                assert(false); // (0, "Add new type!") ;

            case PLAY_TYPE_ONCE:
                m_Time = 0.0f;
                break;

            case PLAY_TYPE_LOOP:

                // Send events for last key
                m_Time = 0;
                Update(true);

                // If we were deactivated - bail!
                if (!IsActive()) {
                    return;
                }

                // Now put to end
                m_PrevTime = TotalTime;
                m_Time += TotalTime;
                break;

            case PLAY_TYPE_PING_PONG:
                m_Time = 0;
                m_Direction *= -1.0f;
                break;
            }
        } else if (m_Time > TotalTime) {
            switch (m_PlayType) {
            default:
                assert(false); // ASSERTS(0, "Add new type!") ;

            case PLAY_TYPE_ONCE:
                m_Time = TotalTime;
                break;

            case PLAY_TYPE_LOOP:

                // Send events for last key
                m_Time = TotalTime;
                Update(true);

                // If we were deactivated - bail!
                if (!IsActive()) {
                    return;
                }

                // Now put to start
                m_PrevTime = 0;
                m_Time -= TotalTime;

                // Just in case we have passed through any portals,
                // copy the zone info from the parent path
                bUsePathZones = true;
                break;

            case PLAY_TYPE_PING_PONG:
                m_Time = TotalTime;
                m_Direction *= -1.0f;
                break;
            }
        }
    }

    // Make sure position is up to date
    Update(true);

    if (bUsePathZones) {
        SetZone1(pPath->GetZone1());
        SetZone2(pPath->GetZone2());

        m_ZoneTracker.SetMainZone((uint8_t)GetZone1());
    }
}

void tracker::OnActivate(bool bFlag)
{
    // Call base class
    Object::OnActivate(bFlag);
}

void tracker::Update(bool bSendKeyEvents)
{
    // Get path
    object_ptr<path> pPath(m_PathGuid, objectManager);
    if (pPath) {
        // Make sure the path is on
        if (!pPath->IsPathOn()) {
            return;
        }

        // Lookup current key
        if (bSendKeyEvents) {
            pPath->GetInterpKey(m_PrevTime, m_Time, m_CurrentKey);
        } else {
            pPath->GetInterpKey(m_Time, m_Time, m_CurrentKey);
        }

        // Update position and rotation?
        if (pPath->GetFlags() & path::FLAG_KEY_ROTATION) {
            // Constructor new L2W
            Matrix4 L2W;
            L2W.Identity();
            L2W.SetTranslation(m_CurrentKey.m_Position);
            L2W.SetRotation(m_CurrentKey.m_Rotation);
            OnTransform(L2W);
        } else {
            // Just update position
            OnMove(m_CurrentKey.m_Position);
        }

        // Send key events?
        if (bSendKeyEvents) {
            // Object events?
            if (pPath->GetFlags() & path::FLAG_KEY_OBJECT_GUID) {
                // Does key have an object?
                object_ptr<Object> pObject(m_CurrentKey.m_ObjectGuid, objectManager);
                if (pObject) {
                    // Activate the object?
                    if (m_CurrentKey.m_Flags & path::key::FLAG_ACTIVATE_OBJECT) {
                        pObject->OnActivate(true);
                    }

                    // De-activate the object?
                    if (m_CurrentKey.m_Flags & path::key::FLAG_DEACTIVATE_OBJECT) {
                        pObject->OnActivate(false);
                    }
                }
            }

            // Deactivate tracker?
            if (m_CurrentKey.m_Flags & path::key::FLAG_DEACTIVATE_TRACKER) {
                OnActivate(false);
            }
        }
    } else {
        // Attached to an object?
        object_ptr<Object> pObject(m_PathGuid, objectManager);
        if (pObject) {
            m_CurrentKey.m_Position = pObject->GetPosition();
            m_CurrentKey.m_Rotation.Setup(pObject->GetL2W());
            OnTransform(pObject->GetL2W());
        }
    }
}

path* tracker::GetPath()
{
    // Get path
    object_ptr<path> pPath(m_PathGuid, objectManager);
    return pPath.m_pObject;
}

bool tracker::IsEditorSelected()
{
    // Is this object selected?
    if (GetAttrBits() & (Object::ATTR_EDITOR_SELECTED | Object::ATTR_EDITOR_PLACEMENT_OBJECT)) {
        return true;
    }

    // Attached to an object?
    object_ptr<path> pObject(m_PathGuid, objectManager);
    if (pObject) {
        // Is path selected?
        if (pObject->GetAttrBits() & (Object::ATTR_EDITOR_SELECTED | Object::ATTR_EDITOR_PLACEMENT_OBJECT)) {
            return true;
        }
    }

    // Not selected
    return false;
}

void tracker::SetTime(float Time)
{
    m_PrevTime = m_Time = Time;
    OnAdvanceLogic(0);
}

void tracker::SetDirection(float Direction)
{
    if (Direction < 0) {
        Direction = -1;
    } else {
        Direction = 1;
    }

    m_Direction = Direction;
}

float tracker::GetTime()
{
    return m_Time;
}

void tracker::SetPath(guid gPath)
{
    m_PathGuid = gPath;
}
