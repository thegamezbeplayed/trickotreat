//<====GMS2 EXPORT GENERATE CODE DO NOT EDIT!====>
//===============================

#ifndef ROOM_DATA_H
#define ROOM_DATA_H
#include "game_common.h"
#include "game_utils.h"

static const ObjectInstance room_instances[] = {
/*  {ENT_STATIC,"buildings/building-f.glb",1.5, 0.2f, 1,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"buildings/building-m.glb",-1.65, 0.2f, 1,270,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"buildings/building-g.glb",1.5, 0.2f, -0.25,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"buildings/building-a.glb",1.5, 0.2f, -1.5,90,1,0,0,{},1,{room_collisions[0]},2},
  //{ENT_MOB, "character-male-d.glb", -1.25, 0, 0.25,180, .33, 16, 4, {"Start"},1,{room_collisions[2]},1},
  //{ENT_MOB, "character-male-d.glb", 0.25, 0, -0.25,0, .33, 16, 4, {"Start"},1,{room_collisions[2]},1},
  */{ENT_PLAYER, "character-female-b.glb", 0, 0, 0,0, .25, 16, 0, {},1,{room_collisions[1]},0},
  /*{ENT_STATIC,"roads/road-straight.glb",0, 0, 0,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-crossing.glb",0, 0, 1,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/light-square.glb",-.6, 0.2f, 1.3,270,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/light-square.glb",.6, 0.2f, 1.3, 90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, -1,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/tile-low.glb",-2.5, 0, 0,90,4,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/tile-low.glb",2.5, 0, 0,90,4,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, 2,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, -2,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, -3,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, 3,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, 4,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, 5,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, 6,90,1,0,0,{},1,{room_collisions[0]},2},
  {ENT_STATIC,"roads/road-straight.glb",0, 0, 7,90,1,0,0,{},1,{room_collisions[0]},2},
  */{ENT_DONE,"",0, 0, 0,0,0,0,0,{},0,{},-1}
};

static const BehaviorData room_behaviors[] = {
  {"change_state_aggro",false,BT_LEAF,LeafChangeState,EVENT_NONE,STATE_AGGRO,0,{}},
  {"change_state_idle",false,BT_LEAF,LeafChangeState,EVENT_NONE,STATE_IDLE,0,{}},
  {"see_target", false,BT_LEAF,LeafCanSeeTarget,EVENT_NONE,STATE_NONE,0,{}},
  {"acquire_target", false,BT_LEAF,LeafAcquireTarget,EVENT_NONE,STATE_NONE,0,{}},
  {"Prep", true,BT_SEQUENCE,NULL,EVENT_NONE,STATE_NONE,3,{"see_target","change_state_aggro","acquire_target"}},
  {"change_state_prep",false,BT_LEAF,LeafChangeState,EVENT_NONE,STATE_PREP,0,{}},
  {"reset_status", false,BT_LEAF,LeafResetStatus,EVENT_NONE,STATE_NONE,0,{}},
  {"return_to_origin", false,BT_LEAF,LeafReturnToOrigin,EVENT_NONE,STATE_NONE,0,{}},
  {"stop_move", false,BT_LEAF,LeafStopMove,EVENT_NONE,STATE_NONE,0,{}},
  {"reset_cooldown", false,BT_LEAF,LeafResetCooldown,EVENT_ATTACK_RATE,STATE_NONE,0,{}},
  {"Start", true,BT_SEQUENCE,NULL,EVENT_NONE,STATE_NONE,5,{"reset_status","return_to_origin","stop_move","reset_cooldown","change_state_prep"}},
  {"acquire_destination", false,BT_LEAF,LeafAcquireDestination,EVENT_NONE,STATE_NONE,0,{}},
  {"can_attack_target", false,BT_LEAF,LeafCanAttackTarget,EVENT_NONE,STATE_NONE,0,{}},
  {"lunge_to_destination", false,BT_LEAF,LeafLungeToDestination,EVENT_NONE,STATE_NONE,0,{}},
  {"check_aggro", false,BT_SEQUENCE,NULL,EVENT_NONE,STATE_NONE,5,{"acquire_destination","can_attack_target","lunge_to_destination","stop_move","change_state_idle"}},
  {"acquire_destination", false,BT_LEAF,LeafAcquireDestination,EVENT_NONE,STATE_NONE,0,{}},
  {"Lunge", true,BT_SELECTOR,NULL,EVENT_NONE,STATE_NONE,2,{"check_aggro","change_state_prep"}},
};

#define ROOM_BEHAVIOR_COUNT 17

#endif // ROOM_DATA_H
