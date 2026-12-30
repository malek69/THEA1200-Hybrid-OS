#!/bin/sh
# ============================================================================
# hybrid_launcher.sh - Lekki launcher Workbench dla THEA1200 Hybrid OS
# ============================================================================
# Czysty POSIX sh (BusyBox ash) — ZERO zależności (nie wymaga python3!).
# Zużycie RAM: < 1 MB. Bezpieczeństwo: 100% TimeMachine (brak zapisów na eMMC).

set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

# Klasyczna paleta kolorów Workbench 3.x (ANSI)
ESC=$(printf '\033')
WB_BLUE="${ESC}[44;97m"
WB_BAR="${ESC}[107;30m"
WB_CYAN="${ESC}[96m"
WB_YELLOW="${ESC}[93m"
WB_GREEN="${ESC}[92m"
RESET="${ESC}[0m"

# Wykryj pendrive USB
USB_ROOT="."
for candidate in /run/media/usb /tmp/mnt/usb1 /tmp/mnt/usb0 /tmp/mnt/usb2; do
    if [ -d "$candidate" ]; then
        USB_ROOT="$candidate"
        break
    fi
done

BENCH_SCRIPT="$SCRIPT_DIR/cpu_bench_turbo.sh"
if [ ! -f "$BENCH_SCRIPT" ] && [ -f "$USB_ROOT/HybridOS/cpu_bench_turbo.sh" ]; then
    BENCH_SCRIPT="$USB_ROOT/HybridOS/cpu_bench_turbo.sh"
fi
if [ ! -f "$BENCH_SCRIPT" ] && [ -f "$SCRIPT_DIR/../scripts/cpu_bench_turbo.sh" ]; then
    BENCH_SCRIPT="$SCRIPT_DIR/../scripts/cpu_bench_turbo.sh"
fi

ALL_TESTS_SCRIPT="$SCRIPT_DIR/run_all_tests.sh"
if [ ! -f "$ALL_TESTS_SCRIPT" ] && [ -f "$USB_ROOT/HybridOS/run_all_tests.sh" ]; then
    ALL_TESTS_SCRIPT="$USB_ROOT/HybridOS/run_all_tests.sh"
fi
if [ ! -f "$ALL_TESTS_SCRIPT" ] && [ -f "$SCRIPT_DIR/../scripts/run_all_tests.sh" ]; then
    ALL_TESTS_SCRIPT="$SCRIPT_DIR/../scripts/run_all_tests.sh"
fi

get_mem_summary() {
    total_kb=$(awk '/^MemTotal:/ {print $2; exit}' /proc/meminfo 2>/dev/null || echo 0)
    avail_kb=$(awk '/^MemAvailable:/ {print $2; exit}' /proc/meminfo 2>/dev/null || echo 0)
    free_kb=$(awk '/^MemFree:/ {print $2; exit}' /proc/meminfo 2>/dev/null || echo 0)
    total_mb=$((total_kb / 1024))
    if [ "${avail_kb:-0}" -gt 0 ]; then
        avail_mb=$((avail_kb / 1024))
        echo "Wolne: ${avail_mb}/${total_mb} MB"
    else
        free_mb=$((free_kb / 1024))
        echo "MemFree: ${free_mb}/${total_mb} MB"
    fi
}

get_cpu_summary() {
    cur=$(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq 2>/dev/null || echo "?")
    maxf=$(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq 2>/dev/null || echo "?")
    gov=$(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo "?")
    case "$cur" in ''|*[!0-9]*) cur_mhz="$cur" ;; *) cur_mhz=$((cur / 1000)) ;; esac
    case "$maxf" in ''|*[!0-9]*) max_mhz="$maxf" ;; *) max_mhz=$((maxf / 1000)) ;; esac
    echo "${cur_mhz}/${max_mhz} MHz (${gov})"
}

get_temp_summary() {
    best=0
    for tz in /sys/class/thermal/thermal_zone*/temp; do
        if [ -r "$tz" ]; then
            val=$(cat "$tz" 2>/dev/null || echo 0)
            case "$val" in ''|*[!0-9]*) val=0 ;; esac
            [ "$val" -gt "$best" ] && best="$val"
        fi
    done
    if [ "$best" -gt 0 ]; then
        c=$((best / 1000))
        d=$(((best % 1000) / 100))
        echo "${c}.${d} C"
    else
        echo "brak czujnika"
    fi
}

pause() {
    printf "\nNaciśnij Enter..."
    read -r _dummy || true
}

show_apps() {
    count=0
    for dir in "$USB_ROOT/HybridOS/apps" "$USB_ROOT/Pandory/.Apps"; do
        [ -d "$dir" ] || continue
        for item in "$dir"/*.app "$dir"/*.sqxz; do
            [ -f "$item" ] || continue
            count=$((count + 1))
            if [ "$count" -le 18 ]; then
                name="${item##*/}"
                printf "  %s[%2d]%s %s\n" "$WB_GREEN" "$count" "$RESET" "$name"
            fi
        done
    done
    if [ "$count" -eq 0 ]; then
        echo "  (brak paczek w HybridOS/apps ani Pandory/.Apps)"
    fi
    return 0
}

while true; do
    clear 2>/dev/null || printf '\033[2J\033[H'
    printf "%s THEA1200 Hybrid OS Workbench 0.2  |  aarch64 TimeMachine  |  %s %s\n" \
        "$WB_BAR" "$(get_mem_summary)" "$RESET"
    printf "%s CPU: %s  |  Temp: %s  |  USB: %s %s\n\n" \
        "$WB_BLUE" "$(get_cpu_summary)" "$(get_temp_summary)" "$USB_ROOT" "$RESET"

    printf "%s=== Działania systemowe ===%s\n" "$WB_CYAN" "$RESET"
    printf "  %s[t]%s Narzędzia linuksowe (sysinfo, ps, df, usb, net, dmesg)\n" "$WB_YELLOW" "$RESET"
    printf "  %s[p]%s Profil CPU (domyślnie bezpieczne 1488 MHz)\n" "$WB_YELLOW" "$RESET"
    printf "  %s[a]%s Pakiet testów ALL-IN-ONE (CPU + RAM + USB + GUI + sesja)\n" "$WB_YELLOW" "$RESET"
    printf "  %s[b]%s Benchmark CPU 1488 MHz vs 1800 MHz (TimeMachine)\n" "$WB_YELLOW" "$RESET"
    printf "  %s[i]%s Podgląd pamięci, SquashFS i temperatur\n" "$WB_YELLOW" "$RESET"
    printf "  %s[s]%s Powłoka diagnostyczna (sh)\n" "$WB_YELLOW" "$RESET"
    printf "  %s[q]%s Wyjście (powrót bez zmian na eMMC)\n\n" "$WB_YELLOW" "$RESET"

    printf "%s=== Paczki (.app / .sqxz) ===%s\n" "$WB_CYAN" "$RESET"
    show_apps
    printf "\n"

    printf "Wybór > "
    read -r choice || break
    case "$choice" in
        q|Q)
            exit 0
            ;;
        t|T)
            if [ -f "$SCRIPT_DIR/linux_tools.sh" ]; then
                sh "$SCRIPT_DIR/linux_tools.sh"
            elif [ -f "$USB_ROOT/HybridOS/linux_tools.sh" ]; then
                sh "$USB_ROOT/HybridOS/linux_tools.sh"
            else
                echo "Brak skryptu linux_tools.sh"
                pause
            fi
            ;;
        p|P)
            if [ -f "$SCRIPT_DIR/cpu_profile.sh" ]; then
                sh "$SCRIPT_DIR/cpu_profile.sh" status
            elif [ -f "$USB_ROOT/HybridOS/cpu_profile.sh" ]; then
                sh "$USB_ROOT/HybridOS/cpu_profile.sh" status
            else
                echo "Brak skryptu cpu_profile.sh"
            fi
            pause
            ;;
        a|A)
            if [ -f "$ALL_TESTS_SCRIPT" ]; then
                sh "$ALL_TESTS_SCRIPT"
            else
                echo "Brak skryptu testów: $ALL_TESTS_SCRIPT"
            fi
            pause
            ;;
        b|B)
            if [ -f "$BENCH_SCRIPT" ]; then
                sh "$BENCH_SCRIPT"
            else
                echo "Brak skryptu benchmarku: $BENCH_SCRIPT"
            fi
            pause
            ;;
        i|I)
            echo "--- Pamięć RAM ---"
            free -m 2>/dev/null || head -n 8 /proc/meminfo
            echo "--- Montowania SquashFS ---"
            sq_cnt=$(mount 2>/dev/null | grep -c squashfs || echo 0)
            echo "Aktywne obrazy SquashFS: $sq_cnt"
            echo "--- Czujniki temperatury ---"
            for tz in /sys/class/thermal/thermal_zone*/temp; do
                [ -r "$tz" ] && echo "$tz = $(cat "$tz" 2>/dev/null)"
            done
            echo "--- Miejsce na USB ---"
            df -h "$USB_ROOT" 2>/dev/null || true
            pause
            ;;
        s|S)
            echo "Wpisz 'exit', aby wrócić do launchera."
            sh
            ;;
        *)
            ;;
    esac
done
