#include "game_assets.h"
#include "game_common.h"
#include "game_utils.h"

int instanceCount = 0;

layout_node_t* blueprint;

ObjectInstance ObjectInstanceFromModelInfo(model_info_t *info,ConnectionDirection dir,Vector3 pos){
  ObjectInstance instance =  {0};

  instance.ent_ref = ENT_STATIC;
  instance.path = info->path;
  instance.x = pos.x;
  instance.z = pos.z;
  instance.scale = 1;
  instance.team_enum = TEAM_ENVIROMENT;
  instance.num_col = 1;
  instance.collisions[0] = room_collisions[0];
  if(info->default_dir!=dir){
    switch(COMBO_KEY(info->default_dir, dir)){
      case (COMBO_KEY(CON_EW,CON_NS)):
      case (COMBO_KEY(CON_NE,CON_NW)):
        instance.rot = 90;
        break;
      case (COMBO_KEY(CON_NS,CON_EW)):
        instance.rot = 0;
        break;
      case (COMBO_KEY(CON_NE,CON_SW)):
      //case (COMBO_KEY(CON_SE,CON_NE)):
        instance.rot = 270;
        break;
      case (COMBO_KEY(CON_NE,CON_SE)):
        instance.rot = 180;
        break;
      default:
        break;
    }
  }
  return instance;

}

void LoadInstancesFromLayout(layout_node_t* node){
  if(node == NULL)
    return;
  
  instances[instanceCount++] = ObjectInstanceFromModelInfo(node->fab,node->direction, node->placement);

  if(!node->children)
    return;

  for (int i = 0; node->children[i] != NULL; i++)
    LoadInstancesFromLayout(node->children[i]);  
}

int GenerateCity(int num_blocks, int width, int depth){
  for (int i = 0; i < num_blocks; i++) {
    GenerateCityBlock(0,0,2,3);
  }

  LoadInstancesFromLayout(blueprint);

  return instanceCount;
}

layout_node_t* BuildLayoutNode(int layout_index,Vector3 pos, int num_children){
  layout_t layout = road_layout_a[layout_index];
  GenRules layout_rule = layout.rule;

  if(layout_rule == GEN_DONE)
    return NULL;

  ConnectionDirection dir = layout.direction;
  
  layout_node_t* node = malloc(sizeof(layout_node_t));

  node->fab = GenerateObjectByRules(layout_rule, dir);
  node->placement = pos;
  node->direction = dir;
  Vector3 next_pos = pos;
  next_pos.x += layout.inc_x;
  next_pos.z += layout.inc_z;
  if(num_children == 0){
    layout_index++;
    num_children =  road_layout_a[layout_index].length;
  }

  //layout_node_t *children = malloc(sizeof(layout_node_t*)); 
  node->children = malloc(sizeof(layout_node_t*)); 
  node->children[0] = BuildLayoutNode(layout_index,next_pos, num_children-1);
  node->children[1] = NULL;
  //
  return node;
}

void GenerateBuildings(layout_node_t* node){
  if(node->fab.open_connections[GEN_TOP])
    //TODO place building in layout_node base building
  if(node->children[0]==NULL)
    return;

  GenerateBuildings(node->children[0]);

}

void GenerateCityBlock(float origX, float origZ,int width, int depth){
  int layout_index = 0;
  int x = origX;
  int z = origZ;
  Vector3 origin = {origX,0,origZ};

  layout_t layout = road_layout_a[layout_index];
  blueprint = BuildLayoutNode(layout_index,origin, layout.length-1);
}

model_info_t* GenerateObjectByRules(GenRules stage, ConnectionDirection required_connections){
  if(stage == GEN_DONE)
    return NULL;

  model_info_t* candidates[4];
  int count = 0;

  for (int i = 0; i < catalogCount; i++) {
    model_info_t* m = &catalog[i];

    if (!m->rules[stage]) continue;

    if(!m->open_connections[stage][required_connections])
      continue;

    candidates[count++] = m;
  }

  if (count == 0) return NULL;
  return candidates[GetRandomValue(0, count-1)];
}
