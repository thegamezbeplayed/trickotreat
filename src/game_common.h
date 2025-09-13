#ifndef __GAME_COMMON__
#define __GAME_COMMON__

#include <stddef.h>
#include "raylib.h"

#define MAX_EVENTS 16
#define MAX_BINDINGS 2

#define HAS_FLAG(f,cond) (((f) & (cond)) != 0)
#define HAS_ALL_FLAGS(f,mask) (((f) & (mask)) == (mask))
#define EPS 1e-6f
#define VECTOR3_ZERO   (Vector3){ 0.0f, 0.0f, 0.0f }
#define VECTOR3_ONE    (Vector3){ 1.0f, 1.0f, 1.0f }
#define VECTOR3_UP     (Vector3){ 0.0f, 1.0f, 0.0f }
#define VECTOR3_DOWN   (Vector3){ 0.0f,-1.0f, 0.0f }
#define VECTOR3_LEFT   (Vector3){1.0f, 0.0f, 0.0f }
#define VECTOR3_RIGHT  (Vector3){ -1.0f, 0.0f, 0.0f }
#define VECTOR3_FORWARD (Vector3){ 0.0f, 0.0f, 1.0f }
#define VECTOR3_BACK   (Vector3){ 0.0f, 0.0f,-1.0f }
#define Vector3X(x) ((Vector3){ (x), 0.0f, 0.0f })
#define Vector3Y(y) ((Vector3){ 0.0f, (y), 0.0f })
#define Vector3Z(z) ((Vector3){ 0.0f, 0.0f, (z) })

typedef struct {
  Vector3 normal;
  Vector3 verts[4];
} face_t;
static inline bool HasAllFlags(unsigned int f, unsigned int mask){
//    TraceLog(LOG_INFO,"flags=%d mask=%d (f&mask)=%d\n", f, mask, (f & mask));

  return (f & mask) == mask;
}

typedef struct { float min, max; } Interval;

typedef enum{
  CONDITION_NONE    = 0,
  CONDITION_MOVING = 1 << 0,
  CONDITION_GROUNDED = 1 <<1,
  CONDITION_AIRBORNE = 1 <<2,
  CONDITION_JUMP = 1<<3,
  CONDITION_FREEFALL = 1<<4,
  CONDITION_RUN = 1<<5,
  CONDITION_AGREE = 1<<6
}ConditionFlags;

typedef enum {
  ENT_NONE,
  ENT_PLAYER,
  ENT_STATIC,
  ENT_MOB,
  ENT_BLANK,
  ENT_DONE
}EntityType;

typedef enum {
  ATTACK_MELEE,
  ATTACK_RANGED
} AttackType;

//====EVENTS===>
typedef enum{
  EVENT_GAME_PROCESS,
  EVENT_INTERACTION,
  EVENT_SPAWN,
  EVENT_ACTION_INPUT,
  EVENT_ATTACK_INPUT,
  EVENT_JUMP_INPUT,
  EVENT_ATTACK_RATE,
  EVENT_PLAY_SFX,
  EVENT_NONE
} EventType;

typedef void (*CooldownCallback)(void* params);

typedef struct{
  EventType         type;
  int               duration;
  int               elapsed;
  bool              is_complete;
  bool              is_recycled;
  void*             on_end_params;
  CooldownCallback  on_end;
}cooldown_t;

cooldown_t* InitCooldown(int dur, EventType type, CooldownCallback on_end_callback, void* params);
void UnloadCooldown(cooldown_t* cd);

typedef struct{
  cooldown_t  cooldowns[MAX_EVENTS];
  bool        cooldown_used[MAX_EVENTS];
}events_t;

events_t* InitEvents();
void UnloadEvents(events_t* ev);
int AddEvent(events_t* pool, cooldown_t* cd);
void StepEvents(events_t* pool);
bool CheckEvent(events_t* pool, EventType);
void ResetEvent(events_t* pool, EventType);

//<======EVENTS>
typedef enum{
  TEAM_PLAYER,
  TEAM_ENEMIES,
  TEAM_ENVIROMENT,
  TEAM_NONE
}TeamName;

typedef enum {
  SHAPE_BLANK,
  SHAPE_CIRCLE,
  SHAPE_RECTANGLE,
  SHAPE_TRIANGLE,
  SHAPE_CUBE,
  SHAPE_SPHERE,
  SHAPE_FACE,
  SHAPE_NONE
} ShapeType;

typedef enum{
  FACE_ALL,
  FACE_TOP,
  FACE_BOT,
  FACE_NONE
}FaceType;

typedef enum {
  COL_GROUND,
  COL_WALL,
  COL_DYNAMIC,
  COL_KINEMATIC,
  COL_NONE
}CollisionType;

typedef struct{
  FaceType      face;
  CollisionType col_type;
  ShapeType     shape;
  float         restitution;
}collider_def_t;

static const collider_def_t room_collisions[] = {
  {FACE_TOP,COL_GROUND,SHAPE_FACE,1.0f},
  {FACE_ALL,COL_DYNAMIC,SHAPE_CUBE,1.0f},
  {FACE_ALL,COL_KINEMATIC,SHAPE_CUBE,0.75f}
};

typedef enum{
  STATE_NONE,//if ent_t is properly initalized to {0} this is already set
  STATE_SPAWN,//Should only be set after NONE
  STATE_IDLE, //should be able to move freely between these ==>
  STATE_PREP,
  STATE_AGGRO,
  STATE_ATTACK,
  STATE_DIE,//<===== In MOST cases. Should not be able to go down from DIE
  STATE_END//sentinel entity state should never be this or greater
}EntityState;

typedef enum{
  OBJECT_NONE,//if ent_t is properly initalized to {0} this is already set
  OBJECT_START,//Should only be set after NONE
  OBJECT_PAUSE,
  OBJECT_RUN,
  OBJECT_FINISH,
  OBJECT_END//sentinel entity state should never be this or greater
}ObjectState;

typedef struct {
  const char* name;
  EntityState   state;
}EntityStateAlias;

static EntityStateAlias ent_state_alias[STATE_END] = {
  {"STATE_IDLE",    STATE_IDLE},
  {"STATE_PREP",    STATE_PREP},
  {"STATE_SPAWN",   STATE_SPAWN},
  {"STATE_ATTACK",  STATE_ATTACK},
  {"STATE_AGGRO",   STATE_AGGRO},
  {"STATE_DIE",     STATE_DIE},
  {"STATE_END",     STATE_END} 
};
EntityState EntityStateLookup(const char* name);
const char* EntityStateName(EntityState s);

typedef struct {
  const char* name;
  EventType   event;
}EventTypeAlias;

static EventTypeAlias event_type_alias[EVENT_NONE] = {
  {"EVENT_ATTACK_RATE",    EVENT_ATTACK_RATE},
};
EventType EventTypeLookup(const char* name);
const char* EventTypeName(EventType s);

//===STATS===>
typedef enum{
  STAT_HEALTH,
  STAT_DAMAGE,
  STAT_SPEED,
  STAT_ACCEL,
  STAT_BLANK//sentinel
}StatType;

typedef struct{
  int keys[MAX_BINDINGS];
}InputKeys;

typedef enum{
  ACTION_BLANK,
  ACTION_MOVE_LEFT,
  ACTION_MOVE_RIGHT,
  ACTION_MOVE_UP,
  ACTION_MOVE_DOWN,
  ACTION_JUMP,
  ACTION_SPECIAL,
  ACTION_NONE
}ActionType;
typedef void (*ActionCallback)(ActionType action);

typedef struct{
  InputKeys       key_binds[ACTION_NONE];
  ActionType      last_pressed;
  Vector3         action_dir[ACTION_NONE];
  events_t        *input_counter;
  ActionCallback  on_press[ACTION_NONE];   
  ActionCallback  on_repeat[ACTION_NONE];   
} controller_input_t;
void InitControllerInput();
void ToggleSprint(ActionType action);
void ToggleSpecial(ActionType action);
void ToggleMove(ActionType action);
void ToggleJump(ActionType action);
void InputSync();
void CaptureInput();
void ClearLastInput(void* params);
#endif
