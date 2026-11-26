#pragma once

#include "../../objectManager/ObjectManager.h"
#include "../../PropertyEnum.h"
#include "CharacterTask.h"

#define MAX_TASK_ARRAY_SIZE     16

class character_task_set : public Object
{
public:

    enum char_states_to_transition_to
    {
        INVALID_CHAR_STATE_TRANS = -1,
 
        CHAR_STATE_TRANS_IDLE,                      //0
        CHAR_STATE_TRANS_PATROL,                    //1

        CHAR_STATE_TRANS_END
    };

    CREATE_RTTI( character_task_set, Object, Object )

                                character_task_set          ( void );
                                ~character_task_set         ( void );
                            
    virtual         BBox        GetLocalBBox            ( void ) const override;
    virtual const object_desc&  GetTypeDesc             ( void ) const override;
    static  const object_desc&  GetObjectType           ( void );
    virtual         int         GetMaterial             ( void ) const override { return MAT_TYPE_NULL; }

	virtual			void	    OnEnumProp		        ( prop_enum& rList ) override;
	virtual			bool	    OnProperty		        ( prop_query& rPropQuery ) override;

    
                    void        AddTasks                ( int nCount = 1 );
                    void        RemoveTask              ( character_task* pTask );           
                    void        MoveTaskUp              ( character_task* pTask );                 
                    void        MoveTaskDown            ( character_task* pTask );     
                    
                    void        ActivateTask            ( void );
    virtual         void        OnActivate              ( bool Flag ) override;   
                    bool       AssignNextTask          ( float DeltaTime );

                    void        OnTaskItemComplete      ( void ); //called when ai has completed a subtask
                    void        OnTaskFailure           ( void );
                    bool       OnTaskInterrupt         ( void ); //return true if we should continue task after interrupt

                    void        OnTaskListFinished      ( void );

                    void        ResetTaskListToTop      ( void );
                    void        ResetTaskListToCurrent  ( void );
                    void        ResetTaskListToNext     ( void );
                    void        ResetIndexPtrs          ( bool bOnlySubTasks );

                    void        MarkForDeletion         ( void );
    virtual         void        OnAdvanceLogic          ( float DeltaTime ) override;
                    object_affecter GetObjectAffecter   ( void )                { return m_TaskAffecter; }

public:
    static enum_table<character_task::handle_commands>  m_HandleOnSuccess;
    static enum_table<char_states_to_transition_to>     m_CharStatesToTransitionTo;

    object_affecter                     m_TaskAffecter;
    guid                                m_TaskApplyToGuid;

    character_task*                     m_Task[MAX_TASK_ARRAY_SIZE];
    int                                 m_TaskCount;

    character_task::handle_commands     m_OnSuccess;
    guid                                m_ActivateOnSuccess;

    int                                 m_CurrentTaskIndex;     //index into which task we are currently on
    char_states_to_transition_to        m_NextCharState;

    bool                               m_bEndingTask;
    bool                               m_bDelete;
    bool                               m_bStartActive;
    bool                               m_bActive;
    bool                               m_bBlink;
                       
};
