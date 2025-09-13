#include "game_common.h"
#include "game_tools.h"


Interval ProjectOntoAxis(face_t *f, Vector3 axis) {
    float min = Vector3DotProduct(f->verts[0], axis);
    float max = min;
    for (int i = 1; i < 4; i++) {
        float d = Vector3DotProduct(f->verts[i], axis);
        if (d < min) min = d;
        if (d > max) max = d;
    }
    Interval r = {min, max};
    return r;
}

bool Overlaps(Interval a, Interval b) {
    return !(a.max < b.min || b.max < a.min);
}

face_t TranslateFace(face_t face, Vector3 trans){
  face_t result = face;

  for(int i = 0; i < 4; i++)
    result.verts[i] = Vector3Add(face.verts[i], trans);

  return result;
}

float BoundingBoxFacePenetrationDepth(BoundingBox box, face_t *face) {
    float d = Vector3DotProduct(face->normal, face->verts[0]); // plane constant
    float deepest = 0.0f;

    // get box corners
    Vector3 corners[8] = {
        {box.min.x, box.min.y, box.min.z},
        {box.max.x, box.min.y, box.min.z},
        {box.min.x, box.max.y, box.min.z},
        {box.max.x, box.max.y, box.min.z},
        {box.min.x, box.min.y, box.max.z},
        {box.max.x, box.min.y, box.max.z},
        {box.min.x, box.max.y, box.max.z},
        {box.max.x, box.max.y, box.max.z},
    };

    for (int i=0; i<8; i++) {
        float dist = Vector3DotProduct(face->normal, corners[i]) - d;
        if (dist < deepest) {
            // optionally: check if projected point is inside quad
            // Vector3 proj = Vector3Subtract(corners[i], Vector3Scale(face->normal, dist));
            // if (PointInQuad(proj, face->verts)) ...
            deepest = dist;
        }
    }

    return -deepest; // penetration depth as positive value
}

Vector3 BoxBoxPenetration(BoundingBox a, BoundingBox b) {
  float dx = fminf(a.max.x, b.max.x) - fmaxf(a.min.x, b.min.x);
  float dy = fminf(a.max.y, b.max.y) - fmaxf(a.min.y, b.min.y);
  float dz = fminf(a.max.z, b.max.z) - fmaxf(a.min.z, b.min.z);

  if (dx <= 0 || dy <= 0 || dz <= 0) return Vector3Zero(); // no overlap
// find axis of minimum penetration
    float minOverlap = dx;
    Vector3 penetration = { (a.max.x+b.min.x < b.max.x+a.min.x) ? -dx : dx, 0, 0 };

    if (dy < minOverlap) {
        minOverlap = dy;
        penetration = (Vector3){0, (a.max.y+b.min.y < b.max.y+a.min.y) ? -dy : dy, 0};
    }

    if (dz < minOverlap) {
        minOverlap = dz;
        penetration = (Vector3){0, 0, (a.max.z+b.min.z < b.max.z+a.min.z) ? -dz : dz};
    }

    return penetration;
}

face_t* FaceFromCollisionBounds(BoundingBox b, Vector3 normal, Vector3 collisionPoint){
  face_t* f = malloc(sizeof(face_t));;

  f->normal = normal;

  // all 8 corners
  Vector3 corners[8] = {
    {b.min.x, b.min.y, b.min.z},
    {b.max.x, b.min.y, b.min.z},
    {b.min.x, b.max.y, b.min.z},
    {b.max.x, b.max.y, b.min.z},
    {b.min.x, b.min.y, b.max.z},
    {b.max.x, b.min.y, b.max.z},
    {b.min.x, b.max.y, b.max.z},
    {b.max.x, b.max.y, b.max.z},
  };

  int vi = 0;

  if (fabsf(normal.x) > 0.5f) {
    float side = (normal.x > 0) ? b.max.x : b.min.x;
    for (int i=0; i<8; i++) if (fabsf(corners[i].x - side) < 1e-6f)
      f->verts[vi++] = corners[i];
  }
  else if (fabsf(normal.y) > 0.5f) {
    float side = (normal.y > 0) ? b.max.y : b.min.y;
    for (int i=0; i<8; i++) if (fabsf(corners[i].y - side) < 1e-6f)
      f->verts[vi++] = corners[i];
  }
  else if (fabsf(normal.z) > 0.5f) {
    float side = (normal.z > 0) ? b.max.z : b.min.z;
    for (int i=0; i<8; i++) if (fabsf(corners[i].z - side) < 1e-6f)
      f->verts[vi++] = corners[i];
  }

  // ensure we got 4 verts
  if (vi != 4) {
    for (int i=0; i<4; i++) f->verts[i] = collisionPoint;
  }

  return f;
}

