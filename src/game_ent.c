#include "game_types.h"
#include "game_tools.h"
#include "game_math.h"

entity_pool_t ent_pool;

MAKE_ADAPTER(StepState, ent_t*);

void InitEntityPool(){
  memset(&ent_pool,0,sizeof(ent_pool));
}

void RegisterPoolRef(EntityType ref){
  if(ent_pool.num_references[ref] == 0){
    //build reference ent
  }
  else
    ent_pool.num_references[ref]++;

}

ent_t* InitEnt(ObjectInstance data){
   ent_t* e = malloc(sizeof(ent_t));
  *e = (ent_t){0};  // zero initialize if needed
  e->type=data.ent_ref;
  Vector3 pos = Vector3FromXYZ(data.x,data.y,data.z);
  e->origin = e->pos = pos;
  e->model=InitModel(data.path);
  BoundingBox box = GetMeshBoundingBox(e->model->model.meshes[0]);

  e->model->scale = MatrixScale(data.scale,data.scale,data.scale);
  box.min = Vector3Scale(box.min, data.scale*1.5);
  box.max = Vector3Scale(box.max, data.scale*1.5);
  box.min.x = box.min.z;
  box.max.x = box.max.z;

  if(e->type == ENT_PLAYER){
    e->stats[STAT_SPEED] = InitStatOnMin(STAT_SPEED, 0.0415f, 0.015f); 
    e->stats[STAT_ACCEL] = InitStatOnMin(STAT_SPEED, 0.61f, 0.425f); 
    box.min.x = box.min.z;
    box.max.x = box.max.z;
  }
  else{
    e->stats[STAT_SPEED] = InitStatOnMin(STAT_SPEED, 0.1f, 0.045f);
    e->stats[STAT_ACCEL] = InitStatOnMin(STAT_SPEED, 0.1f, 0.125f); 
    
    e->control = InitController();
    e->control->bt[STATE_IDLE] = InitBehaviorTree("Start");
    e->control->bt[STATE_PREP] = InitBehaviorTree("Prep");
    e->control->bt[STATE_AGGRO] = InitBehaviorTree("Lunge");
    e->control->ranges[RANGE_AGGRO] = 1.75f;
    e->control->ranges[RANGE_NEAR] = 0.05f;
    e->control->ranges[RANGE_MOVE] = 0.5f;
  }
  
  e->model->model.transform = MatrixMultiply(e->model->model.transform, e->model->scale);
  if(e->model){
    e->facing = data.rot;
    e->model->owner = e;
    e->model->pos = pos;
    e->body = InitRigidBody(e, data, pos,box);
  }

  e->team = data.team_enum;
  e->events = InitEvents();
  SetState(e,STATE_SPAWN,OnStateChange);

  return e;
}

ent_t* InitEntEnviroment(ObjectInstance data){
  ent_t* e = malloc(sizeof(ent_t));
  *e = (ent_t){0};  // zero initialize if needed
  e->type=data.ent_ref;
  Vector3 pos = Vector3FromXYZ(data.x,data.y,data.z);
  e->origin = e->pos = pos;
  e->model=InitModelStatic(data.path);
  if(e->model){
    e->facing = data.rot;
    e->model->owner = e;
    e->model->pos = pos;
    BoundingBox box = GetMeshBoundingBox(e->model->model.meshes[0]);
    e->model->scale = MatrixScale(data.scale,1,data.scale);
    Vector3 bScale = {.x=data.scale,.y=1,.z=data.scale};
    box.min = Vector3Multiply(box.min, bScale);
    box.max = Vector3Multiply(box.max, bScale);
  
    e->model->model.transform = MatrixMultiply(e->model->model.transform, e->model->scale);
    e->body = InitRigidBody(e,data, pos,box);

  }

  e->team = data.team_enum;
  e->events = InitEvents();
  SetState(e,STATE_SPAWN,OnStateChange);

  return e;
}

bool EntCanJump(ent_t* e){
  if(HAS_FLAG(e->body->flags, CONDITION_JUMP))
    return false;

  if(CheckEvent(e->events,EVENT_JUMP_INPUT))
    return false;

  return true;
}

bool EntKill(ent_t* e){
  return SetState(e, STATE_DIE,NULL);
}

void EntDestroy(ent_t* e){
  SetState(e, STATE_END,NULL);//when animations are used do this after the death animation

  if(e->body!=NULL){
    e->body->owner = NULL;
    e->body = NULL;
  }

  e->control = NULL;
}

stat_t InitStatEmpty(){
  return (stat_t){
    .attribute = STAT_BLANK,
      .min = 0,
      .max = 0,
      .current = 0,
      .increment = 0//TODO idk yet
  };
}

stat_t InitStatOnMin(StatType attr, float max, float min){
  return (stat_t){
    .attribute = attr,
      .min = min,
      .max = max,
      .current = min,
      .increment = 1//TODO idk yet
  };
}

stat_t InitStatOnMax(StatType attr, float val){
  return (stat_t){
    .attribute = attr,
      .min = 0,
      .max = val,
      .current = val,
      .increment = 1//TODO idk yet
  };
}

void StatMaxOut(stat_t* s){
  s->current = s->max;
}

void StatEmpty(stat_t* s){
  s->current = s->min;
}

void InitStats(stat_t stats[STAT_BLANK]){

}

void StatChangeValue(ent_t* owner, stat_t* attr, float val){
  float old = attr->current;
  attr->current+=val;
  attr->current = CLAMPF(attr->current,attr->min, attr->max);

  if(attr->current == old)
    return;

  if(attr->on_stat_change != NULL)
    attr->on_stat_change(owner);

  if(attr->current == attr->min && attr->on_stat_empty!=NULL)
    attr->on_stat_empty(owner);
}

controller_t* InitController(){
  controller_t* ctrl = malloc(sizeof(controller_t));
  *ctrl = (controller_t){0};

  ctrl->destination = VEC3_UNSET;
  ctrl->origin = VEC3_UNSET;
  return ctrl;
}

void EntInitOnce(ent_t* e){
  EntSync(e);
  
  cooldown_t* spawner = InitCooldown(3,EVENT_SPAWN,StepState_Adapter,e);
  AddEvent(e->events, spawner);
  if(e->model && e->body){
    CollisionBoundsSync(e->body, e->body->pos);
  }
}

void EntPrepStep(ent_t* e){
  if(e->body->colliders[COL_KINEMATIC].col_type == COL_NONE){
    e->body->flags &= ~CONDITION_GROUNDED;
    if(!HAS_FLAG(e->body->flags,CONDITION_JUMP))
      e->body->flags |= CONDITION_AIRBORNE;

    if(HAS_FLAG(e->body->flags, CONDITION_RUN))
      StatMaxOut(&e->stats[STAT_SPEED]);
    else
      StatEmpty(&e->stats[STAT_SPEED]);
  }
  e->body->forces[FORCE_STEERING].max_velocity = e->stats[STAT_SPEED].current;
}

void EntSync(ent_t* e){
  if(e->control)  
    EntControlStep(e);

  StepEvents(e->events);

  if(e->model){
    e->model->pos = Vector3Lerp(e->model->pos,e->pos,0.25f);
    ModelSync(e->model,e->body->flags);
  }
}

void EntControlStep(ent_t *e){
  if(!e->control || !e->control->bt || !e->control->bt[e->state])
    return;

  behavior_tree_node_t* current = e->control->bt[e->state];

  current->tick(current, e);
}

bool SetState(ent_t *e, EntityState s,StateChangeCallback callback){
  if(CanChangeState(e->state,s)){
    EntityState old = e->state;
    e->state = s;

    if(callback!=NULL)
      callback(e,old,s);
    else
      OnStateChange(e,old,s);
    return true;
  }

  return false;
}

void StepState(ent_t *e){
  SetState(e, e->state+1,NULL);
}

bool CanChangeState(EntityState old, EntityState s){
  if(old == s || old > STATE_END)
    return false;

  switch (COMBO_KEY(old,s)){
    case COMBO_KEY(STATE_NONE,!STATE_SPAWN):
    case COMBO_KEY(!STATE_NONE,STATE_SPAWN):
    case COMBO_KEY(!STATE_DIE,STATE_END):
      return false;
      break;
    case COMBO_KEY(STATE_SPAWN,STATE_ATTACK):
      return false;
      break;
    default:
      return true;
      break;
  }
} 

void OnStateChange(ent_t *e, EntityState old, EntityState s){
  //TraceLog(LOG_INFO,"Entity %s state change from %s to %s",e->name,EntityStateName(old),EntityStateName(s));
  switch(old){
    case STATE_SPAWN:
      break;
    default:
      break;
  }

  switch(s){
    case STATE_AGGRO:
    case STATE_ATTACK:
    default:
      break;
  }

}
