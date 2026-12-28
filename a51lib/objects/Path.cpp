#include "Path.h"
#include "../objectManager/ObjectManager.h"
#include "../xfiles/xfs.h"
#include "../xfiles/x_plus.h"

#define KEY_RADIUS 20
#define PATH_RADIUS 50
#define JUST_AHEAD_TIME (0.05f)

static struct path_desc : public object_desc
{
    path_desc()
        : object_desc(
              Object::TYPE_PATH,
              "Path",
              "SCRIPT",
              0, // Doesn't have to do anything during game
              FLAGS_GENERIC_EDITOR_CREATE |
                  FLAGS_NO_ICON |
                  FLAGS_TARGETS_OBJS |
                  FLAGS_IS_DYNAMIC)
    {
        m_SegmentDensityMultiplier = 10;
    }

    virtual Object* Create(ObjectManager* om, collision_mgr*, ResourceManager* rm) { return new path(om, rm); }

    virtual void OnEnumProp(prop_enum& List);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I);

    int GetSegmentDensityMultiplier() const
    {
        // This whole segment density thing is just a stopgap.
        // The editor runs incredibly slowly with long/large paths.
        // The path rendering should probably be doing a fixed distance step
        // along the spline, or a delta-error base subdivision...
        return m_SegmentDensityMultiplier;
    }

public:
    int m_SegmentDensityMultiplier;

} s_path_Desc;


const object_desc& path::GetTypeDesc() const
{
    return s_path_Desc;
}

const object_desc& path::GetObjectType()
{
    return s_path_Desc;
}

void path_desc::OnEnumProp(prop_enum& List)
{
    object_desc::OnEnumProp(List);

    List.PropEnumHeader("Path", "Editor Path Properties", 0);
    List.PropEnumInt("Path\\Segment Density", "Larger number shows more detail on the path in editor", 0);
}

bool path_desc::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if (object_desc::OnProperty(objectManager, I)) {
    } else if (I.VarInt("Path\\Segment Density", m_SegmentDensityMultiplier)) {
        return true;
    } else {
        return false;
    }

    return true;
}

// A simple function to set/get a flag bit property
static void OnPropertyVarBool(prop_query& I, uint32_t& Flags, uint32_t FlagMask)
{
    // Setting up UI?
    if (I.IsRead()) {
        I.SetVarBool((Flags & FlagMask) != 0);
    } else {
        // Clear flag
        Flags &= ~FlagMask;

        // Set flag bits?
        if (I.GetVarBool()) {
            Flags |= FlagMask;
        }
    }
}

// Returns spline position
static Vector3 GetSplinePos(const Vector3& P0,
                            const Vector3& V0,
                            const Vector3& P1,
                            const Vector3& V1,
                            float          T)
{
    // Compute time powers
    float T2 = T * T;
    float T3 = T2 * T;
    float T3x2 = T3 * 2;
    float T2x3 = T2 * 3;

    // Compute coefficients
    float w0 = T3x2 - T2x3 + 1.0f;
    float w1 = -T3x2 + T2x3;
    float w2 = T3 - (2.0f * T2) + T;
    float w3 = T3 - T2;

    // Compute final spline position
    return ((w0 * P0) + (w1 * P1) + (w2 * V0) + (w3 * V1));
}

// Constructor
path::key::key()
{
    SetDefaults();
}

// Enumerates key properties
void path::key::OnEnumProp(prop_enum& List, path& Path, int iKey, uint32_t PresentFlags, uint32_t NotPresentFlags)
{
    // Lookup path info
    uint32_t PathFlags = Path.GetFlags();
    int      nSelectedCount = Path.GetSelectedKeyCount();

    // Allow creation only if 1 key is selected
    uint32_t CreateBtnFlags = PROP_TYPE_MUST_ENUM;
    if ((iKey == -1) && (nSelectedCount > 1)) {
        CreateBtnFlags |= PROP_TYPE_READ_ONLY;
    }

    // Selected flag
    List.PropEnumBool("Selected", "Editor selection state.", PresentFlags);

    // Corner flag?
    if (Path.GetCurveType() == path::CURVE_TYPE_SPLINE) {
        List.PropEnumBool("Corner", "Key is a sharp corner instead of auto spline curved", PresentFlags);
    } else {
        List.PropEnumBool("Corner", "Key is a sharp corner instead of auto spline curved", NotPresentFlags);
    }

    // Deactivate tracker flag
    List.PropEnumBool("DeactivateTracker", "Tracker will deactive when it reaches this key", PresentFlags);

    // Activate/deactivate object flags?
    if (PathFlags & path::FLAG_KEY_OBJECT_GUID) {
        List.PropEnumBool("ActivateObject", "Object will activate when the tracker reaches this key", PresentFlags);
        List.PropEnumBool("DeactivateObject", "Object will de-activate when the tracker reaches this  key", PresentFlags);
    } else {
        List.PropEnumBool("ActivateObject", "Object will activate when the tracker reaches this key", NotPresentFlags);
        List.PropEnumBool("DeactivateObject", "Object will de-activate when the tracker reaches this  key", NotPresentFlags);
    }

    // DeltaTime? (assumed zero for first key)
    if (iKey != 0) {
        if (PathFlags & path::FLAG_KEY_DELTA_TIME) {
            List.PropEnumFloat("DeltaTime", "Delta time since last key.", PresentFlags);
        } else {
            List.PropEnumFloat("DeltaTime", "Delta time since last key.", NotPresentFlags);
        }
    }

    // Position?
    if (PathFlags & path::FLAG_KEY_POSITION) {
        List.PropEnumVector3("Position", "World position.", PresentFlags);
    } else {
        List.PropEnumVector3("Position", "World position.", NotPresentFlags);
    }

    // Rotation?
    if (PathFlags & path::FLAG_KEY_ROTATION) {
        List.PropEnumRotation("Rotation", "World rotation.", PresentFlags);
    } else {
        List.PropEnumRotation("Rotation", "World rotation.", NotPresentFlags);
    }

    // FieldOfView?
    if (PathFlags & path::FLAG_KEY_FIELD_OF_VIEW) {
        List.PropEnumAngle("FieldOfView", "Camera field of view.", PresentFlags);
    } else {
        List.PropEnumAngle("FieldOfView", "Camera field of view.", NotPresentFlags);
    }

    // Roll?
    if (PathFlags & path::FLAG_KEY_ROLL) {
        List.PropEnumAngle("Roll", "Camera roll.", PresentFlags);
    } else {
        List.PropEnumAngle("Roll", "Camera roll.", NotPresentFlags);
    }

    // Color?
    if (PathFlags & path::FLAG_KEY_COLOR) {
        List.PropEnumColor("Color", "Color.", PresentFlags);
    } else {
        List.PropEnumColor("Color", "Color.", NotPresentFlags);
    }

    // Object guid?
    if (PathFlags & path::FLAG_KEY_OBJECT_GUID) {
        List.PropEnumGuid("ObjectGuid", "Guid of object that can be activated/de-activeated.", PresentFlags);
    } else {
        List.PropEnumGuid("ObjectGuid", "Guid of object that can be activated/de-activeated.", NotPresentFlags);
    }
}

// Evaluates key properties
bool path::key::OnProperty(prop_query& I, path& Path, int iKey)
{
    // Selected?
    if (I.IsVar("Selected")) {
        OnPropertyVarBool(I, m_Flags, key::FLAG_SELECTED);
        return true;
    }

    // Corner?
    if (I.IsVar("Corner")) {
        OnPropertyVarBool(I, m_Flags, key::FLAG_CORNER);
        return true;
    }

    // DeactivateTracker?
    if (I.IsVar("DeactivateTracker")) {
        OnPropertyVarBool(I, m_Flags, key::FLAG_DEACTIVATE_TRACKER);
        return true;
    }

    // ActivateObject?
    if (I.IsVar("ActivateObject")) {
        OnPropertyVarBool(I, m_Flags, key::FLAG_ACTIVATE_OBJECT);
        return true;
    }

    // DeactivateObject?
    if (I.IsVar("DeactivateObject")) {
        OnPropertyVarBool(I, m_Flags, key::FLAG_DEACTIVATE_OBJECT);
        return true;
    }

    // DeltaTime?
    if (I.VarFloat("DeltaTime", m_DeltaTime)) {
        return true;
    }

    // Position?
    if (I.VarVector3("Position", m_Position)) {
        // Force update of bounds
        if (I.IsRead() == false) {
            Path.UpdateBounds();
        }

        return true;
    }

    // Rotation?
    if (I.IsVar("Rotation")) {
        if (I.IsRead()) {
            I.SetVarRotation(Radian3(m_Rotation));
        } else {
            m_Rotation.Setup(I.GetVarRotation());
        }
        return true;
    }

    // FieldOfView?
    if (I.VarAngle("FieldOfView", m_FieldOfView)) {
        return true;
    }

    // Roll?
    if (I.VarAngle("Roll", m_Roll)) {
        return true;
    }

    // Color?
    if (I.VarColor("Color", m_Color)) {
        return true;
    }

    // ObjectGuid?
    if (I.VarGUID("ObjectGuid", m_ObjectGuid)) {
        return true;
    }

    // Not found
    return false;
}

// Sets up defaults
void path::key::SetDefaults()
{
    m_Flags = 0;
    m_DeltaTime = 1.0f;
    m_Position.Zero();
    m_Rotation.identity();
    m_FieldOfView = R_60;
    m_Roll = R_0;
    m_Color = COLOR_WHITE;
    m_ObjectGuid = 0;
}

// Accumulated multi-selection key values
void path::key::MultiSelect(const key& Key)
{
    if (m_Flags != Key.m_Flags) {
        m_Flags = 0xFFFFFFFF;
    }

    if (m_DeltaTime != Key.m_DeltaTime) {
        m_DeltaTime = FLT_MAX;
    }

    if (m_Position != Key.m_Position) {
        m_Position.Zero();
    }

    if (m_Rotation.Difference(Key.m_Rotation) > 0.0001f) {
        m_Rotation.identity();
    }

    if (m_FieldOfView != Key.m_FieldOfView) {
        m_FieldOfView = FLT_MAX;
    }

    if (m_Roll != Key.m_Roll) {
        m_Roll = FLT_MAX;
    }

    if (m_Color != Key.m_Color) {
        m_Color = COLOR_WHITE;
    }

    if (m_ObjectGuid != Key.m_ObjectGuid) {
        m_ObjectGuid = 0;
    }
}

// Interpolates between keys
void path::key::Interpolate(const path& Path,
                            int iKeyA, float KeyATime,
                            int iKeyB, float KeyBTime,
                            float T,
                            float PrevTime,
                            float CurrTime)
{
    // Lookup keys
    const key& KeyA = Path.GetKey(iKeyA);
    const key& KeyB = Path.GetKey(iKeyB);

    // Begin with defaults
    SetDefaults();

    // Interpolate so:
    //      When T=0, the Key=KeyA
    //      When T=1, the Key=KeyB

    //m_Rotation    = Blend(KeyA.m_Rotation, KeyB.m_Rotation, T) ;
    m_FieldOfView = KeyA.m_FieldOfView + (T * (KeyB.m_FieldOfView - KeyA.m_FieldOfView));
    m_Roll = KeyA.m_Roll + (T * (KeyB.m_Roll - KeyA.m_Roll));
    m_Color.r = (uint8_t)((float)KeyA.m_Color.r + (T * (float)(KeyB.m_Color.r - KeyA.m_Color.r)));
    m_Color.g = (uint8_t)((float)KeyA.m_Color.g + (T * (float)(KeyB.m_Color.g - KeyA.m_Color.g)));
    m_Color.b = (uint8_t)((float)KeyA.m_Color.b + (T * (float)(KeyB.m_Color.b - KeyA.m_Color.b)));
    m_Color.a = (uint8_t)((float)KeyA.m_Color.a + (T * (float)(KeyB.m_Color.a - KeyA.m_Color.a)));

    Vector3 AlternatePosition;

    // Use spline position?
    if (Path.GetCurveType() == path::CURVE_TYPE_SPLINE) {
        // Compute key tangents
        Vector3 KeyATangent = Path.GetKeyTangent(iKeyA);
        Vector3 KeyBTangent = Path.GetKeyTangent(iKeyB);

        // Compute spline position
        m_Position = GetSplinePos(KeyA.m_Position, KeyATangent,
                                  KeyB.m_Position, KeyBTangent, T);

        if (T < 1) {
            AlternatePosition = GetSplinePos(KeyA.m_Position, KeyATangent,
                                             KeyB.m_Position, KeyBTangent, T + JUST_AHEAD_TIME);
        } else {
            AlternatePosition = GetSplinePos(KeyA.m_Position, KeyATangent,
                                             KeyB.m_Position, KeyBTangent, T - JUST_AHEAD_TIME);
        }
    } else {
        // Use linear position
        m_Position = KeyA.m_Position + (T * (KeyB.m_Position - KeyA.m_Position));
        if (T < 1) {
            AlternatePosition = KeyA.m_Position + ((T + JUST_AHEAD_TIME) * (KeyB.m_Position - KeyA.m_Position));
        } else {
            AlternatePosition = KeyA.m_Position + ((T + JUST_AHEAD_TIME) * (KeyB.m_Position - KeyA.m_Position));
        }
    }

    // Compute rotation so that we are facing the position just ahead of where we currently are
    if (T < 1) {
        // Alternate position is ahead of current
        Vector3 Delta = AlternatePosition - m_Position;
        Radian3 Rot;
        Rot.roll = 0;
        Delta.GetPitchYaw(Rot.pitch, Rot.yaw);

        m_Rotation.Setup(Rot);
    } else {
        // Alternate position is behind current
        Vector3 Delta = m_Position - AlternatePosition;
        Radian3 Rot;
        Rot.roll = 0;
        Delta.GetPitchYaw(Rot.pitch, Rot.yaw);

        m_Rotation.Setup(Rot);
    }

    // Clear flags
    m_Flags = 0;

    // Collect the flags only when the keys have been crossed.
    // NOTE: The current way these are setup are so that a tracker
    //       can start active on a key that has a deactivate tracker
    //       event. If you change the logic below you will break this!!!

    // Playing forwards?
    if (CurrTime >= PrevTime) {
        // Did tracker cross KeyA?
        if ((KeyATime > PrevTime) && (KeyATime <= CurrTime)) {
            m_Flags = KeyA.m_Flags;
            m_ObjectGuid = KeyA.m_ObjectGuid;
            KeyA.m_Flags |= key::FLAG_RENDER_OBJECT_EVENT;
        }

        // Did tracker cross KeyB?
        if ((KeyBTime > PrevTime) && (KeyBTime <= CurrTime)) {
            m_Flags = KeyB.m_Flags;
            m_ObjectGuid = KeyB.m_ObjectGuid;
            KeyB.m_Flags |= key::FLAG_RENDER_OBJECT_EVENT;
        }
    } else {
        // Did tracker cross KeyA?
        if ((KeyATime >= CurrTime) && (KeyATime < PrevTime)) {
            m_Flags = KeyA.m_Flags;
            m_ObjectGuid = KeyA.m_ObjectGuid;
            KeyA.m_Flags |= key::FLAG_RENDER_OBJECT_EVENT;
        }

        // Did tracker cross KeyB?
        if ((KeyBTime >= CurrTime) && (KeyBTime < PrevTime)) {
            m_Flags = KeyB.m_Flags;
            m_ObjectGuid = KeyB.m_ObjectGuid;
            KeyB.m_Flags |= key::FLAG_RENDER_OBJECT_EVENT;
        }
    }
}

// Render key
void path::key::OnRender(path& Path, int iKey)
{
}

path::path(ObjectManager* om, ResourceManager* rm) : Object(om)
{
    m_Flags = path::FLAG_KEY_DELTA_TIME | path::FLAG_KEY_POSITION; // Flags
    m_CurveType = CURVE_TYPE_SPLINE;                               // Type of curve
    m_bPathOn = true;
}

BBox path::GetLocalBBox() const
{
    BBox bb;
    bb.Clear();

    // Add all keys (in local space!) to bounds
    bb += Vector3(0, 0, 0);
    for (int i = 0; i < m_Keys.size(); i++) {
        bb += m_Keys[i].m_Position - GetPosition();
    }

    // Inflate for selection purposes
    bb.Inflate(KEY_RADIUS, KEY_RADIUS, KEY_RADIUS);
    bb.Inflate(PATH_RADIUS, PATH_RADIUS, PATH_RADIUS);

    return bb;
}

void path::OnInit()
{
}

void path::OnColCheck()
{
}


void path::OnColNotify(Object& Object)
{
}

void path::OnEnumProp(prop_enum& List)
{
    int i;

    // Call base class
    Object::OnEnumProp(List);

    List.PropEnumHeader("Path", "Properties for the path object", 0);

    List.PropEnumEnum("Path\\CurveType", "LINEAR\0SPLINE\0",
                      "Specifies the type of curve between points.",
                      PROP_TYPE_MUST_ENUM);

    // Key flags
    List.PropEnumBool("Path\\KeySelected",
                      "Keys contain \"Selected\" property.",
                      PROP_TYPE_MUST_ENUM | PROP_TYPE_DONT_EXPORT | PROP_TYPE_DONT_SHOW);

    List.PropEnumBool("Path\\KeyDeltaTime",
                      "Keys contain \"DeltaTime\" property.",
                      PROP_TYPE_MUST_ENUM | PROP_TYPE_DONT_EXPORT | PROP_TYPE_DONT_SHOW);

    List.PropEnumBool("Path\\KeyPosition",
                      "Keys contain \"Position\" property.",
                      PROP_TYPE_MUST_ENUM | PROP_TYPE_DONT_EXPORT | PROP_TYPE_DONT_SHOW);

    List.PropEnumBool("Path\\KeyRotation",
                      "Keys contain \"Rotation\" property.",
                      PROP_TYPE_MUST_ENUM);

    List.PropEnumBool("Path\\Auto Yaw",
                      "If keys contain \"Rotation\" property, auto generate rotation yaw based on the path",
                      PROP_TYPE_MUST_ENUM);

    List.PropEnumBool("Path\\Auto Pitch",
                      "If keys contain \"Rotation\" property, auto generate rotation pitch based on the path",
                      PROP_TYPE_MUST_ENUM);

    List.PropEnumBool("Path\\KeyFieldOfView",
                      "Keys contain \"FieldOfView\" property.",
                      PROP_TYPE_MUST_ENUM);

    List.PropEnumBool("Path\\KeyRoll",
                      "Keys contain \"Roll\" property.",
                      PROP_TYPE_MUST_ENUM);

    List.PropEnumBool("Path\\KeyColor",
                      "Keys contain \"Color\" property.",
                      PROP_TYPE_MUST_ENUM);

    List.PropEnumBool("Path\\KeyObjectGuid",
                      "Keys contain \"ObjectGuid\" property.",
                      PROP_TYPE_MUST_ENUM);

    List.PropEnumInt("Path\\KeyCount", "Number of keys in this path.", PROP_TYPE_MUST_ENUM);

    // Add the individual key properties
    for (i = 0; i < m_Keys.size(); i++) {
        // Add common properties
        List.PropEnumHeader(xfs("Path\\Key[%d]", i), "Key", 0);
        int iHeader = List.PushPath(xfs("Path\\Key[%d]\\", i));

        // Enum key
        m_Keys[i].OnEnumProp(List,
                             *this,
                             i,
                             PROP_TYPE_EXPOSE | PROP_TYPE_MUST_ENUM,
                             PROP_TYPE_EXPOSE | PROP_TYPE_MUST_ENUM);

        List.PopPath(iHeader);
    }
}

bool path::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    // Call base class
    if (Object::OnProperty(objectManager, I)) {
        // Reading from UI/File?
        if (I.IsRead() == false) {
            // Updating transform?
            if ((I.IsVar("Base\\Position")) || (I.IsVar("Base\\Rotation"))) {
                // Recompute bounds and rotations
                UpdateBounds();
                AutoGenerateRotation();
            }
        }

        return (true);
    }

    // If writing to any path property, force update of bounds
    if (I.IsRead() == false) {
        SetFlagBits(GetFlagBits() | Object::FLAG_DIRTY_TRANSFORM);
    }

    // Curve type?
    if (I.IsVar("Path\\CurveType")) {
        if (I.IsRead()) {
            switch (m_CurveType) {
            case CURVE_TYPE_LINEAR:
                I.SetVarEnum("LINEAR");
                break;
            case CURVE_TYPE_SPLINE:
                I.SetVarEnum("SPLINE");
                break;
            }
        } else {
            if (!x_stricmp(I.GetVarEnum(), "LINEAR")) {
                m_CurveType = CURVE_TYPE_LINEAR;
            } else if (!x_stricmp(I.GetVarEnum(), "SPLINE")) {
                m_CurveType = CURVE_TYPE_SPLINE;
            }
        }
        return true;
    }

    // KeyTime?
    if (I.IsVar("Path\\KeyDeltaTime")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_DELTA_TIME);
        return true;
    }

    // KeyPosition?
    if (I.IsVar("Path\\KeyPosition")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_POSITION);
        return true;
    }

    // KeyRotation?
    if (I.IsVar("Path\\KeyRotation")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_ROTATION);
        return true;
    }

    // Auto Yaw?
    if (I.IsVar("Path\\Auto Yaw")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_AUTO_YAW);
        AutoGenerateRotation();
        return true;
    }

    // Auto Pitch?
    if (I.IsVar("Path\\Auto Pitch")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_AUTO_PITCH);
        AutoGenerateRotation();
        return true;
    }

    // KeyFieldOfView?
    if (I.IsVar("Path\\KeyFieldOfView")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_FIELD_OF_VIEW);
        return true;
    }

    // KeyRoll?
    if (I.IsVar("Path\\KeyRoll")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_ROLL);
        return true;
    }

    // KeyColor?
    if (I.IsVar("Path\\KeyColor")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_COLOR);
        return true;
    }

    // KeyObjectGuid?
    if (I.IsVar("Path\\KeyObjectGuid")) {
        OnPropertyVarBool(I, m_Flags, path::FLAG_KEY_OBJECT_GUID);
        return true;
    }

    // Key count?
    if (I.IsVar("Path\\KeyCount")) {
        if (I.IsRead()) {
            I.SetVarInt(m_Keys.size());
        } else {
            // Get new count
            int Count = I.GetVarInt();

            // Add new keys on the end
            while (Count > m_Keys.size()) {
                CreateKey(m_Keys.size() - 1, true);
            }

            // Set count incase of deleting keys
            m_Keys.resize(Count);
        }

        return true;
    }

    // Key[] ?
    if (I.IsSimilarPath("Path\\Key[")) {
        // Lookup key
        int  iKey = I.GetIndex(0);
        key& Key = m_Keys[iKey];

        int iHeader = I.PushPath("Path\\Key[]\\");

        // Read/Write key?
        bool bFound = Key.OnProperty(I, *this, iKey);

        I.PopPath(iHeader);

        if (bFound) {
            return true;
        }
    }

    return false;
}

void path::CreateKey(int iRefKey /*= -1*/, bool bAfterRefKey /*= true*/)
{
    // Default new key index and position
    int iNewKey = 0;
    key MidKey;

    // Is this the first key ever?
    if ((iRefKey == -1) || (m_Keys.size() == 0)) {
        iNewKey = 0;
        iRefKey = -1;
    } else {
        // Compute position inbetween keys
        int iPrevKey = iRefKey;
        int iNextKey = iRefKey;
        if (bAfterRefKey) {
            iNextKey = std::min(iRefKey + 1, (int)m_Keys.size() - 1);
        } else {
            iPrevKey = std::max(iRefKey - 1, 0);
        }

        // Compute mid key
        float MidTime = (GetKeyTime(iPrevKey) + GetKeyTime(iNextKey)) * 0.5f;
        GetInterpKey(MidTime, MidTime, MidKey);
        MidKey.m_DeltaTime = m_Keys[iNextKey].m_DeltaTime * 0.5f;

        // Insert after or before reference key?
        if (bAfterRefKey) {
            iNewKey = iRefKey + 1;
        } else {
            iNewKey = iRefKey;
            iRefKey += 1; // Don't forget to update reference key!
        }
    }

    // Create new key
    m_Keys.insert(m_Keys.begin() + iNewKey, key());
    key& Key = m_Keys[iNewKey];
    Key.SetDefaults();

    // Is this the first key added?
    if (m_Keys.size() == 1) {
        Key.m_Position = GetPosition();
    }
    // Is this the second key added?
    else if (m_Keys.size() == 2) {
        Key = m_Keys[iRefKey];
        if (bAfterRefKey) {
            Key.m_Position += Vector3(0, 0, 100 * 1);
        } else {
            Key.m_Position -= Vector3(0, 0, 100 * 1);
        }
    }
    // Adding to front of path?
    else if (iNewKey == 0) {
        Key = m_Keys[iRefKey];
        Key.m_Position += m_Keys[iRefKey].m_Position - m_Keys[iRefKey + 1].m_Position;
        m_Keys[iRefKey].m_DeltaTime = m_Keys[iRefKey + 1].m_DeltaTime;
    }
    // Adding to end of path?
    else if (iNewKey == (m_Keys.size() - 1)) {
        Key = m_Keys[iRefKey];
        Key.m_Position += m_Keys[iRefKey].m_Position - m_Keys[iRefKey - 1].m_Position;
        Key.m_DeltaTime = m_Keys[iRefKey].m_DeltaTime;
    } else {
        // Adding in middle of path?
        if (bAfterRefKey) {
            Key = MidKey;
            m_Keys[iRefKey + 2].m_DeltaTime *= 0.5f;
        } else {
            Key = MidKey;
            m_Keys[iRefKey].m_DeltaTime *= 0.5f;
        }
    }

    // Update object and select new key
    SetFlagBits(GetFlagBits() | Object::FLAG_DIRTY_TRANSFORM);
    SelectKey(iNewKey);
}

void path::DeleteKey(int Index)
{
    // Is the path object at this key?
    if ((GetPosition() == m_Keys[Index].m_Position) && (m_Keys.size() > 1)) {
        // Get next valid key to place path anchor at
        int iPathKey = Index + 1;
        if (iPathKey >= m_Keys.size()) {
            iPathKey = Index - 1;
        }
        assert(iPathKey >= 0);
        assert(iPathKey < m_Keys.size());
        assert(iPathKey != Index);

        // Move path icon
        SetPathIconPosition(iPathKey);
    }

    // Delete the key
    m_Keys.erase(m_Keys.begin() + Index);

    // Update transform
    SetFlagBits(GetFlagBits() | Object::FLAG_DIRTY_TRANSFORM);
}

void path::SelectKey(int Index)
{
    // De-select all keys
    for (int i = 0; i < m_Keys.size(); i++) {
        m_Keys[i].m_Flags &= ~key::FLAG_SELECTED;
    }

    // Select the new key
    m_Keys[Index].m_Flags |= key::FLAG_SELECTED;

    // Put path object at the new key
    SetPathIconPosition(Index);
}

void path::ValidatePosition()
{
    int i;

    // Check position against all keys
    for (i = 0; i < m_Keys.size(); i++) {
        // Path position is at a key - all is good!
        if (GetPosition() == m_Keys[i].m_Position) {
            return;
        }
    }

    // Put path object at 1st key
    if (m_Keys.size()) {
        SetPathIconPosition(0);
    }

    AutoGenerateRotation();
}

void path::OnLoad(text_in& TextIn)
{
    // Call base class
    Object::OnLoad(TextIn);

    // Make sure path position is valid
    ValidatePosition();
}

void path::OnMove(const Vector3& NewPos)
{
    // Force update of bounds
    SetFlagBits(GetFlagBits() | Object::FLAG_DIRTY_TRANSFORM);

    // Compute delta
    Vector3 DeltaPos = NewPos - GetPosition();

    // Call base class
    Object::OnMove(NewPos);

    // Leave keys?
    if (m_Flags & path::FLAG_KEYS_LOCKED) {
        return;
    }

    // Move all selected keys
    for (int i = 0; i < m_Keys.size(); i++) {
        if (m_Keys[i].m_Flags & key::FLAG_SELECTED) {
            m_Keys[i].m_Position += DeltaPos;
        }
    }

    AutoGenerateRotation();
}

void path::OnTransform(const Matrix4& L2W)
{
    int i;

    // Compute deltas
    Vector3 Origin = L2W.GetTranslation();
    Vector3 DeltaPos = Origin - GetPosition();
    Matrix4 PrevL2W = GetL2W();
    PrevL2W.InvertRT();
    Matrix4 DeltaRot = PrevL2W * L2W;

    // Call base class
    Object::OnTransform(L2W);

    // Leave keys?
    if (m_Flags & path::FLAG_KEYS_LOCKED) {
        return;
    }

    // Translate all selected keys
    for (i = 0; i < m_Keys.size(); i++) {
        // Lookup key
        path::key& Key = m_Keys[i];

        // Only move selected keys
        if (Key.m_Flags & key::FLAG_SELECTED) {
            Key.m_Position += DeltaPos;
        }
    }

    // Compute delta rotation
    Quaternion QDeltaRot(DeltaRot.GetRotation());

    // Compute delta rotation matrix to rotate about the origin
    Matrix4 OriginDeltaRot;
    OriginDeltaRot.Identity();
    OriginDeltaRot.Translate(-Origin);
    OriginDeltaRot = DeltaRot * OriginDeltaRot;
    OriginDeltaRot.Translate(Origin);

    // Rotate all keys
    for (i = 0; i < m_Keys.size(); i++) {
        // Lookup key
        path::key& Key = m_Keys[i];

        // Update position
        Key.m_Position = OriginDeltaRot * Key.m_Position;

        // Update rotation
        Key.m_Rotation = QDeltaRot * Key.m_Rotation;
        Key.m_Rotation.Normalize();
    }

    AutoGenerateRotation();
}

// Returns key time
float path::GetKeyTime(int iKey) const
{
    float Time = 0;

    // Always skip first key (for key zero, time = 0)
    for (int i = 1; i <= iKey; i++) {
        Time += m_Keys[i].m_DeltaTime;
    }

    return Time;
}

// Returns path icon selected key
int path::GetPathIconSelectedKey() const
{
    // No keys?
    if (m_Keys.size() == 0) {
        return -1;
    }

    // Loop through all keys
    Vector3 Pos = GetPosition();
    for (int i = 0; i < m_Keys.size(); i++) {
        // Is icon at key?
        if (m_Keys[i].m_Position == Pos) {
            return i;
        }
    }

    // Snap to first key
    return 0;
}

// Sets icon position to key
void path::SetPathIconPosition(int iKey)
{
    // Nothing to do?
    if ((iKey == -1) || (iKey >= m_Keys.size())) {
        return;
    }

    // Stop keys from being moved and set path position
    m_Flags |= path::FLAG_KEYS_LOCKED;
    OnMove(m_Keys[iKey].m_Position);
    m_Flags &= ~path::FLAG_KEYS_LOCKED;
}

// Returns selected key count
int path::GetSelectedKeyCount() const
{
    // Reset count
    int Count = 0;

    // Check all keys
    for (int i = 0; i < m_Keys.size(); i++) {
        // Selected?
        if (m_Keys[i].m_Flags & key::FLAG_SELECTED) {
            Count++;
        }
    }

    return Count;
}

// Returns key tangent for spline
Vector3 path::GetKeyTangent(int iKey) const
{
    // Is this key a corner?
    if (m_Keys[iKey].m_Flags & key::FLAG_CORNER) {
        return Vector3(0, 0, 0);
    }

    // Compute clamped indices of surrounding keys
    int iPrevKey = std::max(iKey - 1, 0);
    int iNextKey = std::min(iKey + 1, (int)m_Keys.size() - 1);

    // Check for a looping spline (need at least two keys)
    int iLastKey = m_Keys.size() - 1;
    if (iLastKey >= 0) {
        // Does this path loop?
        if (m_Keys[0].m_Position == m_Keys[iLastKey].m_Position) {
            // Fix up the indices for correct spline looping
            // NOTE: The -1 and +1 are so the identical position is skipped
            //       and the tangents match up!
            if (iKey == 0) {
                iPrevKey = iLastKey - 1;
            } else if (iKey == iLastKey) {
                iNextKey = +1;
            }
        }
    }

    // Compute direction between surrounding keys
    Vector3 Delta = (m_Keys[iNextKey].m_Position - m_Keys[iPrevKey].m_Position);

    // Scale by 0.5f so that if keys are equally spaced, the internal
    // points will also be equally spaced
    // ie. the tracker will move at a constant speed.
    Delta *= 0.5f;

    return Delta;
}

// Returns key, given previous and current time
void path::GetInterpKey(float PrevTime, float CurrTime, key& Key) const
{
    // Make time valid
    float TotalTime = GetTotalTime(false);

    // Make sure times are valid
    if (PrevTime < 0) {
        PrevTime = 0;
    } else if (PrevTime > TotalTime) {
        PrevTime = TotalTime;
    }

    if (CurrTime < 0) {
        CurrTime = 0;
    } else if (CurrTime > TotalTime) {
        CurrTime = TotalTime;
    }

    // If no keys, return default
    if (m_Keys.size() == 0) {
        Key.SetDefaults();
        return;
    }

    // Just the one key?
    if (m_Keys.size() == 1) {
        Key = m_Keys[0];
        return;
    }

    // Search for keys that surround the requested time
    int   iKeyA = 0;
    int   iKeyB = 1;
    float KeyATime = 0;
    float KeyBTime = m_Keys[1].m_DeltaTime;
    while ((iKeyB < (m_Keys.size() - 1)) && (KeyBTime < CurrTime)) {
        // Next keys
        iKeyA++;
        iKeyB++;

        // Next times
        KeyATime = KeyBTime;
        KeyBTime += m_Keys[iKeyB].m_DeltaTime;
    }

    // Lookup keys
    const key& KeyA = m_Keys[iKeyA];
    const key& KeyB = m_Keys[iKeyB];

    // Past front?
    if (CurrTime < KeyATime) {
        Key = KeyA;
        return;
    }

    // Past end?
    if (CurrTime > KeyBTime) {
        Key = KeyB;
        return;
    }

    // Keys have same time?
    if (KeyATime == KeyBTime) {
        Key = KeyB;
        return;
    }

    // Compute ratio between keys
    assert(CurrTime >= KeyATime);
    assert(CurrTime <= KeyBTime);
    float T = (CurrTime - KeyATime) / (KeyBTime - KeyATime);

    // Interpolate keys
    Key.Interpolate(*this,
                    iKeyA, KeyATime,
                    iKeyB, KeyBTime,
                    T,
                    PrevTime, CurrTime);
}

// Returns total time of all keys
float path::GetTotalTime(bool bSelectedOnly) const
{
    float TotalTime = 0.0f;

    // Total just selected?
    if (bSelectedOnly) {
        // Loop over all keys
        for (int i = 1; i < m_Keys.size(); i++) {
            // Lookup key
            const key& Key = m_Keys[i];

            // Add to total if selected
            if (Key.m_Flags & key::FLAG_SELECTED) {
                TotalTime += m_Keys[i].m_DeltaTime;
            }
        }
    } else {
        // Loop over all keys
        for (int i = 1; i < m_Keys.size(); i++) {
            TotalTime += m_Keys[i].m_DeltaTime;
        }
    }

    return TotalTime;
}

// Forces update of bounds
void path::UpdateBounds()
{
    // Just flag transform as dirty and bounds will get re-computed
    SetFlagBits(GetFlagBits() | Object::FLAG_DIRTY_TRANSFORM);

    AutoGenerateRotation();
}

void path::AutoGenerateRotation()
{
    int      nKeys = GetKeyCount();
    uint32_t PathFlags = GetFlags();
    int      i;

    for (i = 0; i < nKeys; i++) {
        Vector3 Tangent = GetKeyTangent(i);
        Radian  Pitch, Yaw;
        Radian3 Rot = m_Keys[i].m_Rotation.GetRotation();

        Tangent.GetPitchYaw(Pitch, Yaw);

        // Yaw seems to be off by 90 degrees.  There is probably something
        // that is grabbing the wrong coordinate axis somewhere.
        // I don't have time to track it down, and this makes everything
        // "better" in the interim. - SH
        Yaw -= R_90;

        if (PathFlags & FLAG_KEY_AUTO_YAW) {
            Rot.yaw = Yaw;
        }
        if (PathFlags & FLAG_KEY_AUTO_PITCH) {
            Rot.pitch = Pitch;
        }

        m_Keys[i].m_Rotation.Setup(Rot);
    }
}

void path::OnActivate(bool Flag)
{
    // We don't need to call back to the base object OnActivate because
    // we don't actually use logic time.

    m_bPathOn = Flag;
}

bool path::IsPathOn()
{
    return m_bPathOn;
}
