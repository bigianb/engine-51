#pragma once

#include "Loco.h"


class prop_enum ;
class prop_query ;


//=========================================================================
// DESCRIPTION:
//  Automatically adds the specified locomotion animations flag
//  properties to the property list.
//-------------------------------------------------------------------------
// IN:
//  rPropList     - The property list container
//  PropAnimFlags - The flags for which you want properties to be added
//  CurrAnimFlags - The current animation flag values you have
//-------------------------------------------------------------------------
// OUT:
//  None
//=========================================================================
void LocoUtil_OnEnumPropAnimFlags( prop_enum& rPropList, 
                                          uint32_t PropAnimFlags,
                                          uint32_t CurrAnimFlags ) ;



//=========================================================================
// DESCRIPTION:
//  Automatically updates your animation members from the properties
//  NOTE: You must use in conjuction with "LocoUtil_OnEnumPropAnimFlags"
//-------------------------------------------------------------------------
// IN:
//  rPropQuery    - The current property you are querying
//  AnimGroupName - String manger index of the animation group name
//  AnimName      - String manger index of the animation name
//  AnimFlags     - The current animation flag values you have
//  PlayTime      - The current play time value you have
//-------------------------------------------------------------------------
// OUT:
//  AnimGroupName - String manger index of the animation group name
//  AnimName      - String manger index of the animation name
//  AnimFlags     - The current animation flag values you have
//  PlayTime      - The current play time value you have
//=========================================================================
bool LocoUtil_OnPropertyAnimFlags( prop_query& rPropQuery, 
                                           int& AnimGroupName, 
                                           int& AnimName, 
                                           uint32_t& AnimFlags, 
                                           float& PlayTime ) ;

// Same as above function, but you don't need a "PlayTime" parameter
bool LocoUtil_OnPropertyAnimFlags( prop_query& rPropQuery, 
                                           int& AnimGroupName, 
                                           int& AnimName, 
                                           uint32_t& AnimFlags ) ;

// Same as above function, but you don't need a "PlayTime" parameter and it sets the anim group name
bool LocoUtil_OnPropertyAnimFlags(         prop_query& rPropQuery, 
                                                   int& AnimGroupName, 
                                                   int& AnimName, 
                                                   uint32_t& AnimFlags,
                                    AnimGroup::handle& hAnimGroup ) ;


