The file itself is fine (no corruption). The “Error loading files” is almost certainly coming from your editor / the platform that tries to display the files.

Here is the **full content** of `README.md` so you can copy-paste it yourself:

```markdown
*This project has been created as part of the 42 curriculum by yyuskiv.*

# Philosophers

## Description

This project is a complete implementation of the classic **Dining Philosophers** problem using **threads** and **mutexes** (mandatory part of the 42 curriculum).

The scenario is simple but tricky: several philosophers sit around a circular table. Between each pair of philosophers there is one fork. To eat, a philosopher must pick up the two forks next to him. While eating he cannot be interrupted. After eating he puts the forks down and starts sleeping, then thinking, and the cycle repeats.

The difficulty lies in:
- Avoiding **deadlocks** (circular wait for forks)
- Avoiding **data races** on shared variables
- Detecting **starvation** (a philosopher dies if he does not eat within `time_to_die` milliseconds)
- Keeping the timing as precise as possible
- Handling the special case of a single philosopher

Each philosopher is a separate thread. Each fork is protected by its own mutex. A dedicated **monitor thread** continuously checks whether any philosopher has died or whether every philosopher has eaten the required number of meals (optional argument).

## Features

- One thread per philosopher + one monitor thread
- Mutex-protected forks (no two philosophers can hold the same fork)
- Consistent fork acquisition order (always take the lower ID first) → no classic deadlock
- Special routine for the 1-philosopher case
- Precise custom `usleep` that can be interrupted when the simulation ends
- Protected getters/setters for all shared state (`last_meal_time`, `full`, `end_simulation`…)
- Clean status messages with timestamps relative to the start of the simulation
- Optional meal limit: the simulation stops cleanly when every philosopher has eaten N times
- Robust input parsing with overflow and format checks

## Project Structure

```
philo/
├── Makefile
├── philo.h                 # All structures, enums and prototypes
├── main.c                  # Entry point
├── parsing.c               # Argument parsing
├── parsing_utils.c         # Helpers (is_digit, is_space, overflow check)
├── init.c                  # Memory allocation + fork assignment
├── safe_functions.c        # Safe wrappers for malloc, mutex and thread
├── get_set.c               # Thread-safe getters/setters
├── utils.c                 # get_time, precise_usleep, clean, error_exit
├── write.c                 # Status printing under write_mutex
├── eating.c                # Philosopher routine (eat / sleep / think)
├── eating_start.c          # Thread creation, start time, join
└── monitor.c               # Death detection + meal-limit detection
```

## Technical Choices

### Deadlock prevention
Forks are always acquired in ascending order of their ID.  
This classic resource hierarchy completely eliminates the possibility of a circular wait.

### Shared state protection
All variables that can be read/written by multiple threads (`last_meal_time`, `full`, `end_simulation`, `all_threads_ready`…) are protected by the `table_mutex` through the helpers in `get_set.c`.

### Timing
`gettimeofday` is used for millisecond-precision timestamps.  
A custom `precise_usleep` is implemented so that long sleeps can be interrupted as soon as the simulation ends (death or meal limit reached).

### Single philosopher
When there is only one philosopher, a dedicated routine is used: he takes his only fork, waits `time_to_die` and dies. No monitor thread is launched.

### Odd number of philosophers
An extra thinking delay is added when the number of philosophers is odd in order to reduce the chance of simultaneous fork contention.

## How it works (high-level flow)

1. **Parsing** – Validate all arguments, convert them to `long`.
2. **Initialization** – Allocate philosophers and forks, init mutexes, assign forks.
3. **Thread creation** – Create one thread per philosopher + the monitor (except for N = 1).
4. **Synchronized start** – All threads spin until `all_threads_ready` becomes true.  
   The start timestamp and every `last_meal_time` are set just before releasing the threads.
5. **Main loop** (each philosopher):
   - Take first fork → take second fork
   - Update `last_meal_time` and meal counter
   - Eat for `time_to_eat` ms
   - Put forks down
   - Sleep for `time_to_sleep` ms
   - Think (with possible extra delay if odd number of philosophers)
6. **Monitor** – Continuously checks:
   - Whether any philosopher has exceeded `time_to_die` since his last meal
   - Whether every philosopher has reached the optional meal limit
7. **Clean exit** – All threads are joined, all mutexes destroyed, memory freed.

## Instructions

### Compilation
```bash
make          # compile
make re       # recompile from scratch
make clean    # remove .o files
make fclean   # remove .o files + binary
```

The resulting binary is named `philo`.

### Usage
```bash
./philo number_of_philosophers time_to_die time_to_eat time_to_sleep [number_of_times_each_philosopher_must_eat]
```

| Argument                                      | Description                                      | Constraints          |
|-----------------------------------------------|--------------------------------------------------|----------------------|
| `number_of_philosophers`                      | Number of philosophers (and forks)               | > 0                  |
| `time_to_die`                                 | Time (ms) before a philosopher dies of starvation| ≥ 60                 |
| `time_to_eat`                                 | Time (ms) a philosopher spends eating            | ≥ 60                 |
| `time_to_sleep`                               | Time (ms) a philosopher spends sleeping          | ≥ 60                 |
| `number_of_times_each_philosopher_must_eat`   | Optional meal limit                              | > 0 (if present)     |

### Examples
```bash
# Classic infinite run
./philo 5 800 200 200

# Stop when every philosopher has eaten 7 times
./philo 5 800 200 200 7

# Single philosopher → must die
./philo 1 800 200 200

# Death test (a philosopher should die around 310 ms)
./philo 4 310 200 100

# Stress test with many philosophers
./philo 200 800 200 200 5
```

### Expected output format
```
timestamp_in_ms  philosopher_id  action
```
Possible actions:
- `has taken a fork`
- `is eating`
- `is sleeping`
- `is thinking`
- `died`

## Testing tips

- Always test the 1-philosopher case.
- Test with and without the meal-limit argument.
- Test both even and odd numbers of philosophers.
- Use short times (`time_to_die` close to `time_to_eat + time_to_sleep`) to force death scenarios.
- Run under `valgrind --tool=helgrind` or `valgrind --tool=drd` to check for data races (optional but recommended).
- Run under `valgrind --leak-check=full` to verify there are no memory leaks.

## Resources

- Edsger W. Dijkstra – original Dining Philosophers problem
- POSIX threads (`man 3 pthread_create`, `man 3 pthread_join`, `man 3 pthread_mutex_*`)
- 42 Philosophers subject PDF (mandatory part)
- Articles on deadlock prevention (resource hierarchy / lock ordering)
- `man 2 gettimeofday`, `man 3 usleep`

**AI usage**  
AI assistance (Grok by xAI) was used for:
- Code review and identification of potential race conditions / lock-order issues
- Clarification of edge cases (1 philosopher, odd number of philosophers, meal-limit termination)
- Suggestions for the precise timing helper and status printing under mutex
- Refinement of this README according to the exact 42 curriculum requirements