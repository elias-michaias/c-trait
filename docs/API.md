# API Reference

- [Defining traits](#defining-traits)
- [Implementing traits](#implementing-traits)
- [Calling methods](#calling-methods)
- [Default method bodies](#default-method-bodies)
- [Trait extension (inheritance)](#trait-extension-inheritance)
- [Parametric traits](#parametric-traits)
  - [Generic trait families](#generic-trait-families)
  - [Dynamic generic traits](#dynamic-generic-traits)
- [Associated types](#associated-types)
- [Forward declarations](#forward-declarations)

---

## Defining traits

A trait is defined by a **signature macro** and a declaration block:

```c
#define AnimalSignature(Self)                \
  required(Self, int,  get_snacks)            \
  defaults(Self, void, feed, int)             \
  defaults(immutable(Self), void, check)

#define Trait Animal
#include "trait.h"
```

The signature macro name must be `<TraitName>Signature`. It receives `Self` as its first parameter (plus any additional type parameters for parametric traits).

### Signature actions

| Macro | Purpose |
|-------|---------|
| `required(Self, Ret, Name, Args...)` | Method the implementor must provide |
| `defaults(Self, Ret, Name, Args...)` | Method with a default implementation |
| `immutable(Self)` | Marks the method as const (const self parameter) |
| `extends(Base, Self)` | Declares a supertrait constraint |

### Const traits

```c
#define ReaderSignature(Self)                \
  required(immutable(Self), int,  read)       \
  defaults(immutable(Self), void, describe)
#define Trait Reader
#include "trait.h"
```

## Implementing traits

```c
#define For TypeName
#define Impl TraitName
  RetType def(method_name, Args...) { /* body */ }
#include "trait.h"
```

- `def()` — generates the function with correct naming (`Type_Trait_method`) and a self parameter whose constness is derived from the method's declaration. A method declared `immutable(Self)` gets `const Type *self`; a mutable method gets `Type *self`. The same `def()` is used in both cases, so there is nothing to remember.
- Add `dynamic(Self)` anywhere in `<TraitName>Signature` to make that trait dynamic. The mode is derived from the signature for each impl, so dynamic and static impls can be freely interleaved.
- To **override a default method**, use `def()` as usual and define `#define Override_<Type>_<Trait>_<Method> 1` before the `#include "trait.h"` that processes this impl block, so that `defaults()` skips generating the DFL wrapper for that method (otherwise you get a duplicate definition).
- `#include "trait.h"` — finalizes the block: emits registration, auto-calls `impl()` for dynamic traits, undefines `For`/`Impl`.

## Calling methods

The default dispatcher is `$()`, an alias for `trait_dispatch_call`. To use a custom spelling or avoid the compiler-specific `$` token, define the alias before the first include:

```c
#define TraitCustomDispatch
#define tcall trait_dispatch_call
#include "trait.h"
```

Then call methods as `tcall(Trait.method, &obj)`.

```c
// Static dispatch (concrete type pointer)
$(Animal.get_snacks, &dog);         // -> Dog_Animal_get_snacks(&dog)

// Dynamic dispatch (trait object pointer)
DynAnimal da = dyn(Animal, &dog);
$(Animal.get_snacks, &da);          // -> da.vt->get_snacks(da.self)

// Call generated static functions directly (bypass dispatch)
Dog_Animal_get_snacks(&dog);
```

### Dispatch helpers

| Macro | Purpose |
|-------|---------|
| `dyn(Trait, &obj)` | Create a trait object (fat pointer) for dynamic dispatch |
| `from_trait(Type, Trait, obj)` | Recover the original concrete pointer |
| `new_trait(Type, Trait, { .field = val })` | Construct a trait object from a compound literal |

## Default method bodies

Default implementations use `Default` as the sentinel type:

```c
#define For Default
#define Impl Animal
  void def(check) {
    (void)self;
    printf("(default) generic animal.\n");
  }
  void def(feed, int amount) {
    (void)self;
    printf("(default) fed %d.\n", amount);
  }
#include "trait.h"
```

In default bodies, `self` is a `Dyn<Trait> *` (the trait object), so you can call other trait methods via `$(Trait.method, self, ...)` or the generated `Dyn<Trait>_method(*self, ...)` wrappers.

### Overriding a default

To override a default method for a specific type, use `def()` in the impl block and define `Override_<Type>_<Trait>_<Method>` to `1` *before* the `#include "trait.h"` that processes the block:

```c
#define For Dog
#define Impl Animal
  int def(get_snacks) { return self->snacks; }
  void def(feed, int n) { self->snacks += n; }
#define Override_Dog_Animal_feed 1
#include "trait.h"
```

The `Override_Dog_Animal_feed` macro tells `defaults()` to skip generating the DFL wrapper for `feed`, so the `def()` function (which has the same name `Dog_Animal_feed`) is used instead. The detection uses a standard-C PROBE trick — no `#ifdef` with token pasting (which isn't possible in standard C). Forgetting the `Override_` define results in a duplicate-definition error.

**Static traits** also support default methods — the override mechanism works the same way (same `Override_<Type>_<Trait>_<Method>` requirement), but there is no `DynTrait` to call through in the default body.

## Trait extension (inheritance)

```c
#define PetSignature(Self) \
  dynamic(Self) \
  extends(Animal, Self) \
  required(Self, void, play)
#define Trait Pet
#include "trait.h"
```

`extends()` is **purely declarative** — no methods are copied. Each trait is implemented independently. The linker enforces that the base trait is implemented: if `Dog` implements `Pet` but not `Animal`, you get an undefined symbol error at link time.

Multiple supertraits are supported:

```c
#define IntroducibleSignature(Self) \
  extends(Greetable, Self) \
  extends(Describable, Self) \
  required(immutable(Self), void, introduce, const char *)
```

## Parametric traits

Traits can take additional type parameters. Each instantiation is a separate trait:

```c
#define ContainerSignature(Self, T) \
  dynamic(Self) \
  required(Self, T, get)         \
  required(Self, void, set, T)

// Create concrete traits via <Name>Signature aliases
#define Container_intSignature(Self) ContainerSignature(Self, int)
#define Trait Container_int
#include "trait.h"

#define Container_strSignature(Self) ContainerSignature(Self, const char *)
#define Trait Container_str
#include "trait.h"
```

That works for a fixed set of types, but it means writing one alias macro per
instantiation. For a reusable trait template, use the signature hooks instead.

### Generic trait families

c-trait normally looks up `<TraitName>Signature` by pasting the trait name. If
you define any of `TraitSignature`, `ImplSignature`, or `TraitImplSignature`,
those hooks are re-evaluated on every `#include "trait.h"` and replace the
normal lookup. Every signature pass then shares one parameterized macro:

```c
#define CAT_I(a, b) a##b
#define CAT(a, b) CAT_I(a, b)
#define Into(T) CAT(Into_, T)

#define IntoSignature(Self, T) required(Self, T, into)
#define TraitSignature(Self)     IntoSignature(Self, T)
#define ImplSignature(Self)      IntoSignature(Self, T)
#define TraitImplSignature(Self) IntoSignature(Self, T)

/* Into(int) and Into(Point) are distinct concrete traits. */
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

/* One impl block per (source type, target trait) pair. */
#define T int
#define For Foo
#define Impl Into(T)
  T def(into) { return self->value; }
#include "trait.h"
#undef Impl
#undef For
#undef T
```

`Foo` now implements `Into_int` but not `Into_Point`. The target type is part
of the trait's identity, so selector types and dispatch slots are distinct for
every `T`. See `examples/e17_parameterized_trait.c`.

Rules:

- Define all three hooks consistently. `TraitSignature` drives trait
  declaration, `ImplSignature` drives impl-time passes, and
  `TraitImplSignature` drives the static/dynamic dispatch loops.
- `T` must be defined for every `#include "trait.h"` that expands a hook,
  including trait declarations, impls, and `Forward` includes.
- Concrete trait names must be single tokens, hence `CAT(Into_, T)`. For a
  multi-token target such as `const char *`, use a typedef or a concrete alias
  signature.
- Hooks are global. `#undef` them before declaring ordinary traits again.

### Dynamic generic traits

Add `dynamic(Self)` to the shared signature and every concrete trait gets its
own vtable and `DynInto_T` wrapper:

```c
#define IntoSignature(Self, T) dynamic(Self) required(Self, T, into)
/* same three hooks as above */
```

The source type is erased, but `T` is still fixed in the vtable's method
signature:

```c
#define Dyn(Trait) CAT(Dyn, Trait) /* Dyn(Into(int)) -> DynInto_int */

Dyn(Into(int)) a = dyn(Into(int), &foo);
$(Into(int).into, &a);

Dyn(Into(Point)) b = dyn(Into(Point), &foo);
Point p = $(Into(Point).into, &b);
```

See `examples/e19_generic_dynamic_trait.c`. If a generic trait is used as an
`extends` base, add a concrete alias such as
`#define Into_intSignature(Self) IntoSignature(Self, int)`: the base replay
path uses the pasted name, not the hooks.

## Associated types

Use preprocessor defines to specialize a trait per implementation:

```c
#define ContainerSignature(Self) \
  required(Self, int, push, Container_Item) \
  required(Self, int, pop)
#define Trait Container
#include "trait.h"

#define For IntContainer
#define Impl Container
#define Container_Item int
  int def(push, int a1) { /* ... */ }
  int def(pop) { /* ... */ }
#include "trait.h"
#undef Container_Item

#define For StrContainer
#define Impl Container
#define Container_Item const char *
  int def(push, const char *a1) { /* ... */ }
  int def(pop) { /* ... */ }
#include "trait.h"
#undef Container_Item
```

Associated types compose with generic families: the trait parameter fixes the
trait identity, while the associated macro can differ from impl to impl. See
`examples/e18_generic_associated_type.c` for `Map(Key)` with a per-impl
`Map_Value`.

## Forward declarations

Normally, `$()` is not available inside `def()` bodies because SD entries haven't been emitted yet. The `Forward` flag fixes this:

```c
#define For Dog
#define Impl Animal
#define Forward
#include "trait.h"
  int def(get_snacks) {
    return self->snacks;
  }
  void def(feed, int amount) {
    int before = $(Animal.get_snacks, self);  // works!
    self->snacks += amount;
  }
#include "trait.h"
```

The first `#include` with `Forward` pre-emits extern declarations and SD entries, so `$()` resolves correctly inside the function bodies.
