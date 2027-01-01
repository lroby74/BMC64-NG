include ../circle-stdlib/Config.mk
CIRCLE_STDLIB_HOME = ../circle-stdlib
include Config.mk

ifeq ($(BMC64_MACHINE),C64U)
CFLAGS_FOR_TARGET += -DBMC64_C64U
endif

ifeq ($(BOARD),pi0)
CFLAGS_FOR_TARGET += "-DRASPI_LITE"
endif

OBJ = crt_preset.o demo.o emux_api.o font.o gamepad_button_capture.o gamepad_menu_navigation.o joy.o kbd.o keycodes.o keymap_editor.o keyboard_matrix.o menu.o menu_text_layout.o menu_quick_access.o menu_wifi.o menu_confirm_osd.o menu_reset_osd.o menu_key_binding.o menu_gpio.o menu_keyset.o menu_switch.o menu_tape_osd.o menu_timing.o menu_usb.o overlay.o raspi_util.o text.o ui.o semaphore.o usb_gamepad_defaults.o sid_durata.o e8b.o csdb.o p4w.o modland.o archivi.o hvsc.o macchine.o

OBJ += c64u_cfg.o


OBJ += radio_mp3.o radio_json.o radio_sid.o




NIB_OBJ = bmc_nib.o nibtools/gcr.o nibtools/prot.o nibtools/fileio.o nibtools/crc.o \
	nibtools/md5.o nibtools/lz.o
OBJ += $(NIB_OBJ) bmc_nib_cartella.o
$(NIB_OBJ): CFLAGS_FOR_TARGET += -std=gnu99 -DNDEBUG -Dmode=nib_mode -I nibtools -w



LZMA_OBJ = lzma/7zArcIn.o lzma/7zBuf.o lzma/7zCrc.o lzma/7zCrcOpt.o lzma/7zDec.o lzma/7zStream.o lzma/Bcj2.o lzma/Bra.o \
	lzma/Bra86.o lzma/BraIA64.o lzma/CpuArch.o lzma/Delta.o lzma/Lzma2Dec.o lzma/LzmaDec.o lzma/LzmaEnc.o lzma/LzFind.o \
	lzma/LzFindOpt.o
OBJ += zipsd.o $(LZMA_OBJ)
$(LZMA_OBJ): CFLAGS_FOR_TARGET += -DZ7_ST -w
zipsd.o: CFLAGS_FOR_TARGET += -DZ7_ST



NEWLIB_ARCH ?= arm-none-circle

INCLUDES = -I $(CIRCLE_STDLIB_HOME)/install/$(NEWLIB_ARCH)/include \
	-I $(CIRCLE_STDLIB_HOME)/include \
	-I $(CIRCLE_STDLIB_HOME)/libs/circle/include \
	-I $(CIRCLE_STDLIB_HOME)/libs/circle/addon \
	-I $(CIRCLE_STDLIB_HOME)/libs/circle/addon/fatfs

all: libbmc64common.a

%.o : %.cpp
	$(CXX_FOR_TARGET) $(INCLUDES) -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET) $(CPPFLAGS_FOR_TARGET)

%.o : %.c
	$(CC_FOR_TARGET) $(INCLUDES) -c -O2 -o $@ $< $(CFLAGS_FOR_TARGET)

libbmc64common.a: $(OBJ)
	$(AR_FOR_TARGET) cr libbmc64common.a $(OBJ)
	$(RANLIB_FOR_TARGET) libbmc64common.a

clean:
	rm -rf *.o *.a nibtools/*.o lzma/*.o
