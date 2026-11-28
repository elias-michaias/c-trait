/* A genuinely generic trait: Into(T) creates a distinct concrete trait for
 * every T, and one IntoSignature(Self, T) serves all specializations. */
#include <stdio.h>
#include "trait.h"

#define CAT_I(a, b) a##b
#define CAT(a, b) CAT_I(a, b)
#define Into(T) CAT(Into_, T)

/* One signature definition, parameterized by the trait's T. */
#define IntoSignature(Self, T) required(Self, T, into)

/* Route trait.h's <Name>Signature lookups through the shared definition. */
#define TraitSignature(Self) IntoSignature(Self, T)
#define ImplSignature(Self) IntoSignature(Self, T)
#define TraitImplSignature(Self) IntoSignature(Self, T)

#define T int
#define Trait Into(T)
#include "trait.h"
#undef Trait
#undef T

#define T float
#define Trait Into(T)
#include "trait.h"
#undef Trait
#undef T

typedef struct { int value; } IntBox;
typedef struct { float value; } FloatBox;

#define T int
#define For IntBox
#define Impl Into(T)
  int def(into) { return self->value; }
#include "trait.h"
#undef Impl
#undef For
#undef T

#define T float
#define For FloatBox
#define Impl Into(T)
  float def(into) { return self->value; }
#include "trait.h"
#undef Impl
#undef For
#undef T

int main(void) {
  IntBox ib = {42};
  FloatBox fb = {3.5f};

  printf("int=%d float=%.1f\n", $(Into(int).into, &ib),
         $(Into(float).into, &fb));
  return 0;
}
