#!/bin/sh
# run060.sh <game.cfg> - demo na 68060: 64-bit Amiberry 8 (JIT) z obrazem na /dev/fb0
U=$(cd "$(dirname "$0")" && pwd)
D=/tmp/run060
# Test wydajnosci: gdy jest 060/test.txt (linie "nazwa|opcje"), kazde uruchomienie bierze
# kolejny wariant i pisze osobny log amiberry060_<nazwa>.log
VAR=; VN=
if [ -r "$U/060/test.txt" ]; then
    N=$(cat "$U/060/test.n" 2>/dev/null); N=${N:-0}
    C=$(grep -c '|' "$U/060/test.txt")
    if [ "$C" -gt 0 ]; then
        LINE=$(grep '|' "$U/060/test.txt" | sed -n "$((N % C + 1))p")
        echo $((N + 1)) > "$U/060/test.n"
        VN=_${LINE%%|*}; VAR=$(echo "${LINE#*|}" | tr ' ' '\n')
    fi
fi
exec >"$U/amiberry060$VN.log" 2>&1
[ -n "$VN" ] && echo "[wariant] ${VN#_}" $VAR
HDF=$(grep '^hardfile2=' "$1" | tail -n 1)
FS=$(grep '^filesystem2=' "$1") # demo z .lha: katalog startowy + archiwum zamiast HDF
[ -n "$HDF$FS" ] || { echo "brak hardfile2 w $1"; exit 2; }
# kazdy tytul ma wlasny log (klatki/s, temperatura) w 060/log_<nazwa>.log
if [ -z "$VN" ]; then
    if [ -n "$HDF" ]; then N=${HDF#*:}; N=${N%%,*}
    else N=$(readlink "$(echo "$FS" | sed -n 's/^filesystem2=ro,DH1:Demo:\(.*\),0$/\1/p')"); fi
    N=${N##*/}; N=${N%.*}
    [ -n "$N" ] && mkdir -p "$U/060" && exec >"$U/060/log_$N.log" 2>&1
fi
# ntsc z configu tytulu; wybory z edytora karuzeli w pliku $2 (bez CPU/dyskow/Kickstartu)
NTSC=$(grep '^ntsc=' "$1" | tail -n 1)
EXTRA=$([ -r "$2" ] && grep -vE '^(cpu_model|fpu_model|cpu_compatible|kickstart|hardfile2)' "$2")
# Obraz emulatora: odchudzony pod THEA1200 (PGO), a z plikiem stary060.on - poprzedni
IMG=thea_amiberry8_thea.sqxz; M=/tmp/a8thea2
if [ -f "$U/stary060.on" ] || [ ! -f "$U/$IMG" ]; then IMG=thea_amiberry8_a53.sqxz; M=/tmp/a8root; fi
echo "[060] obraz: $IMG"
mkdir -p "$M" "$D"
# po wyjeciu i wlozeniu pendrive'a stary montaz obrazu daje "Input/output error" - zawsze montuj od nowa
umount -l "$M" 2>/dev/null
if [ ! -x "$M/bin/amiberry" ]; then
    mount -t squashfs -o loop,ro "$U/$IMG" "$M" 2>/dev/null || {
        L=$(losetup -f); losetup -r "$L" "$U/$IMG" && mount -t squashfs -o ro "$L" "$M"; }
fi
[ -x "$M/bin/amiberry" ] || { echo "nie moge zamontowac $IMG"; exit 3; }
cp -f "$U/lib_aarch64/libthea_fb060.so" "$D/" || exit 4
K=/usr/share/amiberry/kickstarts
[ -r "$K/kick40068.A1200" ] || K="$U/../THEA1200/Kickstarts"
# Demo do RAM: na starcie czyta najwiecej, a pendrive przycina emulacje (tylko male HDF;
# zapisy dema na dysk po wyjsciu przepadaja)
rm -f "$D/demo.hdf" "$D/demo.lha"
if [ -z "$HDF" ]; then
    L=$(echo "$FS" | sed -n 's/^filesystem2=ro,DH1:Demo:\(.*\),0$/\1/p')
    if [ -n "$L" ] && cp -L "$L" "$D/demo.lha"; then
        FS=$(echo "$FS" | sed "s|DH1:Demo:$L,|DH1:Demo:$D/demo.lha,|"); echo "[ram] $L wczytane do RAM"
    fi
    HDF=$FS
fi
P=${HDF#*:}; P=${P%%,*}
if [ -f "$P" ] && [ "$(wc -c < "$P")" -le 67108864 ] && cp "$P" "$D/demo.hdf"; then
    HDF=${HDF%%"$P"*}$D/demo.hdf${HDF#*"$P"}
    echo "[ram] $P wczytane do RAM"
fi
# HDF z samym demem (bez 68060.library), np. TBL: dysk startowy z SetPatch i bibliotekami z 060/,
# a startup-sequence z obrazu wykonuje sie po nich (Execute z boot-data.zip paczki WHDLoad)
P=${HDF#*:}; P=${P%%,*}
Z="$U/../THEA1200/whdboot/boot-data.zip"
case "$HDF" in hardfile2=*)
    if [ -r "$P" ] && [ "$(wc -c < "$P")" -le 67108864 ] && [ -r "$Z" ] && [ -r "$U/060/SetPatch" ] && [ -r "$U/060/68060.library" ] && [ -r "$U/060/mmu.library" ] &&
       [ "$(head -c 4 "$P")" != RDSK ] && ! grep -qi '68060\.library' "$P"; then
        B="$D/boot"; rm -rf "$B"; mkdir -p "$B/C" "$B/Libs" "$B/S" "$B/T"
        cp "$U/060/SetPatch" "$B/C/"; cp "$U/060/68060.library" "$U/060/mmu.library" "$B/Libs/"
        # polecenia i biblioteki z obrazu dema dalej widoczne (Assign ADD)
        # HBUnprot (zrodlo: hbunprot.s): pliki z obrazu dostaja z powrotem prawo odczytu
        printf '\000\000\003\363\000\000\000\000\000\000\000\001\000\000\000\000\000\000\000\000\000\000\000\054\000\000\003\351\000\000\000\054\110\347\077\076\054\170\000\004\103\372\000\222\160\044\116\256\375\330\112\200\147\000\000\176\054\100\101\372\000\214\042\010\164\376\116\256\377\254\056\000\147\000\000\140\162\002\164\000\116\256\377\034\046\100\112\200\147\000\000\112\050\116\042\007\116\256\377\202\054\000\042\007\044\013\116\256\377\232\112\200\147\000\000\044\042\007\044\013\116\256\377\224\112\200\147\000\000\026\101\353\000\010\042\010\164\360\304\253\000\164\116\256\377\106\140\000\377\340\042\006\116\256\377\202\162\002\044\013\116\256\377\026\042\007\116\256\377\246\042\116\054\170\000\004\116\256\376\142\114\337\174\374\160\000\116\165\144\157\163\056\154\151\142\162\141\162\171\000\104\110\061\072\000\000\000\000\000\000\003\362' > "$B/C/HBUnprot"
        # Execute potrzebuje T: na pliki tymczasowe
        { printf 'FailAt 21\nC:SetPatch QUIET\nC:HBUnprot\nDH2:C/Assign T: DH0:T\n'
          for a in C Libs S Devs; do printf 'IF EXISTS DH1:%s\n DH2:C/Assign %s: DH1:%s ADD\nEndIF\n' $a $a $a; done
          printf 'CD DH1:\nDH2:C/Execute DH1:S/Startup-Sequence\n'; } > "$B/S/Startup-Sequence"
        HDF="filesystem2=rw,DH0:HBOOT:$B,10
$(echo "$HDF" | sed 's/,DH0:/,DH1:/')
filesystem2=ro,DH2:Sys:$Z,-2"
        echo "[060] obraz bez bibliotek 060 - dokladam SetPatch i 68060.library"
    fi ;;
esac

cat > "$D/060.uae" <<CFG
kickstart_rom_file=$K/kick40068.A1200
chipset=aga
chipset_compatible=A1200
cpu_model=68060
fpu_model=68060
cpu_24bit_addressing=false
cpu_compatible=false
cycle_exact=false
cpu_speed=max
cpu_no_unimplemented=true
fpu_no_unimplemented=true
cachesize=16384
compfpu=true
chipmem_size=4
fastmem_size=8
z3mem_size=128
immediate_blits=true
fast_copper=true
cpu_threaded=false
use_gui=no
sound_output=normal
sound_max_buff=8192
joyport0=mouse
joyport1=joy0
joyport1mode=djoy
amiberry.joyport_allow_quit=true
$HDF
$NTSC
$EXTRA
$VAR
CFG
export HOME="$D" XDG_CONFIG_HOME="$D" XDG_RUNTIME_DIR="$D"
export SDL_VIDEO_DRIVER=dummy SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software
export SDL_AUDIO_DRIVER=alsa SDL_AUDIODRIVER=alsa
export SDL_GAMECONTROLLERCONFIG="03000000591c00002400000010010000,THEGamepad,a:b2,b:b1,x:b3,y:b0,back:b8,start:b9,leftshoulder:b4,rightshoulder:b5,leftx:a0,lefty:a1,platform:Linux,"
uname -a
C=/sys/devices/system/cpu/cpu0/cpufreq
echo "[cpu] dostepne: $(cat $C/scaling_available_frequencies 2>/dev/null) rdzenie: $(cat /sys/devices/system/cpu/online 2>/dev/null)"
OLDF=$(cat $C/scaling_max_freq 2>/dev/null)
# 060 zawsze z turbo 1800 MHz (straznik ponizej pilnuje 80 C); plik 060/turbo.off wylacza
[ -f "$U/060/turbo.off" ] || echo 1800000 > $C/scaling_max_freq 2>/dev/null
MAXF=$(cat $C/scaling_max_freq 2>/dev/null)
( while :; do
    # straznik temperatury: od 80 C bez turbo, od 74 C w dol turbo wraca
    T=$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null); [ "${T:-0}" -gt 1000 ] && T=$((T / 1000))
    if [ "${T:-0}" -ge 80 ]; then echo 1488000 > $C/scaling_max_freq 2>/dev/null
    elif [ "${T:-0}" -gt 0 ] && [ "$T" -le 74 ] && [ -n "$MAXF" ]; then echo $MAXF > $C/scaling_max_freq 2>/dev/null; fi
    echo "[cpu] $(cat $C/scaling_cur_freq 2>/dev/null) kHz, $(cat $C/scaling_governor 2>/dev/null), temp $(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null)"
    sleep 5
  done ) &
MON=$!
PRE=$D/libthea_fb060.so
# nowszy glibc w obrazie: arc4random bez getrandom (jadro 3.10)
[ -f "$M/lib64/libthea_rand.so" ] && PRE="$PRE $M/lib64/libthea_rand.so"
"$M/lib64/ld-linux-aarch64.so.1" --library-path "$M/lib64" --preload "$PRE" \
    "$M/bin/amiberry" --log -G -f "$D/060.uae" &
EMU=$!
# pomiar: co 5 s czas CPU kazdego watku (takty, narastajaco) i rdzen, na ktorym siedzi
( while kill -0 "$EMU" 2>/dev/null; do
    sleep 5
    for t in /proc/"$EMU"/task/*; do
        read -r line < "$t/stat" 2>/dev/null || continue
        name=${line#*(}; name=${name%)*}
        set -- ${line##*) }
        [ $((${12} + ${13})) -gt 50 ] && echo "[th] ${t##*/} '$name' rdzen ${37} takty $((${12} + ${13}))"
    done
  done ) &
TH=$!
wait "$EMU"
rc=$?
kill "$MON" "$TH" 2>/dev/null
[ -n "$OLDF" ] && echo "$OLDF" > $C/scaling_max_freq 2>/dev/null
umount -l "$M" 2>/dev/null # nie trzymaj pendrive'a
rm -f "$D/demo.hdf" "$D/demo.lha"
echo "rc=$rc"
free -m
dmesg | tail -n 15
exit $rc
