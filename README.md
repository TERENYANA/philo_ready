*This project has been created as part of the 42 curriculum by yyuskiv.*

# Philosophers

## Description

Philosophers is a systems programming project focused on multithreading, mutex synchronization, and concurrency in C. It implements Edsger Dijkstra’s classic Dining Philosophers Problem.

N philosophers sit around a circular table. Between each pair of philosophers lies a single fork (N forks in total). Each philosopher alternates between three states:

- **Eating** — requires holding both adjacent forks
- **Sleeping** — no forks needed
- **Thinking** — no forks needed

A philosopher dies if they go without eating longer than `time_to_die` milliseconds. The simulation must end as soon as a death is detected (or when every philosopher has reached the optional meal limit).

The program must simultaneously guarantee:

1. **No deadlock** — no philosopher waits forever
2. **No starvation** — every philosopher eventually eats
3. **No data races** — shared state is properly protected

### Implementation highlights

- One `pthread` per philosopher + a dedicated monitor thread
- Dijkstra resource-ordering (always lock the lower-id fork first) prevents deadlock
- Chandy-Misra-inspired `trylock` acquisition prevents starvation
- Per-philosopher mutexes for personal state reduce contention on large N
- Hybrid `usleep` + spinlock for microsecond-accurate timing
- `write()` syscall for fast, thread-safe output
- Special case for a single philosopher
- Passes ThreadSanitizer and Valgrind (memcheck + helgrind)
- Stable up to 1000 philosophers

## Instructions

### Compilation

```bash
make          # builds ./philo
make clean    # removes object files
make fclean   # removes object files and binary
make re       # rebuild from scratch
```

Compiler flags: `-Wall -Wextra -Werror -pthread`

### Usage

**How to Determine if a Simulation Will Survive or Die**

When configuring the philosopher parameters, ensuring the survival of all philosophers depends heavily on whether the total count is odd or even, as well as accounting for hardware scheduling overhead.
#### 1. Mathematical Constraints by Philosopher Count

    Odd number of philosophers (time_to_die condition):
    To prevent starvation in a cyclic waiting pattern, `time_to_die` must be strictly greater than `(2 * time_to_eat) + time_to_sleep` (or similarly evaluated against the action/sleep cycle thresholds depending on your implementation).

    Even number of philosophers (time_to_die condition):
    Even numbers handle fork pairs symmetrically, meaning the strict margin is lower, but `time_to_die` must still comfortably exceed the active eating and sleeping time combined.

#### 2. Hardware Limitations and Timing Offsets

    PC Component Overhead: Due to context switching, CPU scheduling lags, and execution latency inherent to different operating systems and hardware components, theoretical math isn't always enough.

    Example: Running `./philo 5 180 60 60` might result in a death because it leaves a 0ms margin for error. However, running `./philo 5 182 60 60` will survive because adding just a 2ms buffer absorbs the micro-delays caused by system scheduling and CPU execution.


```bash
./philo <number_of_philosophers> <time_to_die> <time_to_eat> <time_to_sleep> [number_of_meals]
```

| Argument                  | Meaning                                              | Constraints |
|---------------------------|------------------------------------------------------|-------------|
| `number_of_philosophers`  | Number of philosophers at the table                  | > 0         |
| `time_to_die`             | Max time between meals before dying (ms)             | ≥ 60        |
| `time_to_eat`             | How long a meal takes (ms)                           | ≥ 60        |
| `time_to_sleep`           | How long a philosopher sleeps (ms)                   | ≥ 60        |
| `number_of_meals`         | Option — sim. ends when all have eaten this times.   | > 0         |

### Output format

<timestamp_ms> <philosopher_id> <event#>

Events: `has taken a fork`, `is eating`, `is sleeping`, `is thinking`, `died`

### Examples

```bash
./philo 1 800 200 200          # 1 philosopher → dies
./philo 5 800 200 200          # runs until interrupted
./philo 4 410 200 200 3        # each eats 3 times then exits cleanly
./philo 200 800 200 200 5      # larger run
./philo 1000 800 200 200 5     # stress test
```

#### Functional tests

```bash
# 1 philosopher must die
./philo 1 800 200 200

# Should not die
timeout 3 ./philo 5 800 200 200

# Classic death case
./philo 4 310 200 100

# Meal limit (stops cleanly)
./philo 5 800 200 200 7

# Meal limit = 1
./philo 3 800 200 200 1
Stress & edge cases
Bash# Odd number of philosophers
timeout 3 ./philo 5 800 200 200

# Even number
timeout 3 ./philo 4 800 200 200

# Many philosophers
timeout 4 ./philo 100 800 200 200

# Very short times
timeout 2 ./philo 5 182 60 60

# High number of philosophers
timeout 4 ./philo 200 800 200 200
AddressSanitizer (memory errors)
Bashmake fclean
make CFLAGS="-Wall -Wextra -Werror -pthread -g -fsanitize=address"

./philo 5 800 200 200 5
./philo 1 200 200 200
ThreadSanitizer (data races)
Bashmake fclean
make CFLAGS="-Wall -Wextra -Werror -pthread -g -fsanitize=thread"

timeout 3 ./philo 5 800 200 200
./philo 4 310 200 100
./philo 5 800 200 200 5
Restore normal binary
Bashmake re

Manual checks:

```bash
# ThreadSanitizer (data races)
cc -Wall -Wextra -Werror -pthread -g -fsanitize=thread *.c -o philo_tsan
./philo_tsan 5 800 200 200 5

# Valgrind
valgrind --leak-check=full ./philo 5 800 200 200 5
valgrind --tool=helgrind ./philo 5 800 200 200 5
```

## Resources

### Classic references

- Dijkstra, E. W. (1965). *Cooperating Sequential Processes* — original formulation of the Dining Philosophers problem
- Chandy, K. M. & Misra, J. (1984). *The Drinking Philosophers Problem*. ACM TOPLAS — inspired the trylock-with-release approach
- POSIX Threads Programming (LLNL Tutorial)
- *The Linux Programming Interface* by Michael Kerrisk (chapters 29–33 on threads and synchronization)
- `man 3 pthread_create`, `man 3 pthread_mutex_lock`, `man 2 gettimeofday`

### Community resources

- [42 Philosophers subject PDF](http://youtube.com/watch?v=zOpzGHwJ3MU&t=7603s)

### Use of AI

AI assistance was used throughout this project in a learning-oriented manner:

- **Design discussions** — comparing naive `lock; lock;` vs Dijkstra ordering vs Chandy-Misra style trylock, and clarifying what each approach guarantees (deadlock-freedom vs starvation-freedom)
- **Optimisation for large N** — suggestions for reducing contention (per-philosopher mutexes instead of a global one, replacing `printf` with `write()`)
- **POSIX semantics** — memory visibility guarantees of `pthread_mutex_lock`, correct pairing of `create`/`join` and `init`/`destroy`, undefined behaviour of destroying a locked mutex
- **Documentation & comments** — clarifying non-obvious sections, README.md.