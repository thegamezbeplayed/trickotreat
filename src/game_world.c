#include <stdio.h>
#include <unistd.h>
#include "game_process.h"
#include "game_tools.h"

game_process_t game_process;
level_t test_level;
TreeCacheEntry tree_cache[18] = {0};
int tree_cache_count = 0;
ObjectInstance instances[MAX_OBJECTS];

void print_mem_usage() {
    FILE* f = fopen("/proc/self/status", "r");
    char buf[256];
    while (fgets(buf, sizeof(buf), f)) {
        if (strncmp(buf, "VmRSS:", 6) == 0) {
            TraceLog(LOG_WARNING,"%s", buf); // prints resident set size
        }
    }
    fclose(f);
}

void GameReady(void *params){
  WorldInitOnce();
  game_process.state[SCREEN_GAMEPLAY] = GAME_READY;
}

static world_t world;
ent_t* player;

int WorldGetEnts(ent_t** results,EntFilterFn fn, void* params){
  int num_results = 0;
  for(int i = 0; i < world.num_ent; i++){
    if(!fn(world.ents[i],params))
      continue;

    results[num_results] = world.ents[i];
    num_results++;
  }

  return num_results;
}

ent_t* WorldGetEnt(const char* name){
  return NULL;
}

int AddEnt(ent_t *e) {
  if (world.num_ent < MAX_ENTS) {
    world.ents[world.num_ent++] = e;
    int index = world.num_ent;
    return index;
  }
  return -1;
} 

unsigned int AddBody(rigid_body_t* b){
  if(world.num_col >= MAX_ENTS)
    return -1;

  world.cols[world.num_col++] = b;
  unsigned int index = world.num_col;
  return index;

}

unsigned int AddModel(model_t* m){
  if(world.num_model >= MAX_ENTS)
    return -1;

  world.models[world.num_model++] = m;
  unsigned int index = world.num_model;
  return index;
}

bool RegisterBehaviorTree(BehaviorData data){
  TreeCacheEntry entry = {0};
  strcpy(entry.name,data.name);
  entry.root = BuildTreeNode(data.name);
  tree_cache[tree_cache_count++] = entry;
  return entry.root!=NULL;
  /*behavior_tree_node_t **kids = malloc(sizeof(*kids) * data.num_children);
  for (int i = 0; i < data.num_children; ++i)
    kids[i] = BuildTreeNode(data.children[i]);
  switch(data.bt_type){
    case BT_SEQUENCE:
      entry.root = BehaviorCreateSequence(kids, data.num_children);
      break;
    case BT_SELECTOR:
    case BT_CONCURRENT:
  }*/
}

bool RegisterModel(model_t* m){
  m->muid = AddModel(m);
}

bool RegisterRigidBody(rigid_body_t* b){
  b->buid = AddBody(b);
}

bool RegisterEnt( ent_t *e){
  e->uid = AddEnt(e);
  if(e->type == ENT_PLAYER)
    player = e;

  if(e->model)
    RegisterModel(e->model);

  if(e->body)
    RegisterRigidBody(e->body);
  return e->uid > -1;
}

void WorldInitOnce(){
  InteractionStep();
  for(int i = 0; i < world.num_ent; i++){
    EntInitOnce(world.ents[i]);
    if(world.ents[i]->body)
      PhysicsInitOnce(world.ents[i]->body);
  }

}

void WorldPreUpdate(){
  InteractionStep();
  for(int i = 0; i < world.num_ent; i++)
    EntPrepStep(world.ents[i]);

  for(int i = 0; i < world.num_col; i++){

    PhysicsCollision(i,world.cols,world.num_col,RigidBodyCollide);
  
  }
}

void WorldFixedUpdate(){
  for(int i = 0; i < world.num_ent; i++){
    switch(world.ents[i]->state){
      case STATE_END:
        break;
      case STATE_DIE:
        EntDestroy(world.ents[i]);
        break;
      default:
        PhysicsStep(world.cols[i]);
        EntSync(world.ents[i]);
        break;
    }
  }
}

void WorldPostUpdate(){
  for (int i = 0; i < world.num_model; i++)
    ModelStep(world.models[i]);

  for (int i = 0; i < world.num_col; i++)
    PhysicsEndStep(world.cols[i]);

  if(player->pos.y < -2)
    game_process.finish[SCREEN_GAMEPLAY]();
}

void InitWorld(world_data_t data){
  world = (world_t){0};

  for (int i = 0; i < data.num_ents; i++){
   if(data.ents[i].team_enum==TEAM_ENVIROMENT)
     RegisterEnt(InitEntEnviroment(data.ents[i]));
   else
     RegisterEnt(InitEnt(data.ents[i]));

  }
  
}

void FreeWorld(){
  for (int i = 0; i < world.num_ent; i++){
    EntDestroy(world.ents[i]);
    free(world.ents[i]);
  }

  world.num_ent = 0;
  for (int i = 0; i < world.num_col; i++){
    free(world.cols[i]);
  }
  world.num_col = 0;

  for (int i = 0; i < world.num_model; i++){
    free(world.models[i]);
  }
  world.num_model = 0;


}

void WorldRender(){
  for(int i = 0; i < world.num_model; i++){
    DrawModelEx(world.models[i]->model,world.models[i]->pos,(Vector3){0,1,0}, world.models[i]->owner->facing,Vector3One(), WHITE);
    continue;
    for(int j = 0; j < COL_NONE;j++){
      if(world.models[i]->owner->body->colliders[j].col_type!=COL_NONE)
        DrawBoundingBox(world.models[i]->owner->body->colliders[j].bounds.bounds,RED);
    //DrawFaces(world.cols[i]->bounds->faces,world.cols[i]->bounds->num_faces, RED);
    }
    
  }
  
}

void InitGameProcess(){
  for(int i = 0; i < ROOM_BEHAVIOR_COUNT; i++)
    if(room_behaviors[i].is_root)
      RegisterBehaviorTree(room_behaviors[i]);

  for(int s = 0; s<SCREEN_DONE; s++){
    for(int u = 0; u<UPDATE_DONE;u++){
      game_process.update_steps[s][u] = DO_NOTHING;
    
    }
    game_process.children[s].process= PROCESS_NONE;
    for(int p = 0; p < PROCESS_DONE; p++)
      game_process.children[s].state[p]=GAME_NONE;
  }
 
  game_process.next[SCREEN_TITLE] = SCREEN_GAMEPLAY;
  game_process.init[SCREEN_TITLE] = InitTitleScreen;
  game_process.finish[SCREEN_TITLE] = UnloadTitleScreen;
  game_process.update_steps[SCREEN_TITLE][UPDATE_DRAW] = DrawTitleScreen;
  game_process.update_steps[SCREEN_TITLE][UPDATE_FRAME] = UpdateTitleScreen;

  game_process.next[SCREEN_GAMEPLAY] = SCREEN_TITLE;
  game_process.init[SCREEN_GAMEPLAY] = InitGameplayScreen;
  game_process.finish[SCREEN_GAMEPLAY] = UnloadGameplayScreen;
  game_process.update_steps[SCREEN_GAMEPLAY][UPDATE_FIXED] = FixedUpdate;
  game_process.update_steps[SCREEN_GAMEPLAY][UPDATE_PRE] = PreUpdate;
  game_process.update_steps[SCREEN_GAMEPLAY][UPDATE_DRAW] = DrawGameplayScreen;
  game_process.update_steps[SCREEN_GAMEPLAY][UPDATE_FRAME] = UpdateGameplayScreen;
  game_process.update_steps[SCREEN_GAMEPLAY][UPDATE_POST] = PostUpdate;
    
  game_process.screen = SCREEN_TITLE;
  game_process.state[SCREEN_GAMEPLAY] = GAME_LOADING;
  game_process.events = InitEvents();
  game_process.init[SCREEN_TITLE]();
}

void InitGameEvents(){
  world_data_t wdata = {0};

  for(int i = 0; i < MAX_ENTS; i++)
  {
    if(room_instances[i].ent_ref == ENT_DONE)
      break;

    wdata.ents[wdata.num_ents++] = room_instances[i];
  }  
  
  int num_objs = GenerateCity(1,0,0);
  for (int i = 0; i< num_objs;i++)
    wdata.ents[wdata.num_ents++] = instances[i]; 

  cooldown_t* loadEvent = InitCooldown(90,EVENT_GAME_PROCESS,GameReady,NULL);
  AddEvent(game_process.events,loadEvent);
  InitWorld(wdata);
  
  InitControllerInput();
  game_process.children[SCREEN_GAMEPLAY].process = PROCESS_LEVEL;
  game_process.children[SCREEN_GAMEPLAY].init[PROCESS_LEVEL] =InitLevel;
  game_process.children[SCREEN_GAMEPLAY].finish[PROCESS_LEVEL] =LevelEnd;
  game_process.children[SCREEN_GAMEPLAY].update_steps[PROCESS_LEVEL][UPDATE_FIXED] = LevelStep;
}

void GameTransitionScreen(){
  GameScreen current = game_process.screen;
  GameScreen prepare = game_process.next[current];
  if(game_process.state[current] >= GAME_FINISHED)
    return;
  game_process.init[prepare]();
  game_process.state[current] = GAME_FINISHED;
  game_process.finish[current]();
  game_process.screen = prepare;
  game_process.state[prepare] = GAME_LOADING;
}

void GameProcessStep(){
  if(game_process.screen != SCREEN_GAMEPLAY)
    return;

  InputSync();
  if(game_process.events)
    StepEvents(game_process.events);
}

void GameProcessSync(bool wait){
  if(game_process.state[game_process.screen] == GAME_FINISHED)
    return;

  for(int i = 0; i <UPDATE_DONE;i++){
    if(i > UPDATE_DRAW && wait)
      return;
    game_process.update_steps[game_process.screen][i]();
  }

  for(int i = 0; i < PROCESS_DONE;i++){
    if(game_process.children[game_process.screen].process==PROCESS_NONE)
      continue;
    child_process_t* kids = &game_process.children[game_process.screen];
    for(int j = 0; j < UPDATE_DONE; j++)
      kids->update_steps[i][j];
  }
}

void GameProcessEnd(){
  UnloadEvents(game_process.events);
  FreeWorld();
  GameTransitionScreen();
}

void InitLevel(){
  InitEntityPool();
}

void InitLevelEvents(){
  
}

void LevelStep(){
  
}

void LevelEnd(){

}
