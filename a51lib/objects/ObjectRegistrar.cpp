#include "ObjectRegistrar.h"

#include "AnimSurface.h"
#include "Coupler.h"
#include "Door.h"
#include "HudObject.h"
#include "InputSetting.h"
#include "LevelSettings.h"
#include "ParticleEmiter.h"
#include "Path.h"
#include "Player.h"
#include "Tracker.h"
#include "triggerEx/TriggerExObject.h"
#include "../characters/God.h"

void ObjectRegistrar::RegisterObjects(std::vector<const object_desc*>& objectDescriptors)
{
    objectDescriptors.push_back(&anim_surface::GetObjectType());
    objectDescriptors.push_back(&coupler::GetObjectType());
    objectDescriptors.push_back(&door::GetObjectType());
    objectDescriptors.push_back(&HudObject::GetObjectType());
    objectDescriptors.push_back(&input_setting::GetObjectType());
    objectDescriptors.push_back(&level_settings::GetObjectType());
    objectDescriptors.push_back(&particle_emitter::GetObjectType());
    objectDescriptors.push_back(&path::GetObjectType());
    objectDescriptors.push_back(&player::GetObjectType());
    objectDescriptors.push_back(&God::GetObjectType());
    objectDescriptors.push_back(&tracker::GetObjectType());
    objectDescriptors.push_back(&trigger_ex_object::GetObjectType());
    // Add more object descriptors here
    // objectDescriptors.push_back(new SomeOtherObjectDesc());
}
