#!/bin/bash
# Скрипт развертывания и очистки тестового стенда для Лабораторной работы №1
# (Интеграция page_pool и нативного XDP в виртуальный сетевой драйвер)

set -e

MODULE_NAME="my_xdp_net"
MODULE_KO="${MODULE_NAME}.ko"
NS_GEN="ns_gen"
IF_GEN="xdp0"
IF_RX="xdp1"
IF_REDIR="dummy0"

IP_GEN="10.10.0.1/24"
IP_RX="10.10.0.2/24"
IP_RX_PLAIN="10.10.0.2"

if [ "$EUID" -ne 0 ]; then
    echo "Ошибка: запустите скрипт с правами root (sudo $0)"
    exit 1
fi

cleanup() {
    echo "=== Очистка тестового стенда ==="

    if ip link show "$IF_RX" >/dev/null 2>&1; then
        echo "[1/5] Снятие XDP-программы и отключение $IF_RX..."
        ip link set dev "$IF_RX" xdp off 2>/dev/null || true
        ip link set dev "$IF_RX" down 2>/dev/null || true
    fi

    if ip netns list | grep -qw "$NS_GEN"; then
        echo "[2/5] Удаление network namespace $NS_GEN..."
        ip netns del "$NS_GEN"
    fi

    if ip link show "$IF_REDIR" >/dev/null 2>&1; then
        echo "[3/5] Удаление интерфейса редиректа $IF_REDIR..."
        ip link del "$IF_REDIR"
    fi

    if lsmod | grep -qw "$MODULE_NAME"; then
        echo "[4/5] Выгрузка модуля ядра $MODULE_NAME..."
        rmmod "$MODULE_NAME"
    fi

    echo "[5/5] Проверка dmesg на наличие утечек страниц в page_pool:"
    dmesg | tail -n 15 | grep -E "page_pool|my_xdp|WARN|BUG|Call Trace" || echo "  -> Ошибок и утечек не обнаружено."
    echo "=== Очистка завершена ==="
}

setup() {
    echo "=== Развертывание тестового стенда для Лабораторной работы №1 ==="

    # Предварительная очистка на случай повторного запуска
    cleanup >/dev/null 2>&1 || true

    if [ ! -f "$MODULE_KO" ]; then
        echo "Ошибка: файл $MODULE_KO не найден. Сначала выполните 'make'."
        exit 1
    fi

    echo "[1/6] Загрузка модуля ядра $MODULE_KO..."
    insmod "$MODULE_KO"
    sleep 0.2

    if ! ip link show "$IF_GEN" >/dev/null 2>&1 || ! ip link show "$IF_RX" >/dev/null 2>&1; then
        echo "Ошибка: интерфейсы $IF_GEN и $IF_RX не появились в системе."
        exit 1
    fi

    echo "[2/6] Создание network namespace '$NS_GEN' и перенос $IF_GEN..."
    ip netns add "$NS_GEN"
    ip link set dev "$IF_GEN" netns "$NS_GEN"

    echo "[3/6] Настройка IP-адресов и подъем интерфейсов..."
    ip netns exec "$NS_GEN" ip link set dev lo up
    ip netns exec "$NS_GEN" ip addr add "$IP_GEN" dev "$IF_GEN"
    ip netns exec "$NS_GEN" ip link set dev "$IF_GEN" up

    ip addr add "$IP_RX" dev "$IF_RX"
    ip link set dev "$IF_RX" up

    echo "[4/6] Отключение аппаратных offloads (TSO/GSO/GRO) для чистоты XDP..."
    ip netns exec "$NS_GEN" ethtool -K "$IF_GEN" tso off gso off gro off 2>/dev/null || true
    ethtool -K "$IF_RX" tso off gso off gro off 2>/dev/null || true

    echo "[5/6] Создание интерфейса '$IF_REDIR' для проверки вердикта XDP_REDIRECT..."
    ip link add "$IF_REDIR" type dummy
    ip link set dev "$IF_REDIR" up

    echo "[6/6] Проверка базовой связности (ICMP ping)..."
    if ip netns exec "$NS_GEN" ping -c 2 -W 1 "$IP_RX_PLAIN" >/dev/null 2>&1; then
        echo "  -> УСПЕХ: базовая связность между $IF_GEN и $IF_RX работает."
    else
        echo "  -> ВНИМАНИЕ: ping не прошел (проверьте реализацию NAPI и XDP_PASS в драйвере)."
    fi

    echo ""
    echo "Стенд готов к работе!"
    echo "  * Загрузить XDP-программу:  sudo ip link set dev $IF_RX xdpdrv obj xdp_test_prog.o sec xdp"
    echo "  * Проверить режим XDP:      sudo bpftool net show"
    echo "  * Генерация трафика:        sudo ip netns exec $NS_GEN ping $IP_RX_PLAIN"
    echo "  * Статистика драйвера:      sudo ethtool -S $IF_RX"
    echo "  * Очистка стенда:           sudo $0 cleanup"
}

case "${1:-setup}" in
    setup)
        setup
        ;;
    cleanup)
        cleanup
        ;;
    *)
        echo "Использование: sudo $0 [setup|cleanup]"
        exit 1
        ;;
esac
