#!/bin/bash

# =============================================================================
#  PHILO POWERFUL TESTER
#  - AddressSanitizer / ThreadSanitizer
#  - Data race detection
#  - Death / no-death / meal limit / stress tests
#  - Output format checks
# =============================================================================

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
BOLD='\033[1m'
RESET='\033[0m'

PHILO_DIR="."
PHILO_BIN="./philo"
PASS=0
FAIL=0
TOTAL=0

# -----------------------------------------------------------------------------
# Helpers
# -----------------------------------------------------------------------------
print_header() {
	echo -e "\n${BOLD}${CYAN}════════════════════════════════════════════════════════════${RESET}"
	echo -e "${BOLD}${CYAN}  $1${RESET}"
	echo -e "${BOLD}${CYAN}════════════════════════════════════════════════════════════${RESET}"
}

print_test() {
	echo -e "\n${BLUE}▶ TEST:${RESET} $1"
}

ok() {
	echo -e "  ${GREEN}✓ PASS${RESET} $1"
	((PASS++))
	((TOTAL++))
}

ko() {
	echo -e "  ${RED}✗ FAIL${RESET} $1"
	((FAIL++))
	((TOTAL++))
}

check_binary() {
	if [ ! -f "$PHILO_BIN" ]; then
		echo -e "${RED}Binary $PHILO_BIN not found. Compile first with 'make'.${RESET}"
		exit 1
	fi
}

# -----------------------------------------------------------------------------
# 1. Compilation tests with sanitizers
# -----------------------------------------------------------------------------
test_compile() {
	print_header "1. COMPILATION & SANITIZERS"

	# Normal
	print_test "Normal compilation (-Wall -Wextra -Werror)"
	make fclean > /dev/null 2>&1
	if make > /dev/null 2>&1; then
		ok "Normal compile"
	else
		ko "Normal compile failed"
		return
	fi

	# AddressSanitizer (LeakSanitizer not available on macOS/Apple Clang)
	print_test "AddressSanitizer"
	make fclean > /dev/null 2>&1
	if make CFLAGS="-Wall -Wextra -Werror -pthread -g -fsanitize=address" > /dev/null 2>&1; then
<<<<<<< HEAD
		ok "ASan compile"
=======
		ok "ASan + LSan compile"
>>>>>>> 287f71b222d8bee0070855311419d295ffbc0176
	else
		ko "ASan compile failed"
	fi

	# ThreadSanitizer (best for data races)
	print_test "ThreadSanitizer (data races)"
	make fclean > /dev/null 2>&1
	if make CFLAGS="-Wall -Wextra -Werror -pthread -g -fsanitize=thread" > /dev/null 2>&1; then
		ok "TSan compile"
		TSAN_OK=1
	else
		echo -e "  ${YELLOW}⚠ SKIP${RESET} TSan not available on this system (install libtsan)"
		TSAN_OK=0
	fi

	# Restore normal binary
	make fclean > /dev/null 2>&1
	make > /dev/null 2>&1
}

# -----------------------------------------------------------------------------
# 2. Basic functional tests
# -----------------------------------------------------------------------------
test_basic() {
	print_header "2. BASIC FUNCTIONAL TESTS"

	# 1 philosopher → must die
	print_test "1 philosopher must die (./philo 1 800 200 200)"
	OUTPUT=$(timeout 3 $PHILO_BIN 1 800 200 200 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ok "1 philo dies"
	else
		ko "1 philo should die"
		echo "$OUTPUT" | tail -5
	fi

	# Should not die
	print_test "Should NOT die (./philo 5 800 200 200) – run 3s"
	OUTPUT=$(timeout 3 $PHILO_BIN 5 800 200 200 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ko "Someone died but should not"
	else
		ok "No death in 3 seconds"
	fi

	# Classic death test
	print_test "Classic death (./philo 4 310 200 100)"
	OUTPUT=$(timeout 2 $PHILO_BIN 4 310 200 100 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ok "Death detected"
	else
		ko "Should have a death"
	fi

	# Meal limit
	print_test "Meal limit (./philo 5 800 200 200 7)"
	OUTPUT=$(timeout 10 $PHILO_BIN 5 800 200 200 7 2>&1)
	EXIT=$?
	if [ $EXIT -eq 0 ] || [ $EXIT -eq 124 ]; then
		if echo "$OUTPUT" | grep -q "died"; then
			ko "Died while meal limit should stop cleanly"
		else
			ok "Meal limit finished without death"
		fi
	else
		ko "Unexpected exit code $EXIT"
	fi
}

# -----------------------------------------------------------------------------
# 3. Output format & uniqueness of "died"
# -----------------------------------------------------------------------------
test_output() {
	print_header "3. OUTPUT FORMAT & DIED UNIQUENESS"

	print_test "Only one 'died' message"
	OUTPUT=$(timeout 2 $PHILO_BIN 4 310 200 100 2>&1)
	COUNT=$(echo "$OUTPUT" | grep -c "died")
	if [ "$COUNT" -eq 1 ]; then
		ok "Exactly one 'died'"
	else
		ko "Found $COUNT 'died' messages (expected 1)"
	fi

	print_test "No negative timestamps"
	if echo "$OUTPUT" | grep -E "^-" > /dev/null; then
		ko "Negative timestamp found"
	else
		ok "No negative timestamps"
	fi

	print_test "Correct action strings"
	BAD=$(echo "$OUTPUT" | grep -vE "(has taken a fork|is eating|is sleeping|is thinking|died)" | grep -E "^[0-9]" || true)
	if [ -z "$BAD" ]; then
		ok "All actions are valid"
	else
		ko "Invalid action found"
		echo "$BAD" | head -3
	fi
}

# -----------------------------------------------------------------------------
# 4. Stress & edge cases
# -----------------------------------------------------------------------------
test_stress() {
	print_header "4. STRESS & EDGE CASES"

	print_test "Odd number of philosophers (./philo 5 800 200 200)"
	OUTPUT=$(timeout 3 $PHILO_BIN 5 800 200 200 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ko "Died with odd number (should not)"
	else
		ok "Odd number OK"
	fi

	print_test "Even number (./philo 4 800 200 200)"
	OUTPUT=$(timeout 3 $PHILO_BIN 4 800 200 200 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ko "Died with even number"
	else
		ok "Even number OK"
	fi

	print_test "Many philosophers (./philo 100 800 200 200) – 4s"
	OUTPUT=$(timeout 4 $PHILO_BIN 100 800 200 200 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ko "Death with 100 philos"
	else
		ok "100 philosophers survived 4s"
	fi

	print_test "Very short times (./philo 5 60 60 60)"
	OUTPUT=$(timeout 2 $PHILO_BIN 5 60 60 60 2>&1)
	# Can die or not, just should not crash
	if [ $? -eq 139 ] || [ $? -eq 134 ]; then
		ko "Segfault / abort"
	else
		ok "No crash with 60ms times"
	fi

	print_test "Meal limit = 1 (./philo 3 800 200 200 1)"
	OUTPUT=$(timeout 5 $PHILO_BIN 3 800 200 200 1 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ko "Died on meal limit 1"
	else
		ok "Meal limit 1 OK"
	fi

	print_test "Huge meal limit (./philo 5 800 200 200 100000) – 5s"
	OUTPUT=$(timeout 5 $PHILO_BIN 5 800 200 200 100000 2>&1)
	if echo "$OUTPUT" | grep -q "died"; then
		ko "Died with huge meal limit (should not die so fast)"
	else
		ok "Huge meal limit (100000) – no death in 5s"
	fi

	print_test "Very high number of philosophers (./philo 200 800 200 200) – 4s"
	OUTPUT=$(timeout 4 $PHILO_BIN 200 800 200 200 2>&1)
	EXIT=$?
	if [ $EXIT -eq 139 ] || [ $EXIT -eq 134 ]; then
		ko "Crash / segfault with 200 philos"
	elif echo "$OUTPUT" | grep -q "died"; then
		ko "Death with 200 philosophers"
	else
		ok "200 philosophers survived 4s"
	fi
}

# -----------------------------------------------------------------------------
# 5. Memory errors (with ASan)
# -----------------------------------------------------------------------------
test_leaks() {
	print_header "5. MEMORY ERRORS (AddressSanitizer)"

	print_test "Recompile with ASan"
	make fclean > /dev/null 2>&1
	if ! make CFLAGS="-Wall -Wextra -Werror -pthread -g -fsanitize=address" > /dev/null 2>&1; then
		ko "Could not compile with ASan"
		make > /dev/null 2>&1
		return
	fi

	print_test "ASan check – meal limit (./philo 5 800 200 200 5)"
	OUTPUT=$(timeout 8 $PHILO_BIN 5 800 200 200 5 2>&1)
	if echo "$OUTPUT" | grep -qi "AddressSanitizer\|detected\|ERROR"; then
		ko "Memory error detected by ASan"
		echo "$OUTPUT" | grep -A5 -i "AddressSanitizer\|ERROR" | head -15
	else
		ok "No memory error reported by ASan"
	fi

	print_test "ASan check – 1 philosopher"
	OUTPUT=$(timeout 3 $PHILO_BIN 1 200 200 200 2>&1)
	if echo "$OUTPUT" | grep -qi "AddressSanitizer\|detected\|ERROR"; then
		ko "Memory error on 1 philosopher"
	else
		ok "No memory error on 1 philosopher"
	fi

	# Restore normal binary
	make fclean > /dev/null 2>&1
	make > /dev/null 2>&1
}

# -----------------------------------------------------------------------------
# 6. Data races (ThreadSanitizer)
# -----------------------------------------------------------------------------
test_races() {
	print_header "6. DATA RACES (ThreadSanitizer)"

	print_test "Recompile with TSan"
	make fclean > /dev/null 2>&1
	if ! make CFLAGS="-Wall -Wextra -Werror -pthread -g -fsanitize=thread" > /dev/null 2>&1; then
		echo -e "  ${YELLOW}⚠ TSan not available on this system – skipped${RESET}"
		make > /dev/null 2>&1
		return
	fi

	print_test "Race check – normal run (./philo 5 800 200 200) 3s"
	OUTPUT=$(timeout 3 $PHILO_BIN 5 800 200 200 2>&1)
	if echo "$OUTPUT" | grep -qi "WARNING: ThreadSanitizer\|data race\|race"; then
		ko "Data race detected by TSan !"
		echo "$OUTPUT" | grep -A10 -i "race\|WARNING" | head -20
	else
		ok "No data race reported"
	fi

	print_test "Race check – death case"
	OUTPUT=$(timeout 2 $PHILO_BIN 4 310 200 100 2>&1)
	if echo "$OUTPUT" | grep -qi "WARNING: ThreadSanitizer\|data race\|race"; then
		ko "Data race on death case"
	else
		ok "No data race on death case"
	fi

	print_test "Race check – meal limit"
	OUTPUT=$(timeout 6 $PHILO_BIN 5 800 200 200 5 2>&1)
	if echo "$OUTPUT" | grep -qi "WARNING: ThreadSanitizer\|data race\|race"; then
		ko "Data race on meal limit"
	else
		ok "No data race on meal limit"
	fi

	# Restore
	make fclean > /dev/null 2>&1
	make > /dev/null 2>&1
}

# -----------------------------------------------------------------------------
# 7. Valgrind (if available)
# -----------------------------------------------------------------------------
test_valgrind() {
	print_header "7. VALGRIND (optional)"

	if ! command -v valgrind > /dev/null; then
		echo -e "  ${YELLOW}⚠ valgrind not installed – skipped${RESET}"
		return
	fi

	print_test "Valgrind leak check (./philo 5 800 200 200 3)"
	OUTPUT=$(timeout 60 valgrind --leak-check=full --error-exitcode=42 $PHILO_BIN 5 800 200 200 3 2>&1)
	if echo "$OUTPUT" | grep -q "All heap blocks were freed\|no leaks are possible"; then
		ok "Valgrind: no leaks"
	elif echo "$OUTPUT" | grep -qi "definitely lost\|indirectly lost"; then
		ko "Valgrind found leaks"
		echo "$OUTPUT" | grep -A5 -i "lost\|LEAK" | head -15
	else
		echo -e "  ${YELLOW}⚠ Could not determine (timeout or other)${RESET}"
	fi

	print_test "Helgrind (data races)"
	OUTPUT=$(timeout 45 valgrind --tool=helgrind --error-exitcode=42 $PHILO_BIN 4 800 200 200 3 2>&1)
	if echo "$OUTPUT" | grep -qi "possible data race\|lock order"; then
		ko "Helgrind found possible races"
		echo "$OUTPUT" | grep -A8 -i "race\|Conflict" | head -20
	else
		ok "Helgrind: no obvious race"
	fi
}

# -----------------------------------------------------------------------------
# Main
# -----------------------------------------------------------------------------
main() {
	echo -e "${BOLD}${GREEN}"
	echo "  ██████╗ ██╗  ██╗██╗██╗      ██████╗     ████████╗███████╗███████╗████████╗███████╗██████╗ "
	echo "  ██╔══██╗██║  ██║██║██║     ██╔═══██╗    ╚══██╔══╝██╔════╝██╔════╝╚══██╔══╝██╔════╝██╔══██╗"
	echo "  ██████╔╝███████║██║██║     ██║   ██║       ██║   █████╗  ███████╗   ██║   █████╗  ██████╔╝"
	echo "  ██╔═══╝ ██╔══██║██║██║     ██║   ██║       ██║   ██╔══╝  ╚════██║   ██║   ██╔══╝  ██╔══██╗"
	echo "  ██║     ██║  ██║██║███████╗╚██████╔╝       ██║   ███████╗███████║   ██║   ███████╗██║  ██║"
	echo "  ╚═╝     ╚═╝  ╚═╝╚═╝╚══════╝ ╚═════╝        ╚═╝   ╚══════╝╚══════╝   ╚═╝   ╚══════╝╚═╝  ╚═╝"
	echo -e "${RESET}"
	echo -e "${BOLD}Powerful tester for 42 Philosophers (mandatory)${RESET}\n"

	check_binary

	test_compile
	test_basic
	test_output
	test_stress
	test_leaks
	test_races
	test_valgrind

	# Summary
	print_header "SUMMARY"
	echo -e "  Total tests : ${BOLD}$TOTAL${RESET}"
	echo -e "  ${GREEN}Passed      : $PASS${RESET}"
	echo -e "  ${RED}Failed      : $FAIL${RESET}"

	if [ $FAIL -eq 0 ]; then
		echo -e "\n${BOLD}${GREEN}🎉 ALL TESTS PASSED – Ready for evaluation!${RESET}\n"
	else
		echo -e "\n${BOLD}${RED}⚠️  Some tests failed – check the output above${RESET}\n"
	fi
}

main "$@"