#include "game_types.h"
#include "game_process.h"
#include "raymath.h"
#include "game_tools.h"

rigid_body_t* InitRigidBody(ent_t* owner, ObjectInstance def, Vector3 pos, BoundingBox bounds){
  rigid_body_t* b = malloc(sizeof(rigid_body_t));

  *b = (rigid_body_t){0};
  b->owner = owner;
  b->pos = pos;
  b->vel = Vector3Zero();

  for(int i =0; i < COL_NONE; i++)
    b->colliders[i] = ColliderEmpty();

  for(int i = 0; i < def.num_col; i++)
    b->colliders[def.collisions[i].col_type] = InitCollider(def.collisions[i], b, bounds);
  
  if(def.ent_ref == ENT_STATIC){
    b->is_static = true;
    b->constraint = FaceFromBounds(bounds);
  }
  return b;
}

collider_t ColliderEmpty(){
  collider_t col = {0};
  col.col_type = COL_NONE;
  return col;
}

collider_t InitCollider(collider_def_t def,rigid_body_t* rb, BoundingBox bounds){

  collider_t col = {0};
  col.col_type = def.col_type;
  col.restitution = def.restitution;
  col.col_rate = 1;

  bounds_t b = {0};
  b.shape = def.shape;
  rb->forces[FORCE_CONSTRAINT] = ForceEmpty(FORCE_CONSTRAINT);
  rb->forces[FORCE_CONSTRAINT].on_react = ReactionAddConstraint;
  rb->forces[FORCE_IMPULSE] = ForceEmpty(FORCE_NONE);
  rb->forces[FORCE_STEERING] = ForceEmpty(FORCE_NONE);
  rb->forces[FORCE_JUMP] = ForceEmpty(FORCE_NONE);
  rb->forces[FORCE_GRAVITY] = ForceEmpty(FORCE_NONE);
  
  switch(def.shape){
    case SHAPE_CUBE:
      b.bounds = bounds;
      break;
    case SHAPE_FACE:
      b.bounds = bounds;
      break;
    default:
      break;
  }

  switch(def.face){
    case FACE_TOP:
      b.normal = VECTOR3_UP;
      b.bounds.min.y = b.bounds.max.y;
      col.offset = Vector3Y(bounds.max.y-0.05f);
      break;
    default:
      col.offset = VECTOR3_ZERO;
      break;
  }

  switch(def.col_type){
    case COL_GROUND:
      rb->forces[FORCE_GRAVITY] = ForceEmpty(FORCE_GRAVITY);
      rb->forces[FORCE_GRAVITY].on_react = GroundingForce;
      break;
    case COL_KINEMATIC:
      col.col_rate = 6;
      rb->flags |= CONDITION_GROUNDED;
      rb->flags &= ~CONDITION_AIRBORNE;
      rb->forces[FORCE_STEERING] = ForceBasic(FORCE_STEERING);
      rb->forces[FORCE_STEERING].max_velocity = .015f;
      rb->forces[FORCE_STEERING].conditions = CONDITION_MOVING;

      rb->forces[FORCE_IMPULSE] = ForceBasic(FORCE_IMPULSE);
      rb->forces[FORCE_IMPULSE].friction = (Vector3){0.95f,0.95f,0.95f};
      rb->forces[FORCE_IMPULSE].on_react = ReactionBumpForce;
      break;
    case COL_DYNAMIC:
      rb->forces[FORCE_STEERING] = ForceBasic(FORCE_STEERING);
      rb->forces[FORCE_STEERING].max_velocity = .015f;
      rb->forces[FORCE_STEERING].conditions = CONDITION_MOVING;

      Vector3 jump = {0,0.035,0};
      rb->forces[FORCE_JUMP] = ForceFromVector3(FORCE_JUMP,jump);
      rb->forces[FORCE_JUMP].conditions = CONDITION_GROUNDED | CONDITION_JUMP;
      rb->forces[FORCE_JUMP].max_velocity = .245f;
      rb->forces[FORCE_JUMP].on_clear = ForceClearJump;
      rb->forces[FORCE_JUMP].threshold = 0.05f;
      rb->forces[FORCE_JUMP].friction = (Vector3){0.8f,0.95f,0.8f};

      rb->forces[FORCE_GRAVITY] = ForceGravity(FORCE_GRAVITY);
      rb->forces[FORCE_GRAVITY].conditions = CONDITION_AIRBORNE;//FREEFALL;

      rb->forces[FORCE_IMPULSE] = ForceBasic(FORCE_IMPULSE);
      rb->forces[FORCE_IMPULSE].friction = (Vector3){0.95f,0.95f,0.95f};
    default:
      break;
  }

  col.bounds = b;
  return col;
}

void PhysicsSync(rigid_body_t* b,Vector3 pos, Vector3 old){
  Vector3 delta = Vector3Subtract(pos,old);
  CollisionBoundsSync(b,delta);

  if(b->constraint==NULL)
    return;

  for(int i = 0; i < 4; i++)
    b->constraint->verts[i] = Vector3Add(b->constraint->verts[i], delta);

  b->owner->pos = b->pos;
}

void RigidBodySetPosition(rigid_body_t* b, Vector3 pos){
  b->pos = pos;
}

face_t* FaceFromBounds(BoundingBox bounds){
  face_t* face = malloc(sizeof(face_t));;

  face->verts[0] = (Vector3){bounds.min.x,bounds.max.y,bounds.min.z};
  face->verts[1] = (Vector3){bounds.max.x,bounds.max.y,bounds.min.z};
  face->verts[2] = (Vector3){bounds.max.x,bounds.max.y,bounds.max.z};
  face->verts[3] = (Vector3){bounds.min.x,bounds.max.y,bounds.max.z};

  face->normal = (Vector3){0,1,0};
  return face;
}

void CollisionBoundsSync(rigid_body_t* b, Vector3 delta){
  for(int i = 0; i < COL_NONE; i++){
    if(b->colliders[i].col_type == COL_NONE)
      continue;

    b->colliders[i].bounds.bounds.min = Vector3Add(delta,b->colliders[i].bounds.bounds.min);
    b->colliders[i].bounds.bounds.max = Vector3Add(delta,b->colliders[i].bounds.bounds.max);
  }
  if(b->constraint==NULL)
    return;

  for(int i = 0; i < 4; i++)
    b->constraint->verts[i] = Vector3Add(b->constraint->verts[i], delta);
  /*for (int i = 0; i < b->bounds->num_faces; i++){
    b->bounds->faces[i] = TranslateFace(b->bounds->faces[i],delta);
  }*/
}

bool FreeRigidBody(rigid_body_t* b){
  if(!b)
    return false;

  free(b);
  return true;
}

void PhysicsInitOnce(rigid_body_t* b){
  b->simulate = true;
  if(b->owner==NULL)
    return;

  //PhysicsSync(b,b->pos,VECTOR3_UNSET);
  if(b->is_static){
    //PlanesFromBoundingBox(b->bounds,b->constraints);
    return;
  }
}

void PhysicsStep(rigid_body_t *b){
  if(!b->simulate)
    return;

  if(b->is_static)
    return;

  PhysicsResolveConstraints(b);

  for (int i = 0; i < FORCE_NONE; i++){
    if(b->forces[i].type == FORCE_NONE)
      continue;

    bool active = b->forces[i].is_active;
    if(b->forces[i].conditions!=CONDITION_NONE)
      active = HasAllFlags(b->flags, b->forces[i].conditions);

    ForceStepStatus status  = PhysicsStepForce(&b->forces[i],active);
    switch(status){
      case FORCESTEP_CLEARED:
        if(b->forces[i].on_clear)
          b->forces[i].on_clear(b);
        break;
      default:
        break;
    }

    b->vel = Vector3Add(b->vel,b->forces[i].vel);
  }

  Vector3 oldPos = b->pos;

  if(Vector3Length(b->vel) < 0.015f)
    b->pos = Vector3Lerp(b->pos,Vector3Add(b->pos,b->vel),0.2f);
  else
    b->pos = Vector3Add(b->pos,b->vel);
  
  PhysicsSync(b,b->pos, oldPos);
  if(b->owner==NULL)
    return;

  b->owner->pos = b->pos;
  if(v3_horizontal_length(b->vel) == 0)
    return;

  if(b->owner->control != NULL)
    return;

  Vector3 dir = Vector3Normalize(b->vel);
  b->owner->facing = atan2f(dir.x, dir.z) * RAD2DEG;
}

void PhysicsEndStep(rigid_body_t *b){
  b->vel = Vector3Zero();
  memset(b->col_constraints, 0, sizeof(b->col_constraints));
  memset(b->corrections, 0, sizeof(b->corrections));
  if(b->colliders[COL_DYNAMIC].col_type == COL_NONE)
    return;

  if(!HAS_FLAG(b->flags, CONDITION_MOVING))
    b->flags &= ~CONDITION_RUN;
    
  b->flags &= ~CONDITION_MOVING;
  b->flags &= ~CONDITION_JUMP;

}

ForceStepStatus PhysicsStepForce(force_t *force,bool accelerate){
  ForceStepStatus status = FORCESTEP_RUNNING;
  if(accelerate){
    force->vel = Vector3Add(force->vel,force->accel);
    //force->vel = Vector3Lerp(force->vel, Vector3Zero(), 1-force->friction.x);
    status = FORCESTEP_ACCEL;
  }
  else{
    force->vel = Vector3Multiply(force->vel,force->friction);

    float len = Vector3Length(force->vel);
    if(len > 0 && len < force->threshold){
      force->vel = Vector3Zero();
      status = FORCESTEP_CLEARED;
    }
  }

  if(!force->is_constant){
    force->is_active = false;
    force->accel = Vector3Zero();
  }
  force->vel = Vector3ClampValue(force->vel,0,force->max_velocity);

  return status;
}

bool CheckStep(rigid_body_t* b, Vector3 vel, float dist, Vector3* out){
  return true;
}

void PhysicsApplyForce(rigid_body_t* body, force_t force){
  if(body->forces[force.type].type == FORCE_NONE)
    return;

  body->forces[force.type].accel = force.accel;
  body->forces[force.type].is_active  = true;
  
}

void PhysicsAccelDir(rigid_body_t *b, ForceType type, Vector3 dir){
  Vector3 accel = Vector3Scale(dir,b->owner->stats[STAT_ACCEL].current);

  PhysicsSetAccel(b,type,accel);
}

void PhysicsSetAccel(rigid_body_t *b, ForceType type,Vector3 accel){
 b->forces[type].accel = accel;
  b->forces[type].is_active = Vector3Length(accel) > 0;

}

void CancelForce(force_t *f){
  f->accel = Vector3Zero();
  f->vel = Vector3Zero();
  f->is_active = false;
}

force_t ForceGravity(){
  force_t g;//= malloc(sizeof(force_t));
  g.type = FORCE_GRAVITY;
  g.vel = Vector3Zero();
  g.accel = (Vector3){0.0f, GRAVITY,0.0f};
  g.max_velocity = TERMINAL_VELOCITY;
  g.friction = Vector3One();
  g.threshold = 0.055f;
  g.is_active = true;
  g.is_constant = true;
  return g;
} 

force_t ForceFromVector3(ForceType type, Vector3 vec){
  force_t g;;
  g.type = type;
  g.vel = Vector3Zero();
  g.accel = vec;
  g.max_velocity = MAX_VELOCITY;
  g.friction = Vector3One();
  g.threshold = 0.0f;
  g.is_active = false;
  return g;

}

force_t ForceBasic(ForceType type){
  force_t g;//= malloc(sizeof(force_t));
  memset(&g, 0, sizeof(force_t));  // Set all bytes to 0

  g.type = type;
  g.vel = Vector3Zero();
  g.accel = Vector3Zero();
  g.max_velocity = MAX_VELOCITY;
  g.friction = (Vector3){0.325,0.59,0.325};
  g.threshold = 0.0165f;
  g.is_active = false;
  return g;
}

force_t ForceEmpty(ForceType type){
  force_t g;//= malloc(sizeof(force_t));
  g.type = type;
  g.vel = Vector3Zero();
  g.accel = Vector3Zero();
  g.max_velocity = MAX_VELOCITY;
  g.friction = Vector3Zero();
  g.threshold = 0.0f;
  g.is_active = false;
  return g;
}

void PhysicsCollision(int i, rigid_body_t* bodies[MAX_ENTS],int num_bodies, CollisionCallback callback){
  if(!bodies[i]->simulate)
    return;

  if(bodies[i]->is_kinematic)
    return;

  for (int j = 0; j < num_bodies; j++){
    if(i == j)
      continue;

    if(bodies[i]->owner == bodies[j]->owner)
      continue;

    if(!bodies[j]->simulate)
      continue;

    if(bodies[j]->is_static)
      continue;

    if(bodies[j]->is_kinematic)
      continue;

    if(!CanInteract(bodies[i]->buid, bodies[j]->buid))
      continue;

    if(!CheckCollision(bodies[i], bodies[j],0))
      continue;

    if(callback)
      if(callback(bodies[i],bodies[j],bodies[j]->owner)){
        AddInteraction(EntInteraction(i,j,bodies[i]->col_rate));
        //        AudioPlayRandomSfx(SFX_ACTION);
      }
  }
}

bool CheckCollision(rigid_body_t *a, rigid_body_t *b, int len) {
  bool col = false;
  for(int i = 0; i < COL_NONE; i++){
    if(a->colliders[i].col_type == COL_NONE)
      continue;

    for(int j = 0; j < COL_NONE; j++){
      if(b->colliders[j].col_type == COL_NONE)
        continue;

      col = CheckCollisionBoxes(a->colliders[i].bounds.bounds,b->colliders[j].bounds.bounds);
    }
  }
   
  return col;
}

bool RigidBodyCollide(rigid_body_t* a, rigid_body_t* b, ent_t *e){
  if(b->is_static)
    return false;


  for (int i = 0; i < FORCE_NONE; i++){
    if (a->forces[i].type == FORCE_NONE ||
        b->forces[i].type == FORCE_NONE ||
        !a->forces[i].on_react)
      continue;

    a->forces[i].on_react(b,a,i);
  }
  return true;

}

void CollisionReflect(rigid_body_t* a, rigid_body_t* b, ForceType t){
}

void CollisionDamage(rigid_body_t* a, rigid_body_t* b, ForceType t){
}

void CollisionBoundsAvoid(rigid_body_t* a, rigid_body_t* b, ForceType t){
}

void ReactionBumpForce(rigid_body_t* a, rigid_body_t* b, ForceType t){
  Vector3 penetration = VECTOR3_ZERO;//BoxBoxPenetration(a->bounds,b->bounds);
  TraceLog(LOG_INFO,"PEN DEPTH %0.4f",penetration);

  for (int i = 0; i < 6; i++){
    if(a->col_constraints[i].face != NULL || a->col_constraints[i].bcuid == b->buid)
      continue;

    a->col_constraints[i].bcuid = b->buid;
    //a->col_constraints[i].face = FaceFromCollisionBounds(b->bounds,Vector3Normalize(penetration),penetration);
  }

  if(Vector3Length(b->forces[FORCE_STEERING].vel)==0)
    return;

  Vector3 bumpForce = Vector3Scale(b->forces[FORCE_STEERING].accel,b->restitution);
  bumpForce = Vector3RotateByAxisAngle(bumpForce, (Vector3){1,0,0},PI/4);
  b->forces[FORCE_IMPULSE].accel = bumpForce;
  PhysicsApplyForce(a,b->forces[FORCE_IMPULSE]);

}

void GroundingForce(rigid_body_t* a, rigid_body_t* b, ForceType t){
  a->flags |= CONDITION_GROUNDED;
  a->flags &= ~CONDITION_AIRBORNE;
  a->flags &= ~CONDITION_FREEFALL;
  a->forces[FORCE_GRAVITY].vel = Vector3Zero();
}

bool CheckCanSeeTarget(rigid_body_t* a, rigid_body_t *b, float range){
  if(PhysicsSimpleDistCheck(a,b) > range)
    return false;

  return false;
}

void ForceClearMove(rigid_body_t* a){
  a->flags &= ~CONDITION_MOVING;
}

void ForceClearJump(rigid_body_t* a){
  TraceLog(LOG_INFO,"END JUMP");
  a->flags &= ~CONDITION_JUMP;
  a->flags |= CONDITION_FREEFALL;
}

void ReactionAddConstraint(rigid_body_t* a, rigid_body_t* b, ForceType t){
  for (int i = 0; i < 6; i++){
    if(a->col_constraints[i].face != NULL || a->col_constraints[i].bcuid == b->buid)
      continue;

    a->col_constraints[i].face = b->constraint;
    a->col_constraints[i].bcuid = b->buid;
  }
}

void PhysicsResolveConstraints(rigid_body_t *b) {
  if(b->colliders[COL_DYNAMIC].col_type == COL_NONE)
    return;

  for (int i = 0; i < 6; i++) {
    if(b->col_constraints[i].face == NULL)
      continue;

    face_t *face = b->col_constraints[i].face;
    float len = BoundingBoxFacePenetrationDepth(b->colliders[COL_DYNAMIC].bounds.bounds, face);

    //TraceLog(LOG_INFO,"Penetration of %0.3f",len);

    Vector3 correction = Vector3Scale(face->normal,len);
    b->pos = Vector3Add(b->pos,correction);
    
    CollisionBoundsSync(b,correction);
  }
}
