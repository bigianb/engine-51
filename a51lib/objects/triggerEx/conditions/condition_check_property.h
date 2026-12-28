#pragma once

#include "../TriggerExConditionals.h"
#include "../affecters/ObjectAffecter.h"


class condition_check_property : public conditional_ex_base
{
public:
    
    enum property_compare_modes
    { 
        INVALID_PCOMP_CODES = -1,
        PCOMP_CODE_EQUAL,
        PCOMP_CODE_NOT_EQUAL,
        PCOMP_CODE_GREATER_INCLUSIVE,
        PCOMP_CODE_LESSER_INCLUSIVE,
        PCOMP_CODE_GREATER,
        PCOMP_CODE_LESSER,
        PCOMP_CODES_END
    };
    
                    condition_check_property                ( conditional_affecter* pParent );

    virtual         conditional_ex_types    GetType         (  )   { return GetTypeStatic(); }
    static          conditional_ex_types    GetTypeStatic   (  )   { return TYPE_CONDITION_CHECK_PROPERTY;}
    virtual         const char*             GetTypeInfo     (  )   { return "Checks an exposed property on an object."; }
    virtual         std::string             GetDescription  (  );

    virtual         bool                   Execute         ( guid TriggerGuid );    
    virtual			void	                OnEnumProp	    ( prop_enum& rList );
    virtual			bool	                OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    
    void            GetExternalPropTag  ( char* pTag );
    void            GetEnumForProperty  ( std::string& strEnum );
    void            SetPropertyType     (  );
    
    object_affecter m_ObjectAffecter;
    int             m_VarRaw;             // Raw data of variable is cast into proper type (f32, u32, int, xbool) at runtime...
    int             m_RawString;
    int             m_Code;               // mode code
    int             m_PropertyName;
    int             m_PropertyType;
    int             m_ObjectType;

    static enum_table<property_compare_modes>    m_CodeTableFull;       // Enumeration of the op types..
    static enum_table<property_compare_modes>    m_CodeTableSmall;      // Enumeration of the op types..
};

