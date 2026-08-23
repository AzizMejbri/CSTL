# CSTL — Implementation Roadmap

## Legend
- [x] implemented
- [~] stubbed (header + empty .c)
- [ ] not started

## Collections

| Status | Structure | Header | Source | Priority |
|--------|-----------|--------|--------|----------|
| [x] | `Vector<T>` | `collections/vector.h` | `collections/vector.c` | — |
| [x] | `HashSet<T>` | `collections/hashset.h` | `collections/hashset.c` | — |
| [x] | `String` + `StringBuilder` | `collections/string.h` | `collections/string.c` | high |
| [~] | `HashMap<K,V>` | `collections/map.h` | `collections/map.c` | medium |
| [~] | `RingBuffer<T>` | `collections/ring_buffer.h` | `collections/ring_buffer.c` | medium |
| [~] | `PriorityQueue<T>` | `collections/priority_queue.h` | `collections/priority_queue.c` | medium |
| [ ] | `List<T>` | `collections/list.h` | `collections/list.c` | low |
| [ ] | `Set<T>` | `collections/set.h` | (same as HashSet) | low |

## Smart Pointers

| Status | Structure | Header | Source | Priority |
|--------|-----------|--------|--------|----------|
| [~] | `Box<T>` | `ptr/box.h` | `ptr/box.c` | medium |
| [ ] | `UniquePtr<T>` | `ptr/unique_ptr.h` | `ptr/unique_ptr.c` | medium |
| [ ] | `SharedPtr<T>` | `ptr/shared_ptr.h` | `ptr/shared_ptr.c` | low |
| [ ] | `WeakPtr<T>` | `ptr/weak_ptr.h` | `ptr/weak_ptr.c` | low |

## Utility / Algebraic Types

| Status | Structure | Header | Source | Priority |
|--------|-----------|--------|--------|----------|
| [x] | `Option<T>` / `OptionScoped<T>` | `utils/option.h` | (header-only) | — |
| [x] | `Either<L,R>` / `EitherScoped<L,R>` | `utils/either.h` | (header-only) | — |
| [x] | `Result<T,E>` / `ResultScoped<T,E>` | `utils/result.h` | (header-only) | — |
| [x] | `Span<T>` | `utils/span.h` | (header-only) | — |
| [x] | `Error` | `utils/error.h` | (header-only) | — |

## Memory

| Status | Structure | Header | Source | Priority |
|--------|-----------|--------|--------|----------|
| [ ] | `Allocator` | `memory/allocator.h` | `memory/allocator.c` | medium |
| [ ] | `Pool` | `memory/pool.h` | `memory/pool.c` | medium |
| [ ] | `Aligned` | `memory/aligned.h` | `memory/aligned.c` | low |

## Async

| Status | Structure | Header | Source | Priority |
|--------|-----------|--------|--------|----------|
| [ ] | `Runtime` | `async/runtime.h` | `async/runtime.c` | low |
| [ ] | `Executor` | `async/executor.h` | `async/executor.c` | low |
| [ ] | `Task` | `async/task.h` | `async/task.c` | low |
