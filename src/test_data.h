#ifndef ROOM_DATA_H
#define ROOM_DATA_H
#include "game_common.h"

typedef struct {
  EntityType  ent_ref;
  const char*  path;
  float x;
  float y;
  float z;
  int rot;
  float scale;
  int speed;
  int accel;
  int	team_enum;
} ObjectInstance;

static const ObjectInstance room_instances[] = {
  {ENT_PLAYER,"resources/models/character-female-b.glb",0, 0, 0,0,0.25f,16, 0,0},
  {ENT_MOB,"resources/models/character-male-d.glb",-1.25, 0, 0.25,180,0.33f,16, 0,1},
  {ENT_STATIC,"resources/models/road-straight.glb",0, 0, 0,0,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",0, 0, 1,90,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",0, 0, 2,90,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",0, 0, 2,90,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",0, 0, 4,90,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",0, 0, 6.05,90,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",0, 0, 8.1,90,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",1, 0, 0,0,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",-1, 0, 0,0,1,0,0,2},
  {ENT_STATIC,"resources/models/building-f.glb",-1, 0, 1,0,1,0,0,2},
  {ENT_STATIC,"resources/models/building-g.glb",-2, 0, 1,0,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",-2, 0, 0,0,1,0,0,2},
  {ENT_STATIC,"resources/models/road-straight.glb",-3, 0, 0,0,1,0,0,2},
  {ENT_STATIC,"resources/models/tile-low.glb",-2, -0.1f, 0,0,4,0,0,2},
  {ENT_STATIC,"resources/models/tile-low.glb",2, -0.1f, 0,0,4,0,0,2},
  {ENT_STATIC,"resources/models/tile-low.glb",0, -0.1f, 2,0,4,0,0,2},
  {ENT_STATIC,"resources/models/tile-low.glb",0, -0.1f, -2,0,4,0,0,2}
};

#define ROOM_INSTANCE_COUNT 19

#endif
