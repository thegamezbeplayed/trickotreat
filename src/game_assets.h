#ifndef __GAME_ASSETS__
#define __GAME_ASSETS__

#include "raylib.h"
#include <stdlib.h>
#include <string.h>
#include "game_common.h"

#define MAX_OBJECTS 512
#define MAX_SONGS 4
typedef struct {
  EntityType ent_ref;
  const char* path;
  float x;
  float y;
  float z;
  int rot;
  float scale;
  int speed;
  int accel;
  const char* behaviors[3];
  int         num_col;
  collider_def_t  collisions[2];
  int team_enum;
} ObjectInstance;
extern ObjectInstance instances[MAX_OBJECTS];

struct ent_s;

typedef enum{
  RoadEnd,
  RoadBend,
  RoadBendSquare,
  RoadCrossing,
  RoadDrivewaySingle,
  RoadDrivewayDouble,
  RoadCrossroad,
  RoadCrossroadLine,
  RoadCrossroadPath,
  RoadIntersection,
  RoadIntersectionLine,
  RoadIntersectionPath,
  RoadRoundabout,
  RoadSide,
  RoadSideEntry,
  RoadSideExit,
  RoadStraight,
  RoadStraightHalf,
  TileLow,
  TileHigh,
  BuildingA,
  BuildingB,
  BuildingC,
  BuildingD,
  BuildingE,
  BuildingF,
  BuildingG,
  BuildingH,
}ModelName;

typedef enum{
  GEN_BASE,
  GEN_ROAD,
  GEN_TOP,
  GEN_DONE
}GenRules;

typedef enum{
  CON_UP,
  CON_NS,
  CON_EW,
  CON_NSEW,
  CON_NW,
  CON_NE,
  CON_SW,
  CON_SE,
  CON_S,
  CON_N,
  CON_W,
  CON_E,
  CON_NONE
}ConnectionDirection;

typedef struct{
  ModelName           id;
  const char*         path;
  ConnectionDirection default_dir;
  bool                rules[GEN_DONE];
  bool                open_connections[GEN_DONE][CON_NONE];
  int                 length;
}model_info_t;

static model_info_t catalog[]={
  {RoadStraight, "roads/road-straight.glb",CON_EW,{[GEN_ROAD]=true},
    {[GEN_ROAD]={[CON_NS] = true, [CON_EW] = true}},1},
  {RoadCrossroad, "roads/road-crossroad.glb",CON_EW,{false,true},
    {[GEN_ROAD] = {false,false,false,true}},1},
  {RoadBendSquare, "roads/road-bend-square.glb",CON_NE,{false,true},
    {[GEN_ROAD]={false,false,false,false,true,true,true,true}},1},
  {RoadDrivewaySingle, "roads/road-driveway-single.glb",CON_EW,{[GEN_ROAD]=true},
    {[GEN_ROAD] = {[CON_NS] = true, [CON_EW] = true}},1},
   {RoadDrivewayDouble, "roads/road-driveway-double.glb",CON_EW,{[GEN_ROAD]=true},
    {[GEN_ROAD] = {[CON_NS] = true, [CON_EW] = true}},1},
 {BuildingA, "buildings/building-a.glb",CON_EW,{[GEN_TOP]=true},
    {[GEN_ROAD] = {[CON_NS] = true, [CON_EW] = true}},1},
};
static int catalogCount = 5;

typedef struct{
  GenRules            rule;
  ConnectionDirection direction;
  ConnectionDirection link;
  int                 length;
  float               inc_x; 
  float               inc_z;
}layout_t;

typedef struct layout_node_t layout_node_t;
struct layout_node_t{
  model_info_t*          fab;
  Vector3                placement;
  bool                   linked;
  ConnectionDirection    direction;
  ConnectionDirection    link;
  layout_node_t**  children;
};

static layout_t road_layout_a[]={
  {GEN_ROAD,CON_NSEW,CON_N,1,1,0},
  {GEN_ROAD,CON_EW,CON_NONE,7,1,0},
  {GEN_ROAD,CON_SW,CON_NONE,1,0,-1},
  {GEN_ROAD,CON_NS,CON_NONE,7,0,-1},
  {GEN_ROAD,CON_NE,CON_NONE,1,-1,0},
  {GEN_ROAD,CON_EW,CON_NONE,7,-1,0},
  {GEN_ROAD,CON_NW,CON_NONE,1,0,1},
  {GEN_ROAD,CON_NS,CON_NONE,7,0,1},
  {GEN_DONE,CON_NONE,CON_NONE,0,-1,-1}
};

ObjectInstance ObjectInstanceFromModelInfo(model_info_t *info,ConnectionDirection dir, Vector3 pos);
void GenerateCityBlock(float x, float z, int width, int depth);
int GenerateCity(int num_blocks, int width, int depth);
model_info_t* GenerateObjectByRules(GenRules stage, ConnectionDirection required_connections);
void InitResources();
typedef enum{
  ANIM_NONE,
  ANIM_IDLE,
  ANIM_WALK,
  ANIM_RUN,
  ANIM_JUMP,
  ANIM_FALL,
  ANIM_CROUCH,
  ANIM_SIT,
  ANIM_DRIVE,
  ANIM_DIE,
  ANIM_LIFT,
  ANIM_YES,
  ANIM_NO,
  ANIM_DONE
}AnimState;

typedef struct{
  AnimState       anim_type;
  ConditionFlags  conditions;
  unsigned int    current_frame;
  unsigned int    num_frames;
  ModelAnimation  anim;
}model_anim_t;

typedef struct{
  unsigned int   muid;
  Vector3        pos;
  Model          model;
  BoundingBox    bounds;
  Matrix         scale;
  float          rot;
  AnimState      current_anim;
  unsigned int   num_anims;
  model_anim_t*  anims[ANIM_DONE];
  struct ent_s    *owner;
}model_t;

model_t* InitModel(const char* path);
model_t* InitModelStatic(const char* path);
void ModelSync(model_t* m, ConditionFlags flags);
void ModelStep(model_t* m);
typedef void (*AnimChangeCallback)(model_t* m, AnimState old, AnimState s);
bool SetAnimState(model_t *m, AnimState s,AnimChangeCallback callback);
void OnAnimStateChange(model_t* m, AnimState old, AnimState s);
bool CanChangeAnim(AnimState old, AnimState s);
face_t MeshToFace(Mesh *mesh, float eps);
int MeshToFaces(Mesh *mesh, face_t *out, int maxFaces, float eps);
void DrawFace(face_t f, Color color);
void DrawFaces(face_t *faces, int count, Color color);
typedef struct{
  Music music;
  float elapsed;
  float duration;
}music_track_t;

typedef struct{
  int           index;
  int           num_songs;
  music_track_t track[MAX_SONGS];
}music_group_t;

typedef enum{
  SFX_ALL,
  SFX_UI,
  SFX_ACTION,
  SFX_NONE
}SfxGroup;

typedef struct{
  int   num_sounds;
  Sound *sounds;
}sfx_group_t;

typedef struct{
  music_group_t   tracks;
  sfx_group_t     sfx[SFX_NONE];
  events_t        *timers[SFX_NONE];
}audio_manager_t;

void InitAudio();
void AudioStep();
void AudioPlayRandomSfx(SfxGroup group);

typedef enum{
  LAYER_ROOT,
  LAYER_BG,
  LAYER_MAIN,
  LAYER_FLOOR,
  LAYER_FX_MAIN,
  LAYER_TOP
}RenderLayer;

typedef struct {
  char      *name;
  char      *group;
  int       sequence_index;
  Vector2   center;
  Rectangle bounds;
  Vector2   offset;
  float     scale;
} sprite_slice_t;

void DrawSlice(Texture2D tex, sprite_slice_t *slice, Vector2 position,float rot);

typedef struct{
  int             num_sprites;
  sprite_slice_t  *sprites[1024];
}sprite_sheet_data_t;
extern sprite_sheet_data_t spritedata;
void LoadrtpAtlasSprite(sprite_sheet_data_t *out);
//SPRITE_T===>
typedef struct {
  int             suid;
  Texture2D       *sheet;
  sprite_slice_t* slice;
  //anim_t          *animation;
  //AnimType        active_anim;
  bool            mirror;
  bool            is_visible;
  float           rot;
  Vector2         offset;
  Vector2         pos;
  RenderLayer     layer;
  struct ent_s    *owner;
} sprite_t;

sprite_t* InitSprite(const char* tag, sprite_sheet_data_t* spritesheet);
sprite_t* InitSpriteByIndex(int index, sprite_sheet_data_t* spritesheet);
bool FreeSprite(sprite_t* s);
void DrawSprite(sprite_t* s);
void DrawSpriteAtPos(sprite_t*s , Vector2 pos);
//====SPRITE_T>>
int GenerateTown(int width, int height);
void PlaceObject(EntityType type, const char *path, float x, float y, float z, float rot);
#endif
