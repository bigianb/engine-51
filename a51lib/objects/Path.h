#pragma once

#include "Object.h"

class path : public Object
{
public:
    // General flags
    enum flags
    {
        // Key "property present" flags
        FLAG_KEY_DELTA_TIME = (1 << 0),    // Keys have "delta time" property
        FLAG_KEY_POSITION = (1 << 1),      // Keys have "position" property
        FLAG_KEY_ROTATION = (1 << 2),      // Keys have "rotation" propery
        FLAG_KEY_FIELD_OF_VIEW = (1 << 3), // Keys have "field of view" property
        FLAG_KEY_ROLL = (1 << 4),          // Keys have "roll" property
        FLAG_KEY_COLOR = (1 << 5),         // Keys have "color" property
        FLAG_KEY_OBJECT_GUID = (1 << 6),   // Keys have "guid" property
        FLAG_KEY_AUTO_YAW = (1 << 7),      // Key  rotation YAW is generated from the path
        FLAG_KEY_AUTO_PITCH = (1 << 8),    // Key  rotation PITCH is generated from the path

        // Editor only flags (not exported)
        FLAG_KEYS_LOCKED = (1 << 31), // Keys do not get updated during OnMove or OnTransform
    };

    // Available curves
    enum curve_type
    {
        CURVE_TYPE_LINEAR, // Linear curve thru points
        CURVE_TYPE_SPLINE  // Spline curve thru points
    };

    // Key
    struct key
    {
        // Flags
        enum flags
        {
            FLAG_SELECTED = (1 << 0),           // Key is selected in editor
            FLAG_CORNER = (1 << 1),             // Key is a corner (no curve)
            FLAG_DEACTIVATE_TRACKER = (1 << 2), // Tracker deactivates at this key
            FLAG_ACTIVATE_OBJECT = (1 << 3),    // Object activates at this key
            FLAG_DEACTIVATE_OBJECT = (1 << 4),  // Object deactivates at this key

            FLAG_RENDER_OBJECT_EVENT = (1 << 5), // Used in the editor when object event is triggered
        };

        // Data
        Vector3          m_Position;    // World position
        Quaternion       m_Rotation;    // World rotation
        guid             m_ObjectGuid;  // Object guid
        mutable uint32_t m_Flags;       // General flags
        float            m_DeltaTime;   // Time since last key
        Radian           m_FieldOfView; // Camera field of view
        Radian           m_Roll;        // Camera roll
        Colour           m_Color;       // Color

        // Functions

        // Constructor
        key();

        // Enumerates properties
        void OnEnumProp(prop_enum& List, path& Path, int iKey, uint32_t PresentFlags, uint32_t NotPresentFlags);

        // Evaluates properties
        bool OnProperty(prop_query& I, path& Path, int iKey);

        // Sets up defaults
        void SetDefaults();

        // Accumulated multi-selection key values
        void MultiSelect(const key& Key);

        // Interpolates between keys
        void Interpolate(const path& Path,
                         int iKeyA, float KeyATime,
                         int iKeyB, float KeyBTime,
                         float T,
                         float PrevTime,
                         float CurrTime);

        // Render key
        void OnRender(path& Path, int iKey);
    };

public:
    CREATE_RTTI(path, Object, Object)

    path(ObjectManager* om, ResourceManager* rm);
    virtual BBox GetLocalBBox() const override;
    virtual int  GetMaterial() const override{ return MAT_TYPE_FLESH; }

    virtual void OnEnumProp(prop_enum& List) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I) override;
    void         ValidatePosition();

    virtual void OnLoad(text_in& TextIn) override;
    virtual void OnMove(const Vector3& NewPos) override;
    virtual void OnTransform(const Matrix4& L2W) override;

    virtual void OnActivate(bool Flag) override;

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();

protected:
    virtual void OnInit() override;
    virtual void OnColCheck() override;
    virtual void OnColNotify(Object& Object) override;

private:
    // Key functions
    void CreateKey(int iRefKey = -1, bool bAfterRefKey = true);
    void DeleteKey(int Index);
    void SelectKey(int Index);

    void AutoGenerateRotation();

public:
    // Gets flags
    uint32_t GetFlags() const { return m_Flags; }

    // Returns key count
    int GetKeyCount() const { return m_Keys.size(); }

    // Returns key
    key& GetKey(int iKey) { return m_Keys[iKey]; }

    // Returns key
    const key& GetKey(int iKey) const { return m_Keys[iKey]; }

    // Returns the curve type
    curve_type GetCurveType() const { return m_CurveType; }

    // Returns path icon selected key
    int GetPathIconSelectedKey() const;

    // Sets icon position to key
    void SetPathIconPosition(int iKey);

    // Returns selected key count
    int GetSelectedKeyCount() const;

    // Returns key time
    float GetKeyTime(int iKey) const;

    // Returns key tangent for spline
    Vector3 GetKeyTangent(int iKey) const;

    // Returns interpolated key, given previous and current time
    void GetInterpKey(float PrevTime, float CurrTime, key& Key) const;

    // Returns total time of all keys
    float GetTotalTime(bool bSelectedOnly) const;

    // Forces update of bounds
    void UpdateBounds();

    // Is the path on or off (trackers should obey this)
    bool IsPathOn();

protected:
    uint32_t         m_Flags;       // General flags
    curve_type       m_CurveType;   // Type of curve
    std::vector<key> m_Keys;        // List of keys
    uint8_t          m_bPathOn : 1; //

    friend struct key;
};
