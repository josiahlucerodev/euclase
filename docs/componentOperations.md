# Component Operations and Queries

This document describes the component operations and component queries declared in the component header.

For component operations, the **current entity** is the entity the operation is executed on.

For `swap` operations:

- **A** is the current entity.
- **B** is the entity identified by `entityId`.

For `move` and `clone` operations:

- `srcEntityId` identifies the source entity.
- The current entity is the destination.

---

# Component Operations

## Destination Policies

The names `add`, `replace`, and `set` define how an operation treats the destination entity.

| Policy | Destination absent | Destination present |
| --- | --- | --- |
| `add` | Add the component | Fail / do not replace |
| `replace` | Fail | Replace the component |
| `set` | Add the component | Replace the component |

---

## Basic Operations

### `add<C>(...)`

Constructs `C` from the supplied arguments and adds it to the current entity.

The operation uses **add** semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the component on the current entity when the operation succeeds.

---

### `set<C>(...)`

Constructs `C` from the supplied arguments and writes it to the current entity.

The operation uses **set** semantics, so a missing component is added and an existing component is replaced.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the resulting component on the current entity.

---

### `replace<C>(...)`

Constructs `C` from the supplied arguments and replaces the component on the current entity.

The operation uses **replace** semantics, so `C` must already exist.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the replaced component when the operation succeeds.

---

### `remove<C>()`

Removes `C` from the current entity.

**Return:**

```cpp
natl::Bool
```

`true` indicates that a component was removed.

---

### `get<C>()`

Gets `C` from the current entity without modifying it.

**Return:**

```cpp
natl::OptionPtr<C>
```

The option contains a pointer when `C` exists.

---

### `getOrAdd<C>(...)`

Gets the existing `C` from the current entity.

If `C` does not exist, it is constructed from the supplied arguments and added.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to either the existing component or the newly added component.

---

### `has<C>()`

Checks whether the current entity contains `C`.

**Return:**

```cpp
natl::Bool
```

---

### `take<C>()`

Removes `C` from the current entity and returns ownership of the removed value.

**Return:**

```cpp
natl::Option<C>
```

The option contains the removed component when `C` existed.

---

## Update Operations

### `update<C>(functor)`

Applies `functor` to the existing `C` on the current entity.

If `C` does not exist, no component is created.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the updated component when it exists.

---

### `updateOrAdd<C>(functor, ...)`

If `C` exists, applies `functor` to it.

If `C` does not exist, constructs a default `C` from the remaining arguments and adds it using **add** semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the updated or newly added component.

---

### `updateOrSet<C>(functor, ...)`

If `C` exists, applies `functor` to it.

If `C` does not exist, constructs a default `C` from the remaining arguments using **set** semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the updated or newly set component.

---

## Swap Operations

All swap operations return the resulting component state for both entities.

The first tuple element is **A**, the current entity.

The second tuple element is **B**, the entity identified by `entityId`.

### `swap<C>(entityId)`

Swaps the `C` state between A and B.

This is the general swap operation and can exchange component values or transfer component presence when only one side contains `C`.

**Return:**

```cpp
natl::Tuple<
    natl::OptionPtr<C>,
    natl::OptionPtr<C>
>
```

Equivalent result layout:

```text
[0] -> A / current entity
[1] -> B / entityId
```

Each `OptionPtr<C>` represents the resulting component on that entity after the swap.

---

### `swapExisting<C>(entityId)`

Swaps `C` between A and B only when both entities already contain the component.

**Return:**

```cpp
natl::Tuple<
    natl::OptionPtr<C>,
    natl::OptionPtr<C>
>
```

Result layout:

```text
[0] -> A / current entity
[1] -> B / entityId
```

---

### `swapEnsure<C>(entityId, ...)`

Ensures the required component state can exist using the supplied construction arguments, then swaps `C` between A and B.

**Return:**

```cpp
natl::Tuple<
    natl::OptionPtr<C>,
    natl::OptionPtr<C>
>
```

Result layout:

```text
[0] -> A / current entity
[1] -> B / entityId
```

---

## Move Operations

Move operations transfer a component from `srcEntityId` to the current entity.

When the source component is successfully used by the move, it is removed from the source entity.

### `moveAdd<C>(srcEntityId)`

Moves `C` from the source entity to the current entity using **add** destination semantics.

The destination must not already contain `C`.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the resulting component on the destination.

---

### `moveReplace<C>(srcEntityId)`

Moves `C` from the source entity to the current entity using **replace** destination semantics.

The destination must already contain `C`.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the resulting component on the destination.

---

### `moveSet<C>(srcEntityId)`

Moves `C` from the source entity to the current entity using **set** destination semantics.

The destination component is added when absent or replaced when present.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the resulting component on the destination.

---

### `moveOrAdd<C>(srcEntityId, ...)`

Uses the source component when it exists.

If the source does not contain `C`, constructs a fallback `C` from the remaining arguments.

The resulting value is written to the current entity using **add** semantics.

A source component is removed only when it is actually used by a successful move.

**Return:**

```cpp
natl::OptionPtr<C>
```

---

### `moveOrReplace<C>(srcEntityId, ...)`

Uses the source component when it exists.

If the source does not contain `C`, constructs a fallback `C`.

The resulting value is written to the current entity using **replace** semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

---

### `moveOrSet<C>(srcEntityId, ...)`

Uses the source component when it exists.

If the source does not contain `C`, constructs a fallback `C`.

The resulting value is written to the current entity using **set** semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

---

## Clone Operations

Clone operations copy a component from `srcEntityId` to the current entity.

The source component is never removed.

These operations require `C` to support the copy behavior required by the ECS implementation.

### `cloneAdd<C>(srcEntityId)`

Clones `C` from the source entity to the current entity using **add** destination semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the resulting destination component.

---

### `cloneReplace<C>(srcEntityId)`

Clones `C` from the source entity to the current entity using **replace** destination semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the resulting destination component.

---

### `cloneSet<C>(srcEntityId)`

Clones `C` from the source entity to the current entity using **set** destination semantics.

**Return:**

```cpp
natl::OptionPtr<C>
```

The returned pointer refers to the resulting destination component.

---

### `cloneOrAdd<C>(srcEntityId, ...)`

Clones the source component when it exists.

If the source does not contain `C`, constructs a fallback `C`.

The resulting value is written to the current entity using **add** semantics.

The source entity is never modified.

**Return:**

```cpp
natl::OptionPtr<C>
```

---

### `cloneOrReplace<C>(srcEntityId, ...)`

Clones the source component when it exists.

If the source does not contain `C`, constructs a fallback `C`.

The resulting value is written to the current entity using **replace** semantics.

The source entity is never modified.

**Return:**

```cpp
natl::OptionPtr<C>
```

---

### `cloneOrSet<C>(srcEntityId, ...)`

Clones the source component when it exists.

If the source does not contain `C`, constructs a fallback `C`.

The resulting value is written to the current entity using **set** semantics.

The source entity is never modified.

**Return:**

```cpp
natl::OptionPtr<C>
```

---

# Operation Result Summary

| Operation | Return type |
| --- | --- |
| `add<C>` | `natl::OptionPtr<C>` |
| `set<C>` | `natl::OptionPtr<C>` |
| `replace<C>` | `natl::OptionPtr<C>` |
| `remove<C>` | `natl::Bool` |
| `get<C>` | `natl::OptionPtr<C>` |
| `getOrAdd<C>` | `natl::OptionPtr<C>` |
| `has<C>` | `natl::Bool` |
| `take<C>` | `natl::Option<C>` |
| `update<C>` | `natl::OptionPtr<C>` |
| `updateOrAdd<C>` | `natl::OptionPtr<C>` |
| `updateOrSet<C>` | `natl::OptionPtr<C>` |
| `swap<C>` | `natl::Tuple<natl::OptionPtr<C>, natl::OptionPtr<C>>` |
| `swapExisting<C>` | `natl::Tuple<natl::OptionPtr<C>, natl::OptionPtr<C>>` |
| `swapEnsure<C>` | `natl::Tuple<natl::OptionPtr<C>, natl::OptionPtr<C>>` |
| `moveAdd<C>` | `natl::OptionPtr<C>` |
| `moveReplace<C>` | `natl::OptionPtr<C>` |
| `moveSet<C>` | `natl::OptionPtr<C>` |
| `moveOrAdd<C>` | `natl::OptionPtr<C>` |
| `moveOrReplace<C>` | `natl::OptionPtr<C>` |
| `moveOrSet<C>` | `natl::OptionPtr<C>` |
| `cloneAdd<C>` | `natl::OptionPtr<C>` |
| `cloneReplace<C>` | `natl::OptionPtr<C>` |
| `cloneSet<C>` | `natl::OptionPtr<C>` |
| `cloneOrAdd<C>` | `natl::OptionPtr<C>` |
| `cloneOrReplace<C>` | `natl::OptionPtr<C>` |
| `cloneOrSet<C>` | `natl::OptionPtr<C>` |

---

# `OperationsResult`

For a component-operation pack:

```cpp
OperationsResult<OpA, OpB, OpC>
```

the result is a `natl::Tuple` containing one result element for each operation, in operation-pack order.

For example:

```cpp
OperationsResult<
    AddComponent<Position>,
    HasComponent<Velocity>,
    SwapComponent<Transform, EntityId>
>
```

has the conceptual shape:

```cpp
natl::Tuple<
    natl::OptionPtr<Position>,
    natl::Bool,
    natl::Tuple<
        natl::OptionPtr<Transform>,
        natl::OptionPtr<Transform>
    >
>
```

---

# Component Queries

Component queries describe how a component participates in an entity query.

Each component type can appear only once in a valid query pack.

The query result tuple always starts with the entity id. Only `read`, `write`, and `option` contribute component elements to that tuple.

---

## `read<C>()`

Requires the entity to contain `C`.

The query function receives the component as read-only.

**Query function argument:**

```cpp
const C&
```

**Stored query result element:**

```cpp
const C*
```

---

## `write<C>()`

Requires the entity to contain `C`.

The query function receives mutable access to the component.

**Query function argument:**

```cpp
C&
```

**Stored query result element:**

```cpp
C*
```

---

## `option<C>()`

Does not require the entity to contain `C`.

When the component exists, the query receives a pointer to it. Otherwise the option is empty.

**Query function argument:**

```cpp
natl::OptionPtr<C>
```

**Stored query result element:**

```cpp
natl::OptionPtr<C>
```

---

## `with<C>()`

Requires the entity to contain `C`.

This is a filter-only query component.

**Query function argument:** none.

**Stored query result element:** none.

---

## `without<C>()`

Requires the entity to not contain `C`.

This is a filter-only query component.

**Query function argument:** none.

**Stored query result element:** none.

---

# Query Result Summary

| Query | Requirement | Query function argument | Stored result element |
| --- | --- | --- | --- |
| `read<C>` | `C` must exist | `const C&` | `const C*` |
| `write<C>` | `C` must exist | `C&` | `C*` |
| `option<C>` | `C` optional | `natl::OptionPtr<C>` | `natl::OptionPtr<C>` |
| `with<C>` | `C` must exist | none | none |
| `without<C>` | `C` must not exist | none | none |

---

# Query Rules

## `IsComponentQueryC`

Accepts:

```text
read
write
option
with
without
```

---

## `IsComponentQueryThatResultInArgC`

Accepts:

```text
read
write
option
```

Only these query descriptors produce arguments for the query function.

---

## `IsWithOrWithoutComponentC`

Accepts:

```text
with
without
```

These are filter-only query descriptors.

---

## `IsValidComponentQueriesC`

A valid component query pack:

- contains at least one query descriptor,
- contains only component-query descriptors,
- contains each component type at most once.

---

## `IsValidComponentQueriesForQueriedOpC`

A valid queried-operation component pack:

- contains at least one query descriptor,
- contains only `with` and `without`,
- contains each component type at most once,
- contains at least one `with`.

---

# Query Result Shape

For:

```cpp
QueryResult<
    EntityId,
    read<A>,
    write<B>,
    option<C>,
    with<D>,
    without<E>
>
```

the stored result has the conceptual shape:

```cpp
natl::Tuple<
    EntityId,
    const A*,
    B*,
    natl::OptionPtr<C>
>
```

The tuple order is:

```text
[0] EntityId
[1] read<A>
[2] write<B>
[3] option<C>
```

`with<D>` and `without<E>` only filter entities and therefore do not occupy tuple elements.
