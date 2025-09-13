#include "raylib.h"
#include "game_process.h"
#include "screens.h"    // NOTE: Declares global (extern) variables and screens functions
Camera camera;
Texture2D texture;

void UpdateCameraFollow(Camera3D *cam, Vector3 targetPos, float distance, float height) {
  Vector3 newPos = {
    targetPos.x,
    targetPos.y + height,
    targetPos.z - distance
  };
  
  cam->position = Vector3Lerp(cam->position,newPos,0.561f);
  cam->target = Vector3Lerp(cam->target,targetPos,0.38f);
}

// Gameplay Screen Initialization logic
void InitGameplayScreen(void){
  InitGameEvents();
  //InitLevelEvents();
  camera.position = (Vector3){ 0.0f, 4.0f, 6.0f };    // Camera position
  camera.target = (Vector3){ 0.0f, 2.0f, 0.0f };      // Camera looking at point
  camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };          // Camera up vector (rotation towards target)
  camera.fovy = 45.0f;                                // Camera field-of-view Y
  camera.projection = CAMERA_PERSPECTIVE;             // Camera projection type

}

void PreUpdate(void){
  AudioStep();
  WorldPreUpdate();
}

void FixedUpdate(void){
  WorldFixedUpdate();
 
}

void PostUpdate(void){
  WorldPostUpdate();
  if(!player)
    return;

  UpdateCameraFollow(&camera, player->pos, 2.1f, 1.1f);
}

// Gameplay Screen Update logic
void UpdateGameplayScreen(void)
{
  // UpdateCamera(&camera, CAMERA_ORBITAL);
  GameProcessStep();
}

// Gameplay Screen Draw logic
void DrawGameplayScreen(void)
{
  BeginDrawing();

  ClearBackground(RAYWHITE);

  BeginMode3D(camera);
  WorldRender();
  //DrawModel(model, position, 1.0f, WHITE);    // Draw animated model
  DrawGrid(10, 1.0f);
  EndMode3D();
  DrawFPS(10,10);
  EndDrawing();
}

// Gameplay Screen Unload logic
void UnloadGameplayScreen(void)
{
  GameProcessEnd();
  // TODO: Unload GAMEPLAY screen variables here!
}

// Gameplay Screen should finish?
int FinishGameplayScreen(void)
{
//  return finishScreen;
}
