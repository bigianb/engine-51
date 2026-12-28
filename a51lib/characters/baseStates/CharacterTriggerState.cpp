
#include "CharacterTriggerState.h"
#include "../../objects/triggerEx/TriggerExObject.h"
#include "../../objects/triggerEx/actions/action_ai_base.h"
#include "../Character.h"

#include "../taskSystem/CharacterTaskSet.h"

character_trigger_state::character_trigger_state(character& Character, states State)
    : character_state(Character, State)
{
    m_PostTriggerTarget = NULL_GUID;
}

void character_trigger_state::OnEnter()
{
    m_TaskCompleted = false;
    m_CharacterBase.ClearInitialState();
    m_TriggerData = m_CharacterBase.GetTriggerStateData();

    // clear our target so we don't immediately switch out to attack state.
    m_CharacterBase.SetTargetGuid(0);
    m_CharacterBase.ClearSoundHeard();
    m_CharacterBase.SetAwarenessLevel(character::AWARENESS_NONE);
    m_BaseAnimPlayRate = m_CharacterBase.GetLocoPointer()->GetStateAnimRate(loco::STATE_PLAY_ANIM);
    character_state::OnEnter();
}

int character_trigger_state::UpdatePhase(float DeltaTime)
{
    int newPhase = PHASE_NONE;
    switch (m_CurrentPhase) {
    case PHASE_NONE:
        switch (m_TriggerData.m_ActionType) {
        case action_ai_base::AI_ATTACK_GUID:
            newPhase = PHASE_TRIGGER_ATTACK_TARGET;
            break;
        case action_ai_base::AI_PATHFIND_TO_GUID:
            newPhase = PHASE_TRIGGER_GOTO_TARGET;
            break;
        case action_ai_base::AI_LOOK_AT_GUID:
            newPhase = PHASE_TRIGGER_LOOKAT_TARGET;
            break;
        case action_ai_base::AI_DIALOG_LINE:
            newPhase = PHASE_TRIGGER_DIALOG;
            break;
        case action_ai_base::AI_PLAY_ANIMATION:
            newPhase = PHASE_TRIGGER_DO_ACTION;
            break;
        case action_ai_base::AI_SEARCHTO_GUID:
            newPhase = PHASE_TRIGGER_SEARCH_FOR_TARGET;
            break;
        case action_ai_base::AI_DEATH:
            newPhase = PHASE_TRIGGER_DEATH;
            break;
        default:
            assert(false);
            break;
        }
        break;
    case PHASE_TRIGGER_GOTO_TARGET:
        if (m_CharacterBase.GetGoalCompleted()) {
            if (m_TriggerData.m_MustSucceed && !m_CharacterBase.GetGoalSucceeded()) {
                newPhase = m_CurrentPhase;
            } else if (m_TriggerData.m_UnionData.m_PathfindData.m_YawDifference < R_180 &&
                       m_CharacterBase.GetGoalSucceeded()) {
                // check, are we within the yawdiff, if so no turn.
                Object* actionObject = m_CharacterBase.getObjectManager()->GetObjectByGuid(m_TriggerData.m_ActionFocus);
                if (actionObject) {
                    // create the location
                    Vector3 positionFacing(0.0f, 0.0f, 2000.0f);
                    positionFacing.Rotate(actionObject->GetL2W().GetRotation());
                    Radian markerYaw = positionFacing.GetYaw();
                    Radian characterYaw = m_CharacterBase.GetYaw();
                    if (fabs(x_MinAngleDiff(markerYaw, characterYaw)) <= m_TriggerData.m_UnionData.m_PathfindData.m_YawDifference) {
                        m_TaskCompleted = true;
                    } else {
                        newPhase = PHASE_TRIGGER_TURNTO_LOCATION;
                    }
                }
            } else {
                m_TaskCompleted = true;
            }
        }
        break;
    case PHASE_TRIGGER_LOOKAT_TARGET:
    case PHASE_TRIGGER_TURNTO_LOCATION:
    case PHASE_TRIGGER_DIALOG:
    case PHASE_TRIGGER_DO_ACTION:
        if (m_CharacterBase.GetGoalCompleted()) {
            if (m_TriggerData.m_MustSucceed && !m_CharacterBase.GetGoalSucceeded()) {
                newPhase = m_CurrentPhase;
            } else {
                m_TaskCompleted = true;
            }
        }
        break;
    case PHASE_TRIGGER_ATTACK_TARGET:
    case PHASE_TRIGGER_SEARCH_FOR_TARGET:
    case PHASE_TRIGGER_DEATH:
        m_TaskCompleted = true;
        break;
    default:
        if (m_CurrentPhase >= PHASE_BASE_COUNT) {
            assert(false); //,"Invalid Current Phase" );
        }
    };

    // trigger state does not obey the base state.
    int basePhase = character_state::UpdatePhase(DeltaTime);
    if (basePhase != PHASE_NONE &&
        !m_CharacterBase.GetRootWhenIdle()) {
        newPhase = basePhase;
    }
    return newPhase;
}

void character_trigger_state::ChangePhase(int newPhase)
{
    Object* actionObject = nullptr;
    Vector3 positionFacing;
    switch (newPhase) {
    case PHASE_TRIGGER_ATTACK_TARGET:
    {
        m_CharacterBase.SetTargetGuid(m_TriggerData.m_ActionFocus);
    } break;
    case PHASE_TRIGGER_GOTO_TARGET:
        if (m_TriggerData.m_UnionData.m_PathfindData.m_Retreating) {
            m_CharacterBase.SetRetreatFromTargetGoal(m_TriggerData.m_ActionFocus, Vector3(0.0f, 0.0f, 0.0f), m_TriggerData.m_UnionData.m_PathfindData.m_MoveStyle, m_TriggerData.m_UnionData.m_PathfindData.m_Distance);
        } else {
            m_CharacterBase.SetGotoTargetGoal(m_TriggerData.m_ActionFocus, Vector3(0.0f, 0.0f, 0.0f), m_TriggerData.m_UnionData.m_PathfindData.m_MoveStyle, m_TriggerData.m_UnionData.m_PathfindData.m_Distance, (m_TriggerData.m_UnionData.m_PathfindData.m_Distance < 0.0f));
        }
        break;
    case PHASE_TRIGGER_TURNTO_LOCATION:
        // get the facing of our previous target and face that exact same direction.
        actionObject = m_CharacterBase.getObjectManager()->GetObjectByGuid(m_TriggerData.m_ActionFocus);
        if (actionObject) {
            // create the location
            positionFacing = Vector3(0.0f, 0.0f, 2000.0f);
            positionFacing.Rotate(actionObject->GetL2W().GetRotation());
            positionFacing += actionObject->GetPosition();

            m_CharacterBase.SetTurnToLocationGoal(positionFacing, m_TriggerData.m_UnionData.m_PathfindData.m_YawDifference, true);
        }
        break;
    case PHASE_TRIGGER_LOOKAT_TARGET:
        m_CharacterBase.SetLookAtTargetGoal(m_TriggerData.m_ActionFocus, Vector3(0.0f, 0.0f, 0.0f), m_TriggerData.m_UnionData.m_LookatData.m_LookatDistance, m_TriggerData.m_UnionData.m_LookatData.m_LookatFOV, m_TriggerData.m_UnionData.m_LookatData.m_LookatHead);
        m_CharacterBase.SetOverrideLookatInterest(m_TriggerData.m_ActionFocus);
        break;
    case PHASE_TRIGGER_DIALOG:
        m_CharacterBase.SetSayDialogGoal(m_TriggerData.m_UnionData.m_DialogData.m_SoundName,
                                         m_TriggerData.m_UnionData.m_DialogData.m_AnimName,
                                         m_TriggerData.m_UnionData.m_DialogData.m_AnimGroupName,
                                         DEFAULT_BLEND_TIME,
                                         m_TriggerData.m_UnionData.m_DialogData.m_AnimFlags,
                                         m_TriggerData.m_UnionData.m_DialogData.m_SoundFlags,
                                         m_TriggerData.m_UnionData.m_DialogData.m_BlockOnDialog,
                                         m_TriggerData.m_UnionData.m_DialogData.m_KillAnim,
                                         m_TriggerData.m_UnionData.m_DialogData.m_AnimBlendTime);
        break;
    case PHASE_TRIGGER_DO_ACTION:
    {
        m_CharacterBase.GetLocoPointer()->SetStateAnimRate(loco::STATE_PLAY_ANIM, 1.0f);
        Object* scaleTarget = m_CharacterBase.getObjectManager()->GetObjectByGuid(m_TriggerData.m_ActionFocus);
        if (scaleTarget) {
            m_CharacterBase.SetScaledPlayAnimationGoal(m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimName,
                                                       m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimGroupName,
                                                       m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimBlendTime,
                                                       m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimFlags,
                                                       m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimPlayTime,
                                                       scaleTarget->GetPosition());
        } else {
            m_CharacterBase.SetPlayAnimationGoal(m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimName,
                                                 m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimGroupName,
                                                 DEFAULT_BLEND_TIME,
                                                 m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimFlags,
                                                 m_TriggerData.m_UnionData.m_PlayAnimData.m_AnimPlayTime);
        }
    } break;
    case PHASE_TRIGGER_SEARCH_FOR_TARGET:
        if (m_CharacterBase.HasState(STATE_SEARCH)) {
            actionObject = m_CharacterBase.getObjectManager()->GetObjectByGuid(m_TriggerData.m_ActionFocus);
            if (actionObject) {
                m_CharacterBase.SetLastLocationOfInterest(actionObject->GetPosition());
                m_CharacterBase.SetLastKnownLocationOfTarget(actionObject->GetPosition());
                m_CharacterBase.SetupState(STATE_SEARCH);
            }
        } else {
            m_CharacterBase.SetupState(STATE_IDLE);
        }
        break;

    case PHASE_TRIGGER_DEATH:
    {
        // Switch to death state
        m_CharacterBase.SetupState(STATE_DEATH);
    } break;

    default:
        if (newPhase >= PHASE_BASE_COUNT) {
            assert(false); //,"Invalid New Phase " );
        }
    }
    character_state::ChangePhase(newPhase);
}

character_state::states character_trigger_state::UpdateState(float DeltaTime)
{
    (void)DeltaTime;
    if (m_TaskCompleted) {
        return ((character_state::states)m_TriggerData.m_NextAiState);
    } else if (m_CharacterBase.GetAwarenessLevel() != character::AWARENESS_NONE &&
               m_CharacterBase.GetAwarenessLevel() != character::AWARENESS_COMBAT_READY) {
        /*
        LOG_MESSAGE( "character::Trigger Break", "Trigger %08X:%08X Character %08X:%08X due to awareness change to state %s",
            GetTriggerGuid().GetHigh(),
            GetTriggerGuid().GetLow(),
            m_CharacterBase.GetGuid().GetHigh(),
            m_CharacterBase.GetGuid().GetLow(),
            m_CharacterBase.GetStateName(m_CharacterBase.GetStateFromAwareness()) );
            */
        return m_CharacterBase.GetStateFromAwareness();
    }
    return STATE_NULL;
}

void character_trigger_state::OnThink()
{
    character_state::OnThink();
}

bool character_trigger_state::OnExit(void)
{
    m_CharacterBase.GetLocoPointer()->SetStateAnimRate(loco::STATE_PLAY_ANIM, m_BaseAnimPlayRate);
    if (m_TriggerData.m_TriggerGuid && m_TriggerData.m_Blocking) {
        Object* pObject = m_CharacterBase.getObjectManager()->GetObjectByGuid(m_TriggerData.m_TriggerGuid);
        if (pObject && pObject->IsKindOf(trigger_ex_object::GetRTTI())) {
            trigger_ex_object& tempTrigger = trigger_ex_object::GetSafeType(*pObject);
            tempTrigger.ReleaseBlocking();
        }
    } else if (m_TriggerData.m_TaskListGuid) {
        Object* pObject = m_CharacterBase.getObjectManager()->GetObjectByGuid(m_TriggerData.m_TaskListGuid);
        if (pObject && pObject->IsKindOf(character_task_set::GetRTTI())) {
            character_task_set& taskSet = character_task_set::GetSafeType(*pObject);
            if (m_TaskCompleted) {
                taskSet.OnTaskItemComplete();
            } else {
                taskSet.OnTaskInterrupt();
            }
        }
    }

    // set up the target if we have one.
    if (m_PostTriggerTarget != NULL_GUID) {
        m_CharacterBase.SetTargetGuid(m_PostTriggerTarget);
    }

    return character_state::OnExit();
}

void character_trigger_state::OnRender()
{
}

bool character_trigger_state::IgnoreFlinches()
{
    return false;
}

bool character_trigger_state::OnPain(const pain& Pain)
{
    if (m_TriggerData.m_ResponseList.HasFlags(response_list::RF_INVINCIBLE)) {
        return false;
    }
    return character_state::OnPain(Pain);
}

void character_trigger_state::OnEnumProp(prop_enum& List)
{
}

bool character_trigger_state::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{

    return false;
}

const char* character_trigger_state::GetPhaseName(int thePhase)
{
    int namedPhase = thePhase;
    if (namedPhase == PHASE_NONE) {
        namedPhase = m_CurrentPhase;
    }

    switch (namedPhase) {
    case PHASE_TRIGGER_ATTACK_TARGET:
        return "PHASE_TRIGGER_ATTACK_TARGET";
        break;
    case PHASE_TRIGGER_GOTO_TARGET:
        return "PHASE_TRIGGER_GOTO_TARGET";
        break;
    case PHASE_TRIGGER_LOOKAT_TARGET:
        return "PHASE_TRIGGER_LOOKAT_TARGET";
        break;
    case PHASE_TRIGGER_TURNTO_LOCATION:
        return "PHASE_TRIGGER_TURNTO_LOCATION";
        break;
    case PHASE_TRIGGER_DIALOG:
        return "PHASE_TRIGGER_DIALOG";
        break;
    case PHASE_TRIGGER_DO_ACTION:
        return "PHASE_TRIGGER_DO_ACTION";
        break;
    case PHASE_TRIGGER_DEATH:
        return "PHASE_TRIGGER_DEATH";
        break;
    }
    return character_state::GetPhaseName(thePhase);
}
