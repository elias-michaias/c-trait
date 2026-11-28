/* A generic trait family that stays generic across dynamic dispatch.
 *
 * Into(T) creates one dynamic trait per target type.  Each DynInto_T erases the
 * source type but keeps T: DynInto_int's vtable returns int, DynInto_Point's
 * returns Point.  The same $(Into(T).into, &dyn) spelling works for every T,
 * and different source types can implement the same concrete trait. */
#include <stdio.h>
#include "trait.h"

typedef struct {
  int x;
  int y;
} Point;

#define CAT_I(a, b) a##b
#define CAT(a, b) CAT_I(a, b)
#define Into(T) CAT(Into_, T)

/* Trait-object types read parametrically too: Dyn(Into(int)) is DynInto_int. */
#define Dyn(Trait) CAT(Dyn, Trait)
#define DynInto(T) Dyn(Into(T))

/* One signature for the whole family.  `dynamic(Self)` makes every concrete
 * Into_T a dynamic trait with its own DynInto_T and vtable. */
#define IntoSignature(Self, T) dynamic(Self) required(Self, T, into)
#define TraitSignature(Self) IntoSignature(Self, T)
#define ImplSignature(Self) IntoSignature(Self, T)
#define TraitImplSignature(Self) IntoSignature(Self, T)

/* Two distinct dynamic traits: Into_int and Into_Point. */
#define T int
#define Trait Into(T)
#include "trait.h"
#undef Trait
#undef T

#define T Point
#define Trait Into(T)
#include "trait.h"
#undef Trait
#undef T

typedef struct {
  int x;
  int y;
} Foo2;

/* Two different source types implement Into_int. */
#define T int
#define For Foo2
#define Impl Into(T)
  T def(into) { return self->x + self->y; }
#include "trait.h"
#undef Impl
#undef For
#undef T

#define T int
#define For Point
#define Impl Into(T)
  T def(into) { return self->x * self->y; }
#include "trait.h"
#undef Impl
#undef For
#undef T

/* A source type can implement a different member of the family as well. */
#define T Point
#define For Foo2
#define Impl Into(T)
  T def(into) { return (T){self->x, self->y}; }
#include "trait.h"
#undef Impl
#undef For
#undef T

int main(void) {
  Foo2 f = {4, 5};
  Point p = {8, 9};

  /* Type erasure keeps the target type: both dyn objects dispatch through
   * Into_int's vtable, but they wrap different source types. */
  Dyn(Into(int)) a = dyn(Into(int), &f);
  Dyn(Into(int)) b = dyn(Into(int), &p);
  Dyn(Into(Point)) c = dyn(Into(Point), &f);

  Point converted = $(Into(Point).into, &c);
  printf("ints=%d,%d point=(%d,%d)\n", $(Into(int).into, &a),
         $(Into(int).into, &b), converted.x, converted.y);
  return 0;
}
