/*
 * menu_switch.c
 *
 * Written by
 *  Randy Rossi <randy.rossi@gmail.com>
 *
 * This file is part of VICE, the Versatile Commodore Emulator.
 * See README for copyright notice.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA
 *  02111-1307  USA.
 *
 */

#include "menu_switch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

#include "circle.h"

#define OPTION_SCRATCH_LEN (KEY_LEN+1+VALUE_LEN+1)

#define ERROR_1 1
#define ERROR_2 2
#define ERROR_3 4
#define ERROR_4 8
#define ERROR_5 16
#define ERROR_6 32
#define ERROR_7 64
#define ERROR_8 128
#define ERROR_9 256
#define ERROR_10 512
#define ERROR_11 1024





#define DEFAULT_GPU_MEM 64

struct s_cfg_flags {
  // Have flags for cmdline.txt
  int have_cycles_per_second;
  int have_machine_timing;
  int have_serial;
  int have_demo;
  int have_audio_out;
  int have_disk_partition;
  int have_enable_dpi;
  int have_scaling_params;
  int have_scaling_params2;
  int have_raster_skip;
  int have_raster_skip2;
  int have_fb_size;
  int have_fb_display;
  int have_fb_pages;
  int have_hdmi_group;
  int have_hdmi_mode;

  // Have flags for config.txt
  int have_kernel;
  int have_gpu_mem;
  int have_hdmi_timings;
  int have_cvt;
  int have_dpi_timings;
  int have_enable_dpi_lcd;
  int have_display_default_lcd;
  int have_dpi_group;
  int have_dpi_mode;
  int have_dpi_output_format;

  // Since kernel comes and goes, need this flag
  // to know whether it should be added if not
  // already present to config.txt
  int need_kernel;
};

static int entry_id;

static int next_id() {
   return entry_id++;
}

static void rtrim(char *txt) {
  if (!txt) return;
  int p=strlen(txt)-1;
  while (p >= 0 && isspace((unsigned char)txt[p])) { txt[p] = '\0'; p--; }
}

static char* ltrim(char *txt) {
  if (!txt) return NULL;
  int p=0;
  while (isspace(txt[p])) { p++; }
  return txt+p;
}

static char* trim(char *txt) {
  if (!txt) return NULL;
  rtrim(txt);
  return ltrim(txt);
}







static int nuovo_rovinato;

static void chiudi_nuovo(FILE *fp2) {
  nuovo_rovinato = ferror(fp2) != 0;
  if (fclose(fp2) != 0) {
    nuovo_rovinato = 1;
  }
}


static char *leggi_intero(const char *nome, size_t *n) {
  FILE *fp = fopen(nome, "r");
  char *d = NULL;
  size_t posto = 0, l = 0, k;

  *n = 0;
  if (fp == NULL) {
    return NULL;
  }
  do {
    if (l + 4096 > posto) {
      char *d2 = realloc(d, posto + 16384);
      if (d2 == NULL) {
        free(d);
        fclose(fp);
        return NULL;
      }
      d = d2;
      posto += 16384;
    }
    k = fread(d + l, 1, 4096, fp);
    l += k;
  } while (k == 4096);
  if (ferror(fp)) {
    free(d);
    d = NULL;
    l = 0;
  }
  fclose(fp);
  *n = l;
  return d;
}

static int scrivi_intero(const char *nome, const char *dati, size_t n) {
  FILE *fp = fopen(nome, "w");
  int male;

  if (fp == NULL) {
    return 1;
  }
  male = fwrite(dati, 1, n, fp) != n;
  if (fclose(fp) != 0) {
    male = 1;
  }
  return male;
}

static int copy_file(char* from, char* to) {
  const size_t l = strlen(from);
  const int nuovo = l > 4 && strcmp(from + l - 4, ".new") == 0;
  size_t n = 0, np = 0;
  char *dati = leggi_intero(from, &n);
  char *prima;
  int male;

  if (dati == NULL || (n == 0 && (nuovo || strcmp(to, "/config.txt") == 0)) ||
      (nuovo && nuovo_rovinato)) {
    printf("[CAMBIO] %s non e' scritto tutto (la scheda e' piena?): %s resta com'era\n", from, to);
    free(dati);
    if (nuovo) {
      unlink(from);
    }
    return 1;
  }
  prima = leggi_intero(to, &np);
  male = scrivi_intero(to, dati, n);
  free(dati);
  if (male) {
    printf("[CAMBIO] %s non si scrive (la scheda e' piena?): torna quello di prima\n", to);
    if (prima == NULL || np == 0 || scrivi_intero(to, prima, np) != 0) {
      unlink(to);
    }
    if (nuovo) {
      unlink(from);
    }
  }
  free(prima);
  return male;
}


static int rimetti_file(const char *nome, const char *dati, size_t n) {
  size_t n_ora = 0;
  char *ora;
  int uguale;

  if (dati == NULL) {
    return 0;
  }
  ora = leggi_intero(nome, &n_ora);
  uguale = ora != NULL && n_ora == n && memcmp(ora, dati, n) == 0;
  free(ora);
  return uguale ? 0 : scrivi_intero(nome, dati, n);
}





static int aggiungi(char *dst, size_t max, const char *src) {
  size_t n = strlen(dst);
  size_t m = strlen(src);
  if (n + m + 1 > max) {
    return 0;
  }
  memcpy(dst + n, src, m + 1);
  return 1;
}

// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
#define VIDTRIAL_MARK "/vidtrial.txt"
#define VIDTRIAL_CONFIG "/config.pre"
#define VIDTRIAL_CMDLINE "/cmdline.pre"
#define VIDTRIAL_CONFIG_PI3 "/config-pi3.pre"



static int vidtrial_enabled = 1;

static int vidtrial_arm(void) {
   if (copy_file("/config.txt", VIDTRIAL_CONFIG)) {
      return ERROR_9;
   }
   if (copy_file("/cmdline.txt", VIDTRIAL_CMDLINE)) {
      return ERROR_9;
   }


   unlink(VIDTRIAL_CONFIG_PI3);
   FILE* pi3 = fopen("/config-pi3.txt", "r");
   if (pi3 != NULL) {
      fclose(pi3);
      if (copy_file("/config-pi3.txt", VIDTRIAL_CONFIG_PI3)) {
         return ERROR_9;
      }
   }
   FILE* fp = fopen(VIDTRIAL_MARK, "w");
   if (fp == NULL) {
      return ERROR_8;
   }
   fprintf(fp, "video trial\n");
   if (fclose(fp) != 0) {
      return ERROR_8;
   }
   return 0;
}

int vidtrial_pending(void) {
   FILE* fp = fopen(VIDTRIAL_MARK, "r");
   if (fp == NULL) {
      return 0;
   }
   fclose(fp);
   return 1;
}

int vidtrial_accept(void) {
   unlink(VIDTRIAL_MARK);
   unlink(VIDTRIAL_CONFIG);
   unlink(VIDTRIAL_CMDLINE);
   unlink(VIDTRIAL_CONFIG_PI3);
   return 0;
}

int vidtrial_revert(void) {
   int status = 0;
   FILE* pi3 = fopen(VIDTRIAL_CONFIG_PI3, "r");
   if (pi3 != NULL) {
      fclose(pi3);
      if (copy_file(VIDTRIAL_CONFIG_PI3, "/config-pi3.txt")) {
         status |= ERROR_9;
      } else {
         unlink(VIDTRIAL_CONFIG_PI3);
      }
   }
   if (copy_file(VIDTRIAL_CONFIG, "/config.txt")) {
      status |= ERROR_9;
   } else {
      unlink(VIDTRIAL_CONFIG);
   }
   if (copy_file(VIDTRIAL_CMDLINE, "/cmdline.txt")) {
      status |= ERROR_9;
   } else {
      unlink(VIDTRIAL_CMDLINE);
   }
   unlink(VIDTRIAL_MARK);
   return status;
}






#define VIDTRIAL_OFF "/switch-timer-off.txt"

int vidtrial_timer_on(void) {
   FILE* fp = fopen(VIDTRIAL_OFF, "r");
   if (fp == NULL) {
      return 1;
   }
   fclose(fp);
   return 0;
}

int vidtrial_timer_set(int on) {
   if (on) {
      unlink(VIDTRIAL_OFF);
      return vidtrial_timer_on() ? 0 : ERROR_10;
   }
   FILE* fp = fopen(VIDTRIAL_OFF, "w");
   if (fp == NULL) {
      return ERROR_8;
   }
   fprintf(fp, "BMC64-NG: the 15 second safety timer of Switch is OFF.\n"
               "Delete this file, or set Switch > Safety timer to On,\n"
               "to turn it back on.\n");
   fclose(fp);
   return 0;
}

static int new_section(struct machine_entry** new_section, char* line) {
  char* header = &line[1];
  for (int i=0;i<strlen(header);i++) {
    if (header[i]==']') { header[i] = '\0'; break; }
  }
  header = trim(header);

  char *video_nam = trim(strtok(header, "/"));
  if (video_nam == NULL) return 1;
  char *video_std = trim(strtok(NULL, "/"));
  if (video_std == NULL) return 1;
  char *video_out = trim(strtok(NULL, "/"));
  if (video_out == NULL) return 1;
  char *video_res = trim(strtok(NULL, "/"));
  if (video_res == NULL) return 1;

  struct machine_entry* entry =
     (struct machine_entry*) malloc(sizeof(struct machine_entry));

  char desc[DESC_LEN];
  entry->id = next_id();
  entry->class = BMC64_MACHINE_CLASS_UNKNOWN;
  entry->variante = 0;
  entry->custom = 0;
  entry->vero = 0;
  entry->video_standard = BMC64_VIDEO_STANDARD_UNKNOWN;
  entry->video_out = BMC64_VIDEO_OUT_UNKNOWN;


  snprintf(entry->desc, sizeof(entry->desc), "%s %s %s", video_std, video_out, video_res);

  entry->options = NULL;
  entry->next = NULL;

  if (strcasecmp(video_nam,"vic20") == 0)
     entry->class = BMC64_MACHINE_CLASS_VIC20;
  else if (strcasecmp(video_nam,"c64") == 0)
     entry->class = BMC64_MACHINE_CLASS_C64;
  else if (strcasecmp(video_nam,"c128") == 0)
     entry->class = BMC64_MACHINE_CLASS_C128;
  else if (strcasecmp(video_nam,"plus4") == 0)
     entry->class = BMC64_MACHINE_CLASS_PLUS4;
  else if (strcasecmp(video_nam,"plus4emu") == 0)
     entry->class = BMC64_MACHINE_CLASS_PLUS4EMU;
  else if (strcasecmp(video_nam,"pet") == 0)
     entry->class = BMC64_MACHINE_CLASS_PET;
  else if (strcasecmp(video_nam,"scpu64") == 0)
     entry->class = BMC64_MACHINE_CLASS_SCPU64;
  else if (strcasecmp(video_nam,"c64dtv") == 0)
     entry->class = BMC64_MACHINE_CLASS_C64DTV;
  else if (strcasecmp(video_nam,"mega65") == 0)
     entry->class = BMC64_MACHINE_CLASS_MEGA65;
  else if (strcasecmp(video_nam,"c64u") == 0)
     entry->class = BMC64_MACHINE_CLASS_C64U;
  else if (strcasecmp(video_nam,"x64") == 0) {


     entry->class = BMC64_MACHINE_CLASS_C64;
     entry->variante = 1;
  }
  else if (strcasecmp(video_nam,"sidplayer") == 0) {



     entry->class = BMC64_MACHINE_CLASS_C64;
     entry->variante = 2;
  }
  else if (strcasecmp(video_nam,"radiosid") == 0) {


     entry->class = BMC64_MACHINE_CLASS_C64;
     entry->variante = 3;
  }
  else if (strcasecmp(video_nam,"max") == 0) {

     entry->class = BMC64_MACHINE_CLASS_C64;
     entry->variante = 4;
  }

  if (strcasecmp(video_std,"ntsc") == 0)
     entry->video_standard = BMC64_VIDEO_STANDARD_NTSC;
  else if (strcasecmp(video_std,"pal") == 0)
     entry->video_standard = BMC64_VIDEO_STANDARD_PAL;

  if (strcasecmp(video_out,"hdmi") == 0)
     entry->video_out = BMC64_VIDEO_OUT_HDMI;
  else if (strcasecmp(video_out,"composite") == 0)
     entry->video_out = BMC64_VIDEO_OUT_COMPOSITE;
  else if (strcasecmp(video_out,"dpi") == 0)
     entry->video_out = BMC64_VIDEO_OUT_DPI;

  *new_section = entry;
  return 0;
}

static int append_to_section(struct machine_entry* section, char* line) {
  if (!section) return 0;

  line = trim(line);
  if (strlen(line) == 0) return 0;

  char *key = trim(strtok(line, "="));
  char *value = trim(strtok(NULL, "="));

  if (key == NULL || value == NULL) {
    return 1;
  }


  if (strlen(key) >= KEY_LEN || strlen(value) >= VALUE_LEN) {
    printf("[SWI] machines.txt: riga troppo lunga, saltata: %.40s\n", key);
    return 1;
  }







  if (strcasecmp(key, "machine_timing") == 0 &&
      strstr(value, "-custom") != NULL) {
    section->custom = 1;
  }

  struct machine_option* option =
     (struct machine_option*) malloc(sizeof(struct machine_option));

  strncpy (option->key, key, KEY_LEN-1);
  strncpy (option->value, value, VALUE_LEN-1);
  option->key[KEY_LEN-1] = '\0';
  option->value[VALUE_LEN-1] = '\0';
  option->next = NULL;

  struct machine_option* prev = NULL;
  struct machine_option* ptr = section->options;
  while (ptr) {
     prev = ptr;
     ptr = ptr->next;
  }
  if (prev)
    prev->next = option;
  else
    section->options = option;

  return 0;
}











static const char *const COMPOSITI_INCORPORATI[] = {
  "[VIC20/NTSC/Composite/480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=432,228,713,456",
  "[VIC20/PAL/Composite/576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",








  "scaling_params=472,280,718,560",
  "[C64/NTSC/Composite/X64SC 480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=364,240,600,480",
  "[C64/PAL/Composite/X64SC 576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",
  "scaling_params=384,272,648,544",
  "[C128/NTSC/Composite/480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=364,240,640,480",
  "scaling_params2=852,228,719,456",
  "[C128/PAL/Composite/576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",
  "scaling_params=384,272,648,544",







  "scaling_params2=852,272,719,544",
  "[PLUS4/NTSC/Composite/480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=360,232,640,464",
  "[PLUS4/PAL/Composite/576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",
  "scaling_params=364,280,640,560",
  "[PLUS4EMU/NTSC/Composite/Plus4Emu 480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=364,240,640,480",
  "[PLUS4EMU/PAL/Composite/Plus4Emu 576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",
  "scaling_params=364,272,640,544",
  "[PET/NTSC/Composite/480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=384,256,691,480",
  "scaling_params2=704,256,691,480",
  "[PET/PAL/Composite/576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",





  "scaling_params=384,256,691,576",
  "scaling_params2=704,256,691,576",
  "[X64/NTSC/Composite/Std 480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=364,240,600,480",
  "[X64/PAL/Composite/Std 576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",
  "scaling_params=384,272,648,544",
  "[SCPU64/NTSC/Composite/480p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "audio_out=analog",
  "machine_timing=ntsc-composite",
  "scaling_params=364,240,600,480",
  "[SCPU64/PAL/Composite/576p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "audio_out=analog",
  "machine_timing=pal-composite",
  "scaling_params=384,272,648,544",
  NULL
};



static int compositi_della_macchina(struct machine_entry *primo,
                                    struct machine_entry *coda,
                                    int classe, int variante, int *ha_voci) {
  int composito = 0;
  struct machine_entry *p;
  *ha_voci = 0;
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == classe && p->variante == variante) {
      *ha_voci = 1;
      if (p->video_out == BMC64_VIDEO_OUT_COMPOSITE) {
        composito = 1;
      }
    }
    if (p == coda) {
      break;
    }
  }
  return composito;
}

static void aggiungi_compositi(struct machine_entry *primo,
                               struct machine_entry *coda) {
  struct machine_entry *ultima = coda;
  struct machine_entry *nuova = NULL;
  char riga[CONFIG_TXT_LINE_LEN];
  int i, ha_voci, n = 0;

  if (primo == NULL || coda == NULL) {
    return;
  }
  for (i = 0; COMPOSITI_INCORPORATI[i] != NULL; i++) {
    strncpy(riga, COMPOSITI_INCORPORATI[i], sizeof(riga) - 1);
    riga[sizeof(riga) - 1] = '\0';
    if (riga[0] == '[') {
      struct machine_entry *s;
      nuova = NULL;
      if (new_section(&s, riga) != 0) {
        continue;
      }
      if (compositi_della_macchina(primo, coda, s->class, s->variante,
                                   &ha_voci) || !ha_voci) {
        free(s);
        continue;
      }
      ultima->next = s;
      ultima = s;
      nuova = s;
      n++;
    } else if (nuova != NULL) {
      append_to_section(nuova, riga);
    }
  }
  if (n > 0) {
    printf("[SWI] voci Composite aggiunte dal kernel: %d\n", n);
  }
}












static const char *const RISOLUZIONI_INCORPORATE[] = {
  "[VIC20/NTSC/HDMI/1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=414,228,1863,1026",
  "[VIC20/PAL/HDMI/1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=414,240,1863,1080",
  "[C64/NTSC/HDMI/X64SC 1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=384,240,1728,1080",
  "[C64/PAL/HDMI/X64SC 1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=384,240,1728,1080",
  "[C128/NTSC/HDMI/1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=384,240,1728,1080",
  "scaling_params2=864,228,1920,1026",
  "[C128/PAL/HDMI/1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=384,240,1728,1080",
  "scaling_params2=864,240,1920,1026",
  "[PLUS4/NTSC/HDMI/1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=384,232,1728,1044",
  "[PLUS4/PAL/HDMI/1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=384,240,1728,1080",
  "[PLUS4EMU/NTSC/HDMI/Plus4Emu 1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=384,240,1728,1080",
  "[PLUS4EMU/PAL/HDMI/Plus4Emu 1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=384,240,1728,1080",
  "[PET/NTSC/HDMI/1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=376,256,1504,1080",
  "scaling_params2=696,256,1650,1080",
  "[PET/PAL/HDMI/1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=376,256,1504,1080",
  "scaling_params2=696,256,1650,1080",
  "[PET/NTSC/HDMI/720p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=4",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=376,256,1003,720",
  "scaling_params2=696,256,1100,720",
  "[PET/PAL/HDMI/720p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=19",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=376,256,1003,720",
  "scaling_params2=696,256,1100,720",
  "[X64/NTSC/HDMI/Std 1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=384,240,1728,1080",
  "[X64/PAL/HDMI/Std 1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=384,240,1728,1080",
  "[SCPU64/NTSC/HDMI/1080p@60Hz]",
  "disable_overscan=1",
  "sdtv_mode=16",
  "hdmi_group=1",
  "hdmi_mode=16",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=ntsc-hdmi",
  "scaling_params=384,240,1728,1080",
  "[SCPU64/PAL/HDMI/1080p@50Hz]",
  "disable_overscan=1",
  "sdtv_mode=18",
  "hdmi_group=1",
  "hdmi_mode=31",
  "hdmi_drive=2",
  "audio_out=hdmi",
  "machine_timing=pal-hdmi",
  "scaling_params=384,240,1728,1080",
  NULL
};


static const char *parola_risoluzione(const struct machine_entry *e) {
  if (strstr(e->desc, "1080p") != NULL) {
    return "1080p";
  }
  if (strstr(e->desc, "720p") != NULL) {
    return "720p";
  }
  return NULL;
}



static struct machine_entry *voce_sorella(struct machine_entry *primo,
                                          struct machine_entry *coda,
                                          const struct machine_entry *s,
                                          const char *parola) {
  struct machine_entry *p;
  for (p = primo; p != NULL; p = p->next) {
    const char *r = parola_risoluzione(p);
    if (p->class == s->class && p->variante == s->variante &&
        p->video_standard == s->video_standard &&
        p->video_out == BMC64_VIDEO_OUT_HDMI && !p->custom &&
        r != NULL && strcmp(r, parola) == 0) {
      return p;
    }
    if (p == coda) {
      break;
    }
  }
  return NULL;
}


static struct machine_entry *aggiungi_risoluzioni(struct machine_entry *primo,
                                                  struct machine_entry *coda) {
  struct machine_entry *nuova = NULL;
  char riga[CONFIG_TXT_LINE_LEN];
  int i, ha_voci, n = 0;

  if (primo == NULL || coda == NULL) {
    return coda;
  }
  for (i = 0; RISOLUZIONI_INCORPORATE[i] != NULL; i++) {
    strncpy(riga, RISOLUZIONI_INCORPORATE[i], sizeof(riga) - 1);
    riga[sizeof(riga) - 1] = '\0';
    if (riga[0] == '[') {
      struct machine_entry *s, *dopo;
      const char *parola;
      nuova = NULL;
      if (new_section(&s, riga) != 0) {
        continue;
      }
      parola = parola_risoluzione(s);
      compositi_della_macchina(primo, coda, s->class, s->variante, &ha_voci);
      if (!ha_voci || parola == NULL ||
          voce_sorella(primo, coda, s, parola) != NULL) {
        free(s);
        continue;
      }
      if (strcmp(parola, "1080p") == 0) {
        dopo = voce_sorella(primo, coda, s, "720p");
      } else {

        struct machine_entry *hd = voce_sorella(primo, coda, s, "1080p");
        struct machine_entry *p;
        dopo = NULL;
        for (p = primo; hd != NULL && p != NULL && p != hd; p = p->next) {
          if (p->next == hd) {
            dopo = p;
          }
        }
      }
      if (dopo == NULL) {
        dopo = coda;
      }
      s->next = dopo->next;
      dopo->next = s;
      if (dopo == coda) {
        coda = s;
      }
      nuova = s;
      n++;
    } else if (nuova != NULL) {
      append_to_section(nuova, riga);
    }
  }
  if (n > 0) {
    printf("[SWI] voci 720p/1080p aggiunte dal kernel: %d\n", n);
  }
  return coda;
}









static struct machine_entry *clona_voce_lettore(const struct machine_entry *s) {
  struct machine_entry *e = (struct machine_entry *)malloc(sizeof(*e));
  struct machine_option *o;
  struct machine_option **coda;
  if (e == NULL) {
    return NULL;
  }
  *e = *s;
  e->id = next_id();
  e->variante = 2;
  e->options = NULL;
  e->next = NULL;
  coda = &e->options;
  for (o = s->options; o != NULL; o = o->next) {
    struct machine_option *c =
        (struct machine_option *)malloc(sizeof(*c));
    if (c == NULL) {
      break;
    }
    *c = *o;
    c->next = NULL;
    *coda = c;
    coda = &c->next;
  }
  return e;
}




















struct quadro_vero {
  BMC64MachineClass classe;
  BMC64VideoStandard standard;
  unsigned long cicli_secondo;
  unsigned long cicli_quadro;
  unsigned long cicli_quadro_vice;
};
static const struct quadro_vero QUADRI_VERI[] = {
  { BMC64_MACHINE_CLASS_VIC20,  BMC64_VIDEO_STANDARD_PAL,  1108405UL, 312UL * 71UL,  312UL * 71UL },
  { BMC64_MACHINE_CLASS_VIC20,  BMC64_VIDEO_STANDARD_NTSC, 1022727UL, 261UL * 65UL,  261UL * 65UL },
  { BMC64_MACHINE_CLASS_C64,    BMC64_VIDEO_STANDARD_PAL,   985248UL, 312UL * 63UL,  312UL * 63UL },
  { BMC64_MACHINE_CLASS_C64,    BMC64_VIDEO_STANDARD_NTSC, 1022730UL, 263UL * 65UL,  263UL * 65UL },
  { BMC64_MACHINE_CLASS_C128,   BMC64_VIDEO_STANDARD_PAL,   985248UL, 312UL * 63UL,  312UL * 63UL },
  { BMC64_MACHINE_CLASS_C128,   BMC64_VIDEO_STANDARD_NTSC, 1022730UL, 263UL * 65UL,  263UL * 65UL },
  { BMC64_MACHINE_CLASS_SCPU64, BMC64_VIDEO_STANDARD_PAL,   985248UL, 312UL * 63UL,  312UL * 63UL },
  { BMC64_MACHINE_CLASS_SCPU64, BMC64_VIDEO_STANDARD_NTSC, 1022730UL, 263UL * 65UL,  263UL * 65UL },
  { BMC64_MACHINE_CLASS_PLUS4,  BMC64_VIDEO_STANDARD_PAL,  1773447UL, 312UL * 114UL, 312UL * 114UL },
  { BMC64_MACHINE_CLASS_PLUS4,  BMC64_VIDEO_STANDARD_NTSC, 1789772UL, 262UL * 114UL, 262UL * 114UL },

  { BMC64_MACHINE_CLASS_PLUS4EMU, BMC64_VIDEO_STANDARD_PAL,  1773447UL, 312UL * 114UL, 312UL * 114UL },
  { BMC64_MACHINE_CLASS_PLUS4EMU, BMC64_VIDEO_STANDARD_NTSC, 1789772UL, 262UL * 114UL, 262UL * 114UL },
  { BMC64_MACHINE_CLASS_PET,    BMC64_VIDEO_STANDARD_PAL,  1000000UL, 20050UL,       313UL * 64UL },
  { BMC64_MACHINE_CLASS_PET,    BMC64_VIDEO_STANDARD_NTSC, 1000000UL, 16650UL,       264UL * 64UL },



  { BMC64_MACHINE_CLASS_MEGA65, BMC64_VIDEO_STANDARD_PAL,  27000000UL, 864UL * 624UL, 312UL * 63UL },
  { BMC64_MACHINE_CLASS_MEGA65, BMC64_VIDEO_STANDARD_NTSC, 27000000UL, 858UL * 526UL, 263UL * 65UL },
};




struct modo_cea {
  const char *parola;
  int ntsc;
  int w, hfp, hs, hbp, h, vfp, vs, vbp, hpos, vpos, hz, forma;
};
static const struct modo_cea MODI_CEA[] = {
  { "1080p", 0, 1920, 528,  44, 148, 1080, 4, 5, 36, 1, 1, 50, 3 },
  { "1080p", 1, 1920,  88,  44, 148, 1080, 4, 5, 36, 1, 1, 60, 3 },
  { "720p",  0, 1280, 440,  40, 220,  720, 5, 5, 20, 1, 1, 50, 3 },
  { "720p",  1, 1280, 110,  40, 220,  720, 5, 5, 20, 1, 1, 60, 3 },
  { "576p",  0,  720,  12,  64,  68,  576, 5, 5, 39, 0, 0, 50, 1 },
  { "480p",  1,  720,  16,  62,  60,  480, 9, 6, 30, 0, 0, 60, 1 },
  { "VGA",   0, 1024,  40, 104, 144,  768, 3, 4, 18, 0, 1, 50, 1 },
  { "VGA",   1, 1024,  24, 136, 160,  768, 3, 6, 29, 0, 0, 60, 1 },
};

static const struct quadro_vero *quadro_vero_di(const struct machine_entry *s) {
  size_t i;
  for (i = 0; i < sizeof(QUADRI_VERI) / sizeof(QUADRI_VERI[0]); i++) {
    if (QUADRI_VERI[i].classe == s->class && QUADRI_VERI[i].standard == s->video_standard) {
      return &QUADRI_VERI[i];
    }
  }
  return NULL;
}


static void quadro_vero_opzione(struct machine_entry *e, const char *chiave, const char *valore) {
  struct machine_option *o;
  char riga[OPTION_SCRATCH_LEN];
  for (o = e->options; o != NULL; o = o->next) {
    if (strcmp(o->key, chiave) == 0) {
      snprintf(o->value, VALUE_LEN, "%s", valore);
      return;
    }
  }
  snprintf(riga, sizeof(riga), "%s=%s", chiave, valore);
  append_to_section(e, riga);
}

static int switch_jack_composito(void);



static struct machine_entry *quadro_vero_voce(const struct machine_entry *s) {
  const struct quadro_vero *q = quadro_vero_di(s);
  const int ntsc = s->video_standard == BMC64_VIDEO_STANDARD_NTSC;
  const struct modo_cea *m = NULL;
  const char *parola = NULL;
  struct machine_entry *e;
  unsigned long long totali, clock, cicli, millesimi;
  char valore[VALUE_LEN], nome[DESC_LEN], resto[DESC_LEN];
  char *spazio1, *spazio2, *chiocciola;
  size_t i;

  if (q == NULL || s->custom || s->vero) {
    return NULL;
  }

  const int composita = s->video_out == BMC64_VIDEO_OUT_COMPOSITE && switch_jack_composito();
  if (s->video_out == BMC64_VIDEO_OUT_HDMI) {
    parola = parola_risoluzione(s);
    if (parola == NULL && strstr(s->desc, "VGA 1024x768") != NULL) {
      parola = "VGA";
    }
  } else if (s->video_out == BMC64_VIDEO_OUT_COMPOSITE) {
    parola = ntsc ? "480p" : "576p";
  }
  if (parola == NULL) {
    return NULL;
  }
  for (i = 0; i < sizeof(MODI_CEA) / sizeof(MODI_CEA[0]); i++) {
    if (strcmp(MODI_CEA[i].parola, parola) == 0 && MODI_CEA[i].ntsc == ntsc) {
      m = &MODI_CEA[i];
      break;
    }
  }
  if (m == NULL) {
    return NULL;
  }
  totali = (unsigned long long)(m->w + m->hfp + m->hs + m->hbp) * (unsigned long long)(m->h + m->vfp + m->vs + m->vbp);
  clock = (totali * q->cicli_secondo + q->cicli_quadro / 2) / q->cicli_quadro;
  cicli = (clock * q->cicli_quadro_vice + totali / 2) / totali;
  millesimi = (clock * 1000ULL + totali / 2) / totali;
  e = clona_voce_lettore(s);
  if (e == NULL) {
    return NULL;
  }
  e->variante = s->variante;
  e->video_out = composita ? BMC64_VIDEO_OUT_COMPOSITE : BMC64_VIDEO_OUT_HDMI;
  e->custom = 1;
  e->vero = 1;

  snprintf(nome, sizeof(nome), "%s", s->desc);
  spazio1 = strchr(nome, ' ');
  spazio2 = spazio1 != NULL ? strchr(spazio1 + 1, ' ') : NULL;
  if (spazio1 != NULL && spazio2 != NULL) {
    snprintf(resto, sizeof(resto), "%s", spazio2 + 1);
    *spazio1 = '\0';
  } else {
    snprintf(resto, sizeof(resto), "%s", parola);
  }
  chiocciola = strrchr(resto, '@');
  if (chiocciola != NULL) {
    *chiocciola = '\0';
  }
  snprintf(e->desc, DESC_LEN, "%s %s %s@%lu.%03luHz", nome, composita ? "Composite" : "HDMI", resto,
           (unsigned long)(millesimi / 1000ULL), (unsigned long)(millesimi % 1000ULL));
  quadro_vero_opzione(e, "hdmi_group", "2");
  quadro_vero_opzione(e, "hdmi_mode", "87");
  snprintf(valore, sizeof(valore), "%d %d %d %d %d %d %d %d %d %d 0 0 0 %d 0 %lu %d", m->w, m->hpos, m->hfp, m->hs, m->hbp,
           m->h, m->vpos, m->vfp, m->vs, m->vbp, m->hz, (unsigned long)clock, m->forma);
  quadro_vero_opzione(e, "hdmi_timings", valore);
  quadro_vero_opzione(e, "machine_timing", ntsc ? "ntsc-custom" : "pal-custom");
  snprintf(valore, sizeof(valore), "%lu", (unsigned long)cicli);
  quadro_vero_opzione(e, "cycles_per_second", valore);
  if (s->video_out == BMC64_VIDEO_OUT_COMPOSITE) {
    quadro_vero_opzione(e, "hdmi_drive", "2");
    if (!composita) {
      quadro_vero_opzione(e, "audio_out", "hdmi");
    }
  }
  return e;
}



static void aggiungi_quadri_veri(struct machine_entry *primo, int mega65) {
  struct machine_entry *p;
  int n = 0;
  for (p = primo; p != NULL; p = p->next) {
    struct machine_entry *e = (p->class == BMC64_MACHINE_CLASS_MEGA65) == (mega65 != 0) ? quadro_vero_voce(p) : NULL;
    if (e != NULL) {
      struct machine_entry *dopo = p->next;
      struct machine_entry sorella = *p;
      *p = *e;
      *e = sorella;
      p->next = e;
      e->next = dopo;











      p = e;
      n++;
    }
  }
  if (n > 0) {
    printf("[SWI] voci col quadro vero aggiunte dal kernel: %d%s\n", n, mega65 ? " (il MEGA65)" : "");
  }
}

static void aggiungi_lettore(struct machine_entry *primo) {
  struct machine_entry *p;
  struct machine_entry *fine;
  struct machine_entry *ultima;
  int n = 0;
  if (primo == NULL) {
    return;
  }
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == 2) {
      return;
    }
  }
  for (fine = primo; fine->next != NULL; fine = fine->next) {
  }
  ultima = fine;






  const int da_variante = circle_get_model() == 3 ? 1 : 0;
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == da_variante) {
      struct machine_entry *c = clona_voce_lettore(p);
      if (c == NULL) {
        break;
      }
      ultima->next = c;
      ultima = c;
      n++;
    }
    if (p == fine) {
      break;
    }
  }
  if (n > 0) {
    printf("[SWI] voci del lettore di SID (come il C64%s): %d\n",
           da_variante == 1 ? " Std" : "", n);
  }
}





static void aggiungi_radio(struct machine_entry *primo) {
  struct machine_entry *p;
  struct machine_entry *fine;
  struct machine_entry *ultima;
  int n = 0;
  if (primo == NULL) {
    return;
  }
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == 3) {
      return;
    }
  }
  for (fine = primo; fine->next != NULL; fine = fine->next) {
  }
  ultima = fine;
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == 2) {
      struct machine_entry *c = clona_voce_lettore(p);
      if (c == NULL) {
        break;
      }
      c->variante = 3;
      ultima->next = c;
      ultima = c;
      n++;
    }
    if (p == fine) {
      break;
    }
  }
  if (n > 0) {
    printf("[SWI] voci della Radio SID (come il SID Player): %d\n", n);
  }
}





static void aggiungi_max(struct machine_entry *primo) {
  struct machine_entry *p;
  struct machine_entry *fine;
  struct machine_entry *ultima;
  const int da_variante = circle_get_model() == 3 ? 1 : 0;
  int n = 0;
  if (primo == NULL) {
    return;
  }
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == 4) {
      return;
    }
  }
  for (fine = primo; fine->next != NULL; fine = fine->next) {
  }
  ultima = fine;
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == da_variante && p->video_standard == BMC64_VIDEO_STANDARD_NTSC) {
      struct machine_entry *c = clona_voce_lettore(p);
      if (c == NULL) {
        break;
      }
      c->variante = 4;
      ultima->next = c;
      ultima = c;
      n++;
    }
    if (p == fine) {
      break;
    }
  }
  if (n > 0) {
    printf("[SWI] voci della MAX Machine (come il C64%s, solo NTSC): %d\n", da_variante == 1 ? " Std" : "", n);
  }
}






static void aggiungi_dtv(struct machine_entry *primo) {
  struct machine_entry *p;
  struct machine_entry *fine;
  struct machine_entry *ultima;
  int n = 0;
  if (primo == NULL) {
    return;
  }
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64DTV) {
      return;
    }
  }
  for (fine = primo; fine->next != NULL; fine = fine->next) {
  }
  ultima = fine;
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == 1) {
      struct machine_entry *c = clona_voce_lettore(p);
      if (c == NULL) {
        break;
      }
      c->class = BMC64_MACHINE_CLASS_C64DTV;
      c->variante = 0;
      ultima->next = c;
      ultima = c;
      n++;
    }
    if (p == fine) {
      break;
    }
  }
  if (n > 0) {
    printf("[SWI] voci del C64DTV (come il C64 Std): %d\n", n);
  }
}







static void aggiungi_mega65(struct machine_entry *primo) {
  struct machine_entry *p;
  struct machine_entry *fine;
  struct machine_entry *ultima;
  int n = 0;
  int n_ntsc = 0;
  if (primo == NULL) {
    return;
  }
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_MEGA65) {
      return;
    }
  }
  for (fine = primo; fine->next != NULL; fine = fine->next) {
  }
  ultima = fine;
  for (p = primo; p != NULL; p = p->next) {

    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == 1 && !p->vero) {
      struct machine_entry *c = clona_voce_lettore(p);
      if (c == NULL) {
        break;
      }
      c->class = BMC64_MACHINE_CLASS_MEGA65;
      c->variante = 0;
      ultima->next = c;
      ultima = c;
      if (p->video_standard == BMC64_VIDEO_STANDARD_NTSC) {
        n_ntsc++;
      } else {
        n++;
      }
    }
    if (p == fine) {
      break;
    }
  }
  if (n > 0) {
    printf("[SWI] voci del MEGA65 (come il C64 Std PAL): %d\n", n);
  }
  if (n_ntsc > 0) {
    printf("[SWI] voci del MEGA65 NTSC (come il C64 Std NTSC): %d\n", n_ntsc);
  }
}












static void c64u_scala_vera(struct machine_entry *c) {
  struct machine_option *o;
  int alto, largo;
  const int pal = c->video_standard == BMC64_VIDEO_STANDARD_PAL;
  if (c->video_out != BMC64_VIDEO_OUT_HDMI) {
    return;
  }
  if (strstr(c->desc, "1080p") != NULL) {
    alto = 1080;
    largo = 1440;
  } else if (strstr(c->desc, "720p") != NULL) {
    alto = 720;
    largo = 960;
  } else {
    return;
  }
  for (o = c->options; o != NULL; o = o->next) {
    if (strcmp(o->key, "scaling_params") == 0) {
      snprintf(o->value, VALUE_LEN, "384,%d,%d,%d", pal ? 270 : 240, largo, alto);
    }
  }
}







static void aggiungi_c64u(struct machine_entry *primo) {
  struct machine_entry *p;
  struct machine_entry *fine;
  struct machine_entry *ultima;
  int n = 0;
  if (primo == NULL) {
    return;
  }
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64U) {
      return;
    }
  }
  for (fine = primo; fine->next != NULL; fine = fine->next) {
  }
  ultima = fine;
  for (p = primo; p != NULL; p = p->next) {
    if (p->class == BMC64_MACHINE_CLASS_C64 && p->variante == 0) {
      struct machine_entry *c = clona_voce_lettore(p);
      if (c == NULL) {
        break;
      }
      c->class = BMC64_MACHINE_CLASS_C64U;
      c->variante = 0;
      c64u_scala_vera(c);
      ultima->next = c;
      ultima = c;
      n++;
    }
    if (p == fine) {
      break;
    }
  }
  if (n > 0) {
    printf("[SWI] voci del C64 Ultimate (come il C64 Cycle Exact): %d\n", n);
  }
}






#include "machines_ng.h"
FILE *fmemopen(void *buf, size_t size, const char *mode);
static FILE *apri_machines(void) {
  FILE *fp = fopen("/machines.txt", "r");
  if (fp != NULL) {
    char riga[CONFIG_TXT_LINE_LEN];
    int nostro = 0;
    while (fgets(riga, sizeof(riga), fp)) {
      if (strncmp(riga, "[X64/", 5) == 0) {
        nostro = 1;
        break;
      }
    }
    if (nostro) {
      rewind(fp);
      return fp;
    }
    fclose(fp);
    printf("[SWI] il machines.txt della scheda non e' quello di BMC64-NG (niente sezioni X64): uso quello incorporato\n");
  } else {
    printf("[SWI] machines.txt non c'e': uso quello incorporato\n");
  }
  return fmemopen((void *) machines_ng_txt, sizeof(machines_ng_txt) - 1, "r");
}





static int pi3_parola(const char *d, const char *inizio, const char *parola) {
  const size_t n = strlen(parola);
  if (strncmp(d, parola, n) != 0) {
    return 0;
  }
  if (d > inizio && !isspace((unsigned char) d[-1])) {
    return 0;
  }
  if (d[n] != '\0' && !isspace((unsigned char) d[n])) {
    return 0;
  }
  return (int) n;
}

static void pi3_nomi(struct machine_entry *primo) {
  static const char *const parole[] = { "Std", "STD", "X64SC", "VICE", NULL };
  struct machine_entry *p;
  int cambiati = 0;
  for (p = primo; p != NULL; p = p->next) {
    char nuovo[DESC_LEN];
    const char *d = p->desc;
    size_t k = 0;
    while (*d && k < sizeof(nuovo) - 1) {
      int i;
      int n = 0;
      for (i = 0; parole[i] != NULL && n == 0; i++) {
        n = pi3_parola(d, p->desc, parole[i]);
      }
      if (n > 0) {
        d += n;
        while (*d == ' ') {
          d++;
        }
        continue;
      }
      nuovo[k++] = *d++;
    }
    nuovo[k] = '\0';
    while (k > 0 && nuovo[k - 1] == ' ') {
      nuovo[--k] = '\0';
    }
    if (k > 0 && strcmp(nuovo, p->desc) != 0) {
      strcpy(p->desc, nuovo);
      cambiati++;
    }
  }
  if (cambiati > 0) {
    printf("[SWI] Pi 3: nomi senza Std, X64SC e VICE: %d\n", cambiati);
  }
}

// Load and parse the machine config from machines.txt
// Returns non-zero on error.
int load_machines(struct machine_entry** head) {
  FILE* fp = apri_machines();
  if (fp == NULL) {
     *head = NULL;
     return 1;
  }

  char line[CONFIG_TXT_LINE_LEN];

  struct machine_entry* current_section = NULL;
  struct machine_entry* first_section = NULL;
  entry_id = 0;
  while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
    if (strlen(line) == 0)
      continue;
    if (line[0] == '#')
      continue;

    if (line[0] == '[') {
      struct machine_entry* section;
      if (new_section(&section, line) == 0) {
        if (current_section != NULL) {
           current_section->next = section;
        }
        current_section = section;
        if (!first_section) {
           first_section = current_section;
        }
      }
    } else {
      append_to_section(current_section, line);
    }
  }

  fclose(fp);


  current_section = aggiungi_risoluzioni(first_section, current_section);
  aggiungi_compositi(first_section, current_section);
  aggiungi_quadri_veri(first_section, 0);
  aggiungi_dtv(first_section);
  aggiungi_mega65(first_section);
  aggiungi_quadri_veri(first_section, 1);
  aggiungi_c64u(first_section);
  aggiungi_lettore(first_section);
  aggiungi_max(first_section);
  aggiungi_radio(first_section);
  pi3_nomi(first_section);
  *head = first_section;
  return 0;
}

void free_machines(struct machine_entry* head) {
  struct machine_entry* ptr = head;
  struct machine_entry* next_ptr;
  while (ptr) {
     struct machine_option* opt = ptr->options;
     struct machine_option* next_opt;
     while (opt) {
        next_opt = opt->next;
        free(opt);
        opt = next_opt;
     }
     next_ptr = ptr->next;
     free(ptr);
     ptr = next_ptr;
  }
}

static struct machine_option* find_option(const char *key,
                                          struct machine_option *head) {
  struct machine_option* opt = head;
  while (opt) {
    if(strcmp(opt->key, key) == 0) {
      return opt;
    }
    opt=opt->next;
  }
  return NULL;
}

// Single line version of apply_override where each param
// is one per line.  This is a non-destructive update in
// that existing parameters will not be altered other
// than those found in the options list for the machine
// entry.  However, the following options will be removed
// unless machine_timing=hdmi-custom or pal-custom is set:
// hdmi_cvt, hdmi_timings, dpi_timings
static void apply_override_s(char *line,
                             struct machine_entry *head, char* kernel_name,
                             struct s_cfg_flags* cfg_flags, int is_custom) {
  if (strlen(line) > 0 && line[0] != '#') {






    char copia[CONFIG_TXT_LINE_LEN];
    snprintf(copia, sizeof(copia), "%s", line);
    char *key = strtok(copia, "=");
    char *value = strtok(NULL, "=");
    if (key == NULL || value == NULL) {
       return;
    }

    // If we find a kernal name, overwrite it now.
    if(strcmp(key, "kernel") == 0) {
       if (cfg_flags->need_kernel) {
          snprintf(line, CONFIG_TXT_LINE_LEN, "kernel=%s\n",kernel_name);
          cfg_flags->have_kernel = 1;
       } else {
          line[0] = '\0';
       }
       return;
    }






    if(strcmp(key, "gpu_mem") == 0) {
       cfg_flags->have_gpu_mem = 1;
       struct machine_option* gm = find_option("gpu_mem", head->options);
       int want = DEFAULT_GPU_MEM;
       if (gm) {
          int minimo = atoi(gm->value);
          int adesso = atoi(value);
          want = adesso > minimo ? adesso : minimo;
       }
       snprintf(line, CONFIG_TXT_LINE_LEN, "gpu_mem=%d\n", want);
       return;
    }

    // Make sure we remove custom hdmi stuff unless we are using a custom mode
    if(strcmp(key, "hdmi_timings") == 0) {
       cfg_flags->have_hdmi_timings = 1;

       if (!is_custom || (head->video_out != BMC64_VIDEO_OUT_HDMI && !head->vero)) {
          cfg_flags->have_hdmi_timings = 0;
          line[0] = '\0';
          return;
       }
    }
    if(strcmp(key, "hdmi_cvt") == 0) {
       cfg_flags->have_cvt = 1;
       if (!is_custom || head->video_out != BMC64_VIDEO_OUT_HDMI) {
          cfg_flags->have_cvt = 0;
          line[0] = '\0';
          return;
       }
    }
    if(strcmp(key, "dpi_timings") == 0) {
       cfg_flags->have_dpi_timings = 1;
       if (!is_custom || head->video_out != BMC64_VIDEO_OUT_DPI) {
          cfg_flags->have_dpi_timings = 0;
          line[0] = '\0';
          return;
       }
    }
    if(strcmp(key, "enable_dpi_lcd") == 0) {
       cfg_flags->have_enable_dpi_lcd = 1;
       if (head->video_out != BMC64_VIDEO_OUT_DPI) {
          cfg_flags->have_enable_dpi_lcd = 0;
          line[0] = '\0';
          return;
       }
    }
    if(strcmp(key, "display_default_lcd") == 0) {
       cfg_flags->have_display_default_lcd = 1;
       if (head->video_out != BMC64_VIDEO_OUT_DPI) {
          cfg_flags->have_display_default_lcd = 0;
          line[0] = '\0';
          return;
       }
    }
    if(strcmp(key, "dpi_group") == 0) {
       cfg_flags->have_dpi_group = 1;
       if (head->video_out != BMC64_VIDEO_OUT_DPI) {
          cfg_flags->have_dpi_group = 0;
          line[0] = '\0';
          return;
       }
    }
    if(strcmp(key, "dpi_mode") == 0) {
       cfg_flags->have_dpi_mode = 1;
       if (head->video_out != BMC64_VIDEO_OUT_DPI) {
          cfg_flags->have_dpi_mode = 0;
          line[0] = '\0';
          return;
       }
    }
    if(strcmp(key, "dpi_output_format") == 0) {
       cfg_flags->have_dpi_output_format = 1;
       if (head->video_out != BMC64_VIDEO_OUT_DPI) {
          cfg_flags->have_dpi_output_format = 0;
          line[0] = '\0';
          return;
       }
    }

    struct machine_option* found = find_option(key, head->options);
    if (found) {
       snprintf(line, CONFIG_TXT_LINE_LEN, "%s=%s\n", key, found->value);
    }
  }
}


// Multi param version of apply_override where there are
// multiple parameters on a single line of text. This is
// a non-destructive update in that existing parameters
// will not be altered other than those found in the
// options list for the machine entry.  The following
// options are removed first:
// cycles_per_second, cycles_per_refresh, machine_timing
// serial, demo, audio_out, disk_partition
static int apply_override_m(char *line, struct machine_entry *head,
                            struct s_cfg_flags* cfg_flags) {
  if (strlen(line) > 0 && line[0] != '#') {
    char replacement[CMDLINE_LINE_LEN];
    char new_option[OPTION_SCRATCH_LEN];
    int pieno = 0;

    replacement[0] = '\0';

    line = trim(line);
    int total = strlen(line);
    if (total == 0) return 0;

    char *option = line;
    int pos = 0;
    int need_space = 0;
    while (pos < total) {
      char* next_option = strtok(option, " ");
      if (next_option == NULL) {
        break;
      }

      // Advance past this token for next iteration before
      // we muck with the option via strtok



      pos = (int)(next_option - line) + (int)strlen(next_option) + 1;



      char *key = next_option;
      char *value = strchr(next_option, '=');
      if (value != NULL) {
        *value++ = '\0';
      }
      if (key[0] == '\0') {
        option = line + pos;
        continue;
      }

      if (strcmp(key,"cycles_per_second") == 0) { cfg_flags->have_cycles_per_second = 1; }
      if (strcmp(key,"machine_timing") == 0) { cfg_flags->have_machine_timing = 1; }
      if (strcmp(key,"serial") == 0) { cfg_flags->have_serial = 1; }
      if (strcmp(key,"demo") == 0) { cfg_flags->have_demo = 1; }
      if (strcmp(key,"audio_out") == 0) { cfg_flags->have_audio_out = 1; }
      if (strcmp(key,"disk_partition") == 0) { cfg_flags->have_disk_partition = 1; }
      if (strcmp(key,"enable_dpi") == 0) { cfg_flags->have_enable_dpi = 1; }
      if (strcmp(key,"scaling_params") == 0) { cfg_flags->have_scaling_params = 1; }
      if (strcmp(key,"scaling_params2") == 0) { cfg_flags->have_scaling_params2 = 1; }
      if (strcmp(key,"raster_skip") == 0) { cfg_flags->have_raster_skip = 1; }
      if (strcmp(key,"raster_skip2") == 0) { cfg_flags->have_raster_skip2 = 1; }
      if (strcmp(key,"fb_size") == 0) { cfg_flags->have_fb_size = 1; }
      if (strcmp(key,"fb_display") == 0) { cfg_flags->have_fb_display = 1; }
      if (strcmp(key,"fb_pages") == 0) { cfg_flags->have_fb_pages = 1; }





      if (strcmp(key,"hdmi_group") == 0) { cfg_flags->have_hdmi_group = 1; }
      if (strcmp(key,"hdmi_mode") == 0) { cfg_flags->have_hdmi_mode = 1; }
      if (strcmp(key,"pi5kms_timings") == 0) {

        option = line + pos;
        continue;
      }








      if (strcmp(key, "audio_out") == 0 && value != NULL && value[0] != 0 &&
          find_option("audio_out", head->options) != NULL) {
         if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " ");}
         snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", key, value);
         pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
         need_space=1;
         option = line + pos;
         continue;
      }

      struct machine_option* found = find_option(key, head->options);
      if (found) {
         if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " ");}
         snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", key, found->value);
         pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
         need_space=1;
      } else {
         // Leave params we don't know about unchanged.
         if (strcmp(key,"cycles_per_refresh")!=0 &&
             strcmp(key,"cycles_per_second")!=0 &&
             strcmp(key,"machine_timing")!=0 &&
             strcmp(key,"serial")!=0 &&
             strcmp(key,"demo")!=0 &&
             strcmp(key,"audio_out")!=0 &&
             strcmp(key,"disk_partition")!=0 &&
             strcmp(key,"enable_dpi")!=0 &&
             strcmp(key,"raster_skip")!=0 &&
             strcmp(key,"raster_skip2")!=0 &&
             strcmp(key,"scaling_params")!=0 &&
             strcmp(key,"scaling_params2")!=0 &&
             strcmp(key,"fb_size")!=0 &&






             strcmp(key,"fb_pages")!=0 &&
             strcmp(key,"hdmi_group")!=0 &&
             strcmp(key,"hdmi_mode")!=0) {
            if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }





            if (value == NULL) {
              snprintf(new_option, OPTION_SCRATCH_LEN, "%s", key);
            } else if (strcmp(value, "(null)") == 0) {

              option = line + pos;
              continue;
            } else {

              pieno |= !aggiungi(replacement, sizeof(replacement), key);
              pieno |= !aggiungi(replacement, sizeof(replacement), "=");
              pieno |= !aggiungi(replacement, sizeof(replacement), value);
              new_option[0] = '\0';
            }
            pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
            need_space=1;
         }
      }

      option = line + pos;
    }

    // Now add params that should be present according to the entry.
    if (!cfg_flags->have_cycles_per_second) {
       struct machine_option* found = find_option("cycles_per_second", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_machine_timing) {
       struct machine_option* found = find_option("machine_timing", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_serial) {
       struct machine_option* found = find_option("serial", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_demo) {
       struct machine_option* found = find_option("demo", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_audio_out) {
       struct machine_option* found = find_option("audio_out", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_disk_partition) {
       struct machine_option* found = find_option("disk_partition", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_enable_dpi) {
       struct machine_option* found = find_option("enable_dpi", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_scaling_params) {
       struct machine_option* found = find_option("scaling_params", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_scaling_params2) {
       struct machine_option* found = find_option("scaling_params2", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_raster_skip) {
       struct machine_option* found = find_option("raster_skip", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_raster_skip2) {
       struct machine_option* found = find_option("raster_skip2", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_fb_size) {
       struct machine_option* found = find_option("fb_size", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_fb_display) {
       struct machine_option* found = find_option("fb_display", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_hdmi_group) {
       struct machine_option* found = find_option("hdmi_group", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }
    if (!cfg_flags->have_hdmi_mode) {
       struct machine_option* found = find_option("hdmi_mode", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }



    {
       struct machine_option* found = find_option("hdmi_timings", head->options);
       if (found && found->value[0] != '\0') {
          char tempi[VALUE_LEN];
          size_t t;
          snprintf(tempi, sizeof(tempi), "%s", found->value);
          for (t = 0; tempi[t] != '\0'; t++) {
             if (isspace((unsigned char)tempi[t])) tempi[t] = ',';
          }
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "pi5kms_timings=%s", tempi);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }

    if (!cfg_flags->have_fb_pages) {
       struct machine_option* found = find_option("fb_pages", head->options);
       if (found) {
          if (need_space) { pieno |= !aggiungi(replacement, sizeof(replacement), " "); }
          snprintf(new_option, OPTION_SCRATCH_LEN, "%s=%s", found->key, found->value);
          pieno |= !aggiungi(replacement, sizeof(replacement), new_option);
          need_space=1;
       }
    }

    if (pieno || !aggiungi(replacement, sizeof(replacement), "\n")) {


      printf("[CAMBIO] la riga di cmdline.txt non ci sta in %d byte:"
             " lasciata com'era\n", (int)sizeof(replacement));
      return ERROR_5;
    }
    strcpy(line, replacement);
  }
  return 0;
}


















#define BMC_PI3_CONFIG "/config-pi3.txt"
#define BMC_PI3_CONFIG_NUOVO "/config-pi3.new"
static char *bmc_pi3_pulita(char *s) {
  size_t n;
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  n = strlen(s);
  while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
    s[--n] = '\0';
  }
  return s;
}




static int bmc_pi3_male;

static int bmc_pi3_config_scrivi(const char *suffisso) {
  static char riga[CONFIG_TXT_LINE_LEN];
  static char altre[8][CONFIG_TXT_LINE_LEN];
  static char da[] = BMC_PI3_CONFIG_NUOVO, a[] = BMC_PI3_CONFIG;
  int n_altre = 0, in_pi3 = 0, i;
  FILE *fp = fopen(BMC_PI3_CONFIG, "r");
  if (fp != NULL) {
    while (fgets(riga, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *t = bmc_pi3_pulita(riga);
      if (*t == '[') {
        in_pi3 = strncmp(t, "[pi3]", 5) == 0;
        continue;
      }
      if (!in_pi3 || *t == '\0' || *t == '#') {
        continue;
      }
      if (strncmp(t, "arm_64bit=", 10) == 0) {

      } else if (strncmp(t, "kernel_address=", 15) != 0 && strncmp(t, "kernel=", 7) != 0 && n_altre < 8) {
        strncpy(altre[n_altre], t, CONFIG_TXT_LINE_LEN - 1);
        altre[n_altre][CONFIG_TXT_LINE_LEN - 1] = '\0';
        n_altre++;
      }
    }
    fclose(fp);
  }
  FILE *fp2 = fopen(BMC_PI3_CONFIG_NUOVO, "w");
  if (fp2 == NULL) {
    printf("[SWITCH] config-pi3.txt: %s non si apre\n", BMC_PI3_CONFIG_NUOVO);
    return -1;
  }




  fprintf(fp2, "[pi3]\narm_64bit=1\nkernel_address=0x80000\nkernel=kernel8-rpi3.img%s\n", suffisso);
  for (i = 0; i < n_altre; i++) {
    fprintf(fp2, "%s\n", altre[i]);
  }
  fprintf(fp2, "[all]\n");
  chiudi_nuovo(fp2);
  if (copy_file(da, a)) {
    printf("[SWITCH] config-pi3.txt: la copia da %s non riesce\n", BMC_PI3_CONFIG_NUOVO);
    return -1;
  }
  unlink(BMC_PI3_CONFIG_NUOVO);
  printf("[SWITCH] config-pi3.txt: [pi3] 64 bit, kernel=kernel8-rpi3.img%s (tutti i Pi 3)\n", suffisso);
  return 0;
}

static void chiudi_ultima_riga(FILE *in, FILE *out, const char *line) {
  size_t n = strlen(line);
  if (feof(in) && n > 0 && line[n - 1] != '\n') {
    fputc('\n', out);
    printf("[CAMBIO] l'ultima riga non aveva l'a capo: aggiunto\n");
  }
}







static const char *AUDIO_OUT_NOMI[4] = {"auto", "analog", "hdmi", "usb"};

int audio_out_apply(int scelta) {
  if (scelta < 0 || scelta > 3) {
    return ERROR_1;
  }
  FILE *fp = fopen("/cmdline.txt", "r");
  if (fp == NULL) {
    return ERROR_1;
  }
  FILE *fp2 = fopen("/cmdline.new", "w");
  if (fp2 == NULL) {
    fclose(fp);
    return ERROR_2;
  }

  char riga[CMDLINE_LINE_LEN];
  char nuova[CMDLINE_LINE_LEN];
  char coda[32];
  int prima = 1;
  int guaio = 0;

  snprintf(coda, sizeof(coda), "audio_out=%s", AUDIO_OUT_NOMI[scelta]);

  while (fgets(riga, CMDLINE_LINE_LEN, fp)) {





    if (!prima) {
      fputs(riga, fp2);
      chiudi_ultima_riga(fp, fp2, riga);
      continue;
    }
    prima = 0;

    size_t n = strlen(riga);
    if (n > 0 && riga[n - 1] != '\n' && !feof(fp)) {

      guaio = ERROR_5;
      fputs(riga, fp2);
      continue;
    }

    nuova[0] = 0;
    char *p = riga;
    while (*p) {
      while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
      if (!*p) break;
      char *fine = p;
      while (*fine && *fine != ' ' && *fine != '\t' && *fine != '\r' &&
             *fine != '\n') fine++;
      char salva = *fine;
      *fine = 0;





      size_t lp = strlen(p);
      int spazzatura = (lp >= 7 && strcmp(p + lp - 7, "=(null)") == 0);

      if (strncmp(p, "audio_out=", 10) != 0 && !spazzatura) {
        if (nuova[0] && !aggiungi(nuova, sizeof(nuova), " ")) guaio = ERROR_2;
        if (!aggiungi(nuova, sizeof(nuova), p)) guaio = ERROR_2;
      }
      *fine = salva;
      p = fine;
    }
    if (nuova[0] && !aggiungi(nuova, sizeof(nuova), " ")) guaio = ERROR_2;
    if (!aggiungi(nuova, sizeof(nuova), coda)) guaio = ERROR_2;
    if (guaio) {
      fclose(fp);
      fclose(fp2);
      unlink("/cmdline.new");
      return guaio;
    }
    fprintf(fp2, "%s\n", nuova);
  }

  fclose(fp);
  chiudi_nuovo(fp2);
  if (guaio) {
    unlink("/cmdline.new");
    return guaio;
  }
  if (prima) {

    unlink("/cmdline.new");
    return ERROR_6;
  }
  if (copy_file("/cmdline.new", "/cmdline.txt")) {
    return ERROR_3;
  }
  if (unlink("/cmdline.new")) {
    return ERROR_4;
  }
  printf("[AUDIO] cmdline.txt: %s\n", coda);
  return 0;
}






int cmdline_opzione(const char *chiave, const char *valore) {
  if (chiave == NULL || chiave[0] == 0) {
    return ERROR_1;
  }
  FILE *fp = fopen("/cmdline.txt", "r");
  if (fp == NULL) {
    return ERROR_1;
  }
  FILE *fp2 = fopen("/cmdline.new", "w");
  if (fp2 == NULL) {
    fclose(fp);
    return ERROR_2;
  }

  char riga[CMDLINE_LINE_LEN];
  char nuova[CMDLINE_LINE_LEN];
  char coda[96];
  char prefisso[48];
  size_t lpref;
  int prima = 1;
  int guaio = 0;

  snprintf(prefisso, sizeof(prefisso), "%s=", chiave);
  lpref = strlen(prefisso);
  coda[0] = 0;
  if (valore != NULL) {
    snprintf(coda, sizeof(coda), "%s=%s", chiave, valore);
  }

  while (fgets(riga, CMDLINE_LINE_LEN, fp)) {
    if (!prima) {
      fputs(riga, fp2);
      chiudi_ultima_riga(fp, fp2, riga);
      continue;
    }
    prima = 0;

    size_t n = strlen(riga);
    if (n > 0 && riga[n - 1] != '\n' && !feof(fp)) {
      guaio = ERROR_5;
      fputs(riga, fp2);
      continue;
    }

    nuova[0] = 0;
    char *p = riga;
    while (*p) {
      while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
      if (!*p) break;
      char *fine = p;
      while (*fine && *fine != ' ' && *fine != '\t' && *fine != '\r' &&
             *fine != '\n') fine++;
      char salva = *fine;
      *fine = 0;
      size_t lp = strlen(p);
      int spazzatura = (lp >= 7 && strcmp(p + lp - 7, "=(null)") == 0);
      if (strncmp(p, prefisso, lpref) != 0 && !spazzatura) {
        if (nuova[0] && !aggiungi(nuova, sizeof(nuova), " ")) guaio = ERROR_2;
        if (!aggiungi(nuova, sizeof(nuova), p)) guaio = ERROR_2;
      }
      *fine = salva;
      p = fine;
    }
    if (coda[0]) {
      if (nuova[0] && !aggiungi(nuova, sizeof(nuova), " ")) guaio = ERROR_2;
      if (!aggiungi(nuova, sizeof(nuova), coda)) guaio = ERROR_2;
    }
    if (guaio) {
      fclose(fp);
      fclose(fp2);
      unlink("/cmdline.new");
      return guaio;
    }
    fprintf(fp2, "%s\n", nuova);
  }

  fclose(fp);
  chiudi_nuovo(fp2);
  if (guaio) {
    unlink("/cmdline.new");
    return guaio;
  }
  if (prima) {
    unlink("/cmdline.new");
    return ERROR_6;
  }
  if (copy_file("/cmdline.new", "/cmdline.txt")) {
    return ERROR_3;
  }
  if (unlink("/cmdline.new")) {
    return ERROR_4;
  }
  printf("[CMDLINE] %s%s\n", valore != NULL ? coda : prefisso,
         valore != NULL ? "" : " tolta");
  return 0;
}












int porta_vga_leggi(void) {
  FILE *fp = fopen("/cmdline.txt", "r");
  if (fp == NULL) {
    return -1;
  }
  char riga[CMDLINE_LINE_LEN];
  int porta = -1;
  if (fgets(riga, CMDLINE_LINE_LEN, fp)) {
    char *p = riga;
    while (*p) {
      while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
      if (!*p) break;
      char *fine = p;
      while (*fine && *fine != ' ' && *fine != '\t' && *fine != '\r' &&
             *fine != '\n') fine++;
      if (fine - p == 11 && strncmp(p, "porta_vga=", 10) == 0 &&
          (p[10] == '0' || p[10] == '1')) {
        porta = p[10] - '0';
      }
      p = fine;
    }
  }
  fclose(fp);
  return porta;
}

int porta_vga_scrivi(int porta) {
  return cmdline_opzione("porta_vga",
                         porta == 0 ? "0" : (porta == 1 ? "1" : NULL));
}






int cmdline_cifra(const char *chiave) {
  char prefisso[48];
  size_t lpref;
  int cifra = -1;
  if (chiave == NULL || chiave[0] == 0) {
    return -1;
  }
  snprintf(prefisso, sizeof(prefisso), "%s=", chiave);
  lpref = strlen(prefisso);
  FILE *fp = fopen("/cmdline.txt", "r");
  if (fp == NULL) {
    return -1;
  }
  char riga[CMDLINE_LINE_LEN];
  if (fgets(riga, CMDLINE_LINE_LEN, fp)) {
    char *p = riga;
    while (*p) {
      while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
      if (!*p) break;
      char *fine = p;
      while (*fine && *fine != ' ' && *fine != '\t' && *fine != '\r' &&
             *fine != '\n') fine++;
      if ((size_t)(fine - p) == lpref + 1 &&
          strncmp(p, prefisso, lpref) == 0 &&
          p[lpref] >= '0' && p[lpref] <= '9') {
        cifra = p[lpref] - '0';
      }
      p = fine;
    }
  }
  fclose(fp);
  return cifra;
}


static int voce_vga(const struct machine_entry *e) {
  const char *d;
  for (d = e->desc; *d; d++) {
    if (toupper((unsigned char) d[0]) == 'V' &&
        toupper((unsigned char) d[1]) == 'G' &&
        toupper((unsigned char) d[2]) == 'A') {
      return 1;
    }
  }
  return 0;
}




int switch_porta_principale(const struct machine_entry *e, int porta_vga) {
  if (porta_vga != 0 && porta_vga != 1) {
    return -1;
  }
  if (e->video_out != BMC64_VIDEO_OUT_HDMI ||
      find_option("fb_display", e->options) != NULL) {
    return -1;
  }
  return voce_vga(e) ? porta_vga : 1 - porta_vga;
}

static int apply_cmdline(struct machine_entry* head, struct s_cfg_flags *cfg_flags) {
  FILE* fp = fopen("/cmdline.txt","r");
  if (fp == NULL) {
     return ERROR_1;
  }

  FILE* fp2 = fopen("/cmdline.new","w");
  if (fp2 == NULL) {
     fclose(fp);
     return ERROR_2;
  }

  char line[CMDLINE_LINE_LEN];
  int troppo_lunga = 0;
  int non_ci_sta = 0;

  while (fgets(line, CMDLINE_LINE_LEN, fp)) {




    size_t n = strlen(line);
    if (n > 0 && line[n - 1] != '\n' && !feof(fp)) {
      troppo_lunga = 1;
    }
    if (apply_override_m(line, head, cfg_flags) != 0) {
      non_ci_sta = 1;
    }
    fprintf(fp2,"%s",line);
    chiudi_ultima_riga(fp, fp2, line);
  }
  if (troppo_lunga) {
    printf("[CAMBIO] cmdline.txt ha una riga piu' lunga di %d byte\n",
           CMDLINE_LINE_LEN);
  }

  fclose(fp);
  chiudi_nuovo(fp2);
  if (troppo_lunga || non_ci_sta) {



    unlink("/cmdline.new");
    return ERROR_5;
  }

  if (copy_file("/cmdline.new","/cmdline.txt")) {
     return ERROR_3;
  }
  if (unlink("/cmdline.new")) {
     return ERROR_4;
  }
  return 0;
}











#define KERNEL_BEGIN "# BMC64-KERNEL-BEGIN"
#define KERNEL_END   "# BMC64-KERNEL-END"

static int is_kernel_line(const char *line) {
   const char *p = ltrim((char *)line);
   if (strncmp(p, "kernel", 6) != 0) return 0;
   p += 6;
   while (*p == ' ' || *p == '\t') p++;
   return *p == '=';
}

// Reads config.txt and creates config.txt.new, overwriting
// any config.txt related items from the machine_entry. If
// kernel param is absent, it will be added.








#define USER_BEGIN "# BMC64-USER-BEGIN"
#define USER_END   "# BMC64-USER-END"
static int sezione_utente(const char *p, const char *nome) {
  size_t n = strlen(nome);
  if (p[0] != '[' || strlen(p) != n + 2 || p[n + 1] != ']') {
    return 0;
  }
  for (size_t i = 0; i < n; i++) {
    char c = p[1 + i];
    if (c >= 'a' && c <= 'z') {
      c = c - 'a' + 'A';
    }
    if (c != nome[i]) {
      return 0;
    }
  }
  return 1;
}

static void scrivi_righe_utente(FILE *fp2, struct machine_entry *head) {
  if (strcmp(head->desc, "Safe") == 0) {
    printf("[UTENTE] Safe: user_config.txt non si applica\n");
    return;
  }
  FILE *u = fopen("/user_config.txt", "r");
  if (u == NULL) {
    return;
  }
  struct machine_option *t = find_option("machine_timing", head->options);
  const int pal = t != NULL && strncmp(t->value, "pal", 3) == 0;
  const int ntsc = t != NULL && strncmp(t->value, "ntsc", 4) == 0;
  int vale = 1;
  int scritte = 0;
  char riga[CONFIG_TXT_LINE_LEN];
  while (fgets(riga, sizeof(riga), u)) {
    char *p = trim(riga);
    if (p[0] == '\0' || p[0] == '#') {
      continue;
    }
    if (p[0] == '[') {
      if (sezione_utente(p, "PAL")) {
        vale = pal;
      } else if (sezione_utente(p, "NTSC")) {
        vale = ntsc;
      } else if (sezione_utente(p, "ALL")) {
        vale = 1;
      } else {
        vale = 0;
        printf("[UTENTE] la sezione %s di user_config.txt non e' [ALL], [PAL] o [NTSC]: saltata\n", p);
      }
      continue;
    }
    if (!vale || strchr(p, '=') == NULL) {
      continue;
    }
    if (scritte == 0) {
      fprintf(fp2, "%s (user_config.txt)\n[all]\n", USER_BEGIN);
    }
    fprintf(fp2, "%s\n", p);
    scritte++;
  }
  fclose(u);
  if (scritte > 0) {
    fprintf(fp2, "[all]\n%s\n", USER_END);
  }
  printf("[UTENTE] user_config.txt: %d righe in config.txt (%s)\n", scritte, pal ? "PAL" : (ntsc ? "NTSC" : "ne' PAL ne' NTSC"));
}

static int apply_config(struct machine_entry* head, int pi_model, struct s_cfg_flags *cfg_flags) {
  char kernel_name[VALUE_LEN];
  const char *suffisso = "";
  switch (pi_model) {
    case 0:
    case 1:
       strcpy(kernel_name,"kernel.img");
       break;
    case 2:
       strcpy(kernel_name,"kernel7.img");
       break;
    case 3:
#if defined(__aarch64__)



       strcpy(kernel_name,"kernel8-rpi3.img");
#else


       strcpy(kernel_name,"kernel8-32-rpi3.img");
#endif
       break;
    case 4:

       //






#if defined(__aarch64__)
       strcpy(kernel_name,"kernel8.img");
#else
       strcpy(kernel_name,"kernel7l.img");
#endif
       break;
    case 5:


       strcpy(kernel_name,"kernel_2712.img");
       break;
    default:
       return ERROR_5;
  }

  switch (head->class) {
     case BMC64_MACHINE_CLASS_C64:



        if (head->variante == 1 && pi_model != 3) {
           suffisso = ".c64-normale";
           strcat(kernel_name,suffisso);
        }
        break;
     case BMC64_MACHINE_CLASS_VIC20:
        suffisso = ".vic20";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_C128:
        suffisso = ".c128";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_PLUS4:
        suffisso = ".plus4";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_PLUS4EMU:
        suffisso = ".plus4emu";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_PET:
        suffisso = ".pet";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_SCPU64:

        suffisso = ".scpu64";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_C64DTV:

        suffisso = ".c64dtv";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_MEGA65:

        suffisso = ".mega65";
        strcat(kernel_name,suffisso);
        break;
     case BMC64_MACHINE_CLASS_C64U:

        suffisso = ".c64u";
        strcat(kernel_name,suffisso);
        break;
     default:
        return ERROR_6;
   }

  FILE* fp = fopen("/config.txt","r");
  if (fp == NULL) {
     return ERROR_7;
  }

  FILE* fp2 = fopen("/config.new","w");
  if (fp2 == NULL) {
     fclose(fp);
     return ERROR_8;
  }

  int is_custom = 0;
  struct machine_option* found = find_option("machine_timing", head->options);
  if (found && (strcmp(found->value, "ntsc-custom") == 0 || strcmp(found->value,"pal-custom") == 0)) {
    is_custom = 1;
  }






  {
    struct machine_option* gruppo = find_option("hdmi_group", head->options);
    struct machine_option* modo = find_option("hdmi_mode", head->options);
    if (gruppo && modo && atoi(gruppo->value) == 2 && atoi(modo->value) == 87 &&
        find_option("hdmi_timings", head->options) != NULL) {
      is_custom = 1;
    }
  }

  char line[CONFIG_TXT_LINE_LEN];
  cfg_flags->need_kernel=head->class != BMC64_MACHINE_CLASS_C64 ||
                        head->variante == 1;
#if defined(__aarch64__)
  const int per_famiglia = (pi_model == 3 || pi_model == 4 || pi_model == 5);
#else


  const int per_famiglia = (pi_model == 3);
#endif
  int nel_blocco = 0;
  int nel_utente = 0;
  while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
    if (strncmp(ltrim(line), USER_BEGIN, strlen(USER_BEGIN)) == 0) {
      nel_utente = 1;
      continue;
    }
    if (nel_utente) {
      if (strncmp(ltrim(line), USER_END, strlen(USER_END)) == 0) {
        nel_utente = 0;
      }
      continue;
    }
    if (per_famiglia) {
      if (strncmp(ltrim(line), KERNEL_BEGIN, strlen(KERNEL_BEGIN)) == 0) {
        nel_blocco = 1;
        continue;
      }
      if (nel_blocco) {
        if (strncmp(ltrim(line), KERNEL_END, strlen(KERNEL_END)) == 0) {
          nel_blocco = 0;
        }
        continue;
      }
      if (is_kernel_line(line)) {
        continue;
      }
    }
    apply_override_s(line, head, kernel_name, cfg_flags, is_custom);
    fprintf(fp2,"%s",line);
    chiudi_ultima_riga(fp, fp2, line);
  }

  if (per_famiglia) {
    if (cfg_flags->need_kernel) {


      fprintf(fp2, "%s %s\n", KERNEL_BEGIN, *suffisso ? suffisso + 1 : "c64");
      fprintf(fp2, "[pi4]\nkernel=kernel8.img%s\n", suffisso);
      fprintf(fp2, "[pi5]\nkernel=kernel_2712.img%s\n", suffisso);






      bmc_pi3_male = bmc_pi3_config_scrivi(suffisso) != 0;


      fprintf(fp2, "[all]\n%s\n", KERNEL_END);
    } else if (pi_model == 3) {







      bmc_pi3_male = bmc_pi3_config_scrivi("") != 0;
    }
  } else if (!cfg_flags->have_kernel && cfg_flags->need_kernel) {
    // This may have been overwritten by the pass above. If not present,

    fprintf(fp2,"kernel=%s\n", kernel_name);
  }




  if (!cfg_flags->have_gpu_mem) {
    found = find_option("gpu_mem", head->options);
    if (found) {
       int minimo = atoi(found->value);
       fprintf(fp2,"gpu_mem=%d\n",
               minimo > DEFAULT_GPU_MEM ? minimo : DEFAULT_GPU_MEM);
    }
  }

  // Ensure we add custom timings if present.
  if (is_custom) {
    if (!cfg_flags->have_hdmi_timings) {
       found = find_option("hdmi_timings", head->options);
       if (found) {
          fprintf(fp2,"hdmi_timings=%s\n", found->value);
       }
    }
    if (!cfg_flags->have_dpi_timings) {
       found = find_option("dpi_timings", head->options);
       if (found) {
          fprintf(fp2,"dpi_timings=%s\n", found->value);
       }
    }
    if (!cfg_flags->have_cvt) {
       found = find_option("hdmi_cvt", head->options);
       if (found) {
          fprintf(fp2,"hdmi_cvt=%s\n", found->value);
       }
    }
  }

  // Ensure we add dpi if necessary
  if (head->video_out == BMC64_VIDEO_OUT_DPI) {
     found = find_option("enable_dpi_lcd", head->options);
     if (found) {
        fprintf(fp2,"enable_dpi_lcd=%s\n", found->value);
     }

     found = find_option("display_default_lcd", head->options);
     if (found) {
        fprintf(fp2,"display_default_lcd=%s\n", found->value);
     }

     found = find_option("dpi_group", head->options);
     if (found) {
        fprintf(fp2,"dpi_group=%s\n", found->value);
     }

     found = find_option("dpi_mode", head->options);
     if (found) {
        fprintf(fp2,"dpi_mode=%s\n", found->value);
     }

     found = find_option("dpi_output_format", head->options);
     if (found) {
        fprintf(fp2,"dpi_output_format=%s\n", found->value);
     }
  }


  scrivi_righe_utente(fp2, head);

  fclose(fp);
  chiudi_nuovo(fp2);

  if (copy_file("/config.new","/config.txt")) {
    return ERROR_9;
  }
  if (unlink("/config.new")) {
    return ERROR_10;
  }
  return 0;
}



#define OC_BEGIN "# BMC64-OVERCLOCK-BEGIN"
#define OC_END   "# BMC64-OVERCLOCK-END"



#define GPU_BEGIN "# BMC64-GPUCLOCK-BEGIN"
#define GPU_END   "# BMC64-GPUCLOCK-END"

static int gpu_blocco_mio(const char *p, int tipo, int famiglia, int *pct);





















#define OCX_BEGIN "# BMC64-OCEXTRA-BEGIN"
#define OCX_END   "# BMC64-OCEXTRA-END"

static void ocx_tutto_auto(struct ocx_valori *v) {
   v->volt = v->temp = v->core = v->v3d = OCX_AUTO;
}

static int ocx_vuoto(const struct ocx_valori *v) {
   return v->volt == OCX_AUTO && v->temp == OCX_AUTO &&
          v->core == OCX_AUTO && v->v3d == OCX_AUTO;
}

static int ocx_numero(const char *p, const char *chiave) {
   const char *q = strstr(p, chiave);
   if (q == NULL) {
      return OCX_AUTO;
   }
   q += strlen(chiave);
   if (strncmp(q, "auto", 4) == 0) {
      return OCX_AUTO;
   }
   return atoi(q);
}




static int ocx_leggi_testa(const char *p, int tipo, int famiglia,
                           struct ocx_valori *v) {
   p += strlen(OCX_BEGIN);
   v->volt = ocx_numero(p, "volt=");
   v->temp = ocx_numero(p, "temp=");
   v->core = ocx_numero(p, "core=");
   v->v3d = ocx_numero(p, "v3d=");
   const char *q = strstr(p, "board-type=");
   if (q) {
      return tipo >= 0 && (int)strtol(q + 11, NULL, 0) == tipo;
   }
   q = strstr(p, "famiglia=");
   if (q) {
      return tipo < 0 && atoi(q + 9) == famiglia;
   }
   return 0;
}

static void ocx_campo(char *dove, size_t n, int valore) {
   if (valore == OCX_AUTO) {
      snprintf(dove, n, "auto");
   } else {
      snprintf(dove, n, "%d", valore);
   }
}


static void ocx_scrivi_blocco(FILE *fp2, const struct ocx_valori *v,
                              const char *section, const char *chi) {
   char volt[12], temp[12], core[12], v3d[12];
   if (ocx_vuoto(v)) {
      return;
   }
   ocx_campo(volt, sizeof(volt), v->volt);
   ocx_campo(temp, sizeof(temp), v->temp);
   ocx_campo(core, sizeof(core), v->core);
   ocx_campo(v3d, sizeof(v3d), v->v3d);
   fprintf(fp2, "%s volt=%s temp=%s core=%s v3d=%s %s\n", OCX_BEGIN, volt,
           temp, core, v3d, chi);
   fprintf(fp2, "%s\n", section);
   if (v->volt != OCX_AUTO) {
      fprintf(fp2, "over_voltage_delta=%d\n", v->volt * 1000);
   }
   if (v->temp != OCX_AUTO) {
      fprintf(fp2, "temp_limit=%d\n", v->temp);
   }

   if (v->core != OCX_AUTO) {
      fprintf(fp2, "core_freq=%d\n", v->core);
      fprintf(fp2, "core_freq_min=%d\n", v->core);
   }
   if (v->v3d != OCX_AUTO) {
      fprintf(fp2, "v3d_freq=%d\n", v->v3d);
      fprintf(fp2, "v3d_freq_min=%d\n", v->v3d);
   }
   fprintf(fp2, "[all]\n");
   fprintf(fp2, "%s\n", OCX_END);
}



static int ocx_volt_su(const struct ocx_valori *v) {
   return v->volt != OCX_AUTO && v->volt > 0;
}











static void gpu_scrivi_blocco(FILE *fp2, int pc, unsigned core, unsigned v3d,
                              const char *chi, const char *section,
                              int turbo) {
   const unsigned core_mhz = (unsigned)((int)core + ((int)core * pc) / 100);
   const unsigned v3d_mhz = (unsigned)((int)v3d + ((int)v3d * pc) / 100);
   fprintf(fp2, "%s %+d%% core=%u v3d=%u %s\n", GPU_BEGIN, pc, core, v3d, chi);
   fprintf(fp2, "%s\n", section);
   fprintf(fp2, "core_freq=%u\n", core_mhz);
   fprintf(fp2, "v3d_freq=%u\n", v3d_mhz);
   if (turbo) {

      fprintf(fp2, "force_turbo=1\n");
   } else {
      fprintf(fp2, "core_freq_min=%u\n", core_mhz);
      fprintf(fp2, "v3d_freq_min=%u\n", v3d_mhz);
   }

   fprintf(fp2, "[all]\n");
   fprintf(fp2, "%s\n", GPU_END);
}





static const char *oc_keys[] = {
   "arm_freq", "arm_freq_min", "over_voltage", "over_voltage_delta",
   "force_turbo", NULL
};

static int is_oc_line(const char *line) {
   const char *p = ltrim((char *)line);
   for (int i = 0; oc_keys[i]; i++) {
      size_t n = strlen(oc_keys[i]);
      if (strncmp(p, oc_keys[i], n) == 0) {
         const char *q = p + n;
         while (*q == ' ' || *q == '\t') q++;
         if (*q == '=') return 1;
      }
   }
   return 0;
}





















struct oc_blocco {
   int c_e;
   int pct;
   int stock;
   int tipo;
   int famiglia;
};


static void oc_leggi_testa(const char *p, struct oc_blocco *b) {
   memset(b, 0, sizeof(*b));
   p += strlen(OC_BEGIN);
   while (*p == ' ' || *p == '\t') p++;
   if (*p == '+') p++;
   b->pct = atoi(p);
   const char *q = strstr(p, "stock=");
   b->stock = q ? atoi(q + 6) : 0;
   q = strstr(p, "board-type=");
   b->tipo = q ? (int)strtol(q + 11, NULL, 0) : -1;
   b->c_e = 1;
}

static int oc_famiglia(int pi_model) {

   return pi_model >= 5 ? 5 : pi_model == 3 ? 3 : 4;
}



static void oc_trova(int tipo_qui, int famiglia_qui, struct oc_blocco *trovato) {
   struct oc_blocco b, vecchio;
   char line[CONFIG_TXT_LINE_LEN];
   int dentro = 0;

   memset(trovato, 0, sizeof(*trovato));
   memset(&vecchio, 0, sizeof(vecchio));
   memset(&b, 0, sizeof(b));
   FILE* fp = fopen("/config.txt","r");
   if (fp == NULL) {
      return;
   }
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (strncmp(p, OC_BEGIN, strlen(OC_BEGIN)) == 0) {
         oc_leggi_testa(p, &b);
         dentro = 1;
         if (b.tipo >= 0 && b.tipo == tipo_qui) {
            *trovato = b;
            break;
         }
         continue;
      }
      if (!dentro) {
         continue;
      }
      if (strncmp(p, OC_END, strlen(OC_END)) == 0) {
         dentro = 0;
         continue;
      }
      if (b.tipo < 0 && b.famiglia == 0) {
         if (strncmp(p, "[pi4]", 5) == 0) b.famiglia = 4;
         else if (strncmp(p, "[pi5]", 5) == 0) b.famiglia = 5;
         if (b.famiglia == famiglia_qui && !vecchio.c_e) {
            vecchio = b;
         }
      }
   }
   fclose(fp);
   if (!trovato->c_e && vecchio.c_e) {
      *trovato = vecchio;
   }
}















int oc_livello_pct(int level) {
   if (level == 3) return 25;
   if (level == 4) return 30;
   return level * 10;
}








int oc_livello_max(int pi_model) {
   return pi_model >= 4 ? 4 : 2;
}











int oc_cpu_livello_max(int pi_model) {
   if (pi_model == 4) {
      return 2;
   }
   return oc_livello_max(pi_model);
}



static int oc_livello_di_pct(int pct, int pi_model) {
   int livello = 0;
   if (pct >= 30) livello = 4;
   else if (pct >= 25) livello = 3;
   else if (pct >= 20) livello = 2;
   else if (pct >= 10) livello = 1;
   else if (pct <= -20) livello = -2;
   else if (pct <= -10) livello = -1;
   if (livello > oc_livello_max(pi_model)) {
      livello = oc_livello_max(pi_model);
   }
   return livello;
}





int overclock_current(void) {
   struct oc_blocco b;
   oc_trova(circle_board_type(), oc_famiglia(circle_get_model()), &b);
   if (!b.c_e) return 0;

   return oc_livello_di_pct(b.pct, circle_get_model());
}


int overclock_stock_mhz(void) {
   int pi_model = circle_get_model();
   int tipo = circle_board_type();
   struct oc_blocco b;
   int adesso = (int)circle_arm_max_mhz();
   int stock;

   oc_trova(tipo, oc_famiglia(pi_model), &b);
   if (b.c_e && b.stock > 0) {
      stock = b.stock;
   } else if (b.c_e && b.pct != 0 && adesso > 0) {

      stock = adesso * 100 / (100 + b.pct);
   } else {
      stock = adesso;
   }
   if (stock < 600 || stock > 4000) {

      if (pi_model >= 5) stock = 2400;
      else if (pi_model == 3) stock = tipo == 0x08 ? 1200 : 1400;
      else if (tipo == 0x13) stock = 1800;
      else stock = 1500;
   }
   return stock;
}

#define OC_RIGHE_BLOCCO 16


static void oc_scrivi(FILE *fp2, const char *riga) {
   size_t n = strlen(riga);
   fprintf(fp2, "%s", riga);
   if (n == 0 || riga[n - 1] != '\n') {
      fprintf(fp2, "\n");
   }
}





int overclock_apply(int level, int pi_model) {
   const char *volt_key;
   int volt[5] = {0, 0, 0, 0, 0};
   char section[24];
   const int tipo = circle_board_type();
   const int famiglia = oc_famiglia(pi_model);

   switch (pi_model) {
      case 3:





         volt_key = "over_voltage";
         volt[0] = 0; volt[1] = 4; volt[2] = 6;
         if (level > 1) {
            level = 1;
         }
         break;
      case 4:
         volt_key = "over_voltage";
         volt[0] = 0; volt[1] = 2; volt[2] = 6;
         break;
      case 5:


         volt_key = "over_voltage_delta";
         volt[0] = 0; volt[1] = 25000; volt[2] = 50000;


         volt[3] = 62500; volt[4] = 75000;
         break;
      default:
         return ERROR_11;
   }


   if (pi_model == 4) {
      volt[3] = 6;
      volt[4] = 6;
   }
   if (tipo >= 0) {
      snprintf(section, sizeof(section), "[board-type=0x%02x]", tipo);
   } else {
      strcpy(section, famiglia == 5 ? "[pi5]" : "[pi4]");
   }


   if (level < -2 || level > oc_cpu_livello_max(pi_model)) {
      level = 0;
   }






   int sdram_su = sdramclock_current() > 0;
   if (level < 0 && sdram_su) {
      const int e = sdramclock_apply(0, pi_model);
      if (e != 0) {
         return e;
      }
      printf("[OC] CPU sotto lo Stock: la SDRAM torna allo Stock\n");
      sdram_su = 0;
   }



   const unsigned stock_mhz = (unsigned)overclock_stock_mhz();

   FILE* fp = fopen("/config.txt","r");
   if (fp == NULL) {
      return ERROR_7;
   }
   FILE* fp2 = fopen("/config.new","w");
   if (fp2 == NULL) {
      fclose(fp);
      return ERROR_8;
   }





   static char blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   int righe = 0;
   int in_block = 0;
   int in_gpu = 0;
   struct oc_blocco b;
   char line[CONFIG_TXT_LINE_LEN];

   static char gpu_blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   int gpu_righe = 0, gpu_mio = 0, gpu_pct = 0, gpu_rifare = 0;
   unsigned gpu_core = 0, gpu_v3d = 0;
   char gpu_chi[32];

   static char ocx_blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   int ocx_righe = 0, in_ocx = 0, ocx_mio = 0, ocx_rifare = 0;
   struct ocx_valori ocx_letto;
   ocx_tutto_auto(&ocx_letto);

   memset(&b, 0, sizeof(b));
   if (tipo >= 0) {
      snprintf(gpu_chi, sizeof(gpu_chi), "board-type=0x%02x", tipo);
   } else {
      snprintf(gpu_chi, sizeof(gpu_chi), "famiglia=%d", famiglia);
   }
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);




      if (!in_gpu && !in_block && strncmp(p, GPU_BEGIN, strlen(GPU_BEGIN)) == 0) {
         in_gpu = 1;
         gpu_righe = 0;
         gpu_mio = gpu_blocco_mio(p, tipo, famiglia, &gpu_pct);
         if (gpu_mio) {
            const char *q = strstr(p, "core=");
            gpu_core = q ? (unsigned)atoi(q + 5) : 0;
            q = strstr(p, "v3d=");
            gpu_v3d = q ? (unsigned)atoi(q + 4) : 0;
         }
      }
      if (in_gpu) {
         in_gpu = strncmp(p, GPU_END, strlen(GPU_END)) != 0;
         if (gpu_mio) {
            if (gpu_righe < OC_RIGHE_BLOCCO) {
               strcpy(gpu_blocco[gpu_righe++], line);
            }
            if (!in_gpu) {
               gpu_rifare = 1;
            }
         } else {
            fprintf(fp2, "%s", line);
            chiudi_ultima_riga(fp, fp2, line);
         }
         continue;
      }



      if (!in_ocx && !in_block && strncmp(p, OCX_BEGIN, strlen(OCX_BEGIN)) == 0) {
         struct ocx_valori letto;
         in_ocx = 1;
         ocx_righe = 0;
         ocx_mio = ocx_leggi_testa(p, tipo, famiglia, &letto);
         if (ocx_mio) {
            ocx_letto = letto;
         }
      }
      if (in_ocx) {
         if (ocx_righe < OC_RIGHE_BLOCCO) {
            strcpy(ocx_blocco[ocx_righe++], line);
         }
         if (strncmp(p, OCX_END, strlen(OCX_END)) == 0) {
            in_ocx = 0;
            if (ocx_mio) {
               ocx_rifare = 1;
            } else {
               for (int i = 0; i < ocx_righe; i++) {
                  oc_scrivi(fp2, ocx_blocco[i]);
               }
            }
         }
         continue;
      }
      if (!in_block && strncmp(p, OC_BEGIN, strlen(OC_BEGIN)) == 0) {
         oc_leggi_testa(p, &b);
         in_block = 1;
         righe = 0;
         strcpy(blocco[righe++], line);
         continue;
      }
      if (in_block) {
         if (b.tipo < 0 && b.famiglia == 0) {
            if (strncmp(p, "[pi4]", 5) == 0) b.famiglia = 4;
            else if (strncmp(p, "[pi5]", 5) == 0) b.famiglia = 5;
         }
         if (righe < OC_RIGHE_BLOCCO) {
            strcpy(blocco[righe++], line);
         }
         if (strncmp(p, OC_END, strlen(OC_END)) == 0) {
            in_block = 0;
            const int di_questo_pi = b.tipo >= 0
                                     ? b.tipo == tipo
                                     : (b.famiglia == 0 || b.famiglia == famiglia);
            if (!di_questo_pi) {
               for (int i = 0; i < righe; i++) {
                  oc_scrivi(fp2, blocco[i]);
               }
            }
         }
         continue;
      }
      // Also drop a stray arm_freq written by hand, so there is exactly one

      if (is_oc_line(line)) continue;
      fprintf(fp2, "%s", line);
      chiudi_ultima_riga(fp, fp2, line);
   }
   fclose(fp);

   if (in_block) {
      for (int i = 0; i < righe; i++) {
         oc_scrivi(fp2, blocco[i]);
      }
   }
   if (in_gpu && gpu_mio) {
      for (int i = 0; i < gpu_righe; i++) {
         oc_scrivi(fp2, gpu_blocco[i]);
      }
   }

   unsigned mhz = stock_mhz;
   if (level != 0) {
      int pct = oc_livello_pct(level);
      mhz = (unsigned)((int)stock_mhz + ((int)stock_mhz * pct) / 100);
      if (tipo >= 0) {
         fprintf(fp2, "%s %+d%% stock=%u board-type=0x%02x\n", OC_BEGIN, pct,
                 stock_mhz, tipo);
      } else {
         fprintf(fp2, "%s %+d%% stock=%u\n", OC_BEGIN, pct, stock_mhz);
      }
      fprintf(fp2, "%s\n", section);
      fprintf(fp2, "arm_freq=%u\n", mhz);
      if (level > 0) {
         fprintf(fp2, "%s=%d\n", volt_key, volt[level]);
      }











      if (level < 0) {
         fprintf(fp2, "force_turbo=1\n");
      }


      fprintf(fp2, "[all]\n");
      fprintf(fp2, "%s\n", OC_END);
   }

   if (in_ocx) {
      for (int i = 0; i < ocx_righe; i++) {
         oc_scrivi(fp2, ocx_blocco[i]);
      }
   }


   if (ocx_rifare && (level > 0 || (level < 0 && ocx_volt_su(&ocx_letto)))) {
      ocx_letto.volt = OCX_AUTO;
   }


   if (gpu_rifare) {
      if (gpu_core == 0 || gpu_v3d == 0) {
         gpuclock_di_serie(pi_model, &gpu_core, &gpu_v3d);
      }
      gpu_scrivi_blocco(fp2, gpu_pct, gpu_core, gpu_v3d, gpu_chi, section,
                        level <= 0 && !sdram_su &&
                        !(ocx_rifare && ocx_volt_su(&ocx_letto)));
   }
   if (ocx_rifare) {
      ocx_scrivi_blocco(fp2, &ocx_letto, section, gpu_chi);
   }
   printf("[OC] scheda 0x%02x, di serie %u MHz, livello %d -> %u MHz\n",
          tipo & 0xFF, stock_mhz, level, mhz);

   chiudi_nuovo(fp2);

   if (copy_file("/config.new","/config.txt")) {
      return ERROR_9;
   }
   if (unlink("/config.new")) {
      return ERROR_10;
   }
   return 0;
}



































static int is_gpu_line(const char *line) {
   static const char *chiavi[] = { "core_freq", "v3d_freq", "gpu_freq", NULL };
   const char *p = ltrim((char *)line);
   for (int i = 0; chiavi[i]; i++) {
      size_t n = strlen(chiavi[i]);
      if (strncmp(p, chiavi[i], n) == 0) {
         const char *q = p + n;
         while (*q == ' ' || *q == '\t') q++;
         if (*q == '=') return 1;
      }
   }
   return 0;
}


void gpuclock_di_serie(int pi_model, unsigned *core, unsigned *v3d) {
   if (oc_famiglia(pi_model) == 5) {
      *core = 910;
      *v3d = 960;
   } else if (oc_famiglia(pi_model) == 3) {

      *core = 400;
      *v3d = 300;
   } else {
      *core = 500;
      *v3d = 500;
   }
}



static int gpu_blocco_mio(const char *p, int tipo, int famiglia, int *pct) {
   p += strlen(GPU_BEGIN);
   while (*p == ' ' || *p == '\t') p++;
   if (*p == '+') p++;
   *pct = atoi(p);
   const char *q = strstr(p, "board-type=");
   if (q) {
      return tipo >= 0 && (int)strtol(q + 11, NULL, 0) == tipo;
   }
   q = strstr(p, "famiglia=");
   if (q) {
      return tipo < 0 && atoi(q + 9) == famiglia;
   }
   return 0;
}



int gpuclock_current(void) {
   char line[CONFIG_TXT_LINE_LEN];
   const int tipo = circle_board_type();
   const int famiglia = oc_famiglia(circle_get_model());
   int pct = 0, livello = 0;
   FILE* fp = fopen("/config.txt","r");
   if (fp == NULL) {
      return 0;
   }
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (strncmp(p, GPU_BEGIN, strlen(GPU_BEGIN)) == 0 &&
          gpu_blocco_mio(p, tipo, famiglia, &pct)) {

         livello = oc_livello_di_pct(pct, circle_get_model());
         break;
      }
   }
   fclose(fp);
   return livello;
}




int gpuclock_apply(int level, int pi_model) {
   char section[24];
   char chi[32];
   const int tipo = circle_board_type();
   const int famiglia = oc_famiglia(pi_model);
   unsigned core, v3d;

   if (pi_model != 3 && pi_model != 4 && pi_model != 5) {
      return ERROR_11;
   }


   if (level < 0 || level > oc_livello_max(pi_model)) {
      level = 0;
   }
   gpuclock_di_serie(pi_model, &core, &v3d);




   const int turbo = overclock_current() <= 0 && sdramclock_current() <= 0;
   if (tipo >= 0) {
      snprintf(section, sizeof(section), "[board-type=0x%02x]", tipo);
      snprintf(chi, sizeof(chi), "board-type=0x%02x", tipo);
   } else {
      strcpy(section, famiglia == 5 ? "[pi5]" : "[pi4]");
      snprintf(chi, sizeof(chi), "famiglia=%d", famiglia);
   }

   FILE* fp = fopen("/config.txt","r");
   if (fp == NULL) {
      return ERROR_7;
   }
   FILE* fp2 = fopen("/config.new","w");
   if (fp2 == NULL) {
      fclose(fp);
      return ERROR_8;
   }



   static char blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   int righe = 0, in_block = 0, mio = 0, pct = 0;
   char line[CONFIG_TXT_LINE_LEN];


   static char ocx_blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   int ocx_righe = 0, in_ocx = 0, ocx_mio = 0, ocx_rifare = 0;
   struct ocx_valori ocx_letto;
   ocx_tutto_auto(&ocx_letto);
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (!in_ocx && !in_block && strncmp(p, OCX_BEGIN, strlen(OCX_BEGIN)) == 0) {
         struct ocx_valori letto;
         in_ocx = 1;
         ocx_righe = 0;
         ocx_mio = ocx_leggi_testa(p, tipo, famiglia, &letto);
         if (ocx_mio) {
            ocx_letto = letto;
         }
      }
      if (in_ocx) {
         if (ocx_righe < OC_RIGHE_BLOCCO) {
            strcpy(ocx_blocco[ocx_righe++], line);
         }
         if (strncmp(p, OCX_END, strlen(OCX_END)) == 0) {
            in_ocx = 0;
            if (ocx_mio) {
               ocx_rifare = 1;
            } else {
               for (int i = 0; i < ocx_righe; i++) {
                  oc_scrivi(fp2, ocx_blocco[i]);
               }
            }
         }
         continue;
      }
      if (!in_block && strncmp(p, GPU_BEGIN, strlen(GPU_BEGIN)) == 0) {
         in_block = 1;
         righe = 0;
         mio = gpu_blocco_mio(p, tipo, famiglia, &pct);
         strcpy(blocco[righe++], line);
         continue;
      }
      if (in_block) {
         if (righe < OC_RIGHE_BLOCCO) {
            strcpy(blocco[righe++], line);
         }
         if (strncmp(p, GPU_END, strlen(GPU_END)) == 0) {
            in_block = 0;
            if (!mio) {
               for (int i = 0; i < righe; i++) {
                  oc_scrivi(fp2, blocco[i]);
               }
            }
         }
         continue;
      }
      if (is_gpu_line(line)) continue;
      fprintf(fp2, "%s", line);
      chiudi_ultima_riga(fp, fp2, line);
   }
   fclose(fp);

   if (in_block) {
      for (int i = 0; i < righe; i++) {
         oc_scrivi(fp2, blocco[i]);
      }
   }
   if (in_ocx) {
      for (int i = 0; i < ocx_righe; i++) {
         oc_scrivi(fp2, ocx_blocco[i]);
      }
   }


   if (ocx_rifare) {
      ocx_letto.core = OCX_AUTO;
      ocx_letto.v3d = OCX_AUTO;
   }

   unsigned core_mhz = core, v3d_mhz = v3d;
   if (level != 0) {
      const int pc = oc_livello_pct(level);
      core_mhz = (unsigned)((int)core + ((int)core * pc) / 100);
      v3d_mhz = (unsigned)((int)v3d + ((int)v3d * pc) / 100);

      gpu_scrivi_blocco(fp2, pc, core, v3d, chi, section,
                        turbo && !(ocx_rifare && ocx_volt_su(&ocx_letto)));
   }
   if (ocx_rifare) {
      ocx_scrivi_blocco(fp2, &ocx_letto, section, chi);
   }
   printf("[GPU] scheda 0x%02x, di serie core %u v3d %u MHz, livello %d -> core %u v3d %u MHz\n",
          tipo & 0xFF, core, v3d, level, core_mhz, v3d_mhz);

   chiudi_nuovo(fp2);

   if (copy_file("/config.new","/config.txt")) {
      return ERROR_9;
   }
   if (unlink("/config.new")) {
      return ERROR_10;
   }
   return 0;
}































#define SDRAM_BEGIN "# BMC64-SDRAMCLOCK-BEGIN"
#define SDRAM_END   "# BMC64-SDRAMCLOCK-END"


int sdramclock_di_serie(void) {
   const int tipo = circle_board_type();
   return (tipo == 0x0d || tipo == 0x0e) ? 500 : 450;
}



static int sdram_blocco_mio(const char *p, int tipo, int famiglia, int *pct) {
   p += strlen(SDRAM_BEGIN);
   while (*p == ' ' || *p == '\t') p++;
   if (*p == '+') p++;
   *pct = atoi(p);
   const char *q = strstr(p, "board-type=");
   if (q) {
      return tipo >= 0 && (int)strtol(q + 11, NULL, 0) == tipo;
   }
   q = strstr(p, "famiglia=");
   if (q) {
      return tipo < 0 && atoi(q + 9) == famiglia;
   }
   return 0;
}



int sdramclock_current(void) {
   char line[CONFIG_TXT_LINE_LEN];
   const int tipo = circle_board_type();
   const int famiglia = oc_famiglia(circle_get_model());
   int pct = 0, livello = 0;
   FILE *fp = fopen("/config.txt", "r");
   if (fp == NULL) {
      return 0;
   }
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (strncmp(p, SDRAM_BEGIN, strlen(SDRAM_BEGIN)) == 0 &&
          sdram_blocco_mio(p, tipo, famiglia, &pct)) {
         livello = pct >= 10 ? 1 : pct <= -10 ? -1 : 0;
         break;
      }
   }
   fclose(fp);
   return livello;
}

static int is_sdram_line(const char *line) {
   static const char *chiavi[] = { "sdram_freq", "sdram_freq_min",
                                   "over_voltage_sdram", "over_voltage_sdram_c",
                                   "over_voltage_sdram_i", "over_voltage_sdram_p",
                                   NULL };
   const char *p = ltrim((char *)line);
   for (int i = 0; chiavi[i]; i++) {
      size_t n = strlen(chiavi[i]);
      if (strncmp(p, chiavi[i], n) == 0) {
         const char *q = p + n;
         while (*q == ' ' || *q == '\t') q++;
         if (*q == '=') return 1;
      }
   }
   return 0;
}


int sdramclock_apply(int level, int pi_model) {
   char section[24];
   char chi[32];
   const int tipo = circle_board_type();
   const int famiglia = oc_famiglia(pi_model);

   if (pi_model != 3) {
      return ERROR_11;
   }
   if (level < -1 || level > 1) {
      level = 0;
   }


   const int cpu = overclock_current();
   if (level > 0 && cpu < 0) {
      return ERROR_11;
   }
   const int stock = sdramclock_di_serie();


   const int gpu_turbo = cpu <= 0 && level <= 0;
   if (tipo >= 0) {
      snprintf(section, sizeof(section), "[board-type=0x%02x]", tipo);
      snprintf(chi, sizeof(chi), "board-type=0x%02x", tipo);
   } else {
      strcpy(section, "[pi3]");
      snprintf(chi, sizeof(chi), "famiglia=%d", famiglia);
   }

   FILE* fp = fopen("/config.txt","r");
   if (fp == NULL) {
      return ERROR_7;
   }
   FILE* fp2 = fopen("/config.new","w");
   if (fp2 == NULL) {
      fclose(fp);
      return ERROR_8;
   }




   static char blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   static char gpu_blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   int righe = 0, in_block = 0, mio = 0, pct = 0;
   int gpu_righe = 0, in_gpu = 0, gpu_mio = 0, gpu_pct = 0, gpu_rifare = 0;
   unsigned gpu_core = 0, gpu_v3d = 0;
   char line[CONFIG_TXT_LINE_LEN];
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (!in_gpu && !in_block && strncmp(p, GPU_BEGIN, strlen(GPU_BEGIN)) == 0) {
         in_gpu = 1;
         gpu_righe = 0;
         gpu_mio = gpu_blocco_mio(p, tipo, famiglia, &gpu_pct);
         if (gpu_mio) {
            const char *q = strstr(p, "core=");
            gpu_core = q ? (unsigned)atoi(q + 5) : 0;
            q = strstr(p, "v3d=");
            gpu_v3d = q ? (unsigned)atoi(q + 4) : 0;
         }
      }
      if (in_gpu) {
         in_gpu = strncmp(p, GPU_END, strlen(GPU_END)) != 0;
         if (gpu_mio) {
            if (gpu_righe < OC_RIGHE_BLOCCO) {
               strcpy(gpu_blocco[gpu_righe++], line);
            }
            if (!in_gpu) {
               gpu_rifare = 1;
            }
         } else {
            fprintf(fp2, "%s", line);
            chiudi_ultima_riga(fp, fp2, line);
         }
         continue;
      }
      if (!in_block && strncmp(p, SDRAM_BEGIN, strlen(SDRAM_BEGIN)) == 0) {
         in_block = 1;
         righe = 0;
         mio = sdram_blocco_mio(p, tipo, famiglia, &pct);
         strcpy(blocco[righe++], line);
         continue;
      }
      if (in_block) {
         if (righe < OC_RIGHE_BLOCCO) {
            strcpy(blocco[righe++], line);
         }
         if (strncmp(p, SDRAM_END, strlen(SDRAM_END)) == 0) {
            in_block = 0;
            if (!mio) {
               for (int i = 0; i < righe; i++) {
                  oc_scrivi(fp2, blocco[i]);
               }
            }
         }
         continue;
      }
      if (is_sdram_line(line)) continue;
      fprintf(fp2, "%s", line);
      chiudi_ultima_riga(fp, fp2, line);
   }
   fclose(fp);

   if (in_block) {
      for (int i = 0; i < righe; i++) {
         oc_scrivi(fp2, blocco[i]);
      }
   }
   if (in_gpu && gpu_mio) {
      for (int i = 0; i < gpu_righe; i++) {
         oc_scrivi(fp2, gpu_blocco[i]);
      }
   }

   unsigned mhz = (unsigned)stock;
   if (level != 0) {
      const int pc = level * 10;
      mhz = (unsigned)(stock + (stock * pc) / 100);
      fprintf(fp2, "%s %+d%% stock=%d %s\n", SDRAM_BEGIN, pc, stock, chi);
      fprintf(fp2, "%s\n", section);
      fprintf(fp2, "sdram_freq=%u\n", mhz);
      if (level > 0) {
         fprintf(fp2, "over_voltage_sdram=4\n");
      }
      fprintf(fp2, "[all]\n");
      fprintf(fp2, "%s\n", SDRAM_END);
   }
   if (gpu_rifare) {
      if (gpu_core == 0 || gpu_v3d == 0) {
         gpuclock_di_serie(pi_model, &gpu_core, &gpu_v3d);
      }
      gpu_scrivi_blocco(fp2, gpu_pct, gpu_core, gpu_v3d, chi, section,
                        gpu_turbo);
   }
   printf("[SDRAM] scheda 0x%02x, di serie %d MHz, livello %d -> %u MHz\n",
          tipo & 0xFF, stock, level, mhz);

   chiudi_nuovo(fp2);

   if (copy_file("/config.new","/config.txt")) {
      return ERROR_9;
   }
   if (unlink("/config.new")) {
      return ERROR_10;
   }
   return 0;
}







void ocx_limiti(int pi_model, int *core_min, int *core_max, int *v3d_min,
                int *v3d_max) {
   if (oc_famiglia(pi_model) == 5) {
      *core_min = 910;
      *core_max = 1200;
      *v3d_min = 960;

      *v3d_max = 1250;
   } else {
      *core_min = 500;
      *core_max = 800;
      *v3d_min = 500;
      *v3d_max = 800;
   }
}


void ocx_current(struct ocx_valori *v) {
   char line[CONFIG_TXT_LINE_LEN];
   const int tipo = circle_board_type();
   const int famiglia = oc_famiglia(circle_get_model());
   struct ocx_valori letto;
   ocx_tutto_auto(v);
   FILE *fp = fopen("/config.txt", "r");
   if (fp == NULL) {
      return;
   }
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (strncmp(p, OCX_BEGIN, strlen(OCX_BEGIN)) == 0 &&
          ocx_leggi_testa(p, tipo, famiglia, &letto)) {
         *v = letto;
         break;
      }
   }
   fclose(fp);
}




int ocx_valido(const struct ocx_valori *v, int pi_model, int cpu_livello) {
   int cmin, cmax, vmin, vmax;
   ocx_limiti(pi_model, &cmin, &cmax, &vmin, &vmax);
   if (v->volt != OCX_AUTO &&
       (v->volt < -100 || v->volt > 100 || v->volt % 5 != 0)) {
      return 1;
   }
   if (v->temp != OCX_AUTO && (v->temp < 60 || v->temp > 85)) {
      return 1;
   }
   if (v->core != OCX_AUTO && (v->core < cmin || v->core > cmax)) {
      return 1;
   }
   if (v->v3d != OCX_AUTO && (v->v3d < vmin || v->v3d > vmax)) {
      return 1;
   }
   if (v->volt != OCX_AUTO && cpu_livello > 0) {
      return 2;
   }
   if (ocx_volt_su(v) && cpu_livello < 0) {
      return 3;
   }
   return 0;
}


static int ocx_riga_sparsa(const char *line, const struct ocx_valori *v) {
   static const char *volt[] = { "over_voltage", "over_voltage_delta", NULL };
   static const char *temp[] = { "temp_limit", NULL };
   static const char *core[] = { "core_freq", "core_freq_min", "gpu_freq", NULL };
   static const char *v3d[] = { "v3d_freq", "v3d_freq_min", "gpu_freq", NULL };
   const char **gruppi[4] = { volt, temp, core, v3d };
   const int scelto[4] = { v->volt != OCX_AUTO, v->temp != OCX_AUTO,
                           v->core != OCX_AUTO, v->v3d != OCX_AUTO };
   const char *p = ltrim((char *)line);
   for (int g = 0; g < 4; g++) {
      if (!scelto[g]) {
         continue;
      }
      for (int i = 0; gruppi[g][i]; i++) {
         size_t n = strlen(gruppi[g][i]);
         if (strncmp(p, gruppi[g][i], n) == 0) {
            const char *q = p + n;
            while (*q == ' ' || *q == '\t') q++;
            if (*q == '=') return 1;
         }
      }
   }
   return 0;
}



static int ocx_ricopia(void) {
   if (copy_file("/config.txt", "/config.bak")) {
      return ERROR_9;
   }
   if (copy_file("/config.new", "/config.txt")) {
      copy_file("/config.bak", "/config.txt");
      return ERROR_9;
   }
   if (unlink("/config.new")) {
      return ERROR_10;
   }
   return 0;
}

int ocx_apply(const struct ocx_valori *v, int pi_model) {
   char section[24], chi[32];
   const int tipo = circle_board_type();
   const int famiglia = oc_famiglia(pi_model);

   if (pi_model != 4 && pi_model != 5) {
      return ERROR_11;
   }
   if (ocx_valido(v, pi_model, overclock_current()) != 0) {
      return ERROR_11;
   }
   if (tipo >= 0) {
      snprintf(section, sizeof(section), "[board-type=0x%02x]", tipo);
      snprintf(chi, sizeof(chi), "board-type=0x%02x", tipo);
   } else {
      strcpy(section, famiglia == 5 ? "[pi5]" : "[pi4]");
      snprintf(chi, sizeof(chi), "famiglia=%d", famiglia);
   }

   const int tocca_gpu = v->core != OCX_AUTO || v->v3d != OCX_AUTO;

   FILE *fp = fopen("/config.txt", "r");
   if (fp == NULL) {
      return ERROR_7;
   }
   FILE *fp2 = fopen("/config.new", "w");
   if (fp2 == NULL) {
      fclose(fp);
      return ERROR_8;
   }



   static char blocco[OC_RIGHE_BLOCCO][CONFIG_TXT_LINE_LEN];
   int righe = 0, in_ocx = 0, in_gpu = 0, mio = 0;
   int in_cpu_altrui = 0;
   int gpu_pct = 0, gpu_rifare = 0;
   unsigned gpu_core = 0, gpu_v3d = 0;
   struct ocx_valori letto;
   char line[CONFIG_TXT_LINE_LEN];
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);





      if (!in_ocx && !in_gpu && !in_cpu_altrui &&
          strncmp(p, OC_BEGIN, strlen(OC_BEGIN)) == 0) {
         struct oc_blocco b;
         oc_leggi_testa(p, &b);
         in_cpu_altrui = b.tipo >= 0 && b.tipo != tipo;
      }
      if (in_cpu_altrui) {
         if (strncmp(p, OC_END, strlen(OC_END)) == 0) {
            in_cpu_altrui = 0;
         }
         fprintf(fp2, "%s", line);
         chiudi_ultima_riga(fp, fp2, line);
         continue;
      }
      if (!in_ocx && !in_gpu && strncmp(p, OCX_BEGIN, strlen(OCX_BEGIN)) == 0) {
         in_ocx = 1;
         righe = 0;
         mio = ocx_leggi_testa(p, tipo, famiglia, &letto);
         strcpy(blocco[righe++], line);
         continue;
      }
      if (!in_ocx && !in_gpu && strncmp(p, GPU_BEGIN, strlen(GPU_BEGIN)) == 0) {
         in_gpu = 1;
         righe = 0;
         mio = gpu_blocco_mio(p, tipo, famiglia, &gpu_pct);
         if (mio) {
            const char *q = strstr(p, "core=");
            gpu_core = q ? (unsigned)atoi(q + 5) : 0;
            q = strstr(p, "v3d=");
            gpu_v3d = q ? (unsigned)atoi(q + 4) : 0;
         }
         strcpy(blocco[righe++], line);
         continue;
      }
      if (in_ocx || in_gpu) {
         if (righe < OC_RIGHE_BLOCCO) {
            strcpy(blocco[righe++], line);
         }
         const int fine = in_ocx ? strncmp(p, OCX_END, strlen(OCX_END)) == 0
                                 : strncmp(p, GPU_END, strlen(GPU_END)) == 0;
         if (fine) {
            if (in_gpu && mio) {


               gpu_rifare = !tocca_gpu;
            } else if (!mio) {
               for (int i = 0; i < righe; i++) {
                  oc_scrivi(fp2, blocco[i]);
               }
            }
            in_ocx = 0;
            in_gpu = 0;
         }
         continue;
      }
      if (ocx_riga_sparsa(line, v)) continue;
      fprintf(fp2, "%s", line);
      chiudi_ultima_riga(fp, fp2, line);
   }
   fclose(fp);

   if (in_ocx || in_gpu) {
      for (int i = 0; i < righe; i++) {
         oc_scrivi(fp2, blocco[i]);
      }
   }
   if (gpu_rifare) {
      if (gpu_core == 0 || gpu_v3d == 0) {
         gpuclock_di_serie(pi_model, &gpu_core, &gpu_v3d);
      }
      gpu_scrivi_blocco(fp2, gpu_pct, gpu_core, gpu_v3d, chi, section,
                        overclock_current() <= 0 && !ocx_volt_su(v));
   }
   ocx_scrivi_blocco(fp2, v, section, chi);
   printf("[OCX] scheda 0x%02x: volt %d temp %d core %d v3d %d\n", tipo & 0xFF,
          v->volt, v->temp, v->core, v->v3d);
   chiudi_nuovo(fp2);
   return ocx_ricopia();
}









#define TV_BEGIN "# BMC64-TVOUT-BEGIN"
#define TV_END   "# BMC64-TVOUT-END"

int tvout_applica(int acceso) {
   FILE* fp = fopen("/config.txt","r");
   if (fp == NULL) {
      return ERROR_7;
   }
   FILE* fp2 = fopen("/config.new","w");
   if (fp2 == NULL) {
      fclose(fp);
      return ERROR_8;
   }
   char line[CONFIG_TXT_LINE_LEN];
   int dentro = 0;
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (!dentro && strncmp(p, TV_BEGIN, strlen(TV_BEGIN)) == 0) {
         dentro = 1;
         continue;
      }
      if (dentro) {
         if (strncmp(p, TV_END, strlen(TV_END)) == 0) {
            dentro = 0;
         }
         continue;
      }
      fprintf(fp2, "%s", line);
      chiudi_ultima_riga(fp, fp2, line);
   }
   fclose(fp);
   if (acceso) {









      if (circle_board_type() == 0x11) {
         fprintf(fp2, "%s\n[board-type=0x11]\nenable_tvout=1\n[all]\n%s\n",
                 TV_BEGIN, TV_END);
      }
   }
   chiudi_nuovo(fp2);
   printf("[VID] config.txt: composito %s\n", acceso ? "acceso" : "spento");
   if (copy_file("/config.new","/config.txt")) {
      return ERROR_9;
   }
   if (unlink("/config.new")) {
      return ERROR_10;
   }
   return 0;
}
























#define USCITA_AUTO "/USCITA-AUTO.TXT"
static char uscita_testo[240] = "non guardata";

const char *uscita_avvio_perche(void) {
   return uscita_testo;
}




int uscita_avvio_scegli(int board, int qemu, int n_display, int edid, int vga,
                        int blocco, int blocco_pi3, int composito, int cambi) {
   if (blocco_pi3) {
      return 1;
   }
   if (board != 0x11 || qemu) {
      return 0;
   }



   const int hdmi = vga || edid || (!blocco && n_display > 0);
   if (hdmi ? (!blocco && !composito) : (blocco && composito)) {
      return 0;
   }
   if (cambi >= 2) {
      return 4;
   }
   return hdmi ? 3 : 2;
}









int oc_cpu_tetto_all_avvio(int qemu) {
   const int pi_model = circle_get_model();
   const int tetto = oc_cpu_livello_max(pi_model);
   const int ora = overclock_current();
   int e, dopo;

   if (pi_model != 4 || ora <= tetto) {
      return 0;
   }
   if (qemu) {
      printf("[OC] all'avvio: CPU Clock a %+d%%, sopra il massimo di questo Pi (%+d%%); in QEMU resta\n",
             oc_livello_pct(ora), oc_livello_pct(tetto));
      return 0;
   }
   e = overclock_apply(tetto, pi_model);
   dopo = overclock_current();
   if (e != 0 || dopo != tetto) {
      printf("[OC] all'avvio: CPU Clock a %+d%%, sopra il massimo di questo Pi (%+d%%): NON riscritto (esito %d, riletto %+d%%)\n",
             oc_livello_pct(ora), oc_livello_pct(tetto), e, oc_livello_pct(dopo));
      return 0;
   }
   snprintf(uscita_testo, sizeof(uscita_testo), "il CPU Clock era %+d%%, sopra il massimo di questo Pi: riscritto a %+d%%",
            oc_livello_pct(ora), oc_livello_pct(tetto));
   printf("[OC] all'avvio: %s\n", uscita_testo);
   return 1;
}

int uscita_avvio(int board, int qemu, int n_display, int edid) {
   int blocco = 0, blocco_pi3 = 0, dentro = 0, cambi = 0, status = 0;
   char line[CONFIG_TXT_LINE_LEN];
   static const char *cosa[] = {
      "niente da cambiare",
      "via il blocco del composito con hdmi_ignore_hotplug (lo Switch del Pi 3 di prima)",
      "nessun televisore HDMI: si accende il composito",
      "un televisore HDMI: si torna all'HDMI",
      "fermi: due cambi di fila"};
   if (vidtrial_pending()) {
      snprintf(uscita_testo, sizeof(uscita_testo),
               "niente: c'e' la prova di un modo video (vidtrial)");
      printf("[VID] uscita all'avvio: %s\n", uscita_testo);
      return 0;
   }

   if (oc_cpu_tetto_all_avvio(qemu)) {
      return 1;
   }
   FILE *fp = fopen("/config.txt", "r");
   if (fp == NULL) {
      snprintf(uscita_testo, sizeof(uscita_testo),
               "niente: config.txt non si legge");
      printf("[VID] uscita all'avvio: %s\n", uscita_testo);
      return 0;
   }
   while (fgets(line, CONFIG_TXT_LINE_LEN - 1, fp)) {
      char *p = ltrim(line);
      if (!dentro && strncmp(p, TV_BEGIN, strlen(TV_BEGIN)) == 0) {
         dentro = 1;
         blocco = 1;
      } else if (dentro && strncmp(p, TV_END, strlen(TV_END)) == 0) {
         dentro = 0;
      } else if (dentro && strstr(p, "hdmi_ignore_hotplug") != NULL) {
         blocco_pi3 = 1;
      }
   }
   fclose(fp);
   const int composito = cmdline_cifra("composito") == 1;
   const int vga = porta_vga_leggi() >= 0;
   fp = fopen(USCITA_AUTO, "r");
   if (fp != NULL) {
      if (fscanf(fp, "%d", &cambi) != 1) {
         cambi = 0;
      }
      fclose(fp);
   }
   const int scelta = uscita_avvio_scegli(board, qemu, n_display, edid, vga,
                                          blocco, blocco_pi3, composito, cambi);
   if (scelta == 1) {
      status = tvout_applica(0);
   } else if (scelta == 2) {
      if (!blocco) {
         status |= tvout_applica(1);
      }
      if (!composito) {
         status |= cmdline_opzione("composito", "1");
      }
   } else if (scelta == 3) {
      if (blocco) {
         status |= tvout_applica(0);
      }
      if (composito) {
         status |= cmdline_opzione("composito", NULL);
      }
   }
   if (scelta == 2 || scelta == 3) {
      fp = fopen(USCITA_AUTO, "w");
      if (fp != NULL) {
         fprintf(fp, "%d\n", cambi + 1);
         fclose(fp);
      }
   } else if (scelta == 0 && cambi > 0) {
      unlink(USCITA_AUTO);
   }
   snprintf(uscita_testo, sizeof(uscita_testo),
            "%s%s (scheda 0x%02x%s, display %d, EDID %s, VGA %s, blocco %s, "
            "composito=1 %s, cambi %d)",
            cosa[scelta], status ? ": NON SCRITTO" : "", board & 0xff,
            qemu ? " QEMU" : "", n_display, edid ? "si'" : "no",
            vga ? "si'" : "no",
            blocco ? (blocco_pi3 ? "si' (del Pi 3)" : "si'") : "no",
            composito ? "si'" : "no", cambi);
   printf("[VID] uscita all'avvio: %s\n", uscita_testo);
   return (scelta >= 1 && scelta <= 3 && status == 0) ? 1 : 0;
}






int risoluzione_hdmi_leggi(void) {
  FILE *fp = fopen("/cmdline.txt", "r");
  char riga[CMDLINE_LINE_LEN];
  int gruppo = 1, modo = -1;
  int larghezza = 0;
  if (fp == NULL) {
    return -1;
  }
  if (fgets(riga, CMDLINE_LINE_LEN, fp)) {
    char *p = riga;
    while (*p) {
      while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
      if (!*p) break;
      char *fine = p;
      while (*fine && *fine != ' ' && *fine != '\t' && *fine != '\r' &&
             *fine != '\n') fine++;
      if (strncmp(p, "hdmi_group=", 11) == 0) {
        gruppo = atoi(p + 11);
      } else if (strncmp(p, "hdmi_mode=", 10) == 0) {
        modo = atoi(p + 10);
      } else if (strncmp(p, "pi5kms_timings=", 15) == 0) {
        larghezza = atoi(p + 15);
      }
      p = fine;
    }
  }
  fclose(fp);

  if (gruppo == 2 && modo == 87) {
    return larghezza == 1920 ? 1 : larghezza == 1280 ? 0 : -1;
  }
  if (gruppo != 1) {
    return -1;
  }
  if (modo == 31 || modo == 16) {
    return 1;
  }
  if (modo == 19 || modo == 4) {
    return 0;
  }
  return -1;
}

extern int emux_machine_class;
extern const char *emux_get_engine_version(void);


int emux_classe_voci(void);
#define emux_machine_class (emux_classe_voci())





static int variante_adesso(void) {
  const char *e = emux_get_engine_version();
  size_t n;
  if (emux_machine_class != BMC64_MACHINE_CLASS_C64 || e == NULL) {
    return 0;
  }

  if (cmdline_cifra("lettore_sid") == 1 && cmdline_cifra("radio_sid") == 1) {
    return 3;
  }



  if (cmdline_cifra("lettore_sid") == 1) {
    return 2;
  }
  if (cmdline_cifra("max_machine") == 1) {
    return 4;
  }
  n = strlen(e);
  if (n >= 4 && strcmp(e + n - 4, " x64") == 0) {
    return 1;
  }
  return 0;
}



int switch_voce_risoluzione(int voglio_1080) {
  struct machine_entry *head = NULL;
  struct machine_entry *p;
  const int t = circle_get_machine_timing();
  const int standard = (t == MACHINE_TIMING_NTSC_HDMI ||
                        t == MACHINE_TIMING_NTSC_COMPOSITE ||
                        t == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
                        t == MACHINE_TIMING_NTSC_DPI ||
                        t == MACHINE_TIMING_NTSC_CUSTOM_DPI)
                           ? BMC64_VIDEO_STANDARD_NTSC
                           : BMC64_VIDEO_STANDARD_PAL;
  const int variante = variante_adesso();
  const char *parola = voglio_1080 ? "1080p" : "720p";

  const int vero = cmdline_cifra("hdmi_group") == 2;
  int id = -1;
  if (load_machines(&head) != 0) {
    return -1;
  }
  for (p = head; p != NULL; p = p->next) {
    const char *r = parola_risoluzione(p);
    if (p->class == emux_machine_class && p->variante == variante &&
        p->video_standard == standard &&
        p->video_out == BMC64_VIDEO_OUT_HDMI && (vero ? p->vero : !p->custom) &&
        r != NULL && strcmp(r, parola) == 0) {
      id = p->id;
      break;
    }
  }
  free_machines(head);
  return id;
}







static int cmdline_parola(const char *chiave, char *out, size_t n) {
  char riga[CMDLINE_LINE_LEN];
  char prefisso[48];
  size_t lpref;
  int trovata = 0;
  FILE *fp;
  if (chiave == NULL || out == NULL || n == 0) {
    return 0;
  }
  snprintf(prefisso, sizeof(prefisso), "%s=", chiave);
  lpref = strlen(prefisso);
  fp = fopen("/cmdline.txt", "r");
  if (fp == NULL) {
    return 0;
  }
  if (fgets(riga, CMDLINE_LINE_LEN, fp)) {
    char *p = riga;
    while (*p) {
      char *fine;
      while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
      if (!*p) break;
      fine = p;
      while (*fine && *fine != ' ' && *fine != '\t' && *fine != '\r' && *fine != '\n') fine++;
      if ((size_t)(fine - p) >= lpref && strncmp(p, prefisso, lpref) == 0) {
        size_t l = (size_t)(fine - p) - lpref;
        if (l >= n) {
          l = n - 1;
        }
        memcpy(out, p + lpref, l);
        out[l] = '\0';
        trovata = 1;
      }
      p = fine;
    }
  }
  fclose(fp);
  return trovata;
}


extern int bmc_pi3_schermo_vero(unsigned *w, unsigned *h) __attribute__((weak));





static int switch_jack_composito(void) {
  const int b = circle_board_type();
  return b == 0x11 || b == 0x08 || b == 0x0d || b == 0x0e;
}










int switch_custom_visibile(const struct machine_entry *e) {






  if (e == NULL || !e->custom ||
      (e->video_out != BMC64_VIDEO_OUT_HDMI && !(e->vero && e->video_out == BMC64_VIDEO_OUT_COMPOSITE))) {
    return 0;
  }
  switch (e->class) {
    case BMC64_MACHINE_CLASS_C64:
      return e->vero || e->variante == 0 || e->variante == 1;
    case BMC64_MACHINE_CLASS_C128:
    case BMC64_MACHINE_CLASS_VIC20:
    case BMC64_MACHINE_CLASS_PLUS4:
    case BMC64_MACHINE_CLASS_PET:
      return 1;
    case BMC64_MACHINE_CLASS_SCPU64:
    case BMC64_MACHINE_CLASS_C64DTV:
    case BMC64_MACHINE_CLASS_C64U:
    case BMC64_MACHINE_CLASS_MEGA65:
    case BMC64_MACHINE_CLASS_PLUS4EMU:
      return e->vero;
    default:
      return 0;
  }
}

int switch_voce_attuale(void) {
  struct machine_entry *head = NULL;
  struct machine_entry *p;
  char mt[32], hg[8], hm[8], pt[VALUE_LEN];
  const int ha_mt = cmdline_parola("machine_timing", mt, sizeof(mt));
  const int ha_hg = cmdline_parola("hdmi_group", hg, sizeof(hg));
  const int ha_hm = cmdline_parola("hdmi_mode", hm, sizeof(hm));


  const int ha_pt = cmdline_parola("pi5kms_timings", pt, sizeof(pt));
  const int composito = ha_mt && strstr(mt, "composite") != NULL;
  const int t = circle_get_machine_timing();
  const int standard = (t == MACHINE_TIMING_NTSC_HDMI ||
                        t == MACHINE_TIMING_NTSC_COMPOSITE ||
                        t == MACHINE_TIMING_NTSC_CUSTOM_HDMI ||
                        t == MACHINE_TIMING_NTSC_DPI ||
                        t == MACHINE_TIMING_NTSC_CUSTOM_DPI)
                           ? BMC64_VIDEO_STANDARD_NTSC
                           : BMC64_VIDEO_STANDARD_PAL;
  const int variante = variante_adesso();
  unsigned sw = raspi_disp_w, sh = raspi_disp_h;
  const char *parola_alto;
  int id = -1;
  int id_hdmi = -1;
  int id_comp = -1;
  int id_alto = -1;
  int id_720 = -1;
  int id_primo = -1;
  if (bmc_pi3_schermo_vero != NULL) {
    unsigned vw = 0, vh = 0;
    if (bmc_pi3_schermo_vero(&vw, &vh) && vh > 0) {
      sw = vw;
      sh = vh;
    }
  }
  (void)sw;
  parola_alto = sh == 1080 ? "1080p" : sh == 720 ? "720p" : NULL;
  if (ha_pt) {
    char *v;
    for (v = pt; *v != '\0'; v++) {
      if (*v == ',') {
        *v = ' ';
      }
    }
  }
  if (load_machines(&head) != 0) {
    return -1;
  }
  for (p = head; p != NULL; p = p->next) {
    struct machine_option *o;
    int tutte = 1;
    int modo = 0;
    int modi = 0;

    if ((p->custom && !switch_custom_visibile(p)) ||
        (p->video_out == BMC64_VIDEO_OUT_COMPOSITE && !switch_jack_composito())) {
      continue;
    }
    if (p->class != emux_machine_class || p->variante != variante || p->video_standard != standard) {
      continue;
    }
    for (o = p->options; o != NULL; o = o->next) {
      if (strcmp(o->key, "machine_timing") == 0) {
        if (!ha_mt || strcasecmp(o->value, mt) != 0) {
          tutte = 0;
        }
      } else if (strcmp(o->key, "hdmi_group") == 0 || strcmp(o->key, "hdmi_mode") == 0) {
        const char *v = strcmp(o->key, "hdmi_group") == 0 ? (ha_hg ? hg : NULL) : (ha_hm ? hm : NULL);
        modi++;
        if (v != NULL && strcmp(o->value, v) == 0) {
          modo++;
        } else {
          tutte = 0;
        }
      } else if (strcmp(o->key, "hdmi_timings") == 0) {
        if (!ha_pt || strcmp(o->value, pt) != 0) {
          tutte = 0;
        }
      }
    }
    if (tutte) {
      id = p->id;
      break;
    }



    if (p->vero) {
      continue;
    }
    if (id_primo < 0) {
      id_primo = p->id;
    }
    if (p->video_out == BMC64_VIDEO_OUT_HDMI) {
      if (id_hdmi < 0 && modi == 2 && modo == 2) {
        id_hdmi = p->id;
      }
      if (id_alto < 0 && parola_alto != NULL && strstr(p->desc, parola_alto) != NULL) {
        id_alto = p->id;
      }
      if (id_720 < 0 && strstr(p->desc, "720p") != NULL) {
        id_720 = p->id;
      }
    } else if (p->video_out == BMC64_VIDEO_OUT_COMPOSITE && composito && id_comp < 0) {
      id_comp = p->id;
    }
  }
  free_machines(head);
  printf("[SWI] la voce di adesso: esatta %d, modo HDMI %d, composito %d, schermo %u righe %d, 720p %d, prima %d\n",
         id, id_hdmi, id_comp, sh, id_alto, id_720, id_primo);
  return id >= 0 ? id : id_hdmi >= 0 ? id_hdmi : id_comp >= 0 ? id_comp : id_alto >= 0 ? id_alto : id_720 >= 0 ? id_720
                                                                                                             : id_primo;
}

int switch_apply_files(struct machine_entry* head) {
  struct s_cfg_flags cfg_flags;
  memset(&cfg_flags, 0, sizeof(struct s_cfg_flags));

  size_t n_config = 0, n_cmdline = 0, n_pi3 = 0;
  char *config_prima, *cmdline_prima, *pi3_prima;




  const int e_radio = head->class == BMC64_MACHINE_CLASS_C64 && head->variante == 3;
  if (e_radio) {
    head->variante = 2;
  }











  const int e_lettore_sid = head->class == BMC64_MACHINE_CLASS_C64 &&
                            head->variante == 2;



  if (vidtrial_enabled && vidtrial_timer_on() && !e_lettore_sid) {
    const int senza_riserva = vidtrial_arm();
    if (senza_riserva != 0) {
      vidtrial_accept();
      if (e_radio) {
        head->variante = 3;
      }
      return senza_riserva;
    }
  } else {
    vidtrial_accept();
  }














  const int composito = head->video_out == BMC64_VIDEO_OUT_COMPOSITE &&
                        (circle_board_type() == 0x11 ||
                         circle_board_type() == 0x08 ||
                         circle_board_type() == 0x0d ||
                         circle_board_type() == 0x0e);
  int status = 0;
  config_prima = leggi_intero("/config.txt", &n_config);
  cmdline_prima = leggi_intero("/cmdline.txt", &n_cmdline);
  pi3_prima = leggi_intero("/config-pi3.txt", &n_pi3);
  if (cmdline_prima != NULL && n_cmdline == 0) {


    static const char di_serie[] = "fast=true enable_wifi=1 enable_ethernet=1\n";
    printf("[CAMBIO] cmdline.txt e' vuoto: torna la riga di serie\n");
    if (scrivi_intero("/cmdline.txt", di_serie, sizeof(di_serie) - 1) != 0) {
      status |= ERROR_1;
    }
  }
  if (composito) {
    status |= cmdline_opzione("composito", "1");
  } else {
    status |= tvout_applica(0);
  }
  status |= apply_config(head, circle_get_model(), &cfg_flags);
  if (bmc_pi3_male) {
    status |= ERROR_9;
  }
  status |= apply_cmdline(head, &cfg_flags);


  status |= cmdline_opzione("lettore_sid",
                            head->class == BMC64_MACHINE_CLASS_C64 &&
                                    head->variante == 2
                                ? "1"
                                : NULL);

  status |= cmdline_opzione("radio_sid", e_radio ? "1" : NULL);

  status |= cmdline_opzione("max_machine", head->class == BMC64_MACHINE_CLASS_C64 && head->variante == 4 ? "1" : NULL);
  if (composito) {
    status |= tvout_applica(1);
  } else {
    status |= cmdline_opzione("composito", NULL);
  }




  const int porta_vga = porta_vga_leggi();
  const int porta = switch_porta_principale(head, porta_vga);
  if (porta >= 0) {
    status |= cmdline_opzione("fb_display", porta == 1 ? "1" : NULL);
    printf("[VID] Switch: monitor VGA sulla HDMI %d, voce %s: schermo "
           "principale sulla HDMI %d\n", porta_vga,
           voce_vga(head) ? "VGA" : "HDMI", porta);
  }
  if (e_radio) {
    head->variante = 3;
  }
  if (status != 0) {
    int male;
    unlink("/config.new");
    unlink("/cmdline.new");
    male = rimetti_file("/config.txt", config_prima, n_config);
    male |= rimetti_file("/cmdline.txt", cmdline_prima, n_cmdline);

    male |= rimetti_file("/config-pi3.txt", pi3_prima, n_pi3);
    if (!male) {
      vidtrial_accept();
    }
    printf("[CAMBIO] il cambio non e' riuscito (%d): config.txt e cmdline.txt %s\n", status,
           male ? "NON tornano com'erano" : "sono quelli di prima");
  }
  free(config_prima);
  free(cmdline_prima);
  free(pi3_prima);
  printf("[VID] Switch: %s\n", composito ? "composito del Pi 4 B" : "HDMI");
  return status;
}

void switch_safe() {
  struct machine_entry* entry =
     (struct machine_entry*) malloc(sizeof(struct machine_entry));

  entry->id = 1;
  entry->class = BMC64_MACHINE_CLASS_C64;
  entry->variante = 0;
  entry->custom = 0;
  entry->vero = 0;
  entry->video_standard = BMC64_VIDEO_STANDARD_PAL;
  entry->video_out = BMC64_VIDEO_OUT_HDMI;
  strcpy(entry->desc,"Safe");
  entry->options = NULL;
  entry->next = NULL;

  char tmp[80];
  strcpy (tmp,"disable_overscan=1");
  append_to_section(entry, tmp);

  strcpy (tmp,"sdtv_mode=18");

  append_to_section(entry, tmp);
  strcpy (tmp,"hdmi_group=1");

  append_to_section(entry, tmp);
  strcpy (tmp,"hdmi_mode=19");

  append_to_section(entry, tmp);




  strcpy (tmp,"machine_timing=pal-hdmi");
  append_to_section(entry, tmp);
  strcpy (tmp,"scaling_params=384,240,1152,720");
  append_to_section(entry, tmp);


  vidtrial_enabled = 0;



  tvout_applica(0);
  cmdline_opzione("composito", NULL);
  switch_apply_files(entry);
  vidtrial_enabled = 1;
}





static int std_scala[2][2][4];





static void std_scala_prendi(struct machine_entry *head, const struct machine_entry *a, int id, int ntsc) {
  static const char *const chiavi[2] = {"scaling_params", "scaling_params2"};
  const BMC64VideoStandard voluto = ntsc ? BMC64_VIDEO_STANDARD_NTSC : BMC64_VIDEO_STANDARD_PAL;
  struct machine_entry *voce = NULL;
  struct machine_entry *p;
  int i, j;
  memset(std_scala[ntsc ? 1 : 0], 0, sizeof(std_scala[0]));
  for (p = a != NULL ? head : NULL; p != NULL; p = p->next) {
    if (p->video_out != BMC64_VIDEO_OUT_COMPOSITE) {
      continue;
    }
    if (p->id == id) {
      voce = p;
      break;
    }
    if (voce == NULL && !p->custom && p->class == a->class && p->variante == a->variante && p->video_standard == voluto) {
      voce = p;
    }
  }
  for (i = 0; voce != NULL && i < 2; i++) {
    const struct machine_option *o = find_option(chiavi[i], voce->options);
    const char *t = o != NULL ? o->value : NULL;
    for (j = 0; t != NULL && j < 4; j++) {
      char *fine = NULL;
      std_scala[ntsc ? 1 : 0][i][j] = (int)strtol(t, &fine, 10);
      t = fine != t && *fine == ',' ? fine + 1 : NULL;
    }
  }
  printf("[504] gli scaling_params del composito %s: %d,%d,%d,%d (voce %d)\n", ntsc ? "NTSC" : "PAL", std_scala[ntsc ? 1 : 0][0][0],
         std_scala[ntsc ? 1 : 0][0][1], std_scala[ntsc ? 1 : 0][0][2], std_scala[ntsc ? 1 : 0][0][3], voce != NULL ? voce->id : -1);
}


int switch_standard_scala(int ntsc, int display, int *fbw, int *fbh, int *sx, int *sy) {
  const int *n = std_scala[ntsc ? 1 : 0][display == 1 ? 1 : 0];
  *fbw = n[0];
  *fbh = n[1];
  *sx = n[2];
  *sy = n[3];
  return n[0] > 0 && n[1] > 0 && n[2] > 0 && n[3] > 0;
}



static const char *tipo_risoluzione(const struct machine_entry *e) {
  const char *r = parola_risoluzione(e);
  return r == NULL && voce_vga(e) ? "VGA" : r;
}

int switch_standard_gemello(int ntsc) {
  struct machine_entry *head = NULL;
  struct machine_entry *p;
  struct machine_entry *a = NULL;
  const int attuale = switch_voce_attuale();
  const int voluto = ntsc ? BMC64_VIDEO_STANDARD_NTSC : BMC64_VIDEO_STANDARD_PAL;
  int id = -1;
  if (attuale < 0 || load_machines(&head) != 0) {
    return -1;
  }
  for (p = head; p != NULL; p = p->next) {
    if (p->id == attuale) {
      a = p;
      break;
    }
  }


  if (a != NULL && (!a->custom || a->vero)) {
    const char *ra = tipo_risoluzione(a);
    for (p = head; p != NULL; p = p->next) {
      const char *r = tipo_risoluzione(p);
      if (p->class != a->class || p->variante != a->variante || p->video_out != a->video_out || p->custom != a->custom ||
          p->vero != a->vero || p->video_standard != voluto) {
        continue;
      }
      if ((ra != NULL && r != NULL && strcmp(r, ra) == 0) ||
          (ra == NULL && r == NULL && (a->video_out != BMC64_VIDEO_OUT_HDMI || a->vero))) {
        id = p->id;
        break;
      }
    }
  }
  std_scala_prendi(head, a, id, ntsc);
  printf("[403] la voce dello Switch di adesso %d, quella %s %d\n", attuale, ntsc ? "NTSC" : "PAL", id);
  free_machines(head);
  return id;
}



int switch_standard_scrivi(int id, int prova) {
  struct machine_entry *head = NULL;
  struct machine_entry *p;
  int esito = -1;
  if (id < 0 || load_machines(&head) != 0) {
    return -1;
  }
  for (p = head; p != NULL; p = p->next) {
    if (p->id == id) {
      if (!prova) {
        vidtrial_enabled = 0;
      }
      esito = switch_apply_files(p) == 0 ? 0 : -1;
      vidtrial_enabled = 1;
      break;
    }
  }
  free_machines(head);
  return esito;
}
