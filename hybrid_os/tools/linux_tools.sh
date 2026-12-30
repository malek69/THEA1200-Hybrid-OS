#!/bin/sh
# ============================================================================
# linux_tools.sh - Zestaw lekkich narzędzi linuksowych (TimeMachine, read-only)
# ============================================================================
# Czysty POSIX sh (BusyBox ash) — działa bez Pandory i bez python3.

set -u

pause() {
    printf "\nNaciśnij Enter..."
    read -r _dummy || true
}

while true; do
    clear 2>/dev/null || printf '\033[2J\033[H'
    echo "=== THEA1200 Hybrid OS - Narzędzia linuksowe (read-only) ==="
    echo "  [1] Informacje o systemie (uname, cpuinfo, uptime)"
    echo "  [2] Pamięć RAM i procesy (free / ps)"
    echo "  [3] Dyski i punkty montowania (df / mount)"
    echo "  [4] Urządzenia USB (lsusb)"
    echo "  [5] Sieć i interfejsy (ip / ifconfig)"
    echo "  [6] Log jądra (dmesg | tail)"
    echo "  [7] Eksplorator katalogu (ls -lh)"
    echo "  [8] Powłoka diagnostyczna (sh)"
    echo "  [q] Powrót"
    echo ""
    printf "Wybór > "
    read -r ch || exit 0
    case "$ch" in
        1)
            uname -a 2>&1 || true
            uptime 2>&1 || true
            head -n 20 /proc/cpuinfo 2>&1 || true
            pause
            ;;
        2)
            free -m 2>/dev/null || head -n 12 /proc/meminfo
            echo "---"
            ps w 2>/dev/null | head -n 25 || ps 2>/dev/null | head -n 25 || true
            pause
            ;;
        3)
            df -h 2>&1 || true
            echo "---"
            mount 2>&1 | head -n 30 || true
            pause
            ;;
        4)
            lsusb 2>&1 || cat /sys/kernel/debug/usb/devices 2>/dev/null | grep -E '^(P:|S:)' || echo "brak lsusb"
            pause
            ;;
        5)
            ip addr 2>&1 || ifconfig -a 2>&1 || true
            pause
            ;;
        6)
            dmesg 2>&1 | tail -n 35 || echo "brak uprawnień do dmesg"
            pause
            ;;
        7)
            printf "Ścieżka [domyślnie /run/media/usb]: "
            read -r dir || dir=""
            [ -n "$dir" ] || dir="/run/media/usb"
            ls -lh "$dir" 2>&1 | head -n 35 || true
            pause
            ;;
        8)
            echo "Wpisz 'exit', aby wrócić do menu narzędzi."
            sh
            ;;
        q|Q)
            exit 0
            ;;
    esac
done
