/* src/config.h.  Generated from config.h.in by configure.  */
/* src/config.h.in.  Generated from configure.ac by autoheader.  */

/* Define if building universal (internal helper macro) */
/* #undef AC_APPLE_UNIVERSAL_BUILD */

/* Are we compiling for either BeOS or Haiku? */
/* #undef BEOS_COMPILE */

/* Are we compiling for *BSD? */
/* #undef BSD_COMPILE */

/* Flags passed to configure */
#define CONFIGURE_FLAGS "--host=aarch64-none-elf --enable-raspiui --without-zlib --without-libcurl --without-png --without-gif --without-vorbis --without-flac --without-mpg123 --without-lame --without-portaudio --without-oss --without-alsa --without-pulse --without-libieee1284 --without-unzip --disable-ethernet --disable-realdevice --disable-ipv6 --disable-catweasel --disable-hardsid --disable-parsid --disable-rs232 --disable-midi --disable-hidmgr --disable-sdl1ui --disable-sdl2ui --disable-gtk3ui --disable-html --disable-pdf --disable-hwscale"

/* Enable plain darwin compilation */
/* #undef DARWIN_COMPILE */

/* Are we compiling for DragonFly BSD? */
/* #undef DRAGONFLYBSD_COMPILE */

/* Use the 65xx cpu history feature. */





/* #undef FEATURE_CPUMEMHISTORY */

/* Are we compiling for FreeBSD? */
/* #undef FREEBSD_COMPILE */

/* Are we compiling for Haiku? */
/* #undef HAIKU_COMPILE */

/* Enable emulation for USB joysticks. */
/* #undef HAS_USB_JOYSTICK */

/* Define to 1 if you have the 'accept' function. */
/* #undef HAVE_ACCEPT */

/* Define to 1 if you have the <alloca.h> header file. */
#define HAVE_ALLOCA_H 1

/* Define to 1 if you have the <alsa/asoundlib.h> header file. */
/* #undef HAVE_ALSA_ASOUNDLIB_H */

/* Define to 1 if you have the <arpa/inet.h> header file. */
/* #undef HAVE_ARPA_INET_H */

/* Define to 1 if you have the 'atexit' function. */
/* #undef HAVE_ATEXIT */

/* Enable AudioUnit support. */
/* #undef HAVE_AUDIO_UNIT */

/* Define to 1 if you have the 'bind' function. */
/* #undef HAVE_BIND */

/* Use backtrace facility of libC or libexecinfo */
/* #undef HAVE_BT_SYMBOLS */

/* Define to 1 if you have the <ByteOrder.h> header file. */
/* #undef HAVE_BYTEORDER_H */

/* Support for POSIX capabilities. */
/* #undef HAVE_CAPABILITIES */

/* Support for Catweasel MKIII. */
/* #undef HAVE_CATWEASELMKIII */

/* Define to 1 if you have the <commctrl.h> header file. */
/* #undef HAVE_COMMCTRL_H */

/* Define to 1 if you have the 'connect' function. */
/* #undef HAVE_CONNECT */

/* Define to 1 if you have the <CoreServices/CoreServices.h> header file. */
/* #undef HAVE_CORESERVICES_CORESERVICES_H */

/* Define to 1 if you have the <CoreVideo/CVHostTime.h> header file. */
/* #undef HAVE_COREVIDEO_CVHOSTTIME_H */

/* Define to 1 if you have the <cwsid.h> header file. */
/* #undef HAVE_CWSID_H */

/* define if the compiler supports basic C++11 syntax */
#define HAVE_CXX11 1

/* Add GTK3 UI debugging code. */
/* #undef HAVE_DEBUG_GTK3UI */

/* Enable threading debug support */
/* #undef HAVE_DEBUG_THREADS */

/* Define to 1 if you have the declaration of 'sys_siglist', and to 0 if you
   don't. */
#define HAVE_DECL_SYS_SIGLIST 0

/* Define to 1 if you have the <dev/ppbus/ppbconf.h> header file. */
/* #undef HAVE_DEV_PPBUS_PPBCONF_H */

/* Define to 1 if you have the <dev/ppbus/ppi.h> header file. */
/* #undef HAVE_DEV_PPBUS_PPI_H */

/* Use DirectInput joystick driver */
/* #undef HAVE_DINPUT */

/* dinput8.lib or libdinput8.a are present */
/* #undef HAVE_DINPUT_LIB */

/* Define to 1 if you have the <direct.h> header file. */
/* #undef HAVE_DIRECT_H */

/* Define to 1 if you have the <dirent.h> header file, and it defines 'DIR'.
   */
#define HAVE_DIRENT_H 1

/* Define to 1 if you have the 'dirname' function. */
/* #undef HAVE_DIRNAME */

/* Define to 1 if you have the <dir.h> header file. */
/* #undef HAVE_DIR_H */

/* dsound.lib or libdsound.a are present */
/* #undef HAVE_DSOUND_LIB */

/* Support for dynamic library loading. */
/* #undef HAVE_DYNLIB_SUPPORT */

/* Define to 1 if you have the <errno.h> header file. */
#define HAVE_ERRNO_H 1

/* Define to 1 if you have the <execinfo.h> header file. */
/* #undef HAVE_EXECINFO_H */

/* Enable experimental devices emulation. */
/* #undef HAVE_EXPERIMENTAL_DEVICES */

/* External linking for lame libs */
/* #undef HAVE_EXTERNAL_LAME */

/* This version provides FastSID support. */
/* #undef HAVE_FASTSID */

/* Define to 1 if you have the <fcntl.h> header file. */
#define HAVE_FCNTL_H 1

/* Define to 1 if you have the <FLAC/stream_decoder.h> header file. */
/* #undef HAVE_FLAC_STREAM_DECODER_H */

/* Use fontconfig for custom fonts. */
/* #undef HAVE_FONTCONFIG */

/* Define to 1 if you have the 'fork' function. */
/* #undef HAVE_FORK */

/* Support for FreeBSD par port device file. */
/* #undef HAVE_FREEBSD_PARPORT_HEADERS */

/* Define to 1 if you have the 'fseeko' function. */
/* #undef HAVE_FSEEKO */

/* Define to 1 if you have the 'ftello' function. */
/* #undef HAVE_FTELLO */

/* Define to 1 if you have the 'getcwd' function. */
/* #undef HAVE_GETCWD */

/* Define to 1 if you have the 'getdtablesize' function. */
/* #undef HAVE_GETDTABLESIZE */

/* Define to 1 if you have the 'gethostbyname' function. */
/* #undef HAVE_GETHOSTBYNAME */

/* Define if gethostbyname2 can be used */
/* #undef HAVE_GETHOSTBYNAME2 */

/* Define if getipnodebyname can be used */
/* #undef HAVE_GETIPNODEBYNAME */

/* Define to 1 if you have the 'getpwuid' function. */
/* #undef HAVE_GETPWUID */

/* Define to 1 if you have the 'getrlimit' function. */
/* #undef HAVE_GETRLIMIT */

/* Define to 1 if you have the 'gettimeofday' function. */
/* #undef HAVE_GETTIMEOFDAY */

/* Can we use the GIF or UNGIF library? */
/* #undef HAVE_GIF */

/* Define to 1 if you have the <glob.h> header file. */
/* #undef HAVE_GLOB_H */

/* Support for HardSID. */
/* #undef HAVE_HARDSID */

/* Define to 1 if you have the 'htonl' function. */
/* #undef HAVE_HTONL */

/* Define to 1 if you have the 'htons' function. */
/* #undef HAVE_HTONS */

/* Enable arbitrary window scaling */
/* #undef HAVE_HWSCALE */

/* Define to 1 if you have the 'i386_set_ioperm' function. */
/* #undef HAVE_I386_SET_IOPERM */

/* Define to 1 if you have the <ieee1284.h> header file. */
/* #undef HAVE_IEEE1284_H */

/* Define to 1 if you have the 'inb' function. */
/* #undef HAVE_INB */

/* Define to 1 if you have the 'inbv' function. */
/* #undef HAVE_INBV */

/* Define to 1 if you have the 'inb_p' function. */
/* #undef HAVE_INB_P */

/* Define to 1 if you have the <inttypes.h> header file. */
#define HAVE_INTTYPES_H 1

/* Define if the in_addr_t type is present. */
/* #undef HAVE_IN_ADDR_T */

/* Define to 1 if you have the 'ioperm' function. */
/* #undef HAVE_IOPERM */

/* Define to 1 if you have the <io.h> header file. */
/* #undef HAVE_IO_H */

/* Define if ipv6 can be used */
/* #undef HAVE_IPV6 */

/* Define to 1 if you have the 'amd64' library (-lamd64). */
/* #undef HAVE_LIBAMD64 */

/* Define to 1 if you have the 'bsd' library (-lbsd). */
/* #undef HAVE_LIBBSD */

/* libcurl support */
/* #undef HAVE_LIBCURL */


#define HAVE_BMX_WIC64 1

/* Define to 1 if you have the 'FLAC' library (-lFLAC). */
/* #undef HAVE_LIBFLAC */

/* Define to 1 if you have the <libgen.h> header file. */
#define HAVE_LIBGEN_H 1

/* Define to 1 if you have the 'iconv' library (-liconv). */
/* #undef HAVE_LIBICONV */

/* Define to 1 if you have the 'ieee1284' library (-lieee1284). */
/* #undef HAVE_LIBIEEE1284 */

/* Define to 1 if you have the 'm' library (-lm). */
/* #undef HAVE_LIBM */

/* Support for libnet library */
/* #undef HAVE_LIBNET */

/* Define to 1 if you have the 'ogg' library (-logg). */
/* #undef HAVE_LIBOGG */

/* Define to 1 if you have the 'ossaudio' library (-lossaudio). */
/* #undef HAVE_LIBOSSAUDIO */

/* Define to 1 if you have the 'pciutils' library. */
/* #undef HAVE_LIBPCI */

/* Define to 1 if you have the 'posix' library (-lposix). */
/* #undef HAVE_LIBPOSIX */

/* Define to 1 if you have the <libusbhid.h> header file. */
/* #undef HAVE_LIBUSBHID_H */

/* Define to 1 if you have the <libusb-1.0/libusb.h> header file. */
/* #undef HAVE_LIBUSB_1_0_LIBUSB_H */

/* Define to 1 if you have the <libusb.h> header file. */
/* #undef HAVE_LIBUSB_H */

/* Define to 1 if you have the 'vorbis' library (-lvorbis). */
/* #undef HAVE_LIBVORBIS */

/* Define to 1 if you have the 'vorbisenc' library (-lvorbisenc). */
/* #undef HAVE_LIBVORBISENC */

/* Define to 1 if you have the 'vorbisfile' library (-lvorbisfile). */
/* #undef HAVE_LIBVORBISFILE */

/* Enable lightpen support */
#define HAVE_LIGHTPEN /**/

/* Define to 1 if you have the <limits.h> header file. */
#define HAVE_LIMITS_H 1

/* Enable support for Linux evdev joysticks. */
/* #undef HAVE_LINUX_EVDEV */

/* Define to 1 if you have the <linux/hardsid.h> header file. */
/* #undef HAVE_LINUX_HARDSID_H */

/* Define to 1 if you have the <linux/parport.h> header file. */
/* #undef HAVE_LINUX_PARPORT_H */

/* Support for Linux par port device file. */
/* #undef HAVE_LINUX_PARPORT_HEADERS */

/* Define to 1 if you have the <linux/ppdev.h> header file. */
/* #undef HAVE_LINUX_PPDEV_H */

/* Define to 1 if you have the <linux/soundcard.h> header file. */
/* #undef HAVE_LINUX_SOUNDCARD_H */

/* Define to 1 if you have the 'listen' function. */
/* #undef HAVE_LISTEN */

/* Define to 1 if you have the 'ltoa' function. */
/* #undef HAVE_LTOA */

/* Define to 1 if you have the <machine/cpufunc.h> header file. */
/* #undef HAVE_MACHINE_CPUFUNC_H */

/* Define to 1 if you have the <machine/pio.h> header file. */
/* #undef HAVE_MACHINE_PIO_H */

/* Define to 1 if you have the <machine/soundcard.h> header file. */
/* #undef HAVE_MACHINE_SOUNDCARD_H */

/* Define to 1 if you have the <machine/sysarch.h> header file. */
/* #undef HAVE_MACHINE_SYSARCH_H */

/* Define to 1 if you have the <math.h> header file. */
#define HAVE_MATH_H 1

/* Define to 1 if you have the 'memmove' function. */
/* #undef HAVE_MEMMOVE */

/* Enable MIDI emulation. */
/* #undef HAVE_MIDI */

/* Define to 1 if you have the 'mkstemp' function. */
/* #undef HAVE_MKSTEMP */

/* Enable 1351 mouse support */
#define HAVE_MOUSE /**/

/* Define to 1 if you have the <mpg123.h> header file. */
/* #undef HAVE_MPG123_H */

/* Use nanosleep instead of usleep */
/* #undef HAVE_NANOSLEEP */

/* Define to 1 if you have the <ndir.h> header file, and it defines 'DIR'. */
/* #undef HAVE_NDIR_H */

/* Define to 1 if you have the <netdb.h> header file. */
#define HAVE_NETDB_H 1

/* Define to 1 if you have the <netinet/in.h> header file. */
#define HAVE_NETINET_IN_H 1

/* Define to 1 if you have the <netinet/tcp.h> header file. */
/* #undef HAVE_NETINET_TCP_H */

/* Enable netplay support */
/* #undef HAVE_NETWORK */

/* Use the new 8580 filter */
#define HAVE_NEW_8580_FILTER /**/

/* Define to 1 if the system has the type 'off_t'. */
#define HAVE_OFF_T 1

/* Include sys/types.h for off_t */
#define HAVE_OFF_T_IN_SYS_TYPES /**/

/* Define to 1 if you have the 'outb' function. */
/* #undef HAVE_OUTB */

/* Define to 1 if you have the 'outbv' function. */
/* #undef HAVE_OUTBV */

/* Define to 1 if you have the 'outb_p' function. */
/* #undef HAVE_OUTB_P */

/* Support for ParSID. */
/* #undef HAVE_PARSID */

/* Support for PCAP library. */
/* #undef HAVE_PCAP */

/* A libpcap version with pcap_inject is available */
/* #undef HAVE_PCAP_INJECT */

/* A libpcap version with pcap_sendpacket is available */
/* #undef HAVE_PCAP_SENDPACKET */

/* Define to 1 if you have the <pci/pci.h> header file. */
/* #undef HAVE_PCI_PCI_H */

/* Can we use the PNG library? */
/* #undef HAVE_PNG */

/* Define to 1 if you have the <portaudio.h> header file. */
/* #undef HAVE_PORTAUDIO_H */

/* Support for file device based access to ParSID. */
/* #undef HAVE_PORTSID */

/* Define to 1 if you have the <process.h> header file. */
/* #undef HAVE_PROCESS_H */

/* Define to 1 if you have the <pulse/simple.h> header file. */
/* #undef HAVE_PULSE_SIMPLE_H */

/* Define to 1 if you have the 'random' function. */
/* #undef HAVE_RANDOM */

/* Support for CS8900A ethernet controller. */
/* #undef HAVE_RAWNET */

/* Support for OpenCBM (former CBM4Linux). */
/* #undef HAVE_REALDEVICE */

/* Define to 1 if you have the 'recv' function. */
/* #undef HAVE_RECV */

/* Define to 1 if you have the <regex.h> header file. */
#define HAVE_REGEX_H 1

/* This version provides ReSID support. */
#define HAVE_RESID /**/
#define HAVE_RESIDFP /**/

/* This version provides ReSID-DTV support. */
#define HAVE_RESID_DTV /**/

/* Define to 1 if you have the 'rewinddir' function. */
/* #undef HAVE_REWINDDIR */

/* Enable the BMC64 Circle-backed RS232 modem. */
#define HAVE_RS232BMC /**/

/* Enable RS232 device emulation. */
/* #undef HAVE_RS232DEV */

/* Enable RS232 network support */
/* #undef HAVE_RS232NET */

/* Enable SDLmain replacement */
/* #undef HAVE_SDLMAIN */

/* Define to 1 if you have the <SDL_audio.h> header file. */
/* #undef HAVE_SDL_AUDIO_H */

/* Define to 1 if you have the <SDL.h> header file. */
/* #undef HAVE_SDL_H */

/* Define to 1 if you have the <SDL_main.h> header file. */
/* #undef HAVE_SDL_MAIN_H */

/* Define to 1 if you have the 'SDL_NumJoysticks' function. */
/* #undef HAVE_SDL_NUMJOYSTICKS */

/* Define to 1 if you have the <SDL/SDL_audio.h> header file. */
/* #undef HAVE_SDL_SDL_AUDIO_H */

/* Define to 1 if you have the <SDL/SDL.h> header file. */
/* #undef HAVE_SDL_SDL_H */

/* Define to 1 if you have the <SDL/SDL_main.h> header file. */
/* #undef HAVE_SDL_SDL_MAIN_H */

/* Define to 1 if you have the 'send' function. */
/* #undef HAVE_SEND */

/* Define to 1 if you have the <shlobj.h> header file. */
/* #undef HAVE_SHLOBJ_H */

/* Define to 1 if you have the <signal.h> header file. */
#define HAVE_SIGNAL_H 1

/* Use more accurate buffer fill reporting */
/* #undef HAVE_SND_PCM_AVAIL */

/* Define to 1 if you have the 'snprintf' function. */
/* #undef HAVE_SNPRINTF */

/* Define to 1 if you have the 'socket' function. */
/* #undef HAVE_SOCKET */

/* Define to 1 if the system has the type 'socklen_t'. */
#define HAVE_SOCKLEN_T 1

/* Define to 1 if you have the <soundcard.h> header file. */
/* #undef HAVE_SOUNDCARD_H */

/* Static linking for lame libs */
/* #undef HAVE_STATIC_LAME */

/* Define to 1 if you have the <stdint.h> header file. */
#define HAVE_STDINT_H 1

/* Define to 1 if you have the <stdio.h> header file. */
#define HAVE_STDIO_H 1

/* Define to 1 if you have the <stdlib.h> header file. */
#define HAVE_STDLIB_H 1

/* Define to 1 if you have the 'stpcpy' function. */
/* #undef HAVE_STPCPY */

/* Define to 1 if you have the 'strcasecmp' function. */
/* #undef HAVE_STRCASECMP */

/* Define to 1 if you have the 'strdup' function. */
/* #undef HAVE_STRDUP */

/* Define to 1 if you have the 'strerror' function. */
/* #undef HAVE_STRERROR */

/* Define to 1 if you have the <strings.h> header file. */
#define HAVE_STRINGS_H 1

/* Define to 1 if you have the <string.h> header file. */
#define HAVE_STRING_H 1

/* Define to 1 if you have the 'strlcpy' function. */
/* #undef HAVE_STRLCPY */

/* Define to 1 if you have the 'strlwr' function. */
/* #undef HAVE_STRLWR */

/* Define to 1 if you have the 'strncasecmp' function. */
/* #undef HAVE_STRNCASECMP */

/* Define to 1 if you have the 'strrev' function. */
/* #undef HAVE_STRREV */

/* Define to 1 if you have the 'strtok' function. */
/* #undef HAVE_STRTOK */

/* Define to 1 if you have the 'strtok_r' function. */
/* #undef HAVE_STRTOK_R */

/* Define to 1 if you have the 'strtoul' function. */
/* #undef HAVE_STRTOUL */

/* Define to 1 if you have the 'swab' function. */
/* #undef HAVE_SWAB */

/* Define to 1 if you have the <sys/audioio.h> header file. */
/* #undef HAVE_SYS_AUDIOIO_H */

/* Define to 1 if you have the <sys/dirent.h> header file. */
#define HAVE_SYS_DIRENT_H 1

/* Define to 1 if you have the <sys/dir.h> header file, and it defines 'DIR'.
   */
/* #undef HAVE_SYS_DIR_H */

/* Define to 1 if you have the <sys/ioctl.h> header file. */
/* #undef HAVE_SYS_IOCTL_H */

/* Define to 1 if you have the <sys/io.h> header file. */
/* #undef HAVE_SYS_IO_H */

/* Define to 1 if you have the <sys/ndir.h> header file, and it defines 'DIR'.
   */
/* #undef HAVE_SYS_NDIR_H */

/* Define to 1 if you have the <sys/select.h> header file. */
#define HAVE_SYS_SELECT_H 1

/* Define to 1 if you have the <sys/socket.h> header file. */
#define HAVE_SYS_SOCKET_H 1

/* Define to 1 if you have the <sys/soundcard.h> header file. */
/* #undef HAVE_SYS_SOUNDCARD_H */

/* Define to 1 if you have the <sys/stat.h> header file. */
#define HAVE_SYS_STAT_H 1

/* Define to 1 if you have the <sys/time.h> header file. */
#define HAVE_SYS_TIME_H 1

/* Define to 1 if you have the <sys/types.h> header file. */
#define HAVE_SYS_TYPES_H 1

/* Define to 1 if you have the <sys/utsname.h> header file. */
/* #undef HAVE_SYS_UTSNAME_H */

/* Is the type time_t defined in <time.h>? */
#define HAVE_TIME_T_IN_TIME_H /**/

/* Is the type time_t defined in <sys/types.h>? */
#define HAVE_TIME_T_IN_TYPES_H /**/

/* TUN/TAP support using <linux/if_tun.h> */
/* #undef HAVE_TUNTAP */

/* Define to 1 if you have the 'ultoa' function. */
/* #undef HAVE_ULTOA */

/* Define to 1 if you have the <unistd.h> header file. */
#define HAVE_UNISTD_H 1

/* Define if Unix domain sockets are supported */
/* #undef HAVE_UNIX_DOMAIN_SOCKETS */

/* Define to 1 if you have the <usbhid.h> header file. */
/* #undef HAVE_USBHID_H */

/* Support for USBSID */
/* #undef HAVE_USBSID */

/* Define to 1 if you have the <usb.h> header file. */
/* #undef HAVE_USB_H */

/* Define to 1 if the system has the type 'u_short'. */
#define HAVE_U_SHORT 1

/* Define to 1 if you have the 'vfork' function. */
/* #undef HAVE_VFORK */

/* Define to 1 if you have the <vfork.h> header file. */
/* #undef HAVE_VFORK_H */

/* Define to 1 if you have the <vorbis/vorbisfile.h> header file. */
/* #undef HAVE_VORBIS_VORBISFILE_H */

/* Define to 1 if you have the 'vsnprintf' function. */
/* #undef HAVE_VSNPRINTF */

/* Define to 1 if you have the <wchar.h> header file. */
#define HAVE_WCHAR_H 1

/* Define to 1 if you have the <winioctl.h> header file. */
/* #undef HAVE_WINIOCTL_H */

/* Define to 1 if you have the <winsock.h> header file. */
/* #undef HAVE_WINSOCK_H */

/* Define to 1 if 'fork' works. */
/* #undef HAVE_WORKING_FORK */

/* Define to 1 if 'vfork' works. */
/* #undef HAVE_WORKING_VFORK */

/* Support X64 images */
/* #undef HAVE_X64_IMAGE */

/* Can we use the ZLIB compression library? */
/* #undef HAVE_ZLIB */

/* Define to 1 if you have the '_fseeki64' function. */
/* #undef HAVE__FSEEKI64 */

/* Define to 1 if you have the '_ftelli64' function. */
/* #undef HAVE__FTELLI64 */

/* Install XDG desktop files and icons */
/* #undef INSTALL_DESKTOP_FILES */

/* Are we compiling for Linux? */
/* #undef LINUX_COMPILE */

/* Enable MacOS-specific code. */
/* #undef MACOS_COMPILE */

/* Whether struct sockaddr::__ss_family exists */
/* #undef NEED_PREFIXED_SS_FAMILY */

/* Are we compiling for NetBSD? */
/* #undef NETBSD_COMPILE */

/* Are we compiling for OpenBSD? */
/* #undef OPENBSD_COMPILE */

/* Name of package */
#define PACKAGE "vice"

/* Define to the address where bug reports for this package should be sent. */
#define PACKAGE_BUGREPORT ""

/* Define to the full name of this package. */
#define PACKAGE_NAME "vice"

/* Define to the full name and version of this package. */
#define PACKAGE_STRING "vice 3.10"

/* Define to the one symbol short name of this package. */
#define PACKAGE_TARNAME "vice"

/* Define to the home page for this package. */
#define PACKAGE_URL ""

/* Define to the version of this package. */
#define PACKAGE_VERSION "3.10"

/* Where do we want to install the executable? */
#define PREFIX "/usr/local"

/* Are we compiling for bare metal raspberry pi? */
#define RASPI_COMPILE /**/

/* Compile the lite version for bare metal raspberry pi? */
/* #undef RASPI_LITE */

/* Define as the return type of signal handlers ('int' or 'void'). */
#define RETSIGTYPE void

/* The size of 'time_t', as computed by sizeof. */
#define SIZEOF_TIME_T 8

/* The size of 'unsigned int', as computed by sizeof. */
#define SIZEOF_UNSIGNED_INT 4

/* The size of 'unsigned long', as computed by sizeof. */
#define SIZEOF_UNSIGNED_LONG 8

/* The size of 'unsigned short', as computed by sizeof. */
#define SIZEOF_UNSIGNED_SHORT 2

/* Define to 1 if all of the C89 standard headers exist (not just the ones
   required in a freestanding environment). This macro is provided for
   backward compatibility; new code need not use it. */
#define STDC_HEADERS 1

/* time_t is 32 bit */
/* #undef TIME_T_IS_32BIT */

/* time_t is 64 bit */
#define TIME_T_IS_64BIT /**/

/* Are we compiling for unix? */
#define UNIX_COMPILE /**/

/* Enable alsa support. */
/* #undef USE_ALSA */

/* Enable CoreAudio support. */
/* #undef USE_COREAUDIO */

/* Enable directx sound support. */
/* #undef USE_DXSOUND */

/* Enable FLAC support. */
/* #undef USE_FLAC */

/* Define when using gcc */
#define USE_GCC /**/

/* Use GTK3 UI. */
/* #undef USE_GTK3UI */

/* Enable Headless UI support. */
/* #undef USE_HEADLESSUI */

/* Use lame for MP3 encoding. */
/* #undef USE_LAMEMP3 */

/* Enable mpg123 mp3 decoding support. */
/* #undef USE_MPG123 */

/* Enable oss support. */
/* #undef USE_OSS */

/* Enable portaudio sampling support. */
/* #undef USE_PORTAUDIO */

/* Enable pulseaudio support. */
/* #undef USE_PULSE */

/* Enable BMC64 bare metal Raspberry Pi UI support. */
#define USE_RASPIUI /**/

/* Enable SDL 2.x UI support. */
/* #undef USE_SDL2UI */

/* Enable SDL 1.2 UI support. */
/* #undef USE_SDLUI */

/* Enable SDL sound support. */
/* #undef USE_SDL_AUDIO */

/* Enable SDL prefix for header inclusion. */
/* #undef USE_SDL_PREFIX */

/* define when using the svn revision in addition to the version */
/* #undef USE_SVN_REVISION */

/* define when using an svn revision passed to configure via
   SVN_REVISION_OVERRIDE env var */
/* #undef USE_SVN_REVISION_OVERRIDE */

/* UI and emu each on different threads */
/* #undef USE_VICE_THREAD */

/* Enable ogg/vorbis support. */
/* #undef USE_VORBIS */

/* Version number of package */
#define VERSION "3.10"

/* Are we compiling for win32? */
/* #undef WINDOWS_COMPILE */

/* Define WORDS_BIGENDIAN to 1 if your processor stores words with the most
   significant byte first (like Motorola and SPARC, unlike Intel). */
#if defined AC_APPLE_UNIVERSAL_BUILD
# if defined __BIG_ENDIAN__
#  define WORDS_BIGENDIAN 1
# endif
#else
# ifndef WORDS_BIGENDIAN
/* #  undef WORDS_BIGENDIAN */
# endif
#endif

/* Define to 1 if 'lex' declares 'yytext' as a 'char *' by default, not a
   'char[]'. */
#define YYTEXT_POINTER 1

/* Number of bits in a file offset, on hosts where this is settable. */
/* #undef _FILE_OFFSET_BITS */

/* Define to 1 on platforms where this makes off_t a 64-bit type. */
/* #undef _LARGE_FILES */

/* Number of bits in time_t, on hosts where this is settable. */
/* #undef _TIME_BITS */

/* Define to 1 on platforms where this makes time_t a 64-bit type. */
/* #undef __MINGW_USE_VC2005_COMPAT */

/* Define to 'long int' if <sys/types.h> does not define. */
/* #undef off_t */

/* Define as a signed integer type capable of holding a process identifier. */
/* #undef pid_t */

/* Define as 'unsigned int' if <stddef.h> doesn't define. */
/* #undef size_t */

/* ss_family is not defined here, use __ss_family instead */
/* #undef ss_family */

/* Define to 'int' if <sys/types.h> does not define. */
/* #undef ssize_t */

/* Define as 'fork' if 'vfork' does not work. */
#define vfork fork
