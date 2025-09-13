#ifndef __GAME_TYPES__
#define __GAME_TYPES__

#include "game_common.h"
#include "game_assets.h"
#include "game_utils.h"
#include "raylib.h"
#include "game_math.h"
#include "room_data.h"

#define GRAVITY -0.055f
#define MAX_VELOCITY  1.0f
#define TERMINAL_VELOCITY 0.125f

#define MAX_ENTS 128  

typedef struct ent_s ent_t;
typedef struct rigid_body_s rigid_body_t;
typedef struct stat_s stat_t;

typedef bool (*StatCallback)(ent_t* owner);

typedef struct stat_s{
  StatType  attribute;
  float     min;
  float     max;
  float     current;
  float     increment;
  StatCallback on_stat_change;
  StatCallback on_stat_empty;
} stat_t;

stat_t InitStatOnMax(StatType attr, float val);
stat_t InitStatOnMin(StatType attr, float max, float min);
stat_t InitStatEmpty();
void InitStats(stat_t stats[STAT_BLANK]);
void StatChangeValue(ent_t* owner, stat_t* attr, float val);
void StatMaxOut(stat_t* s);
void StatEmpty(stat_t* s);
//<====STATS

//PHYSICS====>
typedef struct rigid_body_s rigid_body_t;

typedef enum {
  FORCE_GRAVITY,
  FORCE_STEERING,
  FORCE_IMPULSE,
  FORCE_CONSTRAINT,
  //FORCE_KINEMATIC,
  FORCE_JUMP,
  FORCE_NONE
}ForceType;

typedef enum{
 FORCESTEP_RUNNING,
 FORCESTEP_CLEARED,
 FORCESTEP_ACCEL
}ForceStepStatus;

typedef struct bounds_s {
  ShapeType   shape;
  BoundingBox bounds;
  float       radius;
  Vector3     normal;
  //BoundsCheckCall col_check;
} bounds_t;
int BoundsFromBox(BoundingBox box, bounds_t* out);
int BoundsFromFace(face_t face,bounds_t *out);
typedef void (*ForceReactionCallback)(rigid_body_t *a, rigid_body_t *b, ForceType type);
typedef void (*ForceEndCallback)(rigid_body_t *a);

typedef struct {
  Vector3         vel;
  ForceType       type;
  Vector3         accel;
  float           max_velocity;
  Vector3         friction;
  float           threshold;
  bool            is_active;
  bool            is_constant;
  ConditionFlags  conditions;
  ForceReactionCallback on_react;
  ForceEndCallback on_clear;
}force_t;
force_t ForceFromVector3(ForceType type, Vector3 vec);
force_t ForceEmpty(ForceType type);
force_t ForceBasic(ForceType type);
force_t ForceGravity();
void ForceClearJump(rigid_body_t* a);
//===RIGID_BODY===>
typedef bool (*CollisionCallback)(rigid_body_t* a, rigid_body_t* b, ent_t *e);
void ReactionAddConstraint(rigid_body_t* a, rigid_body_t* b, ForceType t);
face_t* FaceFromBounds(BoundingBox bounds);
void ReactionBumpForce(rigid_body_t* a, rigid_body_t* b, ForceType t);
void GroundingForce(rigid_body_t* a, rigid_body_t* b, ForceType t);
void ReactionAvoidForce(rigid_body_t* a, rigid_body_t* b, ForceType t);
void CollisionBoundsAvoid(rigid_body_t* a, rigid_body_t* b, ForceType t);
bool CheckStep(rigid_body_t* b, Vector3 vel, float dist, Vector3* out);
bool CheckCanSeeTarget(rigid_body_t* a, rigid_body_t *b, float range);
bool CheckGrounded(rigid_body_t* b);

typedef struct{
  unsigned int bcuid;
  face_t      *face;
}constraint_t;

typedef struct{
  unsigned int  cuid;
  Vector3       pos,offset;
  CollisionType col_type;
  bounds_t      bounds;
  float         restitution;
  int           col_rate;
}collider_t;

collider_t ColliderEmpty();
collider_t InitCollider(collider_def_t def,rigid_body_t* b, BoundingBox bounds);

typedef struct rigid_body_s{
  unsigned int  buid;
  Vector3       pos;
  Vector3       accel;
  Vector3       vel;
  Vector3       corrections[4];
  collider_t    colliders[COL_NONE];
  face_t        *constraint;
  constraint_t  col_constraints[6];
  float         restitution;//TODO DEP ==>
  force_t       forces[FORCE_NONE];
  ConditionFlags        flags;
  //BoundingBox   bounds;
  bool          is_static;
  bool          is_kinematic;
  bool          is_ground; //<==== DEP//
  bool          is_grounded;
  bool          simulate;
  struct ent_s  *owner;
  int           col_rate;
}rigid_body_t;

rigid_body_t* InitRigidBody(ent_t* owner, ObjectInstance def, Vector3 pos, BoundingBox bounds);
rigid_body_t* InitRigidBodyStatic(ent_t* owner,Vector3 pos,BoundingBox bounds);

void PhysicsSync(rigid_body_t* b, Vector3 pos, Vector3 old);
void PhysicsResolveConstraints(rigid_body_t *b);
void RigidBodySetPosition(rigid_body_t* b, Vector3 pos);
void CollisionBoundsSync(rigid_body_t* b, Vector3 delta);
bool FreeRigidBody(rigid_body_t* b);
//<====RIGID_BODY
static inline float PhysicsSimpleDistCheck(rigid_body_t* a, rigid_body_t* b){
  return Vector3Distance(a->pos, b->pos);
} 

void PhysicsInitOnce(rigid_body_t* b);
void PhysicsStep(rigid_body_t *b);
void PhysicsEndStep(rigid_body_t *b);
void CancelForce(force_t *f);
ForceStepStatus PhysicsStepForce(force_t *force,bool accelerate);
void PhysicsApplyForce(rigid_body_t* body, force_t force);
void PhysicsAccelDir(rigid_body_t *b, ForceType type, Vector3 dir);
void PhysicsSetAccel(rigid_body_t *b, ForceType type,Vector3 accel);
void PhysicsCollision(int i,rigid_body_t* bodies[MAX_ENTS],int num_bodies, CollisionCallback callback);
bool CheckCollision(rigid_body_t *a, rigid_body_t *b, int len);
bool CheckCollisionFaces(face_t *a, face_t *b, float eps);
bool RigidBodyCollide(rigid_body_t* a, rigid_body_t* b, ent_t *e);
void CollisionReflect(rigid_body_t* a, rigid_body_t* b, ForceType t);
void CollisionDamage(rigid_body_t* a, rigid_body_t* b, ForceType t);

//<====PHYSICS
typedef struct{
  Vector2 dir;
}attack_params_t;

typedef bool (*AttackFunc)(attack_params_t* params);

typedef struct {
  char              name[MAX_NAME_LEN];
  int               duid;
  int               duration;
  int               reach;
  cooldown_t*       cooldown;
  AttackType        attack_type;
  attack_params_t*  params;
  AttackFunc        attack;
  rigid_body_t	  *hurtbox;
  struct ent_s* owner;
}attack_t;

//attack_t InitAttack(ent_t* owner,ProjectileInstance data);
bool AttackPrepare(attack_t* a);
bool EntAttack(attack_params_t* params);
typedef enum{
  RANGE_MOVE,
  RANGE_AGGRO,
  RANGE_LOITER,
  RANGE_NEAR,
  RANGE_EMPTY
}RangeType;

typedef struct{
  ent_t*                target;
  Vector3               origin,destination;
  float                 ranges[RANGE_EMPTY];
  bool                  has_arrived;
  behavior_tree_node_t* bt[STATE_END];
}controller_t;
controller_t* InitController();

//===ENT_T===>
typedef struct ent_s{
  int                   uid;
  EntityType            type;
  TeamName              team;
  Vector3               pos,origin;
  rigid_body_t        *body;
  model_t               *model;
  EntityState           state;
  controller_t          *control;
  events_t              *events;
  stat_t                stats[STAT_BLANK];
  float                 facing;
} ent_t;

ent_t* InitEnt(ObjectInstance data);
ent_t* InitEntEnviroment(ObjectInstance data);
void EntInitOnce(ent_t* e);
void EntPrepStep(ent_t* e);
void EntSync(ent_t* e);
bool EntKill(ent_t* e);
void EntDestroy(ent_t* e);
static inline bool EntTargetable(ent_t* e){
  return (e!=NULL && e->state <= STATE_DIE);
} 
bool EntCanJump(ent_t* e);
void EntControlStep(ent_t *e);
typedef void (*StateChangeCallback)(ent_t *e, EntityState old, EntityState s);
bool SetState(ent_t *e, EntityState s,StateChangeCallback callback);
void StepState(ent_t *e);
void OnStateChange(ent_t *e, EntityState old, EntityState s);
bool CanChangeState(EntityState old, EntityState s);

typedef struct {
  ent_t   reference_ents[ENT_BLANK];
  int     num_references[ENT_BLANK];
}entity_pool_t;

void InitEntityPool();
//===ENT_T==>
#endif
