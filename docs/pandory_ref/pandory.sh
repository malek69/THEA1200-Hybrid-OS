#!/tmp/busybox sh
# Generated HDF entry: mode plus the shared internal mounting bootstrap.
# App selection belongs to /bin/pandash-inner inside pandory.sqxz.
export PANDORY_LAUNCH=services-only
export PANDORY_HDF_NAME='Activate Pandory Services'
# Stable HDF stub: mount the image and hand its mode to the internal runtime.
set -eu
export PATH=/bin:/usr/bin:/sbin:/usr/sbin
unset LD_LIBRARY_PATH LD_PRELOAD
bb=/tmp/busybox
root=/run/pandory-hdf/root
proc=/tmp/pandory-test-hdf-proc
loop=
image_mounted=0
proc_mounted=0
exec >/tmp/Pandory-loader.log 2>&1
cleanup() {
    status=$?
    [ "$image_mounted" != 1 ] || "$bb" umount "$root" || true
    [ -z "$loop" ] || "$bb" losetup -d "$loop" || true
    [ "$proc_mounted" != 1 ] || "$bb" umount "$proc" || true
    exit "$status"
}
trap cleanup EXIT
"$bb" mount --make-rprivate /tmp
"$bb" mount --make-rprivate /run
"$bb" mkdir -p "$proc" "$root"
"$bb" mount -t proc proc "$proc"
proc_mounted=1
slot=
for candidate in /tmp/mnt/usb1 /tmp/mnt/usb0 /tmp/mnt/usb2 /run/media/usb; do
    [ -z "${PANDORY_HDF_NAME:-}" ] || [ -f "$candidate/$PANDORY_HDF_NAME.hdf" ] || continue
    if [ -f "$candidate/Pandory/.fs/pandory.sqxz" ]; then slot=$candidate; break; fi
done
[ -n "$slot" ] || { echo 'Missing USB Pandory/.fs/pandory.sqxz'; exit 1; }
loop=$("$bb" losetup -f)
"$bb" losetup -r "$loop" "$slot/Pandory/.fs/pandory.sqxz"
"$bb" mount -t squashfs -o ro "$loop" "$root"
image_mounted=1
[ -r "$root/usr/libexec/pandory-hdf-session" ] || {
    echo 'Update pandory.sqxz: missing internal pandash HDF-session support'; exit 1;
}
export PANDORY_HDF_SLOT=$slot PANDORY_HDF_LOOP=$loop
export PANDORY_LAUNCH=${PANDORY_LAUNCH:-retroarch}
# HDF-only RAM patch; failed preparation must preserve the original handoff.
handoff_session="$root/usr/libexec/pandory-hdf-session"
prepare_dns_session() {
    "$bb" cat > /tmp/pandory-hdf-services-control.sh <<'PANDORY_SERVICES_CONTROL_EOF'
#!/bin/sh
# Native rendezvous client. HDF startup invokes ensure by default.
set -eu
export PATH=/bin:/usr/bin:/sbin:/usr/sbin
state=/tmp/pandory-test-services1200
case "${1:-}" in
 loaded)
    proc=${2:?}
    [ "$proc" = /tmp/pandory-test-hdf-proc ] || exit 64
    bb=/tmp/busybox
    reply=$("$state/manager" status 2>/dev/null) || exit 0
    set -- $reply
    [ "${1:-}" = READY ] || exit 0
    wrapper=${4:-}
    case "$wrapper" in ''|*[!0-9]*) exit 0;; esac
    service_root="$proc/$wrapper/root/run/pandory-services/root"
    [ -x "$service_root/bin/notify" ] || exit 0
    # Enter the independent service mount before foreground cleanup. The
    # short delay lets the HDF return to Manhattan before the popup appears.
    "$bb" setsid "$bb" chroot "$service_root" /bin/busybox sh -c \
        'sleep 3; /bin/notify "Pandory loaded" "Background services ready" 2>/dev/null || true' \
        </dev/null >/tmp/pandory-services-confirmation.log 2>&1 &
    exit 0
    ;;
 status|stop)
    # SSH is inside the service chroot; PID 1's root is its outer emulator view.
    exec /bin/busybox chroot /proc/1/root "$state/manager" "$1"
    ;;
 ensure) ;;
 *) echo 'usage: pandory-persistent-services ensure ROOT SLOT PROC | loaded PROC | status | stop' >&2; exit 64 ;;
esac
root=${2:?};slot=${3:?};proc=${4:?}
bb=/tmp/busybox
case "$root" in /run/pandory-hdf/root) ;; *) exit 64 ;; esac
case "$slot" in /tmp/mnt/usb[012]|/run/media/usb) ;; *) exit 64 ;; esac
case "$proc" in /tmp/pandory-test-hdf-proc) ;; *) exit 64 ;; esac
[ ! -L "$state" ] || exit 77
"$bb" mkdir -p "$state"
[ "$("$bb" stat -c '%u' "$state")" = 0 ] || exit 77
"$bb" chmod 700 "$state"
device=$("$bb" awk -v t="$slot" '$2==t && $1 ~ /^\/dev\/sd[a-z][0-9]+$/ {print $1; exit}' "$proc/mounts")
case "$device" in /dev/sd[a-z][0-9]*) ;; *) exit 1 ;; esac
identity=${device##*/}:$("$bb" stat -c '%d' "$slot")
# Launching an installed runtime must not read/hash the whole image. Reuse an
# already-ready supervisor on this USB without copying its RAM helpers again.
# Runtime updates must stop the supervisor before replacing the image.
if [ -x "$state/manager" ]; then
    reply=$("$state/manager" status 2>/dev/null) || reply=
    set -- $reply
    if [ "${1:-}" = READY ] && [ "${3:-}" = "$identity" ]; then
        printf '%s\n' "$reply"
        exit 0
    fi
fi
# The manager protocol retains its 64-hex identity field. Use file metadata,
# not a content digest, when starting a new service session.
metadata=$("$bb" stat -c '%d %i %s %Y' "$slot/Pandory/.fs/pandory.sqxz")
set -- $metadata
[ "$#" = 4 ] || exit 1
hash=$(printf '%016x%016x%016x%016x' "$1" "$2" "$3" "$4")
# Publish by rename: an existing running RAM executable is never truncated.
for pair in 'busybox:bin/busybox' 'manager:usr/libexec/pandory-services-manager' 'bootstrap.sh:usr/libexec/pandory-services-bootstrap' 'session.sh:usr/libexec/pandory-services-session'; do
 name=${pair%%:*};source=${pair#*:}
 "$bb" cp "$root/$source" "$state/$name.new"
 "$bb" chmod 700 "$state/$name.new"
 "$bb" mv "$state/$name.new" "$state/$name"
done
exec "$state/manager" ensure "$hash" "$identity" "$slot"
PANDORY_SERVICES_CONTROL_EOF
    "$bb" sh -n /tmp/pandory-hdf-services-control.sh || return 1
    "$bb" cat > /tmp/pandory-hdf-dns-relay.sh <<'PANDORY_DNS_RELAY_EOF'
#!/bin/sh
# HDF-only RAM relay. Pins its original proc via cwd, never changes networking.
set -u
proc=${1:?};guard=${2:?};directory=${3:?};bb=${4:?};once=${5:-}
case "$guard" in ''|*[!0-9]*) exit 64;; esac
case "$directory" in /tmp/pandory-test-hdf-dns-[0-9]*) ;; *) exit 64;; esac
# Firmware/HDF processes can themselves be in a PID namespace. Use the existing
# parent filesystem's proc view when available, deriving our launching parent's
# PID in that view with shell read (an external awk would resolve self to awk).
parent_proc=$proc/1/root/../proc
if [ -r "$parent_proc/self/stat" ]; then
    IFS= read -r self_stat < "$parent_proc/self/stat" || exit 0
    fields=${self_stat##*) }
    set -- $fields
    parent_guard=$2
    case "$parent_guard" in ''|*[!0-9]*) exit 0;; esac
    if [ -r "$parent_proc/$parent_guard/stat" ]; then
        proc=$parent_proc
        guard=$parent_guard
    fi
fi
cd -P "$proc" || exit 0
started=$("$bb" awk '{print $22}' "$guard/stat" 2>/dev/null) || exit 0
[ -n "$started" ] || exit 0
write_resolver() {
    values=
    # Match the runtime's DHCP-managed aggregate, not Wi-Fi credentials/profiles.
    for item in [0-9]*/comm; do
        [ -r "$item" ] || continue
        IFS= read -r name < "$item" || continue
        case "$name" in udhcpc|wpa_supplicant|sshd|sshd-session) ;; *) continue;; esac
        base=${item%/comm}/root
        [ -r "$base/tmp/pandory-pandory1200-resolv.conf" ] || continue
        values=$("$bb" awk '$1=="nameserver" && $2 ~ /^[0-9a-fA-F:.]+$/ {print "nameserver " $2}' "$base/tmp/pandory-pandory1200-resolv.conf" 2>/dev/null)
        [ -z "$values" ] || break
    done
    if [ -z "$values" ] && [ -r /etc/resolv.conf ]; then
        values=$("$bb" awk '$1=="nameserver" && $2 ~ /^[0-9a-fA-F:.]+$/ {print "nameserver " $2}' /etc/resolv.conf 2>/dev/null)
    fi
    [ -n "$values" ] || return 0
    [ -d "$directory/data" ] || return 0
    "$bb" chmod 755 "$directory/data" || return 0
    # Atomic rename is visible through the bound directory on DHCP renewals.
    printf '%s\n' "$values" > "$directory/data/resolv.conf.new" || return 0
    "$bb" chmod 644 "$directory/data/resolv.conf.new" || return 0
    if "$bb" cmp -s "$directory/data/resolv.conf.new" "$directory/data/resolv.conf"; then
        "$bb" rm -f "$directory/data/resolv.conf.new"
    else
        "$bb" mv "$directory/data/resolv.conf.new" "$directory/data/resolv.conf"
    fi
}
if [ "$once" = --once ]; then write_resolver; exit 0; fi
while [ "$("$bb" awk '{print $22}' "$guard/stat" 2>/dev/null)" = "$started" ]; do
    write_resolver
    "$bb" sleep 1
done
cd /
# Only this relay's PID-specific private directory; no application state.
"$bb" rm -rf "$directory"
exit 0
PANDORY_DNS_RELAY_EOF
    "$bb" cat > /tmp/pandory-hdf-dns-pre <<'PANDORY_DNS_PRE_EOF'
    # Optional DNS relay: never make application startup depend on DNS.
    dns_directory=/tmp/pandory-test-hdf-dns-$$
    if "$bb" mkdir -p "$dns_directory/data" &&
       "$bb" cp "$bb" "$dns_directory/busybox" &&
       "$bb" cp /tmp/pandory-hdf-dns-relay.sh "$dns_directory/relay.sh"; then
        printf '# Waiting for DHCP resolver data\n' > "$dns_directory/data/resolv.conf"
        "$bb" chmod 644 "$dns_directory/data/resolv.conf" || true
        export PANDORY_HDF_DNS_DIRECTORY=$dns_directory
        "$dns_directory/busybox" sh "$dns_directory/relay.sh" "$proc" "$$" "$dns_directory" "$dns_directory/busybox" --once || true
        "$dns_directory/busybox" sh "$dns_directory/relay.sh" "$proc" "$$" "$dns_directory" "$dns_directory/busybox" >/tmp/pandory-hdf-dns-relay.log 2>&1 &
    else
        echo 'PANDORY_HDF_DNS_RELAY_UNAVAILABLE: continuing startup'
    fi
PANDORY_DNS_PRE_EOF
    "$bb" cat > /tmp/pandory-hdf-dns-post <<'PANDORY_DNS_POST_EOF'
# Bind only resolver data, not the service namespace or its private /tmp.
if [ -n "${PANDORY_HDF_DNS_DIRECTORY:-}" ] &&
   "$bb" mkdir -p "$root/run/pandory-network" &&
   "$bb" mount -o bind "$PANDORY_HDF_DNS_DIRECTORY/data" "$root/run/pandory-network"; then
    mounts="$root/run/pandory-network $mounts"
    "$bb" mount -o remount,bind,ro "$root/run/pandory-network" || true
    "$bb" ln -snf /run/pandory-network/resolv.conf "$root/etc/resolv.conf" || echo 'PANDORY_HDF_DNS_LINK_FAILED: continuing startup'
    echo 'PANDORY_HDF_DNS_RELAY_READY'
    if [ "${PANDORY_HDF_NAME:-}" = 'Pandory Splash Test' ]; then
        (
            set +e
            "$bb" sleep 2
            echo 'PANDORY_DNS_TEST_BEGIN'
            "$bb" chroot "$root" /bin/busybox ls -l /etc/resolv.conf
            "$bb" chroot "$root" /bin/busybox cat /etc/resolv.conf
            "$bb" chroot "$root" /bin/busybox timeout 8 /bin/busybox nslookup example.com
            echo "ROOT_NSLOOKUP_STATUS=$?"
            if [ -x "$root/usr/bin/getent" ]; then
                "$bb" chroot "$root" /usr/libexec/pandory-access user /bin/busybox timeout 8 /usr/bin/getent hosts example.com
                echo "PANDORY_GETENT_STATUS=$?"
            fi
            echo 'PANDORY_DNS_TEST_END'
        ) > "$usb/Pandory-dns-test.log" 2>&1 &
    fi
else
    echo 'PANDORY_HDF_DNS_BIND_UNAVAILABLE: continuing startup'
fi
PANDORY_DNS_POST_EOF
    "$bb" awk -v hash_line='"$bb" sha256sum "$image"' -v ensure_line='        if "$bb" sh "$root/usr/libexec/pandory-persistent-services" ensure "$root" "$slot" "$proc"; then' -v replacement_line='        if "$bb" sh /tmp/pandory-hdf-services-control.sh ensure "$root" "$slot" "$proc"; then' '
      $0 == hash_line { next }
      $0 == ensure_line { print replacement_line; next }
      $0 == "    # Isolate mount changes and process discovery from the firmware menu." {
        while ((getline line < "/tmp/pandory-hdf-dns-pre") > 0) print line
        close("/tmp/pandory-hdf-dns-pre"); pre++
      }
      { print }
      $0 == "track_mount -o bind \"$root/run/pandory-account/etc\" \"$root/etc\"" {
        while ((getline line < "/tmp/pandory-hdf-dns-post") > 0) print line
        close("/tmp/pandory-hdf-dns-post"); post++
      }
      END { if (pre != 1 || post != 1) exit 1 }
    ' "$root/usr/libexec/pandory-hdf-session" > /tmp/pandory-hdf-dns-session.sh || return 1
    "$bb" sh -n /tmp/pandory-hdf-dns-session.sh || return 1
}
if prepare_dns_session; then
    handoff_session=/tmp/pandory-hdf-dns-session.sh
else
    echo 'PANDORY_HDF_DNS_PATCH_UNAVAILABLE: continuing original startup'
fi
# The internal session now owns cleanup of the image/proc/loop.
trap - EXIT
status=0
"$bb" sh "$handoff_session" || status=$?
# A Linux session does not produce an emulator snapshot for Manhattan.
[ "$status" != 0 ] || status=1
exit "$status"

