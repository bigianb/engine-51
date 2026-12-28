#include "InputSetting.h"
// IJB #include "InputMgr\GamePad.hpp"

static struct input_setting_desc : public object_desc
{
    input_setting_desc()
        : object_desc(
              Object::TYPE_INPUT_SETTINGS,
              "Input Setting",
              "SYSTEM",

              Object::ATTR_NULL,

              FLAGS_GENERIC_EDITOR_CREATE)
    {
    }

    virtual Object* Create(ObjectManager* om, collision_mgr*, ResourceManager* rm) { return new input_setting(om); }

} s_InputSetting_Desc;

const object_desc& input_setting::GetTypeDesc() const
{
    return s_InputSetting_Desc;
}

const object_desc& input_setting::GetObjectType()
{
    return s_InputSetting_Desc;
}

input_setting::input_setting(ObjectManager* om) : Object(om)
{
}

input_setting::~input_setting()
{
}

void input_setting::OnInit()
{
}

void input_setting::OnEnumProp(prop_enum& List)
{
    Object::OnEnumProp(List);

    int i = 0;
    /* IJB
        List.PropEnumHeader( xfs( "Player %d", (i+1) ), "Players controls", 0 );
        int iPath = List.PushPath( xfs( "Player %d\\", (i+1) ) );

        g_IngamePad[i].OnEnumProp( List );

        List.PopPath( iPath );
    */
}

bool input_setting::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if (Object::OnProperty(objectManager, I)) {
        return true;
    }

    int iPath = I.PushPath("Player 1\\");
    /*
        if( g_IngamePad[0].OnProperty(objectManager, I) )
        {
            g_IngamePad[1].SetAllLogical( g_IngamePad[0].GetLogical() );

            for( int i = 0; i < MAX_INPUT_PLATFORMS; i++ )
            {
                g_IngamePad[1].SetAllMap( i, g_IngamePad[0].GetMap( i ), g_IngamePad[0].GetNMaps( i ) );
            }
            return true;
        }
        */
    I.PopPath(iPath);

    return false;
}
