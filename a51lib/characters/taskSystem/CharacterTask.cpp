#include "CharacterTask.h"
#include "CharacterTaskSet.h"
#include "../../xfiles/xfs.h"
#include "../../objectManager/ObjectPtr.h"

static const int MAX_STRING_TASK_DESC_LEN = 255;

character_task* character_task::CreateTask(guid SetGuid, ObjectManager* om, ResourceManager* rm)
{
    character_task* pTask = new character_task(om, rm);
    pTask->m_SetGuid = SetGuid;
    return pTask;
}

typedef enum_pair<character_task::handle_commands> handle_commands_enum_pair;

static handle_commands_enum_pair s_HandleOnInterrupt[] =
    {
        handle_commands_enum_pair("Retry at current", character_task::HANDLE_COMMAND_RETRY_AT_CURRENT),
        handle_commands_enum_pair("Retry at Top", character_task::HANDLE_COMMAND_RETRY_AT_TOP),
        handle_commands_enum_pair("Next Task", character_task::HANDLE_COMMAND_MOVE_TO_NEXT_TASK),
        handle_commands_enum_pair("Remove TaskList", character_task::HANDLE_COMMAND_DELETE_TASK),
        handle_commands_enum_pair(k_EnumEndStringConst, character_task::INVALID_HANDLE_COMMAND) //**MUST BE LAST**//
};

static handle_commands_enum_pair s_HandleOnFailure[] =
    {
        handle_commands_enum_pair("Reassign at current", character_task::HANDLE_COMMAND_REASSIGN_AT_CURRENT),
        handle_commands_enum_pair("Reassign at top", character_task::HANDLE_COMMAND_REASSIGN_AT_TOP),
        handle_commands_enum_pair("Remove TaskList", character_task::HANDLE_COMMAND_DELETE_TASK),
        handle_commands_enum_pair(k_EnumEndStringConst, character_task::INVALID_HANDLE_COMMAND) //**MUST BE LAST**//
};

enum_table<character_task::handle_commands> character_task::m_HandleOnInterrupt(s_HandleOnInterrupt);
enum_table<character_task::handle_commands> character_task::m_HandleOnFailure(s_HandleOnFailure);

character_task::character_task(ObjectManager* om, ResourceManager* rm)
    : objectManager(om), resourceManager(rm)
{
    m_OnInterrupt = HANDLE_COMMAND_DELETE_TASK;
    m_OnFailure = HANDLE_COMMAND_DELETE_TASK;

    m_SubTasksChooser = actions_ex_base::TYPE_ACTION_AI_PATHTO_GUID;

    m_SubTaskCount = 0;
    m_SubCurrentTaskIndex = 0;

    for (int i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        m_SubTask[i] = NULL;
    }
}

character_task::~character_task()
{
    for (int i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i] != NULL) {
            delete m_SubTask[i];
            m_SubTask[i] = NULL;
        }
    }
}

void character_task::OnRender(int TaskId)
{
}
void character_task::OnEnumProp(prop_enum& List)
{
    List.PropEnumButton("MoveUp", "Move this task up the list.", PROP_TYPE_MUST_ENUM);
    List.PropEnumButton("MoveDown", "Move this task down the list.", PROP_TYPE_MUST_ENUM);
    List.PropEnumButton("DeleteTask", "Remove this Task from the List.", PROP_TYPE_MUST_ENUM);

    m_ResponseList.OnEnumProp(List);

    List.PropEnumHeader("OnSuccess", "The task was completed successfully.", 0);
    List.PropEnumGuid("OnSuccess\\ActivateGuid", "Optional activation of an object such as a trigger.", 0);

    List.PropEnumHeader("OnInterrupt", "While performing this task, the character was interrupted (Attacked, Saw Enemy, Heard Enemy)", 0);
    List.PropEnumEnum("OnInterrupt\\Action", m_HandleOnInterrupt.BuildString(), "What to do if we are interrupted during this task", 0);
    List.PropEnumGuid("OnInterrupt\\ActivateGuid", "Optional activation of an object such as a trigger.", 0);

    List.PropEnumHeader("OnFailure", "The character failed to perform the task (Character Died, or impossibly stuck)", 0);
    List.PropEnumEnum("OnFailure\\Action", m_HandleOnFailure.BuildString(), "What to do if we are interrupted during this task", 0);
    List.PropEnumGuid("OnFailure\\ActivateGuid", "Optional activation of an object such as a trigger.", 0);

    List.PropEnumEnum("Choose AI SubTask", actions_ex_base::m_ActionsAIEnum.BuildString(), "Types of AI actions available.", PROP_TYPE_DONT_SAVE);
    List.PropEnumEnum("Choose Meta SubTask", actions_ex_base::m_ActionsTaskEnum.BuildString(), "Types of Meta actions available.", PROP_TYPE_DONT_SAVE);
    List.PropEnumButton("Add SubTask", "Add a new subtask", PROP_TYPE_MUST_ENUM);

    int i = 0;
    for (i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i] != NULL) {
            List.PropEnumInt(xfs("SubTaskType[%d]", i), "", PROP_TYPE_DONT_SHOW);
        }
    }

    for (i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i]) {
            List.PropEnumString(xfs("SubTask[%d]", i), "An ordered sub-task.", PROP_TYPE_HEADER);
            int iHeader = List.PushPath(xfs("SubTask[%d]\\", i));

            m_SubTask[i]->OnEnumProp(List);
            List.PopPath(iHeader);
        }
    }
}

bool character_task::OnProperty(ObjectManager* objectManager, prop_query& I)
{
    if (m_ResponseList.OnProperty(objectManager, I)) {
        return true;
    }

    if (I.VarGUID("OnSuccess\\ActivateGuid", m_ActivateOnSuccess)) {
        return true;
    }

    if (I.IsVar("OnInterrupt\\Action")) {
        if (I.IsRead()) {
            if (character_task::m_HandleOnInterrupt.DoesValueExist(m_OnInterrupt)) {
                I.SetVarEnum(character_task::m_HandleOnInterrupt.GetString(m_OnInterrupt));
            } else {
                I.SetVarEnum("INVALID");
            }
        } else {
            character_task::handle_commands HandleCommand;

            if (character_task::m_HandleOnInterrupt.GetValue(I.GetVarEnum(), HandleCommand)) {
                m_OnInterrupt = HandleCommand;
            }
        }

        return (true);
    }

    if (I.VarGUID("OnInterrupt\\ActivateGuid", m_ActivateOnInterrupt)) {
        return true;
    }

    if (I.IsVar("OnFailure\\Action")) {
        if (I.IsRead()) {
            if (character_task::m_HandleOnFailure.DoesValueExist(m_OnFailure)) {
                I.SetVarEnum(character_task::m_HandleOnFailure.GetString(m_OnFailure));
            } else {
                I.SetVarEnum("INVALID");
            }
        } else {
            character_task::handle_commands HandleCommand;

            if (character_task::m_HandleOnFailure.GetValue(I.GetVarEnum(), HandleCommand)) {
                m_OnFailure = HandleCommand;
            }
        }

        return (true);
    }

    if (I.VarGUID("OnFailure\\ActivateGuid", m_ActivateOnFailure)) {
        return true;
    }

    if (I.IsVar("Choose AI SubTask")) {
        if (I.IsRead()) {
            if (actions_ex_base::m_ActionsAIEnum.DoesValueExist(m_SubTasksChooser)) {
                I.SetVarEnum(actions_ex_base::m_ActionsAIEnum.GetString(m_SubTasksChooser));
            } else {
                I.SetVarEnum("INVALID");
            }
        } else {
            actions_ex_base::action_ex_types SubTasks;

            if (actions_ex_base::m_ActionsAIEnum.GetValue(I.GetVarEnum(), SubTasks)) {
                m_SubTasksChooser = SubTasks;
            }
        }

        return (true);
    }

    if (I.IsVar("Choose Meta SubTask")) {
        if (I.IsRead()) {
            if (actions_ex_base::m_ActionsTaskEnum.DoesValueExist(m_SubTasksChooser)) {
                I.SetVarEnum(actions_ex_base::m_ActionsTaskEnum.GetString(m_SubTasksChooser));
            } else {
                I.SetVarEnum("INVALID");
            }
        } else {
            actions_ex_base::action_ex_types SubTasks;

            if (actions_ex_base::m_ActionsTaskEnum.GetValue(I.GetVarEnum(), SubTasks)) {
                m_SubTasksChooser = SubTasks;
            }
        }
        return (true);
    }

    if (I.IsVar("Add SubTask")) {
        if (I.IsRead()) {
            I.SetVarButton("Add");
        } else {
            AddSubtask(m_SubTasksChooser);
        }

        return true;
    }

    if (I.IsSimilarPath("SubTaskType[")) {
        int iIndex = I.GetIndex(1);

        assert(iIndex < MAX_SUB_TASK_ARRAY_SIZE && iIndex >= 0);

        if (I.IsRead()) {
            if (m_SubTask[iIndex] != NULL) {
                I.SetVarInt(m_SubTask[iIndex]->GetType());
            }
        } else {
            int SubTaskType = -1;

            SubTaskType = I.GetVarInt();

            //for backwards compatibility
            AddSubtask((actions_ex_base::action_ex_types)SubTaskType);
        }

        return (true);
    }

    if (I.IsSimilarPath("SubTask")) {
        int iIndex = I.GetIndex(1);

        assert(iIndex < MAX_SUB_TASK_ARRAY_SIZE && iIndex >= 0);

        if (I.IsVar("SubTask[]")) {
            if (I.IsRead()) {
                I.SetVarString(m_SubTask[iIndex]->GetDescription(), MAX_STRING_TASK_DESC_LEN);
            }

            return true;
        }

        if (m_SubTask[iIndex]) {
            int iHeader = I.PushPath("SubTask[]\\");

            if (m_SubTask[iIndex]->OnProperty(objectManager, I)) {
                I.PopPath(iHeader);
                return true;
            }

            I.PopPath(iHeader);
        }
    }

    //base class calls follow
    object_ptr<character_task_set> SetPtr(m_SetGuid, objectManager);
    if (!SetPtr.IsValid()) {
        return false;
    }

    if (I.IsVar("MoveUp")) {
        if (I.IsRead()) {
            I.SetVarButton("Up");
        } else {
            SetPtr.m_pObject->MoveTaskUp(this);
        }

        return true;
    }

    if (I.IsVar("MoveDown")) {
        if (I.IsRead()) {
            I.SetVarButton("Down");
        } else {
            SetPtr.m_pObject->MoveTaskDown(this);
        }

        return true;
    }

    if (I.IsVar("DeleteTask")) {
        if (I.IsRead()) {
            I.SetVarButton("Delete");
        } else {
            SetPtr.m_pObject->RemoveTask(this);
        }

        return true;
    }

    return false;
}

void character_task::AddSubtask(actions_ex_base::action_ex_types Type)
{
    if (m_SubTaskCount < MAX_SUB_TASK_ARRAY_SIZE) {
        m_SubTask[m_SubTaskCount] = (action_ai_base*)actions_ex_base::CreateAction(Type, 0, objectManager, resourceManager);
        m_SubTask[m_SubTaskCount]->SetTaskOwner(this);
        if (m_SubTask[m_SubTaskCount]->IsKindOf(action_ai_base::GetRTTI())) {
            action_ai_base& actionAIBase = action_ai_base::GetSafeType(*m_SubTask[m_SubTaskCount]);
            actionAIBase.SetResponseFlags(m_ResponseList.GetFlags());
        }
        m_SubTaskCount++;
    } else {
        //we don't support that many subtasks
        assert(false);
        return;
    }
}

void character_task::RemoveSubTask(action_ai_base* pSubTask)
{
    int i = 0;

    for (i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i] == pSubTask) {
            delete m_SubTask[i];
            m_SubTask[i] = NULL;
            break;
        }
    }

    if (i == MAX_SUB_TASK_ARRAY_SIZE) {
        //x_DebugMsg("character_task::RemoveSubTask, Cannot find task in table.\n");
        assert(false);
        return;
    }

    //Shift the array to remove the empty slot...
    for (i++; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        m_SubTask[i - 1] = m_SubTask[i];
    }

    m_SubTask[MAX_SUB_TASK_ARRAY_SIZE - 1] = NULL;

    m_SubTaskCount--;
}

int character_task::GetSubTaskIndex(action_ai_base* pSubTask)
{
    for (int i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i] == pSubTask) {
            //found it
            return i;
        }
    }

    return -1;
}

void character_task::SetSubTaskIndex(action_ai_base* pSubTask, int Index)
{
    if (Index < 0) {
        return;
    }

    if (!pSubTask) {
        return;
    }

    //if the index is too high, set it to the highest used index
    if (Index >= m_SubTaskCount) {
        Index = m_SubTaskCount - 1;
    }

    for (int i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i] == pSubTask) {
            //found the right action, first shift the array to fill in the empty spot
            for (i++; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
                m_SubTask[i - 1] = m_SubTask[i];
            }
            m_SubTask[MAX_SUB_TASK_ARRAY_SIZE - 1] = NULL;

            //now clear out the desired index
            for (i = MAX_SUB_TASK_ARRAY_SIZE - 1; i > Index; i--) {
                m_SubTask[i] = m_SubTask[i - 1];
            }
            m_SubTask[Index] = pSubTask;

            return;
        }
    }

    assert(false);
}

void character_task::MoveSubTaskUp(action_ai_base* pSubTask)
{
    int i = 0;

    for (i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i] == pSubTask) {
            //found it
            break;
        }
    }

    if (i == MAX_SUB_TASK_ARRAY_SIZE) {
        //x_DebugMsg("character_task::MoveSubTask, Cannot find task in table.\n");
        assert(false);
        return;
    }

    if (i == 0) {
        //already at top of list
        return;
    }

    actions_ex_base* pOldSubTask = m_SubTask[i - 1];

    m_SubTask[i - 1] = pSubTask;
    m_SubTask[i] = pOldSubTask;
}

void character_task::MoveSubTaskDown(action_ai_base* pSubTask)
{
    int i = 0;

    for (i = 0; i < MAX_SUB_TASK_ARRAY_SIZE; i++) {
        if (m_SubTask[i] == pSubTask) {
            //found it
            break;
        }
    }

    if (i == MAX_SUB_TASK_ARRAY_SIZE) {
        //x_DebugMsg("character_task::MoveSubTask, Cannot find task in table.\n");
        assert(false);
        return;
    }

    if (i == (m_SubTaskCount - 1)) {
        //already at bottom of list
        return;
    }

    actions_ex_base* pOldSubTask = m_SubTask[i + 1];

    m_SubTask[i + 1] = pSubTask;
    m_SubTask[i] = pOldSubTask;
}

//return true if there is a good task
bool character_task::ExecuteTask(float DeltaTime)
{
    if (m_SubCurrentTaskIndex < m_SubTaskCount) {
        if (m_SubTask[m_SubCurrentTaskIndex]) {
            // make sure our affector and flags are properly setup.
            if (m_SubTask[m_SubCurrentTaskIndex]->IsKindOf(action_ai_base::GetRTTI())) {
                action_ai_base& actionAIBase = action_ai_base::GetSafeType(*m_SubTask[m_SubCurrentTaskIndex]);
                actionAIBase.SetResponseFlags(m_ResponseList.GetFlags());
                object_ptr<character_task_set> SetPtr(m_SetGuid, objectManager);
                if (SetPtr.IsValid()) {
                    actionAIBase.SetCharacterAffecter(SetPtr.m_pObject->GetObjectAffecter());
                }
                // then execute!
                m_SubTask[m_SubCurrentTaskIndex]->Execute(DeltaTime);
            } else {
                if (m_SubTask[m_SubCurrentTaskIndex]->Execute(DeltaTime)) {
                    OnTaskItemCompleted();
                }
            }
            return true;
        }
    }

    //no sub tasks left in this task
    return false;
}

void character_task::OnTaskItemCompleted()
{
    m_SubCurrentTaskIndex++;

    if (m_SubCurrentTaskIndex >= m_SubTaskCount) {
        //must be last subtask
        if (m_ActivateOnSuccess != 0) {
            object_ptr<Object> ObjectPtr(m_ActivateOnSuccess, objectManager);

            if (ObjectPtr.IsValid()) {
                ObjectPtr.m_pObject->OnActivate(true);
            }
        }
    }
}

void character_task::OnTaskFailure()
{
    //handle failure cases
    switch (m_OnFailure) {
    case HANDLE_COMMAND_REASSIGN_AT_CURRENT:

        break;
    case HANDLE_COMMAND_REASSIGN_AT_TOP:

        break;
    case HANDLE_COMMAND_DELETE_TASK:
    {
        object_ptr<character_task_set> SetPtr(m_SetGuid, objectManager);
        if (SetPtr.IsValid()) {
            SetPtr.m_pObject->MarkForDeletion();
        }
    } break;
    default:
        assert(false);
        break;
    }

    if (m_ActivateOnFailure != 0) {
        object_ptr<Object> ObjectPtr(m_ActivateOnFailure, objectManager);

        if (ObjectPtr.IsValid()) {
            ObjectPtr.m_pObject->OnActivate(true);
        }
    }
}

bool character_task::OnTaskInterrupt()
{
    bool bReturn = false;

    if (m_ActivateOnInterrupt != 0) {
        object_ptr<Object> ObjectPtr(m_ActivateOnInterrupt, objectManager);

        if (ObjectPtr.IsValid()) {
            ObjectPtr.m_pObject->OnActivate(true);
        }
    }

    object_ptr<character_task_set> SetPtr(m_SetGuid, objectManager);
    if (!SetPtr.IsValid()) {
        return false;
    }

    // handle interrupt cases
    switch (m_OnInterrupt) {
    case HANDLE_COMMAND_RETRY_AT_CURRENT:
        m_SubCurrentTaskIndex = 0;
        SetPtr.m_pObject->ResetTaskListToCurrent();
        bReturn = true;
        break;
    case HANDLE_COMMAND_RETRY_AT_TOP:
        m_SubCurrentTaskIndex = 0;
        SetPtr.m_pObject->ResetTaskListToTop();
        bReturn = true;
        break;
    case HANDLE_COMMAND_REASSIGN_AT_CURRENT:
        assert(false);
        break;
    case HANDLE_COMMAND_REASSIGN_AT_TOP:
        assert(false);
        break;
    case HANDLE_COMMAND_MOVE_TO_NEXT_TASK:
        m_SubCurrentTaskIndex = 0;
        SetPtr.m_pObject->ResetTaskListToNext();
        bReturn = true;
        break;
    case HANDLE_COMMAND_DELETE_TASK:
        SetPtr.m_pObject->MarkForDeletion();
        break;
    default:
        assert(false);
        break;
    }

    return bReturn;
}
