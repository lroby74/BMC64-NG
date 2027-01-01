#!/bin/bash
#
# Links the BMC64-NG kernels for one 64-bit board: the VICE machines (C64SC,
# C64, C64DTV, C128, VIC20, Plus4, PET; the Pi 3 has no C64SC) and the Plus4Emu one.
#
#   ./make_machines.sh pi3-64     Raspberry Pi 3 (3 B, 3 B+ and 3 A+)
#   ./make_machines.sh pi4-64     Raspberry Pi 4 and 400
#   ./make_machines.sh pi5        Raspberry Pi 5 and 500
#
# Run ./make_all.sh <board> first. The kernels are left in the repository root
# as kernel8-rpi3.img.<machine> (pi3-64, built in build/pi3-64/tree),
# kernel8-rpi4.img.<machine> (pi4-64) or kernel_2712.img.<machine> (pi5);
# BUILDING.md has the names they get on the microSD card.

SRC_DIR=$(cd "$(dirname "$0")" && pwd)
cd "$SRC_DIR" || exit 1

BOARD=$1

case "$BOARD" in
pi3-64)
   KERNEL=kernel8.img
   OUT=kernel8-rpi3.img
   RASPBERRYPI=3
   MACHINES="C64:c64 C64DTV:c64dtv C128:c128 VIC20:vic20 Plus4:plus4 PET:pet Plus4Emu:plus4emu"
   ;;
pi4-64)
   KERNEL=kernel8-rpi4.img
   OUT=$KERNEL
   RASPBERRYPI=4
   MACHINES="C64SC:c64sc C64:c64 C64DTV:c64dtv C128:c128 VIC20:vic20 Plus4:plus4 PET:pet Plus4Emu:plus4emu Mega65:mega65 C64U:c64u"
   ;;
pi5)
   KERNEL=kernel_2712.img
   OUT=$KERNEL
   RASPBERRYPI=5
   MACHINES="C64SC:c64sc C64:c64 C64DTV:c64dtv C128:c128 VIC20:vic20 Plus4:plus4 PET:pet Plus4Emu:plus4emu Mega65:mega65 C64U:c64u"
   ;;
pi0|pi2|pi3|pi4)
   echo "$BOARD is a 32-bit target of the original BMC64: it cannot be built from this" >&2
   echo "repository. BMC64-NG builds pi3-64 (Pi 3), pi4-64 (Pi 4, 400) and pi5 (Pi 5, 500)." >&2
   exit 1
   ;;
*)
   echo "Need arg [pi3-64|pi4-64|pi5]" >&2
   exit 1
   ;;
esac

# The Pi 3 kernels are linked in the tree that make_all.sh pi3-64 prepared, and
# copied back here.
if [ "$BOARD" = "pi3-64" ] && [ ! -f "$SRC_DIR/.pi3-tree" ]
then
   if [ ! -f "$SRC_DIR/build/pi3-64/tree/.pi3-tree" ]
   then
      echo "Run ./make_all.sh pi3-64 first: build/pi3-64/tree is missing." >&2
      exit 1
   fi
   "$SRC_DIR/build/pi3-64/tree/make_machines.sh" pi3-64 || exit 1
   cp "$SRC_DIR/build/pi3-64/tree/"kernel8-rpi3.img.* "$SRC_DIR/" || exit 1
   echo
   echo "Kernels built for pi3-64, copied to the repository root:"
   ls -l "$SRC_DIR/"kernel8-rpi3.img.*
   exit 0
fi

if ! source "$SRC_DIR/get_gnu_toolchain64.sh"
then
   echo "AArch64 Arm GNU Toolchain setup failed." >&2
   exit 1
fi

# make_all.sh must have been run, for this very board
if [ "$(cat "$SRC_DIR/build/logs/board-built" 2>/dev/null)" != "$BOARD" ] ||
   ! grep -q -E -- "-DRASPPI=$RASPBERRYPI"'( |$)' third_party/circle-stdlib/Config.mk
then
   echo "Run ./make_all.sh $BOARD first: the libraries are not built for $BOARD." >&2
   exit 1
fi

# Objects built for the other board must not be linked into these kernels.
# The "make clean" below removes only the root objects and the EXTRACLEAN list
# of the Makefile, not the subdirectories (v3dcrt, pi4v3d, pi5v3d, kms, pi4kms,
# pi5kms): they do not depend on the machine, so they go once, here.
find . \( -path ./third_party -o -path ./.git \) -prune -o -type f \( -name '*.o' -o -name '*.d' \) -exec rm -f {} +

cd third_party/common || exit 1
make clean
if ! BOARD=$BOARD make
then
   echo "Build failed for third_party/common" >&2
   exit 1
fi
cd ../..

for m in $MACHINES
do
   P1=`echo $m | sed 's/:.*$//'`
   P2=`echo $m | sed 's/^.*://'`
   MK=Makefile-$P1
   echo "Building $P1 -> ${OUT}.$P2"
   case "$P1" in
   Mega65)
      # the engine of the MEGA65 (third_party/xemu/README.md)
      if ! (cd third_party/xemu && make clean && make)
      then
         echo "Build failed for third_party/xemu" >&2
         exit 1
      fi
      ;;
   C64U)
      # the C64 Ultimate is the C64SC kernel with its own menu
      MK=Makefile-C64SC
      if ! (cd third_party/common && make clean && BOARD=$BOARD BMC64_MACHINE=C64U make)
      then
         echo "Build failed for third_party/common (C64 Ultimate)" >&2
         exit 1
      fi
      ;;
   esac
   if ! make clean
   then
      echo "make clean failed" >&2
      exit 1
   fi

   rm -f "$KERNEL"
   if [ "$BOARD" = "pi3-64" ]
   then
      BOARD_MAKE=
   else
      BOARD_MAKE=$BOARD
   fi
   if ! BOARD=$BOARD_MAKE make -f $MK
   then
      echo "Build failed for $P1" >&2
      exit 1
   fi

   if [ ! -f "$KERNEL" ]
   then
      echo "Expected output $KERNEL was not created for $P1" >&2
      exit 1
   fi

   if ! cp "$KERNEL" "${OUT}.$P2"
   then
      echo "Copy failed for ${OUT}.$P2" >&2
      exit 1
   fi
done

echo
echo "Kernels built for $BOARD:"
ls -l "$OUT".*
