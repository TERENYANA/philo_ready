*This project has been created as part of the 42 curriculum by yyuskiv.*

# Philosophers

## Description

Philosophers is a systems programming project from the 42 curriculum focused on **multithreading**, **mutex synchronization**, and **concurrency in C**. It is an implementation of Edsger Dijkstra's classic *Dining Philosophers Problem*.

### The problem

`N` philosophers sit around a circular table. Between each pair of philosophers lies a single fork — so there are `N` forks in total. Each philosopher alternates between three states:

- **Eating** — requires holding both adjacent forks
- **Sleeping** — no forks needed
- **Thinking** — no forks needed

Since each fork is shared between two philosophers, they must synchronize their access. If a philosopher goes without eating for longer than `time_to_die` milliseconds, they die and the simulation ends.

### The challenge

The program must satisfy three critical properties simultaneously:

1. **No deadlock** — even under adversarial timing, no philosopher should wait forever
2. **No starvation** — every philosopher must eventually get a chance to eat
3. **No data races** — shared state must be protected with proper synchronization

### Implementation highlights

- Each philosopher runs in its own `pthread`
- A separate monitor thread watches for deaths and satiety
- **Dijkstra's resource-ordering** prevents deadlock (each philosopher always locks the lower-id fork first)
- **Custom `my_trylock` (test-and-set pattern)** prevents starvation without using `pthread_mutex_trylock`. Each fork has a paired `state_mutex` guarding an `is_locked` flag. A philosopher checks the flag under the short `state_mutex` before touching the fork itself — so it never blocks on a busy fork and never holds one fork while waiting for another.
- **Per-philosopher mutexes** for personal state (`last_meal_time`, `full`) reduce contention on large `N`
- **Hybrid `usleep + spinlock`** for microsecond-accurate timing
- Uses only the standard POSIX subset allowed by the 42 subject: `pthread_create`, `pthread_join`, `pthread_detach`, `pthread_mutex_init`, `pthread_mutex_destroy`, `pthread_mutex_lock`, `pthread_mutex_unlock` — no `pthread_mutex_trylock`, no condition variables, no semaphores.

The program compiles cleanly with `-Wall -Wextra -Werror`, passes ThreadSanitizer, AddressSanitizer, and Valgrind (helgrind), and remains stable up to 500+ philosophers.

## Instructions

### Compilation

```bash
make          # builds ./philo
make clean    # removes object files
make fclean   # removes object files and binary
make re       # rebuild from scratch
```

Compiler flags: `-Wall -Wextra -Werror -pthread`.

### Usage

```bash
./philo <number_of_philosophers> <time_to_die> <time_to_eat> <time_to_sleep> [number_of_meals]
```

**Arguments** (all in milliseconds except the count):

| Argument | Meaning | Constraints |
|---|---|---|
| `number_of_philosophers` | Number of philosophers at the table | `> 0`, `≤ INT_MAX` |
| `time_to_die` | Max time between meals before dying | `≥ 60` ms |
| `time_to_eat` | How long a meal takes | `≥ 60` ms |
| `time_to_sleep` | How long a philosopher sleeps | `≥ 60` ms |
| `number_of_meals` *(optional)* | Simulation ends when all have eaten this many times | `> 0` |

### Output format

Each line reports a state change:

```
<timestamp_ms> <philosopher_id> <event>
```

Where `<event>` is one of:

- `has taken a fork`
- `is eating`
- `is sleeping`
- `is thinking`
- `died`

### Examples

```bash
# 1 philosopher, dies after 800ms (only one fork available)
./philo 1 800 200 200

# 5 philosophers, no meal limit — runs forever until interrupted
./philo 5 800 200 200

# 4 philosophers, each must eat 3 times, then exit cleanly
./philo 4 410 200 200 3

# 200 philosophers, each eats 5 meals
./philo 200 800 200 200 5

# Stress test — 500 philosophers
./philo 500 800 200 200 3
```

### Testing

Manual sanitizer runs:

```bash
# thread races
cc -Wall -Wextra -Werror -pthread -g -fsanitize=thread *.c -o philo_tsan
./philo_tsan 5 800 200 200 5

# memory errors and leaks
cc -Wall -Wextra -Werror -pthread -g -fsanitize=address *.c -o philo_asan
./philo_asan 5 800 200 200 5

# valgrind (Linux)
valgrind --leak-check=full ./philo 5 800 200 200 5
valgrind --tool=helgrind ./philo 5 800 200 200 5
```

## Project Structure

```
philo/
├── philo.h              # shared types, enums, function prototypes
├── main.c               # entry point, argc validation
├── parsing.c            # argv → t_table (parser, ft_atoil)
├── parsing_utils.c      # is_digit, is_space, check_int_overflow
├── init.c               # data_init, philo_init, assign_forks (Dijkstra ordering)
├── safe_functions.c     # safe wrappers over pthread and malloc
├── get_set.c            # thread-safe getters/setters for shared fields
├── eating_start.c       # thread creation, barrier release, join
├── eating.c             # philo_routine, eat, think, my_trylock, my_unlock
├── routine_utils.c      # wait_all_threads, initial_offset
├── monitor.c            # monitor_routine, death detection, satiety check
├── write.c              # write_status (write() syscall + snprintf)
├── utils.c              # get_time, fix_usleep, error_exit, clean
├── Makefile
```

## Design Notes

### Key architectural decisions

- **13 files instead of one big one** — enforced by the 42 Norm (max 5 functions per file, max 25 lines per function).
- **Fork = mutex** — the classical mapping. `pthread_mutex_lock` on a `t_fork` is literally "picking up the fork".
- **Custom `my_trylock` via test-and-set** — since `pthread_mutex_trylock` is not part of the allowed subset, each fork carries an extra `state_mutex` and an `is_locked` flag. `my_trylock` acquires the small `state_mutex`, checks the flag, sets it and releases `state_mutex` before locking the fork itself. If the flag was already true, it returns `false` without ever blocking on the fork mutex. This preserves the "release the first fork if the second is busy" pattern that eliminates starvation on large `N`.
- **Per-philosopher mutex (`philo_mutex`)** — protects `full` and `last_meal_time`. Prevents contention on a single global mutex when there are 500+ threads reading/writing personal state.
- **Barrier via `all_threads_ready` flag** — `pthread_barrier_wait` is forbidden by the 42 Norm, so a simple spin-based barrier is used to guarantee synchronous simulation start.
- **`fix_usleep` hybrid** — `usleep(5000)` for coarse approach, `usleep(rem/2)` for dichotomy, spinlock for the final <1ms. Achieves microsecond accuracy where plain `usleep` drifts by tens of ms.
- **`write()` syscall instead of `printf`** — avoids stdio buffering overhead under heavy contention.
- **Special case for 1 philosopher** — `one_philo_routine` handles the degenerate case where both fork pointers refer to the same mutex (`right = (0+1) % 1 = 0`), which would cause self-deadlock in the standard `philo_routine`.

## Resources

### Classical references

- Dijkstra, E. W. (1965). *Cooperating Sequential Processes.* — original formulation of the dining philosophers problem
- Chandy, K. M., & Misra, J. (1984). *The Drinking Philosophers Problem.* ACM TOPLAS. — inspired the release-first pattern reproduced by `my_trylock`
- [POSIX Threads Programming (LLNL Tutorial)](https://hpc-tutorials.llnl.gov/posix/) — comprehensive `pthread` reference
- `man 3 pthread_create`, `man 3 pthread_mutex_lock`, `man 2 gettimeofday`

### Community resources

- [42 Philosophers subject](https://cdn.intra.42.fr/pdf/pdf/960/en.subject.pdf)
- [Norminette 42](https://github.com/42School/norminette) — style checker

### Use of AI

AI assistance was used throughout this project in a **learning-oriented** manner:

- **Debugging and reasoning about concurrency bugs** — AI helped analyze traces from Helgrind/TSan output to understand *why* a specific race or starvation pattern appeared, particularly in cases involving fork-acquisition.
- **Explanation of subtle POSIX semantics** — memory visibility guarantees of `pthread_mutex_lock`, why `pthread_mutex_destroy` on a locked mutex is undefined behavior, correct pairing of `create`↔`join` and `init`↔`destroy`.
- **Documentation and code comments** — clarifying the intent of non-obvious code sections (adaptive `sleep_us` values in the monitor, three-tier strategy in `fix_usleep`, three-tier `initial_offset`).

AI was **not** used to write the code from scratch. Every function was written and understood by the author. AI acted as a Socratic tutor and a rubber duck for edge cases, not as an auto-generator.