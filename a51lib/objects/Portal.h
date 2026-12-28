#pragma once

#include "../objectManager/ObjectManager.h"
#define MAX_PORTAL_NAME 32

class zone_portal : public Object
{
public:
    CREATE_RTTI(zone_portal, Object, Object)

    zone_portal(ObjectManager* om);
    virtual BBox GetLocalBBox() const override;
    virtual int  GetMaterial() const override { return MAT_TYPE_NULL; }
    virtual void OnEnumProp(prop_enum& List) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& I) override;

    uint8_t GetZone1() { return m_Zone1; }
    uint8_t GetZone2() { return m_Zone2; }
    void    SetZone1(uint8_t Zone) { m_Zone1 = Zone; }
    void    SetZone2(uint8_t Zone) { m_Zone2 = Zone; }
    float   GetWidth() const { return m_Width; }
    float   GetHeight() const { return m_Height; }

    bool IsPortalValid();

    void  SetSoundOcclusion(float SoundOcclusion) { m_SoundOcclusion = SoundOcclusion; }
    float GetSoundOcclusion() { return m_SoundOcclusion; }

    virtual const object_desc& GetTypeDesc() const override;
    static const object_desc&  GetObjectType();

protected:
    float   m_Width;
    float   m_Height;
    uint8_t m_Zone1;
    uint8_t m_Zone2;
    float   m_SoundOcclusion;
};
