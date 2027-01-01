#
# Makefile for a machine kernel image
#

CIRCLEHOME = third_party/circle-stdlib/libs/circle



-include $(CIRCLEHOME)/Config.mk

ifeq ($(strip $(AARCH)),64)
NEWLIBDIR = third_party/circle-stdlib/install/aarch64-none-circle
else
NEWLIBDIR = third_party/circle-stdlib/install/arm-none-circle
endif




ifeq ($(strip $(AARCH)),64)
BMC_NATIVO = 64
else ifeq ($(strip $(RASPPI)),3)
BMC_NATIVO = 64
else
BMC_NATIVO = 32
endif

APP_INCLUDES = -I"$(NEWLIBDIR)/include" -I$(STDDEF_INCPATH) \
	      -Ithird_party/circle-stdlib/include \
	      -I$(CIRCLEHOME)/include \
	      -I$(CIRCLEHOME)/addon \
	      -Ithird_party/vice-3.11/src \
	      -I$(CIRCLEHOME)/addon/fatfs

ifeq ($(MACHINE_CLASS),RASPI_PLUS4EMU)
	APP_INCLUDES += -I "third_party/plus4emu/src"
endif




APP_INCLUDES += -I.

EXTRAINCLUDE += $(APP_INCLUDES)

OBJS	= main.o kernel.o new_io.o usblog.o bmcmodem.o xum1541_glue.o \
		  viceoptions.o viceapp.o vice_network.o network_time_sync.o \
		  bmc_condivisione.o



bmc_condivisione.o: CPPFLAGS += -DBMC_SOCK_IOVEC -Ithird_party/smb/libsmb2/include \
	-Ithird_party/smb/libsmb2/include/smb2 -Ithird_party/smb/src






ifeq ($(RASPPI),5)
HDMI_SOUND = 1
endif
ifeq ($(HDMI_SOUND),1)
OBJS	+= vicesoundhdmi.o
else
OBJS	+= vicesound.o vicesoundbasedevice.o




ifneq ($(filter 3 4 5,$(RASPPI)),)
OBJS	+= vicesoundhdmi.o
endif
endif





ifneq ($(filter 3 4 5,$(RASPPI)),)
OBJS	+= vicesoundusb.o
endif







ifeq ($(BMC_NATIVO),64)
OBJS	+= fbl_native_kms.o

OBJS	+= bmc_pixfilter.o
else
OBJS	+= fbl.o crt_pi_idx.o crt_pi_rgb.o
endif









ifeq ($(BMC_NATIVO),64)
OBJS	+= kms/kms_mode.o
ifeq ($(strip $(RASPPI)),5)
OBJS	+= pi5kms/pi5_kms.o pi5kms/pi5_kms_probe.o
endif
ifeq ($(strip $(RASPPI)),4)
OBJS	+= pi4kms/pi4_kms.o pi4kms/pi4_kms_dlist.o pi4kms/pi4_kms_mode.o \
	   pi4kms/pi4_kms_probe.o pi4kms/pi4_native_kms.o
endif


ifeq ($(strip $(RASPPI)),3)
OBJS	+= pi3kms/pi3_native_kms.o

OBJS	+= pi3kms/pi3_kms_dlist.o
endif
endif










ifeq ($(BMC_NATIVO),64)
OBJS	+= v3dcrt/v3d_crt.o v3dcrt/effect_params.o v3dcrt/semantic_values.o \
	   v3dcrt/rgba8_texture_layout.o v3dcrt/output_response.o \
	   v3dcrt/shaders/shader_package.o
ifeq ($(strip $(RASPPI)),5)
OBJS	+= pi5v3d/pi5_v3d.o pi5v3d/pi5_v3d71_texture_state.o \
	   pi5v3d/pi5_v3d_shader.o \
	   pi5v3d/shaders/pi5_shader_package_adapter.o \
	   pi5v3d/shaders/shader_artifact_materializer.o
endif
ifeq ($(strip $(RASPPI)),4)
OBJS	+= pi4v3d/pi4_v3d.o pi4v3d/pi4_v3d_identity.o pi4v3d/pi4_v3d_mmu.o \
	   pi4v3d/pi4_v3d_power.o \
	   pi4v3d/pi4_v3d42_shader_package_adapter.o \
	   pi4v3d/pi4_v3d42_texture_state.o pi4v3d/pi4_v3d_render.o
endif
endif




ifeq ($(BMC_NATIVO),64)
OBJS	+= screenshot/screenshot.o screenshot/storage.o screenshot/png.o \
	   screenshot/layer_capture.o screenshot/snapshot.o \
	   third_party/miniz/miniz_tinfl.o
endif








OBJS	+= radio_flusso.o


OBJS	+= https_get.o
WIC64_LIBS = third_party/circle-stdlib/src/circle-mbedtls/libcircle-mbedtls.a \
	third_party/circle-stdlib/libs/mbedtls/library/libmbedtls.a \
	third_party/circle-stdlib/libs/mbedtls/library/libmbedx509.a \
	third_party/circle-stdlib/libs/mbedtls/library/libmbedcrypto.a
ifneq ($(MACHINE_CLASS),RASPI_PLUS4EMU)
OBJS	+= wic64/service.o
endif
ifeq ($(MACHINE_CLASS),RASPI_C64)
ifeq ($(filter -DRASPI_SCPU64,$(CPPFLAGS)),)

OBJS	+= bmc_uci_rete.o

OBJS	+= bmc_uci_http.o third_party/uci_http/http_protocol.o third_party/uci_http/multipart.o

bmc_uci_http.o: CPPFLAGS += -I third_party/uci_http/bmc -funsigned-char

OBJS	+= bmc_c64u_servizi.o
bmc_c64u_servizi.o: CPPFLAGS += -I third_party/uci_http/bmc -funsigned-char
third_party/uci_http/%.o: CFLAGS += -w -funsigned-char
OBJS	+= wic64_bmc.o wic64/engine.o wic64/policy.o wic64/reply_buffer.o wic64/persistence.o \
	   network/io/deadline.o network/io/dns_query.o network/io/tcp_endpoint.o \
	   network/io/circle_tcp_stream.o network/io/circle_tcp_stream_factory.o \
	   network/tls/client_stream.o network/tls/circle_client_factory.o network/tls/web_profile.o \
	   network/http/response_parser.o network/http/body_decoder.o network/http/url.o \
	   network/http/multipart.o network/http/client.o network/http/circle_connection.o


OBJS	+= sid_preload.o


endif
endif

ifeq ($(MACHINE_CLASS),RASPI_PLUS4EMU)
OBJS	+= plus4emulatorcore.o
else
OBJS	+= viceemulatorcore.o sidworker.o








RESIDFP_DIR = $(VICE)/lib/libresidfp
RESIDFP_OBJS = residfp/Dac.o residfp/EnvelopeGenerator.o \
	residfp/ExternalFilter.o residfp/Filter.o residfp/Filter6581.o \
	residfp/Filter8580.o residfp/FilterModelConfig.o \
	residfp/FilterModelConfig6581.o residfp/FilterModelConfig8580.o \
	residfp/Integrator6581.o residfp/Integrator8580.o residfp/OpAmp.o \
	residfp/SID.o residfp/Spline.o residfp/State.o \
	residfp/WaveformCalculator.o residfp/WaveformGenerator.o \
	residfp/resample/SincResampler.o residfp/residfp_colla.o
OBJS	+= $(RESIDFP_OBJS)
endif





ifneq ($(findstring libc64sc.a,$(VICELIBS)),)
OBJS	+= c64u_ponte.o
endif

include $(CIRCLEHOME)/Rules.mk

CFLAGS += $(APP_INCLUDES) -D $(MACHINE_CLASS)
CPPFLAGS += $(APP_INCLUDES) -D $(MACHINE_CLASS) -fno-exceptions -fno-rtti





CFLAGS += -DBMX_PI4_LEGACY_DISPLAY=$(if $(filter 4-32,$(RASPPI)-$(AARCH)),1,0)
CPPFLAGS += -DBMX_PI4_LEGACY_DISPLAY=$(if $(filter 4-32,$(RASPPI)-$(AARCH)),1,0)
CPPFLAGS += -fcheck-new


CPPFLAGS += -DBMX_SID_WORKER=1 -DBMX_SID_DIAGNOSTICS=0






fbl_native_kms.o: CPPFLAGS += -DNDEBUG


bmc_pixfilter.o: CFLAGS += -O3

ifeq ($(HDMI_SOUND),1)
CFLAGS += -DBMC64_HDMI_SOUND
CPPFLAGS += -DBMC64_HDMI_SOUND
endif



ifeq ($(HDMI_SOUND),1)
VCHIQ_LIB =
else
VCHIQ_LIB = $(CIRCLEHOME)/addon/vc4/vchiq/libvchiq.a
endif

ifeq ($(BMC_NATIVO),64)
VC4_USERLAND_LIBS =
else
VC4_USERLAND_LIBS = \
	$(CIRCLEHOME)/addon/vc4/interface/bcm_host/libbcm_host.a \
	$(CIRCLEHOME)/addon/vc4/interface/khronos/libkhrn_client.a \
	$(CIRCLEHOME)/addon/vc4/interface/vcos/libvcos.a \
	$(CIRCLEHOME)/addon/vc4/interface/vmcs_host/libvmcs_host.a
endif

FILTERED_CIRCLE_NEWLIB = libcirclenewlib-bmc64.a

$(FILTERED_CIRCLE_NEWLIB): $(NEWLIBDIR)/lib/libcirclenewlib.a
	@cp $< $@
	@$(AR) d $@ io.o

EXTRACLEAN += $(FILTERED_CIRCLE_NEWLIB)

$(TARGET).img: $(FILTERED_CIRCLE_NEWLIB)

LIBS := $(VICELIBS) \
        third_party/common/libbmc64common.a \
        third_party/smb/libbmcsmb.a \
        $(NEWLIBDIR)/lib/libm.a \
	$(NEWLIBDIR)/lib/libc.a \
	$(FILTERED_CIRCLE_NEWLIB) \
 	$(CIRCLEHOME)/addon/SDCard/libsdcard.a \
  	$(CIRCLEHOME)/lib/usb/libusb.a \
 	$(CIRCLEHOME)/lib/input/libinput.a \
 	$(CIRCLEHOME)/lib/fs/libfs.a \
  	$(CIRCLEHOME)/lib/net/libnet.a \
  	$(VCHIQ_LIB) \
	$(VC4_USERLAND_LIBS) \
  	$(CIRCLEHOME)/addon/linux/liblinuxemu.a \
	$(CIRCLEHOME)/addon/fatfs/libfatfs.a \
	$(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a \
	$(CIRCLEHOME)/addon/wlan/libwlan.a \
	$(CIRCLEHOME)/lib/sound/libsound.a \
  	$(CIRCLEHOME)/lib/sched/libsched.a \
  	$(CIRCLEHOME)/lib/libcircle.a


LIBS += $(WIC64_LIBS)



kms/%.o: kms/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

pi4kms/%.o: pi4kms/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

pi5kms/%.o: pi5kms/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

pi3kms/%.o: pi3kms/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

v3dcrt/%.o: v3dcrt/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

v3dcrt/shaders/%.o: v3dcrt/shaders/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

pi4v3d/%.o: pi4v3d/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

pi5v3d/%.o: pi5v3d/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<

pi5v3d/shaders/%.o: pi5v3d/shaders/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -I. -c -o $@ $<



screenshot/%.o: screenshot/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) -DNDEBUG -I. -c -o $@ $<

third_party/miniz/miniz_tinfl.o: third_party/miniz/miniz_tinfl.c \
		third_party/miniz/miniz.c third_party/miniz/miniz.h
	@echo "  CC    $@"
	@$(CC) $(CFLAGS) $(C_STANDARD) -DNDEBUG -Ithird_party/miniz -c -o $@ $<

EXTRACLEAN += screenshot/*.o screenshot/*.d third_party/miniz/*.o third_party/miniz/*.d






WIC64_FLAGS = -DNDEBUG -DRASPI_COMPILE -DHAVE_BMX_WIC64=1 -I. -Ithird_party/common \
	-Ithird_party/circle-stdlib/include -Ithird_party/circle-stdlib/libs/mbedtls/include \
	"-DMBEDTLS_CONFIG_FILE=<circle-mbedtls/config-circle-mbedtls.h>"

wic64/%.o: wic64/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -c -o $@ $<

network/http/%.o: network/http/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -c -o $@ $<

network/io/%.o: network/io/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -c -o $@ $<

network/tls/%.o: network/tls/%.cpp
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -c -o $@ $<

wic64/%.d: wic64/%.cpp
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -M -MG -MT $(@:.d=.o) -MT $@ -MF $@ $<

network/http/%.d: network/http/%.cpp
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -M -MG -MT $(@:.d=.o) -MT $@ -MF $@ $<

network/io/%.d: network/io/%.cpp
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -M -MG -MT $(@:.d=.o) -MT $@ -MF $@ $<

network/tls/%.d: network/tls/%.cpp
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -M -MG -MT $(@:.d=.o) -MT $@ -MF $@ $<

wic64_bmc.o: CPPFLAGS += $(WIC64_FLAGS)

wic64_bmc.d: wic64_bmc.cpp
	@$(CPP) $(CPPFLAGS) $(WIC64_FLAGS) -M -MG -MT wic64_bmc.o -MT $@ -MF $@ $<



HTTPS_FLAGS = -I. -Ithird_party/circle-stdlib/include -Ithird_party/circle-stdlib/libs/mbedtls/include \
	"-DMBEDTLS_CONFIG_FILE=<circle-mbedtls/config-circle-mbedtls.h>"
https_get.o: CPPFLAGS += $(HTTPS_FLAGS)
https_get.d: https_get.cpp
	@$(CPP) $(CPPFLAGS) $(HTTPS_FLAGS) -M -MG -MT https_get.o -MT $@ -MF $@ $<

EXTRACLEAN += wic64/*.o wic64/*.d network/http/*.o network/http/*.d network/io/*.o network/io/*.d \
	network/tls/*.o network/tls/*.d








RESIDFP_FLAGS = -std=gnu++17 -O3 -ffp-contract=off -fno-sized-deallocation \
	-DNDEBUG -DRESIDFP_SENZA_THREAD -DRESIDFP_SENZA_ECCEZIONI \
	-DRESIDFP_MASCHERA_VOCI -DRESIDFP_INVILUPPI_VISIBILI \
	-DRESIDFP_RUMORE_REGOLABILE

EXTRACLEAN += residfp/*.o residfp/*.d residfp/resample/*.o residfp/resample/*.d

residfp/residfp_colla.o: $(VICE)/sid/residfp.cc
	@mkdir -p $(@D)
	@echo "  CPP   $@"
	@$(CPP) -I"$(NEWLIBDIR)/include" $(CPPFLAGS) $(RESIDFP_FLAGS) -I$(VICE) -I$(VICE)/sid \
		-I$(VICE)/arch/shared -I$(VICE)/arch/raspi -I$(RESIDFP_DIR) -I$(RESIDFP_DIR)/src -c -o $@ $<

residfp/%.o: $(RESIDFP_DIR)/src/%.cpp
	@mkdir -p $(@D)
	@echo "  CPP   $@"
	@$(CPP) -I"$(NEWLIBDIR)/include" $(CPPFLAGS) $(RESIDFP_FLAGS) -I$(RESIDFP_DIR)/src -c -o $@ $<
