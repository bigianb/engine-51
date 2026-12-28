#pragma once
#include "../objectManager/ObjectManager.h"

class level_settings : public Object
{
public:
    struct slideshow_slide
    {
        void Reset(void);

        // This isn't necessarily the best way to store this data, but
        // it is the best way for artists to pull the information from
        // EDL files exported by Premiere. Better that than trying to
        // to parse EDL files ourselves...
        // When we create the slideshow script we can convert this into more
        // meaningful data.
        char   TextureName[64];
        Colour SlideColor;
        int    StartFadeIn;
        int    EndFadeIn;
        int    StartFadeOut;
        int    EndFadeOut;
    };

    enum
    {
        MAX_SLIDES = 16
    };

    CREATE_RTTI(level_settings, Object, Object)

    level_settings(ObjectManager* om, ResourceManager* rm);
    ~level_settings();

    virtual void OnInit() override;

    virtual int  GetMaterial() const override;
    virtual BBox GetLocalBBox() const override;
    virtual void OnEnumProp(prop_enum& List) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I) override;

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();

    float           GetNearPlane() const;
    float           GetFarPlane() const;
    guid            GetStartupGuid() const;
    texture::handle GetFogPalette() const;

protected:
    float           m_NearPlane;
    float           m_FarPlane;
    guid            m_StartUpTrigger;
    texture::handle m_hFogPalette;
};

inline guid level_settings::GetStartupGuid() const
{
    return m_StartUpTrigger;
}

inline int level_settings::GetMaterial() const
{
    return MAT_TYPE_NULL;
}

inline BBox level_settings::GetLocalBBox() const
{
    return BBox(Vector3(0.0f, 0.0f, 0.0f), 50.0f);
}

inline float level_settings::GetNearPlane() const
{
    return m_NearPlane;
}

inline float level_settings::GetFarPlane() const
{
    return m_FarPlane;
}

inline texture::handle level_settings::GetFogPalette() const
{
    return m_hFogPalette;
}
