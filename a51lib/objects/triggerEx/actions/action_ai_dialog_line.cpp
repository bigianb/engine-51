#include "action_ai_dialog_line.h"
#include "../../../characters/Character.h"
#include "../../../loco/LocoUtil.h"
#include "../../../xfiles/xfs.h"

action_ai_dialog_line::action_ai_dialog_line ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) 
:   action_ai_base( ParentGuid, om, rm ),
    m_hAudioPackage(rm),
    m_AnimGroupName(-1),
    m_AnimName(-1),
    m_AnimFlags(0),
    m_SoundName(-1),
    m_InterruptAI(true),
    m_BlockOnDialog(true),
    m_KillAnim(true),
    m_SoundFlags(0),
    m_BlendTime(0.25f),
    m_PreDialogDelay(0.0f),
    m_PostDialogDelay(0.0f),
    m_DelayPreCountDown(0.0f),
    m_DelayPostCountDown(0.0f),
    m_NextAiState(character_state::STATE_IDLE)
{
}
//=============================================================================

void action_ai_dialog_line::OnEnumProp	( prop_enum& rPropList )
{
    action_ai_base::OnEnumProp( rPropList );
    
    // Audio resource.
    rPropList.PropEnumExternal( "Audio Package", "Resource\0audiopkg\0", "The audio package associated with this task.", 0 );
    rPropList.PropEnumExternal( "SoundName",     "Sound\0soundexternal","Sound Descriptor (Label)", PROP_TYPE_MUST_ENUM  );
    rPropList.PropEnumBool    ( "Interrupt AI",  "Are we interrupting the flow of the AI to play the audio?", 0 ) ;

    if( m_InterruptAI )
    {    
        rPropList.PropEnumBool    ( "Block on Dialog","If true we block until Dialog done, if false we block on Anim done.", 0 ) ;   
    }
    if( m_BlockOnDialog )
    {    
        rPropList.PropEnumBool( "Kill Anim",  "Should we cut off the anim when the dialog finishes?", 0 ) ;
    }
    if( !m_BlockOnDialog || !m_KillAnim )
    {
        rPropList.PropEnumFloat( "Anim Blend Time", "Time to blend out of the lipsync anim. (Currrently non-functional)", 0 ) ;
    }

    rPropList.PropEnumBool    ( "Play2D",        "Play 2D sound, such as over a headset.", 0 ) ;
    rPropList.PropEnumFloat    ( "PreDelay",		"Delay before playing dialog in seconds", 0 ) ;
    rPropList.PropEnumFloat    ( "PostDelay",	"Delay after playing dialog in seconds", 0 ) ;

    // Add loco animation properties
    LocoUtil_OnEnumPropAnimFlags(   rPropList,
                                    loco::ANIM_FLAG_END_STATE_ALL        |
                                    loco::ANIM_FLAG_INTERRUPT_BLEND      |
                                    loco::ANIM_FLAG_TURN_OFF_AIMER       |
                                    loco::ANIM_FLAG_MASK_TYPE_ALL        |
                                    loco::ANIM_FLAG_RESTART_IF_SAME_ANIM,
                                    m_AnimFlags) ;

    // Misc
    if( m_TriggerGuid )
    {   
        rPropList.PropEnumEnum    ( "Next State" ,    character::GetStatesEnum(), "State to transition the AI to after the action is complete.", 0 );
    }
}

bool action_ai_dialog_line::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if( action_ai_base::OnProperty(objectManager, rPropQuery) )
        return true;

    // Check for loco animation property
    if (LocoUtil_OnPropertyAnimFlags(rPropQuery, 
                                     m_AnimGroupName, 
                                     m_AnimName, 
                                     m_AnimFlags)) 
    {
        return true ;
    }

    // Next ai state
    else if ( rPropQuery.IsVar( "Next State" ) ) 
    {
        if( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarEnum( character::GetStateName(m_NextAiState) ); 
            return true;
        }
        else
        {
            const char* pString = rPropQuery.GetVarEnum();
            m_NextAiState = character::GetStateByName  ( pString) ;
            return true;
        }
    }
    
    // External
    else if( rPropQuery.IsVar( "Audio Package" ) )
    {
        if( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarExternal( m_hAudioPackage.getName() );
        }
        else
        {
            // Get the FileName
            const char* pString = rPropQuery.GetVarExternal();

            if( pString[0] )
            {
                if( std::string(pString) == "<null>" )
                {
                    m_hAudioPackage.setName( "" );
                }
                else
                {
                    m_hAudioPackage.setName( pString );                

                    // Load the audio package.
                    if( m_hAudioPackage.isLoaded() == false )
                        m_hAudioPackage.getPointer();
                }
            }
        }
        return true;
    }

    // Sound name
    /* IJB
    else if( SMP_UTIL_IsAudioVar( rPropQuery, "SoundName", m_hAudioPackage, m_SoundName ) )
    {
        if( m_SoundName == -1 )
            m_hAudioPackage.setName( "" );

        return( true );
    }
        */
    else if( rPropQuery.VarBool("Interrupt AI", m_InterruptAI) )
    {    
        if( !m_InterruptAI )
        {
            m_BlockOnDialog = true;
        }
        return true;
    }
    else if( rPropQuery.VarBool("Block on Dialog", m_BlockOnDialog) )
    {    
        return true;
    }
    else if( rPropQuery.VarBool("Kill Anim", m_KillAnim) )
    {    
        return true;
    }
    else if( rPropQuery.VarFloat("Anim Blend Time", m_BlendTime) )
    {    
        return true;
    }
    /* IJB
    else if( rPropQuery.IsVar("Play2D") )
    {    
        if( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarBool( (m_SoundFlags & PLAY_2D) );
        }
        else
        {
            if( rPropQuery.GetVarBool() )
                m_SoundFlags |= PLAY_2D;
            else
                m_SoundFlags &= ~PLAY_2D;
        }
        return true;
    }
        */

    else if( rPropQuery.VarFloat("PreDelay", m_PreDialogDelay) )
    {    
        return true;
    }
    else if( rPropQuery.VarFloat("PostDelay", m_PostDialogDelay) )
    {    
        return true;
    }


    return false;
}

std::string action_ai_dialog_line::GetDescription()
{
    static std::string   Info;
    static std::string   SoundLine;

    if (m_SoundName == -1 )
    {
        SoundLine = "Unknown Sound";
    }
    else
    {
        SoundLine = g_StringMgr.GetString(m_SoundName);
    }
    
    Info = xfs("%s Say Line %s", GetAIName(), SoundLine.c_str());          
    return Info;
}

