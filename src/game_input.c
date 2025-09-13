#include "game_process.h"

controller_input_t control_input;

bool IsKeyInBindings(int key, int bindings[MAX_BINDINGS]) {
  for (int i = 0; i < MAX_BINDINGS; i++) {
    if (bindings[i] == key) return true;
  }
  return false;
}

bool IsActionPressed(const int bindings[MAX_BINDINGS]) {
  for (int i = 0; i < MAX_BINDINGS; i++) {
    if (bindings[i] != 0 && IsKeyPressed(bindings[i])) {
      return true;
    }
  }
  return false;
}

bool IsActionInputDown(const int bindings[MAX_BINDINGS]) {
  for (int i = 0; i < MAX_BINDINGS; i++) {
    if (bindings[i] != 0 && IsKeyDown(bindings[i])) {
      return true;
    }
  }
  return false;
}

void InitControllerInput(){
  control_input.action_dir[ACTION_MOVE_LEFT] = VECTOR3_LEFT;
  control_input.action_dir[ACTION_MOVE_RIGHT] = VECTOR3_RIGHT;
  control_input.action_dir[ACTION_MOVE_UP] = VECTOR3_FORWARD;
  control_input.action_dir[ACTION_MOVE_DOWN] = VECTOR3_BACK;
  control_input.action_dir[ACTION_JUMP] = VECTOR3_UP;


  control_input.key_binds[ACTION_MOVE_LEFT] = (InputKeys){.keys={KEY_A,KEY_LEFT}};
  control_input.key_binds[ACTION_MOVE_RIGHT] = (InputKeys){.keys={KEY_D,KEY_RIGHT}};
  control_input.key_binds[ACTION_MOVE_UP] = (InputKeys){.keys={KEY_W,KEY_UP}};
  control_input.key_binds[ACTION_MOVE_DOWN] = (InputKeys){.keys={KEY_S,KEY_DOWN}};
  control_input.key_binds[ACTION_JUMP] = (InputKeys){.keys={KEY_SPACE}};
  control_input.key_binds[ACTION_SPECIAL] = (InputKeys){.keys={KEY_TAB}};

  for(int i = 0; i < ACTION_JUMP; i++){
    control_input.on_repeat[i] = ToggleSprint;
    control_input.on_press[i] = ToggleMove;
  }

  control_input.on_press[ACTION_JUMP] = ToggleJump;
  control_input.on_press[ACTION_SPECIAL] = ToggleSpecial;
  control_input.input_counter = InitEvents();
  AddEvent(control_input.input_counter, InitCooldown(4,EVENT_ACTION_INPUT,ClearLastInput,NULL));
}

void ToggleSpecial(ActionType action){
  player->body->flags |= CONDITION_AGREE;
}

void ToggleSprint(ActionType action){
  player->body->flags |= CONDITION_RUN;
  TraceLog(LOG_INFO,"repeat key press %d",action);
}

void ToggleMove(ActionType action){
  player->body->flags |= CONDITION_MOVING;
  PhysicsAccelDir(player->body,FORCE_STEERING,control_input.action_dir[action]);

}

void ToggleJump(ActionType action){
   if(!EntCanJump(player))
     return;

   AddEvent(player->events,InitCooldown(21,EVENT_JUMP_INPUT,NULL,NULL));
   PhysicsApplyForce(player->body,ForceFromVector3(FORCE_JUMP,control_input.action_dir[action]));

   player->body->flags |= CONDITION_JUMP;
}

void CaptureInput(){
  for(int i = 0; i < ACTION_NONE; i++){
    bool is_pressed = IsActionPressed(control_input.key_binds[i].keys);
    bool is_down = IsActionInputDown(control_input.key_binds[i].keys);
    if(!is_pressed && !is_down)
      continue;
    if(control_input.on_press[i])
      control_input.on_press[i](i);

    if(!is_pressed)
      continue;

    if(control_input.on_repeat[i] && control_input.last_pressed == i)
      control_input.on_repeat[i](i);

    control_input.last_pressed = i;
    ResetEvent(control_input.input_counter,EVENT_ACTION_INPUT);
  }
}

void InputSync(){
  if(player && player->state < STATE_DIE)
    CaptureInput();

  StepEvents(control_input.input_counter);
}

void ClearLastInput(void* params){
  control_input.last_pressed = 0;
}

