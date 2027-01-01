





#include "xemu/emutools.h"
#include "xemu/emutools_gui.h"
#include "xemu/emutools_osk.h"
#include "xemu/lodepng.h"
#include "ethernet65.h"
#include "matrix_mode.h"
#include "ui.h"
#include <string.h>
#include <sys/utsname.h>
#include <sys/types.h>
#include <unistd.h>


const char XEMU_BUILDINFO_ON[] = "BMC64-NG";
const char XEMU_BUILDINFO_AT[] = "8 dic 2026";
const char XEMU_BUILDINFO_GIT[] = "xemu-next (copia locale, invariata)";
const char XEMU_BUILDINFO_CC[] = "aarch64-none-elf-gcc";
const char XEMU_BUILDINFO_TARGET[] = "mega65 (BMC64-NG, kernel di prova)";



#include "cdate-bmc.h"
_Static_assert(sizeof(XEMU_CDATE_BMC) == 15, "XEMU_BUILDINFO_CDATE: 14 cifre AAAAMMGGhhmmss");
const char XEMU_BUILDINFO_CDATE[] = XEMU_CDATE_BMC;
void xemu_dump_version ( FILE *fp, const char *slogan ) {
	if (fp)
		fprintf(fp, "Xemu MEGA65 dentro BMC64-NG (kernel di prova) %s" NL, slogan ? slogan : "");
}


Uint8 eth_rx_buf[0x800];
Uint8 eth_tx_buf[0x800];
char *eth65_options_used = NULL;
int   eth65_init ( const char *options ) { (void)options; return 1; }
unsigned int eth65_get_stat ( char *buf, const unsigned int buf_size, unsigned int *rxcnt, unsigned int *txcnt ) {
	if (buf && buf_size)
		buf[0] = '\0';
	if (rxcnt) *rxcnt = 0;
	if (txcnt) *txcnt = 0;
	return 0;
}
void  eth65_shutdown ( void ) { }
void  eth65_reset ( void ) { }
Uint8 eth65_read_reg ( const unsigned int addr ) { (void)addr; return 0xFF; }
void  eth65_write_reg ( const unsigned int addr, const Uint8 data ) { (void)addr; (void)data; }



int  xemugui_init ( const char *name ) { (void)name; return 1; }
int  xemugui_iteration ( void ) { return 0; }
void ui_enter ( void ) { }
void emu_dropfile_callback ( const char *fn ) { (void)fn; }


bool osk_init ( const struct osk_desc_st *desc, const int sx, const int sy, const int kh ) { (void)desc; (void)sx; (void)sy; (void)kh; return false; }
bool osk_status ( void ) { return false; }
bool osk_render ( void ) { return false; }
bool osk_mouse_movement_event ( const int x, const int y ) { (void)x; (void)y; return false; }
bool osk_key_activation_event ( const int x, const int y ) { (void)x; (void)y; return false; }


unsigned lodepng_encode24(unsigned char** out, size_t* outsize, const unsigned char* image, unsigned w, unsigned h) {
	(void)image; (void)w; (void)h;
	if (out) *out = NULL;
	if (outsize) *outsize = 0;
	return 1;
}


int uname ( struct utsname *buf ) {
	memset(buf, 0, sizeof(*buf));
	strcpy(buf->sysname, "BMC64-NG");
	strcpy(buf->nodename, "bmc64ng");
	strcpy(buf->release, "1.8");
	strcpy(buf->version, "Circle bare metal");
	strcpy(buf->machine, "aarch64");
	return 0;
}
uid_t getuid ( void ) { return 1000; }
uid_t geteuid ( void ) { return 1000; }
gid_t getgid ( void ) { return 1000; }
gid_t getegid ( void ) { return 1000; }
int execvp ( const char *file, char *const argv[] ) { (void)file; (void)argv; return -1; }
pid_t waitpid ( pid_t pid, int *status, int options ) { (void)pid; (void)status; (void)options; return -1; }
