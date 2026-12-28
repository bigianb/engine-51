#pragma once

#include "action_ai_base.h"
#include "../../../GlobalDictionary.h"

class action_ai_dialog_line : public action_ai_base
{
public:
                    action_ai_dialog_line               ( guid ParentGuid, ObjectManager* om,  ResourceManager* rm );

    virtual         action_ex_types     GetType         ()    { return GetTypeStatic();}
    static          action_ex_types     GetTypeStatic   ()    { return TYPE_ACTION_AI_DIALOG_LINE;}
    virtual         const char*         GetTypeInfo     ()    { return "Say a line of dialog."; } 
    virtual         std::string         GetDescription  ();

    virtual			void	            OnEnumProp	    ( prop_enum& rList );
    virtual			bool	            OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

    virtual         ai_action_types     GetAIActionType () { return AI_DIALOG_LINE; }

    inline          int                 GetNextState    () { return m_NextAiState; }
    inline          std::string         GetAnimGroupName(); 
    inline          std::string         GetAnimName     ();
    inline          uint32_t                 GetAnimFlags    () { return m_AnimFlags ; }
    inline          std::string         GetSoundName    ();
    inline          bool               GetInterrupAI   () { return m_InterruptAI; }    
    inline          bool               GetBlockOnDialog() { return m_BlockOnDialog; }    
    inline          bool               GetKillAnim     () { return m_KillAnim; }    
    inline          float                 GetBlendTime    () { return m_BlendTime; }    
    inline          uint8_t                  GetSoundFlags   () { return m_SoundFlags; }
    inline          void                InitPreDelay();
    inline          void                InitPostDelay();
    inline          bool               CheckPreDelay( float DeltaTime );
    inline          bool               CheckPostDelay( float DeltaTime );
    
protected:
    
    int             m_AnimGroupName;   
    int             m_AnimName;
    uint32_t             m_AnimFlags;
    
    ResourceHandle<char>   m_hAudioPackage;        // Audio resource for this object.
    int             m_SoundName;

    bool           m_InterruptAI;
    bool           m_BlockOnDialog;
    bool           m_KillAnim;
    bool           m_SoundFlags;
    float             m_BlendTime;
    
    float             m_PreDialogDelay;
    float             m_PostDialogDelay;
    float             m_DelayPreCountDown;
    float             m_DelayPostCountDown;
    int             m_NextAiState;          // AI State to change too at end..
};


inline std::string action_ai_dialog_line::GetAnimGroupName() 
{ 
    if (m_AnimGroupName != -1)
        return g_StringMgr.GetString(m_AnimGroupName); 
    else
        return "";
}


inline std::string action_ai_dialog_line::GetAnimName() 
{ 
    if (m_AnimName != -1)
        return g_StringMgr.GetString(m_AnimName); 
    else
        return "";
}


inline std::string action_ai_dialog_line::GetSoundName() 
{ 
    if (m_SoundName != -1)
        return g_StringMgr.GetString(m_SoundName); 
    else
        return "";
}


inline void action_ai_dialog_line::InitPreDelay()
{
    m_DelayPreCountDown = m_PreDialogDelay;
}


inline void action_ai_dialog_line::InitPostDelay()
{
    m_DelayPostCountDown = m_PostDialogDelay;
}


inline bool action_ai_dialog_line::CheckPreDelay( float DeltaTime )
{
    if(m_DelayPreCountDown <= 0.0f)
	    return true;

    m_DelayPreCountDown -= DeltaTime;
    return false;
}

inline bool action_ai_dialog_line::CheckPostDelay( float DeltaTime )
{
    if(m_DelayPostCountDown <= 0.0f)
	    return true;

    m_DelayPostCountDown -= DeltaTime;
    return false;
}

