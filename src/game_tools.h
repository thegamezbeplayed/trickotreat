#ifndef __GAME_TOOLS__
#define __GAME_TOOLS__
#include <float.h>
#include "game_math.h"
#include <stdlib.h>

#define CLAMPV2(v,a,b) ((v)<(a)?(a):((v)>(b)?(b):(v)))
#define VEC2_UNSET (Vector2){FLT_MAX, FLT_MAX}
#define VEC3_UNSET (Vector3){FLT_MAX, FLT_MAX,FLT_MAX}

static inline bool BIG_TRUE() {return true;}

typedef struct {
  int x,y;
} Cell;

static inline float distance(int x1, int y1, int x2, int y2) {
    int dx = x2 - x1;
    int dy = y2 - y1;
    return sqrtf(dx*dx + dy*dy);
}

static inline float frand() {
    return (float)rand() / (float)RAND_MAX;
}
static inline Vector2 CellToVector2(Cell c, float scale){
  Vector2 result = Vector2FromXY(c.x,c.y);

  return Vector2Scale(result,scale);
}
static inline bool v3_compare(Vector3 v1,Vector3 v2){
  return (v1.x==v2.x && v1.y==v2.y && v1.z ==v2.z);
}
static inline bool v2_compare(Vector2 v1,Vector2 v2){
  return (v1.x==v2.x && v1.y==v2.y);
}
static inline float v2_ang_deg(Vector2 v){ return atan2(v.y,v.x)*180.0 /M_PI;}
static inline float v2_ang(Vector2 v){ return atan2(v.y,v.x);}
static inline float v2_len(Vector2 v){ return sqrtf(v.x*v.x + v.y*v.y); }
static inline Vector2 v2_add(Vector2 a, Vector2 b){ return (Vector2){a.x+b.x,a.y+b.y}; }
static inline Vector2 v2_sub(Vector2 a, Vector2 b){ return (Vector2){a.x-b.x,a.y-b.y}; }
static inline Vector2 v2_scale(Vector2 a, float s){ return (Vector2){a.x*s,a.y*s}; }
static inline Vector2 v2_norm_safe(Vector2 v){
  float L = v2_len(v);
  return (L > 1e-6f) ? v2_scale(v, 1.0f/L) : (Vector2){1,0};
}

static inline float v3_horizontal_length(Vector3 v){
  return sqrtf(v.x * v.x +v.z * v.z);
}

static inline Vector3 ComputeNormal(Vector3 a, Vector3 b, Vector3 c) {
    Vector3 u = Vector3Subtract(b, a);
    Vector3 v = Vector3Subtract(c, a);
    return Vector3Normalize(Vector3CrossProduct(u, v));
}

static inline bool SameNormal(Vector3 n1, Vector3 n2, float eps) {
    float dot = Vector3DotProduct(n1, n2);
    return fabsf(1.0f - dot) < eps; // close to parallel and same direction
}

static inline bool VecEqual(Vector3 a, Vector3 b, float eps) {
    return (fabsf(a.x - b.x) < eps &&
            fabsf(a.y - b.y) < eps &&
            fabsf(a.z - b.z) < eps);
}
static inline Vector3 Vector3FromAngle2D(float angle, float length) {
    // angle in radians
    return (Vector3){
        sinf(angle) * length,   // x
        0.0f,                   // y (if flat on XZ)
        cosf(angle) * length    // z
    };
}

static inline float AngleFromVector3XZ(Vector3 v) {
    return atan2f(v.z, v.x); // radians
}
static inline float DegFromVector3XZ(Vector3 v) {
    return AngleFromVector3XZ(v) * RAD2DEG; // radians
}
Interval ProjectOntoAxis(face_t *f, Vector3 axis);
bool Overlaps(Interval a, Interval b);
face_t TranslateFace(face_t face, Vector3 trans);
float BoundingBoxFacePenetrationDepth(BoundingBox box, face_t *face);
Vector3 BoxBoxPenetration(BoundingBox a, BoundingBox b);
face_t* FaceFromCollisionBounds(BoundingBox b, Vector3 normal, Vector3 collisionPoint);
#endif
