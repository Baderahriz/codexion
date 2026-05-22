# Codexion

*This project has been created as part of the 42 curriculum by bahriz.*

## Description

Codexion is a concurrency simulation written in C using POSIX threads. Multiple coders share a circular co-working hub where each must hold two USB dongles (left + right neighbor) to compile their quantum code. After compiling, they release the dongles and move through debug and refactor phases before trying to compile again.

The simulation is a variant of Dijkstra's classic Dining Philosophers problem with two added twists: a mandatory cooldown period after each dongle release, and configurable scheduling (FIFO or EDF) to arbitrate between coders waiting for the same dongle. A dedicated monitor thread watches every coder and stops the simulation if any of them goes too long without compiling — a state called *burnout*.

Goals demonstrated:
- Deadlock-free synchronization between threads sharing limited resources
- Fair arbitration through a custom-built priority queue (min-heap)
- Precise burnout detection within 10 ms of the actual event
- Thread-safe logging with no interleaved messages
- Proper resource cleanup with no memory leaks

## Instructions

### Build

```bash
make
```

This produces the `codexion` executable. The build uses `cc` with `-Wall -Wextra -Werror -pthread`.

### Run

```bash
./codexion <num_coders> <time_to_burnout> <time_to_compile> \
           <time_to_debug> <time_to_refactor> <compiles_required> \
           <dongle_cooldown> <scheduler>
```

All arguments are mandatory. Times are in milliseconds. `scheduler` must be exactly `fifo` or `edf`.

### Examples

```bash
# Three coders, generous burnout, FIFO scheduling
./codexion 3 5000 200 200 200 2 100 fifo

# Five coders, tight burnout, EDF scheduling
./codexion 5 800 100 100 100 5 200 edf

# Single coder — burns out by design (cannot compile alone with one dongle)
./codexion 1 500 200 200 200 3 100 fifo
```

### Make targets

| Target | Action |
|---|---|
| `make` / `make all` | Build the executable |
| `make clean` | Remove object files |
| `make fclean` | Remove object files and executable |
| `make re` | Full rebuild |

## Resources

### References

- YouTube Playlist — *C Programming & Concurrency Tutorials*  
  https://www.youtube.com/watch?v=d9s_d28yJq0&list=PLfqABt5AS4FmuQf70psXrsMLEDQXNkLq2
- YouTube Playlist — *Threads, Mutexes & Synchronization*  
  https://www.youtube.com/watch?v=uA8X5zNOGw8&list=PL9IEJIKnBJjFZxuqyJ9JqVYmuFZHr7CFM

### Use of AI

AI assistance (Claude) was used in the following ways during development:

- **Concept explanation** — explaining the relationship between mutexes and condition variables, why `pthread_cond_wait` releases the mutex atomically, and how `pthread_cond_timedwait` differs from `pthread_cond_wait`.
- **Debugging race conditions** — tracing through scenarios where multiple coders woke from `cond_broadcast` simultaneously and identifying which conditions had to be rechecked in the while loop.
- **Spec interpretation** — clarifying ambiguous wording in the subject (e.g., what "simulation stops" means in practice).


## Blocking cases handled

### Deadlock prevention

Without intervention, the canonical Dining Philosophers deadlock would occur: every coder grabs their left dongle simultaneously, then every coder waits forever for their right dongle.

**Solution: alternating lock order based on coder id** Even-numbered coders pick up the left dongle first, then the right one, while odd-numbered coders briefly delay with usleep(1000) and pick up the right dongle first. By alternating the acquisition order between neighboring coders, the implementation reduces the likelihood that all threads simultaneously wait on the same resource direction, helping prevent a deadlock where every coder holds one dongle and waits forever for the other.

```c
void	pick_dongles(t_coder *me, t_dongle **first, t_dongle **second)
{
	if (me->id % 2 == 0)
	{
		*first = me->left;
		*second = me->right;
	}
	else
	{
		usleep(1000);
		*first = me->right;
		*second = me->left;
	}
}
pthread_mutex_lock(&first->mutex);
pthread_mutex_lock(&second->mutex);
```

### Starvation prevention

If the OS scheduler always picked the same coder when releasing a contested dongle, others would starve.

**Solution: priority queue per dongle.** Each dongle owns a min-heap of waiters. A coder inserts a ticket on arrival, sleeps until they reach the front of the queue, takes the dongle, then extracts their ticket on release. The comparison function depends on the scheduler:
- FIFO: smaller `arrival_time` wins.
- EDF: smaller `deadline` (= `last_compile_start + time_to_burnout`) wins. When two deadlines are equal, the tie-breaker falls back to `arrival_time` for full determinism.

### Cooldown handling

After a coder releases a dongle, that dongle must remain unavailable for `dongle_cooldown` milliseconds.

**Solution: timestamp-based cooldown.** On release, the coder sets `dongle->available_at = now + cooldown` *before* unlocking. Waiting coders check this timestamp in their wait loop and sleep until both conditions hold:

```c
while (heap_peek_coder_id(dongle) != me->id
    || get_time_ms() < dongle->available_at)
    pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &timeout);
```

### Precise burnout detection

A coder burns out if the time since their last compile exceeds `time_to_burnout`. The subject requires the burnout log within 10 ms.

**Solution: dedicated monitor thread.** A separate thread sleeps 5 ms then scans every coder. If any coder's gap exceeds `time_to_burnout` (and they have not yet finished `compiles_required`), the monitor logs "X burned out", sets `stop_flag`, broadcasts on every dongle's condition variable to wake sleeping coders, and exits. The 5 ms polling interval guarantees detection well within the 10 ms requirement.

### Log serialization

Multiple threads call `printf` simultaneously, which would interleave characters within a single line.

**Solution: dedicated `log_mutex`.** Every log message is wrapped in `pthread_mutex_lock(&sim->log_mutex)` and `pthread_mutex_unlock(...)`. No two threads can be inside `printf` at the same time, so each line appears atomically.

### Single-coder edge case

With only one coder, the left and right dongles are the same dongle. The coder cannot acquire two dongles, so they cannot compile, so they burn out by design.

**Solution: skip thread creation for the lone coder.** The monitor thread still runs and detects the burnout naturally. The simulation ends with the expected "1 burned out" message.

### Clean shutdown

When `stop_flag` is set, sleeping coders need to wake up and exit. Without intervention they would sleep until their `cond_timedwait` timeout naturally — possibly seconds.

**Solution: broadcast on every dongle on shutdown.** When the monitor sets `stop_flag`, it walks every dongle, locks its mutex, broadcasts its cond, and unlocks. Every sleeping coder wakes up immediately, rechecks `stop_flag` at the top of its loop, and returns. `pthread_join` in `main` then unblocks cleanly.

## Thread synchronization mechanisms

### Threading primitives used

| Primitive | Where | Purpose |
|---|---|---|
| `pthread_mutex_t log_mutex` | inside `t_sim` | serializes all `printf` calls |
| `pthread_mutex_t stop_mutex` | inside `t_sim` | protects `stop_flag` from torn reads/writes |
| `pthread_mutex_t mutex` | per dongle | protects the dongle's queue, `queue_size`, and `available_at` |
| `pthread_mutex_t coder_mutex` | per coder | protects `compile_count` and `last_compile_start` from data races |
| `pthread_cond_t cond` | per dongle | wakes coders waiting for this dongle |
| `pthread_cond_timedwait` | inside `acquire_dongle` | sleeps with a timeout — wakes on broadcast OR when cooldown expires |
| `pthread_cond_broadcast` | on release + on shutdown | wakes all coders sleeping on a dongle |

### Coordination patterns

#### Coders ↔ shared dongles

The dongle struct contains the queue, the cooldown timestamp, and the condition variable. All three are protected by the same `dongle->mutex`. A coder acquires the mutex, drops a ticket in the queue, then enters a `cond_timedwait` loop that releases the mutex while sleeping (atomically) and reacquires it on wakeup. This pairing of a single mutex with a single cond is the textbook condition variable usage and prevents lost wakeups.

#### Coders ↔ stdout

`log_action` is the only function that prints. It always wraps its `printf` inside `pthread_mutex_lock(&sim->log_mutex)` and `pthread_mutex_unlock(...)`. This guarantees that no two log lines ever interleave, regardless of how many threads call `log_action` concurrently.

#### Coders ↔ monitor

The monitor reads each coder's `last_compile_start` and `compile_count` under `coder_mutex` to prevent data races. Each coder has its own `coder_mutex` initialized in `init_coders`. In `compile_phase`, the coder locks `coder_mutex` before writing `last_compile_start`, and again before incrementing `compile_count`. In `check_coders` and `all_done`, the monitor locks the same `coder_mutex` before reading either field. This guarantees that the monitor never reads a partially-written value and that ThreadSanitizer reports zero data races on these fields. The `stop_flag` shared between monitor and coders is protected by `stop_mutex` — coders make control-flow decisions based on it, so a torn read there would be a real correctness bug.

#### Race condition prevention examples

**Race 1: lost broadcast.** A coder might release a dongle while another coder is between checking the wait condition and entering `cond_wait` — the broadcast would fire before the coder is asleep, and the signal would be lost. This is prevented by the rule that `cond_broadcast` is always called while holding the same mutex that the waiter holds during `cond_wait`. Either the broadcaster has the mutex (forcing the waiter to either be already asleep or still outside the critical section) or the waiter has it (forcing the broadcaster to wait).

**Race 2: stale `available_at`.** When a coder finishes compiling, it must set `available_at` *before* broadcasting. If we broadcast first, a waiting coder could wake, see the old `available_at`, and think the cooldown is already done. The fix is strict ordering: set `available_at`, extract from heap, broadcast, unlock — in that order — all while holding the dongle mutex.

**Race 3: queue corruption.** Two coders inserting tickets into the same dongle queue simultaneously could overwrite each other or double-increment `queue_size`. This is impossible because every queue access happens inside a `dongle->mutex` lock.

**Race 4: stop_flag torn read.** Without `stop_mutex`, a coder reading `stop_flag` while the monitor writes it could read a partially-written value on some architectures. Wrapping every read and write in `stop_mutex` makes the operation atomic from the coders' perspective.

**Race 5: compile_count and last_compile_start torn read.** The monitor reads `compile_count` and `last_compile_start` from coder threads that write them simultaneously in `compile_phase`. Without protection, the monitor could read a partially-written value. Each coder has a dedicated `coder_mutex` that is locked in `compile_phase` during every write and in `check_coders`/`all_done` during every read, eliminating this race entirely.

### Why `pthread_cond_timedwait` and not `pthread_cond_wait`

`cond_wait` sleeps forever until someone broadcasts. In Codexion, a coder may be waiting for a cooldown to expire — but cooldown expiration does not trigger any broadcast. Without `timedwait`, the coder would sleep until the *next* coder finishes compiling and broadcasts, which could be far longer than the cooldown itself. `cond_timedwait` solves this by waking the coder automatically when the cooldown deadline arrives, even if no broadcast happens.

The wake-up is a hint, not a guarantee — the waiter rechecks both conditions (at the front of the queue + cooldown done) inside the `while` loop and sleeps again if either is still false.