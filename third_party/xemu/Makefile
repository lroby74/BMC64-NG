#
# The MEGA65 of BMC64-NG.
#
#   src/        the files of Xemu (https://github.com/lgblgblgb/xemu) this kernel
#               uses, with the changes for BMC64-NG: see README.md
#   inc/        the headers of SDL2, for the types only, and the configuration of
#               Xemu for bare metal
#   glue/       what SDL2, the operating system and the front end of Xemu do on a
#               PC, on top of BMC64-NG
#   main.c      the front end: menu, status bar, video, sound, keyboard
#   *.cpp       the IEC bus with the drives of plus4emu, and the reSID of VICE
#
# make_machines.sh runs this Makefile, after make_all.sh has built circle-stdlib,
# plus4emu and VICE for the board, and then Makefile-Mega65 of the main folder.
#

include ../circle-stdlib/Config.mk

NEWLIB_ARCH ?= aarch64-none-circle
VICE ?= ../vice-3.11
CROSS ?= aarch64-none-elf-

all: libxmega65.a main.o m65_iec.o m65_xum.o opencbm_xum1541.o m65_resid.o libresid_m65.a

# ---- the engine of Xemu and the glue

XTARGET = configdb mega65 sdcard hypervisor memory_mapper io_mapper vic4 vic4_palette input_devices memcontent \
	fat32 sdcontent audio65 inject dma65 rom hdos cart matrix_mode
XCOMMON = emutools cpu65 cia6526 emutools_hid f011_core c64_kbd_mapping emutools_config emutools_files d81access \
	basic_text opl3 compressed_disk_image cpu65_disasm
XGLUE = $(basename $(notdir $(wildcard glue/*.c)))
XOBJS = $(addprefix obj/,$(addsuffix .o,$(sort $(XTARGET) $(XCOMMON) $(XGLUE))))

XINC = -Iinc -Iinc/SDL2 -I../circle-stdlib/install/$(NEWLIB_ARCH)/include -I../circle-stdlib/libs/circle/addon \
	-I../circle-stdlib/libs/circle/include -Isrc/targets/mega65 -Isrc -include inc/config-circle.h
XFLAGS = -D_GNU_SOURCE -Dbase64_encode=xemu_base64_encode $(ARCH) -D__circle__ $(filter -DRASPPI=%,$(CFLAGS_FOR_TARGET)) \
	-O2 -Wno-parentheses -fsigned-char -ffunction-sections -fdata-sections

# symbols.txt: the calls of an object that go to the glue instead of the function
# they name (object, symbol, new symbol).
define rename_symbols
@s=`awk -v o=$(basename $(notdir $@)) '$$1 == o {printf " --redefine-sym %s=%s", $$2, $$3}' symbols.txt`; \
	if [ -n "$$s" ]; then $(CROSS)objcopy $$s $@ || { rm -f $@; exit 1; }; fi
endef

define compile_x
@mkdir -p obj
$(CROSS)gcc $(XFLAGS) $(XINC) -Dmain=xemu_mega65_main -c -o $@ $<
$(rename_symbols)
endef

libxmega65.a: $(XOBJS)
	rm -f $@
	$(CROSS)ar cr $@ $(XOBJS)
	$(CROSS)ranlib $@

$(XOBJS): inc/cdate-bmc.h symbols.txt

inc/cdate-bmc.h:
	echo "#define XEMU_CDATE_BMC \"`date +%Y%m%d%H%M%S`\"" > $@

obj/%.o: src/targets/mega65/%.c
	$(compile_x)

obj/%.o: src/xemu/%.c
	$(compile_x)

obj/%.o: glue/%.c
	$(compile_x)

# ---- the front end

main.o: main.c
	$(CC_FOR_TARGET) -I../plus4emu -I$(VICE)/src/arch/raspi -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET)

P4INC = -I ../circle-stdlib/install/$(NEWLIB_ARCH)/include -I ../circle-stdlib/include -I ../circle-stdlib/libs/circle/include \
	-I ../circle-stdlib/libs/circle/addon -I ../circle-stdlib/libs/circle/addon/fatfs -I ../plus4emu/src -I ../plus4emu

m65_iec.o: m65_iec.cpp
	$(CXX_FOR_TARGET) $(P4INC) -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET) $(CPPFLAGS_FOR_TARGET)

# ---- the real drives on the XUM1541: the driver of the VICE kernels, with the
# fast sectors of the 1581, its files and its messages through m65_xum.c

CIRCINC = -I../common -I../circle-stdlib/install/$(NEWLIB_ARCH)/include -I../circle-stdlib/include \
	-I../circle-stdlib/libs/circle/include -I../circle-stdlib/libs/circle/addon -I../circle-stdlib/libs/circle/addon/fatfs
VICEINC = -I$(VICE)/src/arch/raspi -I$(VICE)/src -I$(VICE)/src/arch/systemheaderoverride -DNDEBUG -I$(VICE)/src/arch/raspi \
	-I$(VICE)/src/arch/shared -I$(VICE)/src/arch -I$(VICE)/src -I$(VICE)/src/crtc -I$(VICE)/src/drive -I$(VICE)/src/joyport \
	-I$(VICE)/src/lib -I$(VICE)/src/lib/p64 -I$(VICE)/src/raster -I$(VICE)/src/rs232drv -I$(VICE)/src/sid -I$(VICE)/src/vdc \
	-I$(VICE)/src/c64 -I$(VICE)/src/c64dtv -I$(VICE)/src/c128 -I$(VICE)/src/cbm2 -I$(VICE)/src/pet -I$(VICE)/src/plus4 \
	-I$(VICE)/src/scpu64 -I$(VICE)/src/vic20 -I$(VICE)/src/samplerdrv -I$(VICE)/src/c64/cart -I$(VICE)/src/imagecontents \
	-I$(VICE)/src/monitor -I$(VICE)/src/tapeport -I$(VICE)/src/core/rtc -I$(VICE)/src/hvsc -I$(VICE)/src/datasette \
	-I$(VICE)/src/vdrive -I$(VICE)/src/diskimage -I$(VICE)/src/fsdevice -I$(VICE)/src/vicii -I$(VICE)/src/vic20/cart \
	-I$(VICE)/src/plus4/cart -I$(VICE)/src/userport

opencbm_xum1541.o: $(VICE)/src/arch/raspi/opencbm_xum1541.c symbols.txt
	$(CC_FOR_TARGET) -DHAVE_CONFIG_H -DBMC64_SETTORI_1581 $(VICEINC) -O3 $(CIRCINC) -O3 -fno-exceptions $(ARCH) -ffreestanding -nostdlib -c -o $@ $<
	$(rename_symbols)

m65_xum.o: m65_xum.c
	$(CC_FOR_TARGET) -I$(VICE)/src/arch/raspi -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET)

# ---- the SIDs with the reSID of VICE; its messages go through the glue

m65_resid.o: m65_resid.cpp
	$(CXX_FOR_TARGET) -I$(VICE)/src $(P4INC) -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET) $(CPPFLAGS_FOR_TARGET)

libresid_m65.a: $(VICE)/src/resid/libresid.a
	$(CROSS)objcopy --redefine-sym printf=bmc_m65_357_printf $< $@

clean:
	rm -rf obj
	rm -f *.o *.a inc/cdate-bmc.h

.PHONY: all clean
