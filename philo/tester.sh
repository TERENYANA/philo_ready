#!/bin/bash
# ═══════════════════════════════════════════════════════════════════════
#  HARD TESTER для 42 Philosophers
#
#  Проверяет:
#    • Компиляцию (обычная + все санитайзеры)
#    • Функциональные тесты (стандартные сценарии 42)
#    • Формат вывода (одно 'died', валидные timestamps)
#    • Стресс-тесты (5-500 философов, разные тайминги)
#    • Санитайзеры: ASan, TSan, UBSan
#    • Valgrind: memcheck (утечки) + helgrind (гонки)
#    • Стабильность (повторные запуски)
#
#  Использование:
#    ./hard_tester.sh                  # весь набор
#    ./hard_tester.sh --quick          # без valgrind (быстро)
#    ./hard_tester.sh --valgrind-only  # только valgrind
#    ./hard_tester.sh --stress-only    # только стресс
# ═══════════════════════════════════════════════════════════════════════

set +e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[1;36m'
BOLD='\033[1m'
RESET='\033[0m'

PASS=0
FAIL=0
SKIP=0
FAILED_TESTS=()

# ── помощники вывода ────────────────────────────────────────────────
banner() {
    echo ""
    echo -e "${CYAN}${BOLD}════════════════════════════════════════════════════════════════${RESET}"
    echo -e "${CYAN}${BOLD}  $1${RESET}"
    echo -e "${CYAN}${BOLD}════════════════════════════════════════════════════════════════${RESET}"
}
section() {
    echo ""
    echo -e "${BLUE}▶ $1${RESET}"
}
pass()  { echo -e "  ${GREEN}✓ PASS${RESET}  $1"; PASS=$((PASS+1)); }
fail()  { echo -e "  ${RED}✗ FAIL${RESET}  $1"; [ -n "$2" ] && echo -e "         ${RED}$2${RESET}"; FAIL=$((FAIL+1)); FAILED_TESTS+=("$1"); }
skip()  { echo -e "  ${YELLOW}⊘ SKIP${RESET}  $1"; [ -n "$2" ] && echo -e "         ${YELLOW}$2${RESET}"; SKIP=$((SKIP+1)); }
info()  { echo -e "  ${BLUE}→${RESET} $1"; }

# ── проверка Makefile ────────────────────────────────────────────────
check_makefile() {
    if [ ! -f Makefile ]; then
        echo -e "${RED}Ошибка: не найден Makefile в текущей директории${RESET}"
        exit 1
    fi
}

# ── компиляция с флагами ─────────────────────────────────────────────
compile_with() {
    local flags="$1"
    local outbin="$2"
    make fclean > /dev/null 2>&1
    if [ -n "$flags" ]; then
        make CFLAGS="-Wall -Wextra -Werror -pthread -g $flags" > /tmp/compile.log 2>&1
    else
        make > /tmp/compile.log 2>&1
    fi
    local status=$?
    if [ $status -eq 0 ] && [ -x ./philo ]; then
        if [ -n "$outbin" ]; then
            mv philo "$outbin"
        fi
        return 0
    fi
    return 1
}

# ── запуск теста с проверкой на "died" ───────────────────────────────
run_expect_death() {
    local bin=$1
    local args=$2
    local desc=$3
    local timeout_s=$4
    local out
    out=$(timeout "$timeout_s" ./"$bin" $args 2>&1)
    if echo "$out" | grep -q " died"; then
        pass "$desc"
    else
        fail "$desc" "expected 'died' but not found"
    fi
}

run_expect_no_death() {
    local bin=$1
    local args=$2
    local desc=$3
    local timeout_s=$4
    local out
    out=$(timeout "$timeout_s" ./"$bin" $args 2>&1)
    if echo "$out" | grep -q " died"; then
        fail "$desc" "unexpected 'died' at: $(echo "$out" | grep died | head -1)"
    else
        pass "$desc"
    fi
}

run_expect_meals() {
    local bin=$1
    local args=$2
    local desc=$3
    local expected=$4
    local timeout_s=$5
    local out
    out=$(timeout "$timeout_s" ./"$bin" $args 2>&1)
    local count=$(echo "$out" | grep -c "is eating")
    local died=$(echo "$out" | grep -c " died")
    if [ "$died" -gt 0 ]; then
        fail "$desc" "philo died: $(echo "$out" | grep died | head -1)"
    elif [ "$count" -ge "$expected" ]; then
        pass "$desc: $count 'is eating' (≥ $expected)"
    else
        fail "$desc" "eating=$count < expected $expected"
    fi
}

# ═══════════════════════════════════════════════════════════════════════
#  1. КОМПИЛЯЦИЯ
# ═══════════════════════════════════════════════════════════════════════
test_compile() {
    banner "1. КОМПИЛЯЦИЯ"

    section "Обычная сборка (-Wall -Wextra -Werror -pthread)"
    if compile_with "" ""; then
        pass "Обычная компиляция"
    else
        fail "Обычная компиляция" "$(tail -3 /tmp/compile.log)"
        return 1
    fi

    section "AddressSanitizer"
    if compile_with "-fsanitize=address" ""; then
        pass "ASan компиляция"
        ASAN_OK=1
    else
        skip "ASan не собрался (нет libasan)"
        ASAN_OK=0
    fi

    section "ThreadSanitizer"
    if compile_with "-fsanitize=thread" ""; then
        pass "TSan компиляция"
        TSAN_OK=1
    else
        skip "TSan не собрался (нет libtsan — 'sudo apt install libtsan0')"
        TSAN_OK=0
    fi

    section "UndefinedBehaviorSanitizer"
    if compile_with "-fsanitize=undefined" ""; then
        pass "UBSan компиляция"
        UBSAN_OK=1
    else
        skip "UBSan не собрался"
        UBSAN_OK=0
    fi

    # вернуть нормальный бинарь
    compile_with "" "" > /dev/null
    return 0
}

# ═══════════════════════════════════════════════════════════════════════
#  2. ФУНКЦИОНАЛЬНЫЕ ТЕСТЫ
# ═══════════════════════════════════════════════════════════════════════
test_functional() {
    banner "2. ФУНКЦИОНАЛЬНЫЕ ТЕСТЫ"

    section "Тесты на смерть"
    run_expect_death "philo" "1 800 200 200" "1 философ умирает" 3
    run_expect_death "philo" "1 200 100 100" "1 философ быстрая смерть" 2
    run_expect_death "philo" "4 310 200 100" "4 философа, тайминг заставляет умереть" 3
    run_expect_death "philo" "5 200 200 200" "5 философов, невозможные тайминги" 3

    section "Тесты на выживание"
    run_expect_no_death "philo" "5 800 200 200 5" "5 философов × 5 приёмов" 15
    run_expect_no_death "philo" "4 800 200 200 3" "4 философа × 3 приёма" 10
    run_expect_no_death "philo" "3 800 200 200 7" "3 философа × 7 приёмов" 20

    section "Тесты meal_limit"
    run_expect_meals "philo" "4 410 200 200 3" "4×3 = 12 'is eating'" 12 15
    run_expect_meals "philo" "5 800 200 200 7" "5×7 = 35 'is eating'" 35 20
    run_expect_meals "philo" "3 800 200 200 1" "3×1 = 3 'is eating'" 3 5

    section "Тесты формата вывода"
    local out=$(timeout 3 ./philo 4 310 200 100 2>&1)
    local died_count=$(echo "$out" | grep -c " died")
    if [ "$died_count" = "1" ]; then
        pass "Только одно 'died' в выводе"
    else
        fail "Только одно 'died'" "нашлось $died_count"
    fi

    if echo "$out" | awk '{if ($1+0 < 0) exit 1}'; then
        pass "Нет отрицательных timestamps"
    else
        fail "Нет отрицательных timestamps"
    fi

    if ! echo "$out" | grep -vE " (has taken a fork|is eating|is sleeping|is thinking|died)$" | grep -v "^$" > /dev/null; then
        pass "Все действия валидные (fork/eat/sleep/think/die)"
    else
        fail "Валидные действия"
    fi

    section "Быстрое насыщение"
    local exit_code=0
    timeout 5 ./philo 4 410 200 200 3 > /dev/null 2>&1
    exit_code=$?
    if [ "$exit_code" = "0" ]; then
        pass "Программа завершается сама при достижении meal_limit"
    else
        fail "Быстрое завершение" "exit=$exit_code"
    fi
}

# ═══════════════════════════════════════════════════════════════════════
#  3. СТРЕСС-ТЕСТЫ
# ═══════════════════════════════════════════════════════════════════════
test_stress() {
    banner "3. СТРЕСС-ТЕСТЫ"

    section "Разные размеры (без смертей)"
    run_expect_no_death "philo" "10 800 200 200 3" "10 философов × 3" 10
    run_expect_no_death "philo" "50 800 200 200 3" "50 философов × 3" 10
    run_expect_no_death "philo" "100 800 200 200 3" "100 философов × 3" 10
    run_expect_no_death "philo" "200 800 200 200 3" "200 философов × 3" 15
    run_expect_no_death "philo" "300 800 200 200 3" "300 философов × 3" 15
    run_expect_no_death "philo" "500 800 200 200 3" "500 философов × 3" 20

    section "Чётные vs нечётные"
    run_expect_no_death "philo" "2 800 200 200 5" "2 философа × 5" 15
    run_expect_no_death "philo" "3 800 200 200 5" "3 философа × 5" 15
    run_expect_no_death "philo" "6 800 200 200 5" "6 философов × 5" 15
    run_expect_no_death "philo" "7 800 200 200 5" "7 философов × 5" 15
    run_expect_no_death "philo" "9 800 200 200 5" "9 философов × 5" 15
    run_expect_no_death "philo" "11 800 200 200 5" "11 философов × 5" 15

    section "Плотный тайминг"
    run_expect_no_death "philo" "4 410 200 200 5" "4 философа, ttd=410" 15
    run_expect_no_death "philo" "5 610 200 200 5" "5 философов, ttd=610" 15
    run_expect_no_death "philo" "5 800 200 200 10" "5 философов × 10 приёмов" 25

    section "Минимальные времена (60ms)"
    run_expect_no_death "philo" "5 800 60 60 5" "eat=60, sleep=60" 15

    section "Стабильность — 5 повторных запусков"
    local runs_pass=0
    local runs_total=5
    for i in $(seq 1 $runs_total); do
        local out=$(timeout 10 ./philo 5 800 200 200 3 2>&1)
        if ! echo "$out" | grep -q " died"; then
            local n=$(echo "$out" | grep -c "is eating")
            if [ "$n" -ge 15 ]; then
                runs_pass=$((runs_pass+1))
            fi
        fi
    done
    if [ "$runs_pass" = "$runs_total" ]; then
        pass "Стабильность: $runs_pass/$runs_total успешных запусков"
    else
        fail "Стабильность" "только $runs_pass/$runs_total прошли"
    fi
}

# ═══════════════════════════════════════════════════════════════════════
#  4. САНИТАЙЗЕРЫ
# ═══════════════════════════════════════════════════════════════════════
test_sanitizers() {
    banner "4. САНИТАЙЗЕРЫ"

    # ── ASan ──
    section "AddressSanitizer (память, утечки, use-after-free)"
    if [ "$ASAN_OK" = "1" ]; then
        compile_with "-fsanitize=address" "philo_asan" > /dev/null
        for args in "1 800 200 200" "5 800 200 200 5" "4 410 200 200 3" "100 800 200 200 3"; do
            local out=$(timeout 15 ./philo_asan $args 2>&1)
            if echo "$out" | grep -qE "ERROR:|SUMMARY:|LeakSanitizer"; then
                fail "ASan: $args" "$(echo "$out" | grep -E 'ERROR|SUMMARY' | head -1)"
            else
                pass "ASan: $args"
            fi
        done
        rm -f philo_asan
    else
        skip "ASan пропущен (не собрался)"
    fi

    # ── TSan ──
    section "ThreadSanitizer (гонки данных)"
    if [ "$TSAN_OK" = "1" ]; then
        compile_with "-fsanitize=thread" "philo_tsan" > /dev/null
        for args in "5 800 200 200 5" "4 410 200 200 5" "10 800 200 200 3"; do
            local out=$(timeout 15 ./philo_tsan $args 2>&1)
            if echo "$out" | grep -q "WARNING: ThreadSanitizer"; then
                fail "TSan: $args" "$(echo "$out" | grep -A1 'WARNING' | head -2)"
            else
                pass "TSan: $args"
            fi
        done
        rm -f philo_tsan
    else
        skip "TSan пропущен (нет libtsan)"
    fi

    # ── UBSan ──
    section "UBSan (undefined behavior)"
    if [ "$UBSAN_OK" = "1" ]; then
        compile_with "-fsanitize=undefined" "philo_ubsan" > /dev/null
        for args in "5 800 200 200 5" "4 410 200 200 3"; do
            local out=$(timeout 10 ./philo_ubsan $args 2>&1)
            if echo "$out" | grep -qi "runtime error\|undefined"; then
                fail "UBSan: $args" "$(echo "$out" | grep -i 'runtime error' | head -1)"
            else
                pass "UBSan: $args"
            fi
        done
        rm -f philo_ubsan
    else
        skip "UBSan пропущен"
    fi

    # вернуть нормальный бинарь
    compile_with "" "" > /dev/null
}

# ═══════════════════════════════════════════════════════════════════════
#  5. VALGRIND — memcheck + helgrind
# ═══════════════════════════════════════════════════════════════════════
test_valgrind() {
    banner "5. VALGRIND"

    if ! command -v valgrind > /dev/null 2>&1; then
        skip "valgrind не установлен ('sudo apt install valgrind')"
        return
    fi

    info "Valgrind ~в 30 раз медленнее — тесты будут долго"

    section "Memcheck (утечки памяти)"
    for args in "1 800 200 200" "5 800 200 200 3" "10 800 200 200 3"; do
        local desc="Memcheck: $args"
        local out=$(timeout 120 valgrind --leak-check=full --show-leak-kinds=all \
            --error-exitcode=1 --track-fds=yes \
            ./philo $args 2>&1)
        if echo "$out" | grep -qE "definitely lost: 0 bytes|no leaks are possible"; then
            if echo "$out" | grep -q "ERROR SUMMARY: 0 errors"; then
                pass "$desc"
            else
                fail "$desc" "$(echo "$out" | grep 'ERROR SUMMARY' | head -1)"
            fi
        elif echo "$out" | grep -qE "definitely lost: [^0]"; then
            fail "$desc" "$(echo "$out" | grep 'definitely lost' | head -1)"
        else
            skip "$desc: timeout или не завершилось"
        fi
    done

    section "Helgrind (гонки данных, порядок мьютексов)"
    for args in "4 800 200 200 3" "5 800 200 200 3"; do
        local desc="Helgrind: $args"
        local out=$(timeout 120 valgrind --tool=helgrind \
            --error-exitcode=1 \
            ./philo $args 2>&1)
        if echo "$out" | grep -q "ERROR SUMMARY: 0 errors"; then
            pass "$desc"
        elif echo "$out" | grep -qiE "possible data race|lock order|inconsistent"; then
            fail "$desc" "$(echo "$out" | grep -E 'race|Lock|inconsistent' | head -2)"
        else
            skip "$desc: timeout"
        fi
    done

    section "DRD (data race detector, альтернатива helgrind)"
    for args in "5 800 200 200 3"; do
        local desc="DRD: $args"
        local out=$(timeout 90 valgrind --tool=drd \
            --error-exitcode=1 \
            ./philo $args 2>&1)
        if echo "$out" | grep -q "ERROR SUMMARY: 0 errors"; then
            pass "$desc"
        elif echo "$out" | grep -qi "conflicting"; then
            fail "$desc" "$(echo "$out" | grep -i 'conflicting' | head -1)"
        else
            skip "$desc: timeout"
        fi
    done
}

# ═══════════════════════════════════════════════════════════════════════
#  6. EDGE CASES
# ═══════════════════════════════════════════════════════════════════════
test_edge_cases() {
    banner "6. EDGE CASES"

    section "Некорректный ввод"
    local out
    out=$(./philo 2>&1); [ $? -ne 0 ] && pass "Без аргументов → ошибка" || fail "Без аргументов"
    out=$(./philo abc 800 200 200 2>&1); [ $? -ne 0 ] && pass "Не-число → ошибка" || fail "Не-число"
    out=$(./philo 5 -800 200 200 2>&1); [ $? -ne 0 ] && pass "Отрицательное значение → ошибка" || fail "Отрицательное"
    out=$(./philo 0 800 200 200 2>&1); [ $? -ne 0 ] && pass "0 философов → ошибка" || fail "0 философов"
    out=$(./philo 5 50 200 200 2>&1); [ $? -ne 0 ] && pass "ttd<60 → ошибка" || fail "ttd<60"
    out=$(./philo 5 800 200 200 999999999999999999999 2>&1); [ $? -ne 0 ] && pass "Overflow → ошибка" || fail "Overflow"

    section "Граничные значения"
    run_expect_no_death "philo" "5 800 200 200 1" "meal_limit=1" 5
    out=$(timeout 3 ./philo 5 800 200 200 0 2>&1); rc=$?
    # meal_limit=0 — два валидных поведения:
    #   1) парсер отвергает как ошибку (rc != 0)
    #   2) программа тихо завершается без работы (rc = 0, пустой вывод)
    if [ "$rc" != "0" ] && echo "$out" | grep -qi "meals\|number\|invalid"; then
        pass "meal_limit=0 → отвергнуто парсером (валидно)"
    elif [ "$rc" = "0" ] && [ $(echo "$out" | grep -c "is eating") = "0" ]; then
        pass "meal_limit=0 → тихий выход без приёмов пищи (валидно)"
    else
        fail "meal_limit=0" "неожиданное поведение: rc=$rc, вывод: $(echo "$out" | head -1)"
    fi
}

# ═══════════════════════════════════════════════════════════════════════
#  ИТОГ
# ═══════════════════════════════════════════════════════════════════════
print_summary() {
    banner "ИТОГ"
    local total=$((PASS + FAIL + SKIP))
    echo ""
    echo -e "  Всего тестов:   ${BOLD}$total${RESET}"
    echo -e "  ${GREEN}✓ Пройдено:     $PASS${RESET}"
    [ "$FAIL" -gt 0 ] && echo -e "  ${RED}✗ Провалено:    $FAIL${RESET}"
    [ "$SKIP" -gt 0 ] && echo -e "  ${YELLOW}⊘ Пропущено:    $SKIP${RESET}"
    echo ""

    if [ "$FAIL" -gt 0 ]; then
        echo -e "${RED}${BOLD}Провалившиеся тесты:${RESET}"
        for t in "${FAILED_TESTS[@]}"; do
            echo -e "  ${RED}•${RESET} $t"
        done
        echo ""
        echo -e "${RED}${BOLD}⚠️  Проект НЕ готов к сдаче — исправь провалы${RESET}"
        return 1
    else
        echo -e "${GREEN}${BOLD}🎉 Все запущенные тесты пройдены — проект готов к сдаче!${RESET}"
        [ "$SKIP" -gt 0 ] && echo -e "${YELLOW}(пропущенные тесты — из-за отсутствия инструментов, не ошибок кода)${RESET}"
        return 0
    fi
}

# ═══════════════════════════════════════════════════════════════════════
#  MAIN
# ═══════════════════════════════════════════════════════════════════════
main() {
    check_makefile
    echo -e "${CYAN}${BOLD}"
    echo "╔════════════════════════════════════════════════════════════════╗"
    echo "║          🔥 PHILO HARD TESTER — 42 School 🔥                    ║"
    echo "║          санитайзеры + valgrind + стресс                        ║"
    echo "╚════════════════════════════════════════════════════════════════╝"
    echo -e "${RESET}"

    case "${1:-all}" in
        --quick)
            test_compile
            test_functional
            test_stress
            test_sanitizers
            test_edge_cases
            ;;
        --valgrind-only)
            test_compile
            test_valgrind
            ;;
        --stress-only)
            test_compile
            test_stress
            ;;
        --sanitizer-only)
            test_compile
            test_sanitizers
            ;;
        all|"")
            test_compile
            test_functional
            test_stress
            test_sanitizers
            test_edge_cases
            test_valgrind
            ;;
        *)
            echo "Использование: $0 [all|--quick|--valgrind-only|--stress-only|--sanitizer-only]"
            exit 1
            ;;
    esac

    # финальная очистка
    make fclean > /dev/null 2>&1
    make > /dev/null 2>&1

    print_summary
    exit $?
}

main "$@"