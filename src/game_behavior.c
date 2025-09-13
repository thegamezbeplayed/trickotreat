#include <raylib.h>
#include "game_utils.h"
#include "game_process.h"
#include "game_tools.h"


behavior_tree_node_t *BehaviorGetTree(const char *name) {
  for (int i = 0; i < tree_cache_count; i++){
    if (strcmp(tree_cache[i].name, name) == 0)
      return tree_cache[i].root;
  }
  return NULL;
}

behavior_tree_node_t *BuildTreeNode(const char *name) {
  for (int i = 0; i < ROOM_BEHAVIOR_COUNT; i++){
    if (strcmp(room_behaviors[i].name, name) != 0)
      continue;

    BehaviorData data = room_behaviors[i];
    if(data.bt_type == BT_LEAF){
      behavior_params_t *params = malloc(sizeof *params);
      *params =(behavior_params_t){
        .owner = NULL,
        .event = data.event,
        .state = data.state
      };
      return room_behaviors[i].func(params);
    }
    else{
      behavior_tree_node_t **kids = malloc(sizeof(*kids) * data.num_children);
      for (int j = 0; j < data.num_children; ++j)
        kids[j] = BuildTreeNode(data.children[j]);
      
      switch(data.bt_type){
        case BT_SEQUENCE:
          return BehaviorCreateSequence(kids, data.num_children);
          break;
        case BT_SELECTOR:
          return BehaviorCreateSelector(kids, data.num_children);
          break;
        case BT_CONCURRENT:
          return BehaviorCreateConcurrent(kids, data.num_children);
          break;
        default:
          TraceLog(LOG_WARNING,"Behavior Node Type %d NOT FOUND!",data.bt_type);
          break;
      }

    }
  }
  return NULL;
}

behavior_tree_node_t* InitBehaviorTree( const char* name){
  behavior_tree_node_t* node = BehaviorGetTree(name);

  if(node != NULL)
    return node;

  TraceLog(LOG_WARNING,"<=====Behavior Tree %s not found=====>",name);
  return NULL;
}

BehaviorStatus BehaviorChangeState(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  if(!params->state)
    return BEHAVIOR_FAILURE;

  SetState(e, params->state,NULL);
  return BEHAVIOR_SUCCESS;

}

BehaviorStatus BehaviorReturnToOrigin(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  if(v3_compare(e->control->origin,VEC3_UNSET))
    return BEHAVIOR_FAILURE;

  if(Vector3Distance(e->pos, e->control->origin) <= e->control->ranges[RANGE_NEAR]){
    return BEHAVIOR_SUCCESS;
  }
  StatEmpty(&e->stats[STAT_SPEED]);
  StatEmpty(&e->stats[STAT_ACCEL]);

  Vector3 dir = Vector3Normalize(Vector3Subtract(e->control->origin,e->pos));
  PhysicsAccelDir(e->body, FORCE_STEERING, dir);
  e->body->flags |= CONDITION_MOVING;
  return BEHAVIOR_RUNNING;
}

BehaviorStatus BehaviorResetCooldown(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  AddEvent(e->events,InitCooldown(150,EVENT_ATTACK_RATE,NULL,NULL));
  return BEHAVIOR_SUCCESS;

}

BehaviorStatus BehaviorResetStatus(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;


  if(v3_compare(e->control->origin, VEC3_UNSET))
    e->control->origin = e->pos;

  e->control->has_arrived = false;
  return BEHAVIOR_SUCCESS;

}

BehaviorStatus BehaviorAcquireDestination(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  if(!e->control->has_arrived && !v3_compare(e->control->destination,VEC3_UNSET))
    return BEHAVIOR_SUCCESS;
//TODO SHIOT DONT WORK
  e->control->destination = Vector3Add(e->pos,Vector3FromAngle2D(e->facing*DEG2RAD, e->control->ranges[RANGE_MOVE]));
 
  return BEHAVIOR_SUCCESS;
}

BehaviorStatus BehaviorLungeToDestination(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  if(e->control->has_arrived){
    e->body->flags &= ~CONDITION_MOVING;
    e->control->has_arrived = false;
    return BEHAVIOR_SUCCESS;
  }

  TraceLog(LOG_INFO,"distance: %0.4f",Vector3Distance(e->pos,e->control->destination));
  if(Vector3Distance(e->pos,e->control->destination) < e->control->ranges[RANGE_NEAR]){
    e->control->has_arrived = true;
    return BEHAVIOR_SUCCESS;
  } 
  StatMaxOut(&e->stats[STAT_SPEED]);
  StatMaxOut(&e->stats[STAT_ACCEL]);

  Vector3 dir = Vector3Normalize(Vector3Subtract(e->control->destination,e->pos));
  PhysicsAccelDir(e->body, FORCE_STEERING, dir);
  e->body->flags |= CONDITION_MOVING;
  return BEHAVIOR_RUNNING;
}

BehaviorStatus BehaviorMoveToDestination(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  if(e->control->has_arrived){
    e->control->has_arrived = false;
    return BEHAVIOR_SUCCESS;
  }
  return BEHAVIOR_RUNNING;

}

BehaviorStatus BehaviorStopMove(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  e->control->target = NULL;
  e->control->destination = VEC3_UNSET;

  e->body->flags &= ~CONDITION_MOVING;
  CancelForce(&e->body->forces[FORCE_STEERING]);

  return BEHAVIOR_SUCCESS;
}

BehaviorStatus BehaviorAcquireTarget(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  if(EntTargetable(e->control->target))
    return BEHAVIOR_SUCCESS;

  e->control->target = NULL;

  /*struct ent_s* others[MAX_ENTS];
  int num_others =  WorldGetEnts(others,FilterEntTargetable, e);
  for (int i = 0; i < num_others; i++){
    if(CheckCanSeeTarget(e->body,others[i]->body, e->control->ranges[RANGE_AGGRO])){
      e->control->target = others[i];
      return BEHAVIOR_SUCCESS;
    }
  }
  */
  if(Vector3Distance(player->pos, e->pos) < e->control->ranges[RANGE_AGGRO]){
    e->control->target = player;
    return BEHAVIOR_SUCCESS;
  }

  return BEHAVIOR_FAILURE;
}

BehaviorStatus BehaviorCanAttackTarget(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e || !e->control)
    return BEHAVIOR_FAILURE;

  if(!EntTargetable(e->control->target))
    return BEHAVIOR_FAILURE;

  if(CheckEvent(e->events, EVENT_ATTACK_RATE))
    return BEHAVIOR_FAILURE;


  return BEHAVIOR_SUCCESS;

}

BehaviorStatus BehaviorCanSeeTarget(behavior_params_t *params){
  struct ent_s* e = params->owner;
  if(!e)
    return BEHAVIOR_FAILURE;
  
  return BEHAVIOR_SUCCESS;
}

BehaviorStatus BehaviorTickLeaf(behavior_tree_node_t *self, void *context) {
    behavior_tree_leaf_t *leaf = (behavior_tree_leaf_t *)self->data;
    if (!leaf || !leaf->action) return BEHAVIOR_FAILURE;
    leaf->params->owner = context;
    return leaf->action(leaf->params);
}

behavior_tree_node_t* BehaviorCreateLeaf(BehaviorTreeLeafFunc fn, behavior_params_t* params){
  behavior_tree_leaf_t *data = malloc(sizeof(behavior_tree_leaf_t));

  data->action = fn;
  data->params = params;
  
  behavior_tree_node_t* node = malloc(sizeof(behavior_tree_node_t));
  node->bt_type = BT_LEAF;
  node->tick = BehaviorTickLeaf;
  node->data = data;

  return node;
}


behavior_tree_node_t* BehaviorCreateSequence(behavior_tree_node_t **children, int count) {
    behavior_tree_sequence_t *data = calloc(1,sizeof(behavior_tree_sequence_t));
    data->children = children;
    data->num_children = count;
    data->current = 0;

    behavior_tree_node_t *node = malloc(sizeof(behavior_tree_node_t));
    node->bt_type = BT_SEQUENCE;
    node->tick = BehaviorTickSequence;
    node->data = data;
    return node;
}

behavior_tree_node_t* BehaviorCreateSelector(behavior_tree_node_t **children, int count) {
    behavior_tree_selector_t *data = malloc(sizeof(behavior_tree_selector_t));
    data->children = children;
    data->num_children = count;
    data->current = 0;

    behavior_tree_node_t *node = malloc(sizeof(behavior_tree_node_t));
    node->bt_type = BT_SELECTOR;
    node->tick = BehaviorTickSelector;
    node->data = data;
    return node;
}

behavior_tree_node_t* BehaviorCreateConcurrent(behavior_tree_node_t **children, int count) {
    behavior_tree_selector_t *data = malloc(sizeof(behavior_tree_selector_t));
    data->children = children;
    data->num_children = count;
    data->current = 0;

    behavior_tree_node_t *node = malloc(sizeof(behavior_tree_node_t));
    node->bt_type = BT_CONCURRENT;
    node->tick = BehaviorTickConcurrent;
    node->data = data;
    return node;
}

BehaviorStatus BehaviorTickSequence(behavior_tree_node_t *self, void *context) {
    behavior_tree_sequence_t *seq = (behavior_tree_sequence_t *)self->data;
    while (seq->current < seq->num_children) {
        BehaviorStatus status = seq->children[seq->current]->tick(seq->children[seq->current], context);
        if (status == BEHAVIOR_RUNNING) return BEHAVIOR_RUNNING;
        if (status == BEHAVIOR_FAILURE) {
            seq->current = 0;
            return BEHAVIOR_FAILURE;
        }
        seq->current++;
    }

    seq->current = 0;
    return BEHAVIOR_SUCCESS;
}

BehaviorStatus BehaviorTickSelector(behavior_tree_node_t *self, void *context) {
    behavior_tree_selector_t *sel = (behavior_tree_selector_t *)self->data;

    while (sel->current < sel->num_children) {
        BehaviorStatus status = sel->children[sel->current]->tick(sel->children[sel->current], context);
        if (status == BEHAVIOR_RUNNING) return BEHAVIOR_RUNNING;
        if (status == BEHAVIOR_SUCCESS) {
            sel->current = 0;
            return BEHAVIOR_SUCCESS;
        }
        sel->current++;
    }

    sel->current = 0;
    return BEHAVIOR_FAILURE;
}

BehaviorStatus BehaviorTickConcurrent(behavior_tree_node_t *self, void *context) {
  behavior_tree_selector_t *sel = (behavior_tree_selector_t *)self->data;

  bool anyRunning = false;
  bool anySuccess = false;
  bool anyFailure = false;

  for (int i = 0; i < sel->num_children; i++) {
    BehaviorStatus status = sel->children[i]->tick(sel->children[i], context);
    if (status == BEHAVIOR_RUNNING) anyRunning = true;
    else if (status == BEHAVIOR_SUCCESS) anySuccess = true;
    else if (status == BEHAVIOR_FAILURE) anyFailure = true;
  }

  // Rule set: "success if all succeed"
  if (!anyRunning && !anyFailure) return BEHAVIOR_SUCCESS;
  if (anyRunning) return BEHAVIOR_RUNNING;
  return BEHAVIOR_FAILURE;

}

