
#include "CharacterTaskSet.h"
#include "../Character.h"
#include "../../objectManager/ObjectPtr.h"
#include "../../xfiles/xfs.h"

#define MAX_TASK_STRING_LEN 255

typedef enum_pair<character_task::handle_commands>                  handle_commands_enum_pair;
typedef enum_pair<character_task_set::char_states_to_transition_to> handle_next_char_state;

static handle_commands_enum_pair s_HandleOnSuccess[] =
    {
        handle_commands_enum_pair("Retry at Top", character_task::HANDLE_COMMAND_RETRY_AT_TOP),
        handle_commands_enum_pair("Remove TaskList", character_task::HANDLE_COMMAND_DELETE_TASK),
        handle_commands_enum_pair("Do Nothing", character_task::HANDLE_COMMAND_DO_NOTHING),
        handle_commands_enum_pair(k_EnumEndStringConst, character_task::INVALID_HANDLE_COMMAND) //**MUST BE LAST**//
};

static handle_next_char_state s_NextCharState[] =
    {
        handle_next_char_state("Idle", character_task_set::CHAR_STATE_TRANS_IDLE),
        handle_next_char_state(k_EnumEndStringConst, character_task_set::INVALID_CHAR_STATE_TRANS) //**MUST BE LAST**//
};

enum_table<character_task::handle_commands>                  character_task_set::m_HandleOnSuccess(s_HandleOnSuccess);
enum_table<character_task_set::char_states_to_transition_to> character_task_set::m_CharStatesToTransitionTo(s_NextCharState);

const float c_Sphere_Radius = 50.0f;

static struct character_task_set_desc : public object_desc
{
    character_task_set_desc()
        : object_desc(Object::TYPE_CHARACTER_TASK,
                      "Character TaskList",
                      "SCRIPT",

                      Object::ATTR_NEEDS_LOGIC_TIME,

                      FLAGS_GENERIC_EDITOR_CREATE |
                          FLAGS_TARGETS_OBJS |
                          FLAGS_IS_DYNAMIC)
    {
    }

    virtual Object* Create(ObjectManager* om, collision_mgr*, ResourceManager* rm) { return new character_task_set(om, rm); }

} s_character_task_set_Desc;

const object_desc& character_task_set::GetTypeDesc() const
{
    return s_character_task_set_Desc;
}

const object_desc& character_task_set::GetObjectType()
{
    return s_character_task_set_Desc;
}

character_task_set::character_task_set(ObjectManager* om, ResourceManager* rm) : Object(om), resourceManager(rm)
{
    m_OnSuccess = character_task::HANDLE_COMMAND_DELETE_TASK;

    m_TaskApplyToGuid = 0;
    m_CurrentTaskIndex = 0;
    m_TaskCount = 0;

    m_NextCharState = CHAR_STATE_TRANS_IDLE;
    m_bEndingTask = false;
    m_bDelete = false;
    m_bStartActive = false;
    m_bActive = false;

    for (int i = 0; i < MAX_TASK_ARRAY_SIZE; i++) {
        m_Task[i] = NULL;
    }

    m_bBlink = false;
}

//==============================================================================
character_task_set::~character_task_set()
{
    for (int i = 0; i < MAX_TASK_ARRAY_SIZE; i++) {
        if (m_Task[i] != NULL) {
            delete m_Task[i];
            m_Task[i] = NULL;
        }
    }
}

BBox character_task_set::GetLocalBBox() const
{
    return BBox(Vector3(0, 0, 0), c_Sphere_Radius);
}

//=========================================================================

void character_task_set::OnEnumProp(prop_enum& List)
{
    Object::OnEnumProp(List);

    List.PropEnumHeader("TaskList", "The overall task list associated with this object", 0);

    int iTaskHeader = List.PushPath("TaskList\\");
    m_TaskAffecter.OnEnumProp(List, "Target");
    List.PopPath(iTaskHeader);

    List.PropEnumButton("TaskList\\AddTask", "Adds a new task to the Task List.", PROP_TYPE_MUST_ENUM);

    List.PropEnumInt("TaskList\\TaskCount", "HIDDEN", PROP_TYPE_DONT_SHOW);

    for (int i = 0; i < MAX_TASK_ARRAY_SIZE; i++) {
        if (m_Task[i]) {
            List.PropEnumString(xfs("TaskList\\Task[%d]", i), "An ordered task.", PROP_TYPE_HEADER);
            int iHeader = List.PushPath(xfs("TaskList\\Task[%d]\\", i));

            m_Task[i]->OnEnumProp(List);
            List.PopPath(iHeader);
        }
    }

    List.PropEnumBool("TaskList\\Start Active", "Does this task start active, if false a trigger will need to activate it.", 0);

    List.PropEnumHeader("TaskList\\OnSuccess", "The task was completed successfully.", 0);
    List.PropEnumEnum("TaskList\\OnSuccess\\Action", m_HandleOnSuccess.BuildString(), "What to do once the task is completed.", 0);
    List.PropEnumGuid("TaskList\\OnSuccess\\ActivateGuid", "Optional activation of an object such as a trigger.", 0);

    List.PropEnumEnum("TaskList\\OnSuccess\\NextState", m_CharStatesToTransitionTo.BuildString(), "Which state to transition the character to, when done.", 0);
}

//===========================================================================

bool character_task_set::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if (Object::OnProperty(objectManager, I)) {
        return true;
    }

    if (I.VarBool("TaskList\\Start Active", m_bStartActive)) {
        return true;
    }

    int iTaskHeader = I.PushPath("TaskList\\");
    if (m_TaskAffecter.OnProperty(I, "Target")) {
        return true;
    }

    I.PopPath(iTaskHeader);

    if (I.IsVar("TaskList\\AddTask")) {
        if (I.IsRead()) {
            I.SetVarButton("Add Task");
        } else {
            AddTasks();
        }

        return true;
    }

    if (I.IsVar("TaskList\\TaskCount")) {
        if (I.IsRead()) {
            I.SetVarInt(m_TaskCount);
        } else {
            AddTasks(I.GetVarInt());
        }

        return (true);
    }

    if (I.IsSimilarPath("TaskList\\Task")) {
        int iIndex = I.GetIndex(0);

        if (m_Task[iIndex]) {
            int iHeader = I.PushPath("TaskList\\Task[]\\");

            if (m_Task[iIndex]->OnProperty(objectManager, I)) {
                I.PopPath(iHeader);
                return true;
            }

            I.PopPath(iHeader);
        }
    }

    if (I.VarGUID("TaskList\\OnSuccess\\ActivateGuid", m_ActivateOnSuccess)) {
        return true;
    }

    if (I.IsVar("TaskList\\OnSuccess\\Action")) {
        if (I.IsRead()) {
            if (character_task_set::m_HandleOnSuccess.DoesValueExist(m_OnSuccess)) {
                I.SetVarEnum(character_task_set::m_HandleOnSuccess.GetString(m_OnSuccess));
            } else {
                I.SetVarEnum("INVALID");
            }
        } else {
            character_task::handle_commands HandleCommand;

            if (character_task_set::m_HandleOnSuccess.GetValue(I.GetVarEnum(), HandleCommand)) {
                m_OnSuccess = HandleCommand;
            }
        }

        return (true);
    }

    if (I.IsVar("TaskList\\OnSuccess\\NextState")) {
        if (I.IsRead()) {
            if (character_task_set::m_CharStatesToTransitionTo.DoesValueExist(m_NextCharState)) {
                I.SetVarEnum(character_task_set::m_CharStatesToTransitionTo.GetString(m_NextCharState));
            } else {
                I.SetVarEnum("INVALID");
            }
        } else {
            character_task_set::char_states_to_transition_to NextState;

            if (character_task_set::m_CharStatesToTransitionTo.GetValue(I.GetVarEnum(), NextState)) {
                m_NextCharState = NextState;
            }
        }

        return (true);
    }

    return false;
}

//===========================================================================

void character_task_set::AddTasks(int nCount)
{
    for (int i = 0; i < nCount; i++) {
        if (m_TaskCount < MAX_TASK_ARRAY_SIZE) {
            m_Task[m_TaskCount] = character_task::CreateTask(GetGuid(), objectManager, resourceManager);
            m_TaskCount++;
        } else {
            //we don't support that many tasks
            assert(false);
            return;
        }
    }
}

//=============================================================================

void character_task_set::RemoveTask(character_task* pTask)
{
    int i = 0;

    for (i = 0; i < MAX_TASK_ARRAY_SIZE; i++) {
        if (m_Task[i] == pTask) {
            delete m_Task[i];
            m_Task[i] = NULL;
            break;
        }
    }

    if (i == MAX_TASK_ARRAY_SIZE) {
        // x_DebugMsg("character_task_set::RemoveTask, Cannot find task in table.\n");
        assert(false);
        return;
    }

    //Shift the array to remove the empty slot...
    for (i++; i < MAX_TASK_ARRAY_SIZE; i++) {
        m_Task[i - 1] = m_Task[i];
    }

    m_Task[MAX_TASK_ARRAY_SIZE - 1] = NULL;

    m_TaskCount--;
}

//=============================================================================

void character_task_set::MoveTaskUp(character_task* pTask)
{
    int i = 0;

    for (i = 0; i < MAX_TASK_ARRAY_SIZE; i++) {
        if (m_Task[i] == pTask) {
            //found it
            break;
        }
    }

    if (i == MAX_TASK_ARRAY_SIZE) {
        // x_DebugMsg("character_task_set::MoveTask, Cannot find task in table.\n");
        assert(false);
        return;
    }

    if (i == 0) {
        //already at top of list
        return;
    }

    character_task* pOldTask = m_Task[i - 1];

    m_Task[i - 1] = pTask;
    m_Task[i] = pOldTask;
}

//=============================================================================

void character_task_set::MoveTaskDown(character_task* pTask)
{
    int i = 0;

    for (i = 0; i < MAX_TASK_ARRAY_SIZE; i++) {
        if (m_Task[i] == pTask) {
            //found it
            break;
        }
    }

    if (i == MAX_TASK_ARRAY_SIZE) {
        // x_DebugMsg("character_task_set::MoveTask, Cannot find task in table.\n");
        assert(false);
        return;
    }

    if (i == (m_TaskCount - 1)) {
        //already at bottom of list
        return;
    }

    character_task* pOldTask = m_Task[i + 1];

    m_Task[i + 1] = pTask;
    m_Task[i] = pOldTask;
}

//=============================================================================

void character_task_set::ActivateTask()
{
    if (m_bActive) {
        // x_DebugMsg("ERROR: Task System character_task_set::ActivateTask, you attempted to reactivate an already active task!\n");
        return;
    }

    ResetIndexPtrs(false);

    //do something
    Object* pObject = m_TaskAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        m_TaskApplyToGuid = pObject->GetGuid();
    } else {
        m_TaskApplyToGuid = 0;
        // x_DebugMsg("Failed to Activate Task due to invalid guid.\n");
        return;
    }

    Object* pCharObject = objectManager->GetObjectByGuid(m_TaskApplyToGuid);
    if (pCharObject && pCharObject->IsKindOf(character::GetRTTI()) == true) {
        ((character*)pCharObject)->SetPendingTaskListGuid(GetGuid());
    }
}

//=============================================================================

void character_task_set::OnActivate(bool Flag)
{
    Object* pCharObject = objectManager->GetObjectByGuid(m_TaskApplyToGuid);
    if (pCharObject && pCharObject->IsKindOf(character::GetRTTI()) == true) {
        ((character*)pCharObject)->SetupState(character_state::STATE_IDLE);
    }

    if (Flag) {
        ActivateTask();
        m_bActive = true;
    } else {
        //turn task off
        m_bActive = false;
        if (pCharObject && pCharObject->IsKindOf(character::GetRTTI()) == true) {
            ((character*)pCharObject)->SetPendingTaskListGuid(0);
        }
    }
}

//=============================================================================

bool character_task_set::AssignNextTask(float DeltaTime)
{
    m_bActive = true;

    bool bTasksLeft = false;
    while (!bTasksLeft) {
        if (m_CurrentTaskIndex < m_TaskCount && m_Task[m_CurrentTaskIndex]) {
            bTasksLeft = m_Task[m_CurrentTaskIndex]->ExecuteTask(DeltaTime);
        } else {
            //out of tasks, must be done
            OnTaskListFinished();
            if (m_OnSuccess == character_task::HANDLE_COMMAND_DELETE_TASK) {
                MarkForDeletion();
                break;
            }
        }

        if (!bTasksLeft) {
            //no good tasks left, so increment task pointer
            m_CurrentTaskIndex++;
        }
    }
    return bTasksLeft;
}

//=============================================================================

void character_task_set::OnTaskItemComplete()
{
    if (m_CurrentTaskIndex < m_TaskCount && m_Task[m_CurrentTaskIndex]) {
        m_Task[m_CurrentTaskIndex]->OnTaskItemCompleted();
    } else {
        //something went wrong somewhere... helpful huh
    }
}

//=============================================================================

void character_task_set::OnTaskFailure()
{
    if (m_CurrentTaskIndex < m_TaskCount && m_Task[m_CurrentTaskIndex]) {
        m_Task[m_CurrentTaskIndex]->OnTaskFailure();
    } else {
        //something went wrong somewhere... helpful huh
    }
}

//=============================================================================

bool character_task_set::OnTaskInterrupt()
{
    if (m_CurrentTaskIndex < m_TaskCount && m_Task[m_CurrentTaskIndex]) {
        return m_Task[m_CurrentTaskIndex]->OnTaskInterrupt();
    } else if (!m_bEndingTask) {
        //something went wrong somewhere... helpful huh
    }

    return false;
}

//=============================================================================

void character_task_set::OnTaskListFinished()
{
    if (m_ActivateOnSuccess != 0) {
        object_ptr<Object> ObjectPtr(m_ActivateOnSuccess, objectManager);

        if (ObjectPtr.IsValid()) {
            ObjectPtr.m_pObject->OnActivate(true);
        }
    }

    switch (m_OnSuccess) {
    case character_task::HANDLE_COMMAND_RETRY_AT_TOP:
        //restart tasks
        ResetIndexPtrs(false);
        m_CurrentTaskIndex = -1; //will get incremented to 0 below
        break;
    case character_task::HANDLE_COMMAND_DO_NOTHING:
    case character_task::HANDLE_COMMAND_DELETE_TASK:
    default:
    {
        Object* pCharObject = objectManager->GetObjectByGuid(m_TaskApplyToGuid);
        if (pCharObject && pCharObject->IsKindOf(character::GetRTTI()) == true) {
            m_bEndingTask = true; //ignore the interrupt

            character* pCharacter = (character*)pCharObject;
            switch (m_NextCharState) {
            case CHAR_STATE_TRANS_IDLE:
            default:
                pCharacter->SetupState(character_state::STATE_IDLE);
                break;
            }
        }
    } break;
    }
}

//=============================================================================

void character_task_set::ResetIndexPtrs(bool bOnlySubTasks)
{
    if (!bOnlySubTasks) {
        //reset main task list
        m_CurrentTaskIndex = 0;
    }

    //now reset sub task lists
    for (int i = 0; i < MAX_TASK_ARRAY_SIZE; i++) {
        if (m_Task[i]) {
            m_Task[i]->m_SubCurrentTaskIndex = 0;
        }
    }
}

//=============================================================================

void character_task_set::ResetTaskListToTop(void)
{
    ResetIndexPtrs(false);
}

//=============================================================================

void character_task_set::ResetTaskListToCurrent(void)
{
    ResetIndexPtrs(true);
}

//=============================================================================

void character_task_set::ResetTaskListToNext(void)
{
    ResetIndexPtrs(true);
    m_CurrentTaskIndex++;

    //make sure we don't go past the end of the array
    if (m_CurrentTaskIndex >= m_TaskCount) {
        m_CurrentTaskIndex = m_TaskCount - 1;
    }
}

//=============================================================================

void character_task_set::MarkForDeletion()
{
    //set up logic time
    m_bDelete = true;
}

//=============================================================================

void character_task_set::OnAdvanceLogic(float DeltaTime)
{
    (void)DeltaTime;

    //remove logic time immediately
    //only want 1 pass through unless reactivated
    //SetAttrBits( GetAttrBits() & ~Object::ATTR_NEEDS_LOGIC_TIME );

    if (m_bStartActive) {
        m_bStartActive = false;
        ActivateTask();
    }

    if (m_bActive) {
        //do object polling to test for failure
        if (m_TaskApplyToGuid != 0) {
            if (!objectManager->GetObjectByGuid(m_TaskApplyToGuid)) {
                //oh no object does not exist
                OnTaskFailure();
            }
        }
    }

    //do delete last
    if (m_bDelete) {
        //got logic time, must mean we need to delete ourselves
        objectManager->DestroyObject(GetGuid());
    }
}
