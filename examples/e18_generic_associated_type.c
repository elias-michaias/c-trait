/* A generic trait family with an associated type.
 *
 * Map(Key) creates a distinct concrete trait for each key type, while the
 * associated Map_Value is supplied by each impl.  One MapSignature serves the
 * whole family; there is no per-Key or per-impl signature boilerplate. */
#include <stdio.h>
#include "trait.h"

typedef struct {
  int x;
  int y;
} Point;

#define CAT_I(a, b) a##b
#define CAT(a, b) CAT_I(a, b)
#define Map(Key) CAT(Map_, Key)

/* Key is the generic trait parameter; Map_Value is the associated type. */
#define MapSignature(Self, Key)                                                  \
  required(Self, void, put, Key, Map_Value)                                      \
  required(Self, Map_Value, get, Key)
#define TraitSignature(Self) MapSignature(Self, Key)
#define ImplSignature(Self) MapSignature(Self, Key)
#define TraitImplSignature(Self) MapSignature(Self, Key)

/* Two distinct traits: Map_int and Map_Point. */
#define Key int
#define Trait Map(Key)
#include "trait.h"
#undef Trait
#undef Key

#define Key Point
#define Trait Map(Key)
#include "trait.h"
#undef Trait
#undef Key

/* Impls choose both the key trait and their own associated value type. */
typedef struct {
  float data[4];
} SmallMap;

typedef struct {
  int data[4];
} PointMap;

#define Key int
#define Map_Value float
#define For SmallMap
#define Impl Map(Key)
  void def(put, Key key, Map_Value value) { self->data[key] = value; }
  Map_Value def(get, Key key) { return self->data[key]; }
#include "trait.h"
#undef Impl
#undef For
#undef Map_Value
#undef Key

#define Key Point
#define Map_Value int
#define For PointMap
#define Impl Map(Key)
  void def(put, Key key, Map_Value value) { self->data[key.x] = value; }
  Map_Value def(get, Key key) { return self->data[key.x]; }
#include "trait.h"
#undef Impl
#undef For
#undef Map_Value
#undef Key

int main(void) {
  SmallMap sm = {0};
  PointMap pm = {0};
  Point key = {1, 2};

  $(Map(int).put, &sm, 0, 1.5f);
  $(Map(Point).put, &pm, key, 7);

  printf("small=%.1f point=%d\n", $(Map(int).get, &sm, 0),
         $(Map(Point).get, &pm, key));
  return 0;
}
