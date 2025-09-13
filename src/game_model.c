#include "game_assets.h"
#include "game_tools.h"
#include <stdio.h>

model_t* InitModel(const char* path){
  model_t* model = malloc(sizeof(model_t));
  memset(model,0,sizeof(model_t));
  char fullpath[256]; // make sure it's large enough
  sprintf(fullpath, "resources/models/characters/%s", path);
  model->model = LoadModel(fullpath);
  model->bounds = GetMeshBoundingBox(model->model.meshes[0]);
  int animsCount = 0;
  ModelAnimation *anims = LoadModelAnimations(fullpath, &animsCount);
  for(int i = 0; i<ANIM_DONE; i++){
    model->anims[i] = malloc(sizeof(model_anim_t));
    model->anims[i]->anim=anims[i];
    model->anims[i]->current_frame = 0;
    model->anims[i]->num_frames = model->anims[i]->anim.frameCount;
  }

  model->num_anims = animsCount;
  return model;
}

model_t* InitModelStatic(const char* path){
  model_t* model = malloc(sizeof(model_t));
  memset(model,0,sizeof(model_t));
  char fullpath[256]; // make sure it's large enough
  sprintf(fullpath, "resources/models/%s", path);
  model->model = LoadModel(fullpath);
  model->bounds = GetMeshBoundingBox(model->model.meshes[0]);
  model->num_anims =0;
  return model;
}

void OnAnimStateChange(model_t* m, AnimState old, AnimState s){
  m->anims[old]->current_frame = 0;
}

bool SetAnimState(model_t *m, AnimState s,AnimChangeCallback callback){
  if(m->num_anims==0)
    return false;

  if(!CanChangeAnim(m->current_anim, s))
    return false;
  AnimState old = m->current_anim;
  m->current_anim = s;

 OnAnimStateChange(m, old, m->current_anim);
}

bool CanChangeAnim(AnimState old, AnimState s){
  if(old == s)
    return false;

  return true;
}
void ModelAnimate(model_t* m){
  model_anim_t* anim = m->anims[m->current_anim];
  anim->current_frame = (anim->current_frame + 1)%anim->num_frames;

 UpdateModelAnimation(m->model, anim->anim, anim->current_frame);

}

void ModelSync(model_t* m, ConditionFlags flags){
  if(m->num_anims==0)
    return;
  
  AnimState state = ANIM_NONE;
  
  if(HAS_FLAG(flags,CONDITION_JUMP))
    state = ANIM_JUMP;
  else if(HAS_FLAG(flags,CONDITION_AIRBORNE))
    state = ANIM_FALL;
  else if(HAS_FLAG(flags,CONDITION_MOVING))
    if(HAS_FLAG(flags,CONDITION_RUN))
      state= ANIM_RUN;
    else
      state = ANIM_WALK;
  else if(HAS_FLAG(flags, CONDITION_AGREE))
    state = ANIM_YES;
  else
    state = ANIM_IDLE;
 
  SetAnimState(m,state,NULL);
  

}

void ModelStep(model_t* m){
  if(m->num_anims==0)
    return;

  ModelAnimate(m);//, modelAnims[ANIM_WALK], animCurrentFrame);
}

