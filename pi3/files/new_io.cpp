#include "config.h"
#include <_ansi.h>
#include <_syslist.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include "third_party/circle-stdlib/include/wrap_fatfs.h"
extern "C" const char *bmc_diag_nome(void);
#include <sys/dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#undef errno
extern int errno;
#include "third_party/circle-stdlib/libs/circle-newlib/libgloss/circle/warning.h"

#include "circle_glue.h"
#include <assert.h>

#include <malloc.h>
#include <stdio.h>
#include <sys/unistd.h>
#include <circle/serial.h>
#include <circle/synchronize.h>
#include <circle/interrupt.h>
#include <circle/timer.h>
#include <circle/multicore.h>
#include <circle/spinlock.h>
#include <circle/memorymap.h>
#include "third_party/common/circle.h"

#include "third_party/smb/src/bmc_nas.h"

#include "third_party/common/e8b.h"

#include "third_party/common/csdb.h"

#include "third_party/common/p4w.h"

#include "third_party/common/modland.h"

#include "third_party/common/archivi.h"

#include "third_party/common/hvsc.h"
#include "third_party/common/zipsd.h"
#include <strings.h>

extern "C" unsigned long bmc_tempo_us(void);





struct SchedaInUso {



  SchedaInUso(const char *cosa) {







    if (bmc_vice_partito && CMultiCoreSupport::ThisCore() == 0) {
      static volatile int avviso_in_corso = 0;
      bmc_core0_nella_scheda++;
      bmc_core0_nella_scheda_cosa = cosa;
      if (!avviso_in_corso) {
        avviso_in_corso = 1;
        printf("[CORE0-SCHEDA] %s\n", cosa);
        avviso_in_corso = 0;
      }
    }
    bmc_scheda_in_uso++;
    DataMemBarrier();
    while (bmc_scheda_core0) {
      bmc_scheda_in_uso--;
      DataMemBarrier();
      while (bmc_scheda_core0) {
      }
      bmc_scheda_in_uso++;
      DataMemBarrier();
    }
    if (bmc_scheda_in_uso == 1) {


      bmc_scheda_da = bmc_tempo_us();
    }
    bmc_scheda_cosa = cosa;
    bmc_scheda_file = nullptr;
  }
  ~SchedaInUso() {
    DataMemBarrier();
    bmc_scheda_in_uso--;
  }
};

struct _CIRCLE_DIR {
  _CIRCLE_DIR() : mFirstRead(0), mOpen(0) {
    mEntry.d_ino = 0;
    mEntry.d_type = DT_UNKNOWN;
    mEntry.d_name[0] = 0;
  }

  FATFS_DIR mCurrentEntry;
  struct dirent mEntry;
  unsigned int mFirstRead : 1;
  unsigned int mOpen : 1;
};

// This is a replacement io.cpp specifically for BMC64.
// This implementation will sometimes load the entire file
// into memory to provide faster seek operations, improving
// performance on slow SD cards.  Since any file the emulator
// attempts to load is relatively small (<200k), this works out
// just fine for our needs. Obviously, this would not be a
// viable solution for most other circumstances.  It also
// works around an issue with circle/fatfs integration that
// was causing memory corruption.
//
// When a file is opened for READ ONLY, fatfs is used to open
// the file.  As long as the client never seeks, the file will
// not be loaded into ram and the disk still backs the data.  As
// soon as seek is called, the file will be loaded into ram and
// from then on, ram backs the data.  NOTE the fatfs file remains
// open even after the file is loaded into ram in this case. If
// the client never calls seek, the data will be read from fatfs.
//
// When a file is opened for WRITE ONLY, fatfs is used to create
// the file. However, all write operations write to ram and only
// when the file is finally closed will the data be dumped to
// the fat fs filesystem.  The fatfs file remains open during
// the entire time between open/close.  Seek is technically
// supported in this case but attempting to seek past the
// current file size is not.  Call to fstat on a file in WRTE_ONLY
// mode will not work as expected.
//
// When a file is opened for READ_WRITE, fat fs is used to
// immediately load the contents of the existing file into RAM,
// while retaining the read/write FatFs handle. Reads and seeks use
// the RAM copy; writes also update the corresponding range in the
// backing file. The caller's fsync() requests commit those writes to
// the storage device. Seeking past the current file length is not
// supported.






#define MAX_OPEN_FILES 32
#define MAX_OPEN_DIRS 10



#define SLURP_CHUNK 32768



#define WRITE_BUF_SIZE 1024
















#ifndef SLURP_MAX_BYTES
#define SLURP_MAX_BYTES (32u * 1024u * 1024u)
#endif




#define STREAM_MAX_BYTES 0x7F000000u

static const char *pattern = "*";









#define CIRCLE_PATH_MAX 1024

static char currentDir[CIRCLE_PATH_MAX];

/**
 * @fn int strend(const char *s, const char *t)
 * @brief Searches the end of string s for string t
 * @param s the string to be searched
 * @param t the substring to locate at the end of string s
 * @return one if the string t occurs at the end of the string s, and zero otherwise
 */
int strend(const char *s, const char *t)
{
    size_t ls = strlen(s); // find length of s
    size_t lt = strlen(t); // find length of t
    if (ls >= lt)  // check if t can fit in s
    {
        // point s to where t should start and compare the strings from there
        return (0 == memcmp(t, s + (ls - lt), lt));
    }
    return 0; // t was longer than s
}

static void reverse(char *x, int begin, int end) {
  char c;

  if (begin >= end)
    return;

  c = *(x + begin);
  *(x + begin) = *(x + end);
  *(x + end) = c;

  reverse(x, ++begin, --end);
}

static void itoa2(int i, char *dst) {
  int q = 0;
  int j;
  do {
    j = i % 10;
    dst[q] = '0' + j;
    q++;
    i = i / 10;
  } while (i > 0);
  dst[q] = '\0';

  reverse(dst, 0, strlen(dst) - 1);
}

CSerialDevice *g_serial;

static void logm(const char *msg) {
   if (g_serial) {
      g_serial->Write(msg, strlen(msg));
   }
}

static void logi(int i) {
   char nn[16];
   itoa2(i,nn);
   if (g_serial) {
      g_serial->Write(nn, strlen(nn));
   }
}

struct CirclePath {
   CirclePath(const char* p) {
      path[0] = '\0';
      troppo_lungo = 0;

      if (p == nullptr) {
         return;
      }

      int len = strlen(p);
      if (len == 0) {
         return;
      }

      if (p[0] == '/') {
         // Absolute
         copia(p, "");
         return;
      }

      // Relative
      copia(currentDir, "");
      if (len == 1 && p[0] == '.') {
         // Treat as current dir
         return;
      }

      // Handle ./ at start but we don't in the middle.
      if (len >= 2 && p[0] == '.' && p[1] == '/') {

         size_t lc = strlen(currentDir);
         copia(currentDir, lc == 0 || currentDir[lc-1] != '/' ? p+1 : p+2);
      } else {
         copia(p, "");
      }

      // Fat fs doesn't like trailing slashes for dirs
      size_t n = strlen(path);
      if (n > 1 && path[n-1] == '/') {
         path[n-1] = '\0';
      }
   }




   void copia(const char *a, const char *b) {
      size_t la = strlen(a);
      size_t lb = strlen(b);
      if (la + lb >= sizeof(path)) {
         path[0] = '\0';
         troppo_lungo = 1;
         return;
      }
      memcpy(path, a, la);
      memcpy(path + la, b, lb + 1);
   }

   char path[CIRCLE_PATH_MAX];
   int troppo_lungo;
};

struct CircleFile {
  FIL file;
  int in_use;
  char fname[CIRCLE_PATH_MAX];

  char *contents; // bytes for file in memory
  int allocated; // total bytes allocated for in memory file
  unsigned size; // total size of file in memory file
  unsigned position; // current in memory write position
  int mode; // remembers mode this file was opened under
  int written_to;



  unsigned int riversato_fino_a;
  int fopen_called; // f_open was called and thus f_close needs to be called
  int streamed;
  DWORD *cltbl;




  int in_coda;
  unsigned int coda_da;


  int da_sincronizzare;


  int da_svuotare;

  int nato;



  int nas;
  int nas_crea;
  unsigned nas_da;
  unsigned nas_a;


  int zip;
  unsigned nas_dove;
};

struct CircleDir {
  CircleDir() {
    in_use = 0;
    nas = nullptr;
    e8b = nullptr;
    csdb = nullptr;
    p4w = nullptr;
    modland = nullptr;
    archivi = nullptr;
    hvsc = nullptr;
    zip = nullptr;
  }

  DIR dir;
  int in_use;
  void *nas;
  void *e8b;
  void *csdb;
  void *p4w;
  void *modland;
  void *archivi;
  void *hvsc;
  void *zip;
};

CircleFile fileTab[MAX_OPEN_FILES];
CircleDir dirTab[MAX_OPEN_DIRS];

static const char* const VolumeStr[FF_VOLUMES] = {FF_VOLUME_STRS};
#if FF_MULTI_PARTITION
PARTITION VolToPart[FF_VOLUMES];
#endif

void CGlueStdioInit(CSerialDevice *serial) {
  g_serial = serial;

  if (g_serial) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    setvbuf(stderr, nullptr, _IOLBF, 0);
  }

  // Initialize stdio, stderr and stdin
  fileTab[0].in_use = 1;
  fileTab[1].in_use = 1;
  fileTab[2].in_use = 1;

  // By default, use the first partition of each physical drive.
#if FF_MULTI_PARTITION
  for (int pd = 0; pd < FF_VOLUMES; pd++) {
    VolToPart[pd].pd = pd;
    VolToPart[pd].pt = 0;
  }
#endif

  strcpy (currentDir, "/");
}

static int g_bootStatNum = 0;
static int *g_bootStatWhat;
static const char **g_bootStatFile;
static int *g_bootStatSize;

// Set global vars pointing to bootstat info
void CGlueStdioInitBootStat (int num,
        int *bootStatWhat,
        const char **bootStatFile,
        int *bootStatSize) {
   g_bootStatNum = num;
   g_bootStatWhat = bootStatWhat;
   g_bootStatFile = bootStatFile;
   g_bootStatSize = bootStatSize;
}

void CGlueStdioSetPartitionForVolume (const char* volume, int part, unsigned int ss) {
#if FF_MULTI_PARTITION
  for (int pd = 0; pd < FF_VOLUMES; pd++) {
     if (strcmp(volume, VolumeStr[pd]) == 0) {
        VolToPart[pd].pt = part;
        return;
     }
  }
#else
  (void) volume;
  (void) part;
  (void) ss;
#endif
}

static int FindFreeFileSlot(void) {
  int slotNr = -1;

  for (const CircleFile &slot : fileTab) {
    if (slot.in_use == 0) {
      slotNr = &slot - fileTab;
      break;
    }
  }

  return slotNr;
}





extern "C" int circle_file_aperti(int stampa) {
  int n = 0;

  for (int i = 3; i < MAX_OPEN_FILES; i++) {
    if (fileTab[i].in_use) {
      n++;
    }
  }
  if (stampa) {
    printf("[FT] aperti %d su %d\n", n, MAX_OPEN_FILES - 3);
    for (int i = 3; i < MAX_OPEN_FILES; i++) {
      if (fileTab[i].in_use) {
        printf("[FT]   %d: %s (modo %d, a flusso %d)\n", i, fileTab[i].fname,
               fileTab[i].mode, fileTab[i].streamed);
      }
    }
  }
  return n;
}

static char *strdup2(const char *s) {
  char *d = (char *)malloc(strlen(s) + 1);
  if (d == nullptr)
    return nullptr;
  strcpy(d, s);
  return d;
}


static int FindFreeDirSlot(void) {
  int slotNr = -1;

  for (const CircleDir &slot : dirTab) {
    if (!slot.in_use) {
      slotNr = &slot - dirTab;
      break;
    }
  }

  return slotNr;
}

static CircleDir *FindCircleDirFromDIR(DIR *dir) {
  for (CircleDir &slot : dirTab) {
    if (slot.in_use && dir == &slot.dir) {
      return &slot;
    }
  }
  return nullptr;
}

// Returns non zero value on any failure. Any memory will be
// freed on error and file.contents nulled.



























static int e_una_reu(const char *percorso) {
  size_t n;

  if (percorso == nullptr) {
    return 0;
  }
  n = strlen(percorso);
  if (n < 4 || percorso[n - 4] != '.') {
    return 0;
  }
  return (percorso[n - 3] | 0x20) == 'r' && (percorso[n - 2] | 0x20) == 'e' &&
         (percorso[n - 1] | 0x20) == 'u';
}

static int e_un_dischetto(const char *percorso) {
  static const char *const dischetti[] = {"FLP1:", "FLP2:", nullptr};

  if (percorso == nullptr) {
    return 0;
  }
  for (int v = 0; dischetti[v] != nullptr; v++) {
    int i = 0;
    while (dischetti[v][i] != '\0') {
      char c = percorso[i];
      if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
      }
      if (c != dischetti[v][i]) {
        break;
      }
      i++;
    }
    if (dischetti[v][i] == '\0') {
      return 1;
    }
  }
  return 0;
}

static int slurp_file(CircleFile &file) {
  if (file.contents == nullptr) {







    unsigned size = (unsigned)f_size(&file.file);
    file.size = 0;
    if (size == 0) {

      return 0;
    }
    file.allocated = 0;

    if (f_lseek(&file.file, 0) != FR_OK) {
       return -1;
    }

    file.contents = (char *)malloc(size);
    if (file.contents == nullptr) {


       return -2;
    }
    file.allocated = (int)size;


    unsigned long t0 = (unsigned long)CTimer::GetClockTicks64();
    unsigned total = 0;
    while (total < size) {
      unsigned int want = size - total;
      if (want > SLURP_CHUNK) {
         want = SLURP_CHUNK;
      }
      unsigned int num_read;
      if (f_read(&file.file, file.contents + total, want, &num_read) != FR_OK) {
        free(file.contents);
        file.contents = nullptr;
        file.allocated = 0;
        return -1;
      }
      if (num_read == 0) {


        break;
      }
      total += num_read;
    }
    file.size = total;
    if (total >= 1024u * 1024u) {
      unsigned long ms = ((unsigned long)CTimer::GetClockTicks64() - t0) / 1000;

      printf("[IO] %s: %u KB in RAM in %lu ms (%lu KB/s)\n", file.fname,
             total / 1024, ms, ms > 0 ? (unsigned long)total / ms : 0);
    }
  }
  return 0;
}









char bmc_assert_testo[160];
extern volatile int bmc_panico_core;









char bmc_assert_pila[128];

static void pila_dell_assert(void) {
  extern unsigned char _etext;
  uintptr_t sp;
  size_t k = 0;
  int trovati = 0;

  asm volatile("mov %0, sp" : "=r"(sp));
  const uintptr_t *p = (const uintptr_t *)sp;
  bmc_assert_pila[0] = '\0';
  for (unsigned i = 0; i < 512 && trovati < 10; i++) {
    const uintptr_t v = p[i];
    if (v >= MEM_KERNEL_START && v < (uintptr_t)&_etext && (v & 3) == 0) {
      int w = snprintf(bmc_assert_pila + k, sizeof(bmc_assert_pila) - k,
                       "%s%lx", trovati ? " " : "", (unsigned long)v);
      if (w < 0 || (size_t)w >= sizeof(bmc_assert_pila) - k) {
        break;
      }
      k += (size_t)w;
      trovati++;
    }
  }
}





static void esci_dalla_fiq(void) {
#if RASPPI <= 3
  if (CurrentExecutionLevel() == FIQ_LEVEL) {
    unsigned long prima;
    asm volatile("mrs %0, spsr_el1" : "=r"(prima));
    CInterruptSystem::DisableFIQ();
    EnableFIQs();
    if (!(prima & 0x80)) {
      EnableIRQs();
    }
  }
#endif
}

extern "C" void assertion_failed(const char *pExpr, const char *pFile,
                                 unsigned nLine) {
  static int already_here = 0;
  static volatile int dentro[CORES];
  char line[512];
  int n;

  if (dentro[CMultiCoreSupport::ThisCore()]++) {
    for (;;) {
    }
  }
  esci_dalla_fiq();

  if (!already_here) {
    pila_dell_assert();
  }
  n = snprintf(line, sizeof(line),
               "\r\n*** BMC64 STOPPED: failed assert ***\r\n"
               "    %s\r\n    %s line %u\r\n    stack: %s\r\n",
               pExpr ? pExpr : "?", pFile ? pFile : "?", nLine,
               bmc_assert_pila);
  if (n < 0) {
    n = 0;
  }

  if (g_serial != nullptr) {
    g_serial->Write(line, n);
  }




  if (!already_here && n > 0) {
    FIL f;
    already_here = 1;
    if (f_open(&f, bmc_diag_nome(), FA_WRITE | FA_OPEN_APPEND) == FR_OK) {
      unsigned int written;
      f_write(&f, line, (unsigned)n, &written);
      f_close(&f);
    }
  }







  const unsigned core = CMultiCoreSupport::ThisCore();
  if (core != 0) {
    const char *breve = pFile ? strrchr(pFile, '/') : nullptr;
    snprintf(bmc_assert_testo, sizeof(bmc_assert_testo), "%s (%s:%u)",
             pExpr ? pExpr : "?",
             breve ? breve + 1 : (pFile ? pFile : "?"), nLine);
    DataSyncBarrier();
    bmc_panico_core = (int)core;
    DataSyncBarrier();
  }

  for (;;) {

  }
}



static void stream_drop_cltbl(CircleFile &file) {
#if FF_USE_FASTSEEK
  file.file.cltbl = nullptr;
#endif
  if (file.cltbl) {
    free(file.cltbl);
    file.cltbl = nullptr;
  }
}






static void stream_setup(CircleFile &file) {
  file.streamed = 1;
  file.size = (unsigned)f_size(&file.file);
  printf("new_io: %s a flusso, %u byte\n", file.fname, file.size);

#if FF_USE_FASTSEEK




  DWORD n = 64;
  for (int tentativo = 0; tentativo < 2; tentativo++) {
    DWORD *t = (DWORD *)realloc(file.cltbl, n * sizeof(DWORD));
    if (t == nullptr) {
      break;
    }
    file.cltbl = t;
    file.cltbl[0] = n;
    file.file.cltbl = file.cltbl;
    FRESULT r = f_lseek(&file.file, CREATE_LINKMAP);
    if (r == FR_OK) {
      return;
    }
    if (r == FR_NOT_ENOUGH_CORE && file.cltbl[0] > n && file.cltbl[0] <= 4096) {
      n = file.cltbl[0];
      continue;
    }
    break;
  }
  stream_drop_cltbl(file);
#endif
}

















static int e_in_zip(const char *p) {
  return zipsd_volume_locale(p) && zipsd_di(p) == 1;
}





static char salvo_testo[32];
static volatile int salvo_c_e = 0;

extern "C" int bmc_salvo_avviso(char *testo, unsigned misura) {
  if (!salvo_c_e) {
    return 0;
  }
  snprintf(testo, misura, "%s", salvo_testo);
  salvo_c_e = 0;
  return 1;
}

static void metti_in_salvo(CircleFile &file, const char *cartella, const char *chi, const char *perche) {
  const char *nome = strrchr(file.fname, '/');
  const char *due = strchr(file.fname, ':');
  char dove[CIRCLE_PATH_MAX];
  UINT scritti = 0;
  FIL f;
  int preso = 0, riuscita = 0;

  nome = nome != nullptr ? nome + 1 : (due != nullptr ? due + 1 : file.fname);
  const char *punto = strrchr(nome, '.');
  const int radice = punto != nullptr && punto != nome ? (int)(punto - nome) : (int)strlen(nome);
  f_mkdir(cartella);
  dove[0] = '\0';
  for (int k = 1; k < 1000 && !preso; k++) {
    if (k == 1) {
      snprintf(dove, sizeof(dove), "%s/%s", cartella, nome);
    } else {
      snprintf(dove, sizeof(dove), "%s/%.*s (%d)%s", cartella, radice, nome, k, nome + radice);
    }
    const FRESULT fr = f_open(&f, dove, FA_WRITE | FA_CREATE_NEW);
    if (fr == FR_OK) {
      preso = 1;
    } else if (fr != FR_EXIST) {
      break;
    }
  }
  if (preso) {
    riuscita = f_write(&f, file.contents, file.size, &scritti) == FR_OK && scritti == file.size;
    if (f_close(&f) != FR_OK) {
      riuscita = 0;
    }
    if (!riuscita) {
      f_unlink(dove);
    }
  }
  snprintf(salvo_testo, sizeof(salvo_testo), riuscita ? "%s FAILED: SAVED ON THE SD" : "%s FAILED: SAVE LOST", chi);
  salvo_c_e = 1;
  printf("[SALVO] %s non e' arrivato (%s): %s %s, %u byte\n", file.fname, perche, riuscita ? "copia in" : "e nemmeno in", dove,
         (unsigned)scritti);
}

static int zip_open(int slot, const char *percorso, int masked_flags, int flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;
  int crea = 0;

  f.in_use = 1;
  f.nas = 1;
  f.zip = 1;
  f.contents = nullptr;
  if ((masked_flags == O_WRONLY && !(flags & O_APPEND)) || (masked_flags == O_RDWR && (flags & O_TRUNC))) {
    crea = 1;


    unsigned long long dz = 0;
    int cz = 0;
    if (zipsd_stat(percorso, &dz, &cz) != 0 || cz) {
      f.in_use = 0;
      f.nas = 0;
      f.zip = 0;
      errno = EROFS;
      printf("[ZIPSD] %s: dentro un archivio non si crea un file nuovo\n", percorso);
      return -1;
    }
  } else {
    int r = zipsd_leggi_tutto(percorso, &dati, &dim);
    if (r == -ENOENT && (flags & O_CREAT) && masked_flags != O_RDONLY) {
      f.in_use = 0;
      f.nas = 0;
      f.zip = 0;
      errno = EROFS;
      return -1;
    } else if (r < 0) {
      f.in_use = 0;
      f.nas = 0;
      f.zip = 0;
      errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : (r == -ENOMEM ? ENOMEM : (r == -EISDIR ? EISDIR :
              (r == -EACCES ? EACCES : EIO))));
      printf("[ZIPSD] %s non si apre: %s\n", percorso, zipsd_errore());
      return -1;
    }
  }
  if (dati == nullptr) {
    dati = (char *)malloc(WRITE_BUF_SIZE);
    if (dati == nullptr) {
      f.in_use = 0;
      f.nas = 0;
      f.zip = 0;
      errno = ENOMEM;
      return -1;
    }
    f.allocated = WRITE_BUF_SIZE;
    dim = 0;
  } else {
    f.allocated = (int)dim + 1;
  }
  f.contents = dati;
  f.size = dim;
  f.position = (flags & O_APPEND) ? dim : 0;
  f.mode = masked_flags;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = (flags & O_APPEND) ? 1 : 0;
  f.coda_da = 0;
  f.nas = 1;
  f.zip = 1;
  f.nas_crea = crea;
  f.nas_da = 0;
  f.nas_a = 0;
  f.nas_dove = bmc_nas_destinazione();
  snprintf(f.fname, sizeof(f.fname), "%s", percorso);
  f.in_use = 1;
  printf("[ZIPSD] aperto %s, %u byte%s\n", percorso, dim, masked_flags == O_RDONLY ? ", sola lettura" : "");
  return slot;
}


static int zip_riversa(CircleFile &file, int chiusura) {
  if (file.mode == O_RDONLY || (!file.nas_crea && file.nas_a <= file.nas_da)) {
    file.nas_da = file.nas_a = 0;
    file.da_sincronizzare = 0;
    return 0;
  }
  if (!chiusura && zipsd_misura_contenitore(file.fname) > ZIPSD_SUBITO) {
    return 0;
  }
  if (zipsd_scrivi(file.fname, file.contents, file.size) != 0) {
    printf("[ZIPSD] %s non e' tornato nell'archivio: %s\n", file.fname, zipsd_errore());
    return -1;
  }
  printf("[ZIPSD] %s riscritto nell'archivio, %u byte\n", file.fname, file.size);
  file.nas_crea = 0;
  file.nas_da = file.nas_a = 0;
  file.da_sincronizzare = 0;
  return 0;
}


static void zip_in_salvo(CircleFile &file) {
  metti_in_salvo(file, "SD:/ARCHIVI-NON-SALVATI", "ARCHIVE", zipsd_errore());
}

static struct dirent *zip_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (zipsd_leggi_cartella(c->zip, de->d_name, (int)sizeof(de->d_name), &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}


static int zip_del_nas(const char *p) {
  return strncasecmp(p, "NAS:", 4) == 0;
}

extern "C" int bmc_zipsd_firma(const char *c, unsigned long long *firma, int *cartella) {
  *firma = 0;
  *cartella = 0;
  if (zip_del_nas(c)) {
    unsigned long long dim = 0;
    int cart = 0;
    if (bmc_nas_stat(c, &dim, &cart) != 0) {
      return -ENOENT;
    }
    *cartella = cart;
    *firma = dim;
    return 0;
  }
  SchedaInUso guardia("bmc_zipsd_firma");
  FILINFO fno;
  if (f_stat(c, &fno) != FR_OK) {
    return -ENOENT;
  }
  *cartella = (fno.fattrib & AM_DIR) ? 1 : 0;
  *firma = ((unsigned long long)fno.fsize << 32) ^ ((unsigned long long)fno.fdate << 16) ^ (unsigned long long)fno.ftime;
  return 0;
}

extern "C" int bmc_zipsd_carica(const char *c, char **dati, unsigned *dim, unsigned long long *firma) {
  int cart = 0;

  *dati = nullptr;
  *dim = 0;
  if (zip_del_nas(c)) {
    int r = bmc_nas_leggi_tutto(c, dati, dim);
    if (r < 0) {
      return r;
    }
    bmc_zipsd_firma(c, firma, &cart);
    return 0;
  }
  SchedaInUso guardia("bmc_zipsd_carica");
  FIL f;
  if (f_open(&f, c, FA_READ) != FR_OK) {
    return -ENOENT;
  }
  FSIZE_t n = f_size(&f);
  if (n > ZIPSD_MASSIMO) {
    f_close(&f);
    return -EFBIG;
  }
  char *d = (char *)malloc((size_t)n + 1);
  if (d == nullptr) {
    f_close(&f);
    return -ENOMEM;
  }
  FSIZE_t fatto = 0;
  while (fatto < n) {
    UINT pezzo = (n - fatto) > SLURP_CHUNK ? SLURP_CHUNK : (UINT)(n - fatto);
    UINT letti = 0;
    if (f_read(&f, d + fatto, pezzo, &letti) != FR_OK || letti == 0) {
      free(d);
      f_close(&f);
      return -EIO;
    }
    fatto += letti;
  }
  f_close(&f);
  d[n] = '\0';
  *dati = d;
  *dim = (unsigned)n;
  bmc_zipsd_firma(c, firma, &cart);
  return 0;
}

static int zip_scrivi_file(const char *p, const char *dati, unsigned dim) {
  if (zip_del_nas(p)) {
    return bmc_nas_scrivi(p, dati, 0, dim, 1) < 0 ? -EIO : 0;
  }
  SchedaInUso guardia("zip_scrivi_file");
  FIL f;
  UINT scritti = 0;
  if (f_open(&f, p, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) {
    return -EIO;
  }
  if (dim > 0 && (f_write(&f, dati, dim, &scritti) != FR_OK || scritti != dim)) {
    f_close(&f);
    f_unlink(p);
    return -EIO;
  }
  if (f_close(&f) != FR_OK) {
    f_unlink(p);
    return -EIO;
  }
  return 0;
}

static void zip_togli(const char *p) {
  if (zip_del_nas(p)) {
    bmc_nas_cancella_comunque(p);
    return;
  }
  SchedaInUso guardia("zip_togli");
  f_unlink(p);
}

static int zip_rinomina(const char *da, const char *a) {
  if (zip_del_nas(da)) {
    return bmc_nas_rinomina(da, a) < 0 ? -EIO : 0;
  }
  SchedaInUso guardia("zip_rinomina");
  return f_rename(da, a) == FR_OK ? 0 : -EIO;
}



static int zip_nome_accanto(char *out, size_t max, const char *c, const char *est) {
  unsigned long long f = 0;
  int cart = 0;

  for (int k = 0; k < 10; k++) {
    const int n = k == 0 ? snprintf(out, max, "%s%s", c, est) : snprintf(out, max, "%s%s%d", c, est, k);
    if (n < 0 || n >= (int)max) {
      return -1;
    }
    if (bmc_zipsd_firma(out, &f, &cart) < 0) {
      return 0;
    }
  }
  return 0;
}

extern "C" int bmc_zipsd_salva(const char *c, const char *dati, unsigned dim, unsigned long long *firma) {
  char nuovo[CIRCLE_PATH_MAX];
  char vecchio[CIRCLE_PATH_MAX];
  char *letti = nullptr;
  unsigned ln = 0;
  unsigned long long f2 = 0;
  int cart = 0;

  if (zip_nome_accanto(nuovo, sizeof(nuovo), c, ".NEW") != 0 || zip_nome_accanto(vecchio, sizeof(vecchio), c, ".BAK") != 0) {
    return -ENAMETOOLONG;
  }
  if (zip_scrivi_file(nuovo, dati, dim) != 0) {
    zip_togli(nuovo);
    return -EIO;
  }
  if (bmc_zipsd_carica(nuovo, &letti, &ln, &f2) != 0 || ln != dim || (dim > 0 && memcmp(letti, dati, dim) != 0)) {
    free(letti);
    zip_togli(nuovo);
    return -EIO;
  }
  free(letti);
  zip_togli(vecchio);
  if (zip_rinomina(c, vecchio) != 0) {
    zip_togli(nuovo);
    return -EIO;
  }
  if (zip_rinomina(nuovo, c) != 0) {
    zip_rinomina(vecchio, c);
    return -EIO;
  }
  zip_togli(vecchio);
  bmc_zipsd_firma(c, firma, &cart);
  return 0;
}

static int e_del_nas(const char *p) {
  return p != nullptr && strncasecmp(p, "NAS:", 4) == 0;
}

static int nas_open(int slot, const char *percorso, int masked_flags,
                    int flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;
  int crea = 0;




  f.in_use = 1;
  f.nas = 1;
  f.contents = nullptr;

  if ((masked_flags == O_WRONLY && !(flags & O_APPEND)) ||
      (masked_flags == O_RDWR && (flags & O_TRUNC))) {
    crea = 1;
  } else {
    int r = bmc_nas_leggi_tutto(percorso, &dati, &dim);


    if (r == -ENOENT && (flags & O_CREAT)) {
      unsigned long long d = 0;
      int c = 0;
      const int s = bmc_nas_stat(percorso, &d, &c);
      if (s != -ENOENT) {
        r = s < 0 ? s : -EIO;
      }
    }
    if (r == -ENOENT && (flags & O_CREAT)) {
      crea = 1;
    } else if (r < 0) {
      f.in_use = 0;
      f.nas = 0;
      errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : EACCES);
      return -1;
    }
  }
  if (dati == nullptr) {
    dati = (char *)malloc(WRITE_BUF_SIZE);
    if (dati == nullptr) {
      f.in_use = 0;
      f.nas = 0;
      errno = ENOMEM;
      return -1;
    }
    f.allocated = WRITE_BUF_SIZE;
    dim = 0;
  } else {
    f.allocated = (int)dim + 1;
  }
  f.contents = dati;
  f.size = dim;
  f.position = (flags & O_APPEND) ? dim : 0;
  f.mode = masked_flags;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = (flags & O_APPEND) ? 1 : 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = crea;
  f.nas_da = 0;
  f.nas_a = 0;
  f.nas_dove = bmc_nas_destinazione();
  strcpy(f.fname, percorso);
  f.in_use = 1;
  return slot;
}


static int nas_riversa(CircleFile &file) {


  if (file.mode != O_RDONLY && (file.nas_crea || file.nas_a > file.nas_da) && zip_del_nas(file.fname) && !bmc_nas_stesso(file.nas_dove)) {
    return -1;
  }
  if (file.zip) {
    return zip_riversa(file, 0);
  }
  if (file.mode == O_RDONLY) {
    file.nas_da = file.nas_a = 0;
    file.da_sincronizzare = 0;
    return 0;
  }
  if (file.nas_crea) {
    if (bmc_nas_scrivi(file.fname, file.contents, 0, file.size, 1) < 0) {
      return -1;
    }
    file.nas_crea = 0;
  } else if (file.nas_a > file.nas_da) {
    unsigned a = file.nas_a > file.size ? file.size : file.nas_a;
    if (a > file.nas_da &&
        bmc_nas_scrivi(file.fname, file.contents, file.nas_da, a - file.nas_da,
                       0) < 0) {
      return -1;
    }
  }
  file.nas_da = file.nas_a = 0;
  file.da_sincronizzare = 0;
  return 0;
}



static void nas_in_salvo(CircleFile &file) {
  metti_in_salvo(file, "SD:/NAS-NON-SALVATI", "NAS", bmc_nas_errore());
}

static int nas_close(CircleFile &file) {

  int esito = file.zip ? zip_riversa(file, 1) : nas_riversa(file);
  if (esito != 0 && file.mode != O_RDONLY) {
    if (file.zip) {
      zip_in_salvo(file);
    } else {
      nas_in_salvo(file);
    }
  }
  free(file.contents);
  file.contents = nullptr;
  file.allocated = 0;
  file.size = 0;
  file.position = 0;
  file.mode = 0;
  file.written_to = 0;
  file.riversato_fino_a = 0;
  file.da_sincronizzare = 0;
  file.fopen_called = 0;
  file.streamed = 0;
  file.in_coda = 0;
  file.coda_da = 0;
  file.nas = 0;
  file.zip = 0;
  file.nas_crea = 0;
  file.nas_da = 0;
  file.nas_a = 0;
  file.fname[0] = '\0';
  file.in_use = 0;
  if (esito != 0) {
    errno = EIO;
    return -1;
  }
  return 0;
}

static struct dirent *nas_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (bmc_nas_leggi_cartella(c->nas, de->d_name, (int)sizeof(de->d_name),
                             &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}





static int e_del_hvsc(const char *p) {
  return p != nullptr && strncasecmp(p, "HVSC:", 5) == 0;
}

static int hvsc_open(int slot, const char *percorso, int masked_flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;

  if (masked_flags != O_RDONLY) {
    errno = EROFS;
    return -1;
  }

  f.in_use = 1;
  f.nas = 1;
  f.contents = nullptr;
  int r = hvsc_leggi_tutto(percorso, &dati, &dim);
  if (r < 0) {
    f.in_use = 0;
    f.nas = 0;
    errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : (r == -ENOMEM ? ENOMEM : (r == -EISDIR ? EISDIR : EIO)));
    return -1;
  }
  f.allocated = (int)dim + 1;
  f.contents = dati;
  f.size = dim;
  f.position = 0;
  f.mode = O_RDONLY;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = 0;
  f.nas_da = 0;
  f.nas_a = 0;
  strcpy(f.fname, percorso);
  f.in_use = 1;
  return slot;
}

static struct dirent *hvsc_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (hvsc_leggi_cartella(c->hvsc, de->d_name, (int)sizeof(de->d_name), &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}





static int e_del_archivi(const char *p) {
  return archivi_di(p) != 0;
}

static int archivi_open(int slot, const char *percorso, int masked_flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;

  if (masked_flags != O_RDONLY) {
    errno = EROFS;
    return -1;
  }

  f.in_use = 1;
  f.nas = 1;
  f.contents = nullptr;
  int r = archivi_leggi_tutto(percorso, &dati, &dim);
  if (r < 0) {
    f.in_use = 0;
    f.nas = 0;
    errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : (r == -ENOMEM ? ENOMEM : (r == -EISDIR ? EISDIR : EIO)));
    return -1;
  }
  f.allocated = (int)dim + 1;
  f.contents = dati;
  f.size = dim;
  f.position = 0;
  f.mode = O_RDONLY;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = 0;
  f.nas_da = 0;
  f.nas_a = 0;
  snprintf(f.fname, sizeof(f.fname), "%s", percorso);
  f.in_use = 1;
  return slot;
}

static struct dirent *archivi_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (archivi_leggi_cartella(c->archivi, de->d_name, (int)sizeof(de->d_name), &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}




static int e_del_modland(const char *p) {
  return p != nullptr && strncasecmp(p, "MOD:", 4) == 0;
}

static int modland_open(int slot, const char *percorso, int masked_flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;

  if (masked_flags != O_RDONLY) {
    errno = EROFS;
    return -1;
  }

  f.in_use = 1;
  f.nas = 1;
  f.contents = nullptr;
  int r = modland_leggi_tutto(percorso, &dati, &dim);
  if (r < 0) {
    f.in_use = 0;
    f.nas = 0;
    errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : (r == -ENOMEM ? ENOMEM : (r == -EISDIR ? EISDIR : EIO)));
    return -1;
  }
  f.allocated = (int)dim + 1;
  f.contents = dati;
  f.size = dim;
  f.position = 0;
  f.mode = O_RDONLY;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = 0;
  f.nas_da = 0;
  f.nas_a = 0;
  strcpy(f.fname, percorso);
  f.in_use = 1;
  return slot;
}

static struct dirent *modland_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (modland_leggi_cartella(c->modland, de->d_name, (int)sizeof(de->d_name), &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}




static int e_del_p4w(const char *p) {
  return p != nullptr && strncasecmp(p, "P4W:", 4) == 0;
}

static int p4w_open(int slot, const char *percorso, int masked_flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;

  if (masked_flags != O_RDONLY) {
    errno = EROFS;
    return -1;
  }

  f.in_use = 1;
  f.nas = 1;
  f.contents = nullptr;
  int r = p4w_leggi_tutto(percorso, &dati, &dim);
  if (r < 0) {
    f.in_use = 0;
    f.nas = 0;
    errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : (r == -ENOMEM ? ENOMEM : EIO));
    return -1;
  }
  f.allocated = (int)dim + 1;
  f.contents = dati;
  f.size = dim;
  f.position = 0;
  f.mode = O_RDONLY;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = 0;
  f.nas_da = 0;
  f.nas_a = 0;
  strcpy(f.fname, percorso);
  f.in_use = 1;
  return slot;
}

static struct dirent *p4w_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (p4w_leggi_cartella(c->p4w, de->d_name, (int)sizeof(de->d_name), &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}





static int e_del_csdb(const char *p) {
  return p != nullptr && strncasecmp(p, "CSDB:", 5) == 0;
}

static int csdb_open(int slot, const char *percorso, int masked_flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;

  if (masked_flags != O_RDONLY) {
    errno = EROFS;
    return -1;
  }

  f.in_use = 1;
  f.nas = 1;
  f.contents = nullptr;
  int r = csdb_leggi_tutto(percorso, &dati, &dim);
  if (r < 0) {
    f.in_use = 0;
    f.nas = 0;
    errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : (r == -ENOMEM ? ENOMEM : EIO));
    return -1;
  }
  f.allocated = (int)dim + 1;
  f.contents = dati;
  f.size = dim;
  f.position = 0;
  f.mode = O_RDONLY;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = 0;
  f.nas_da = 0;
  f.nas_a = 0;
  strcpy(f.fname, percorso);
  f.in_use = 1;
  return slot;
}

static struct dirent *csdb_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (csdb_leggi_cartella(c->csdb, de->d_name, (int)sizeof(de->d_name), &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}





static int e_del_e8b(const char *p) {
  return p != nullptr && strncasecmp(p, "E8B:", 4) == 0;
}

static int e8b_open(int slot, const char *percorso, int masked_flags) {
  CircleFile &f = fileTab[slot];
  char *dati = nullptr;
  unsigned dim = 0;

  if (masked_flags != O_RDONLY) {
    errno = EROFS;
    return -1;
  }

  f.in_use = 1;
  f.nas = 1;
  f.contents = nullptr;
  int r = e8b_leggi_tutto(percorso, &dati, &dim);
  if (r < 0) {
    f.in_use = 0;
    f.nas = 0;
    errno = r == -EFBIG ? EFBIG : (r == -ENOENT ? ENOENT : (r == -ENOMEM ? ENOMEM : EIO));
    return -1;
  }
  f.allocated = (int)dim + 1;
  f.contents = dati;
  f.size = dim;
  f.position = 0;
  f.mode = O_RDONLY;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = 0;
  f.nas_da = 0;
  f.nas_a = 0;
  strcpy(f.fname, percorso);
  f.in_use = 1;
  return slot;
}

static struct dirent *e8b_readdir(CircleDir *c, struct dirent *de) {
  int cartella = 0;

  if (e8b_leggi_cartella(c->e8b, de->d_name, (int)sizeof(de->d_name), &cartella) != 1) {
    return nullptr;
  }
  de->d_ino = 0;
  de->d_type = cartella ? DT_DIR : DT_REG;
  return de;
}





extern "C" int sid_preload_prendi(const char *percorso, char **dati, unsigned *dim) __attribute__((weak));

extern "C" int bmc_e_di_rete(const char *p) {
  if (zipsd_nel_nome(p)) {
    return 0;
  }
  return e_del_hvsc(p) || e_del_archivi(p) || e_del_modland(p) || e_del_p4w(p) || e_del_csdb(p) || e_del_e8b(p) || e_del_nas(p);
}

extern "C" int bmc_rete_leggi_tutto(const char *p, char **dati, unsigned *dim) {
  *dati = nullptr;
  *dim = 0;
  if (e_del_hvsc(p)) {
    return hvsc_leggi_tutto(p, dati, dim);
  }
  if (e_del_archivi(p)) {
    return archivi_leggi_tutto(p, dati, dim);
  }
  if (e_del_modland(p)) {
    return modland_leggi_tutto(p, dati, dim);
  }
  if (e_del_p4w(p)) {
    return p4w_leggi_tutto(p, dati, dim);
  }
  if (e_del_csdb(p)) {
    return csdb_leggi_tutto(p, dati, dim);
  }
  if (e_del_e8b(p)) {
    return e8b_leggi_tutto(p, dati, dim);
  }
  if (e_del_nas(p)) {
    return bmc_nas_leggi_tutto(p, dati, dim);
  }
  return -ENOENT;
}

static int preso_prima(int slot, const char *percorso, char *dati, unsigned dim) {
  CircleFile &f = fileTab[slot];

  f.allocated = (int)dim + 1;
  f.contents = dati;
  f.size = dim;
  f.position = 0;
  f.mode = O_RDONLY;
  f.written_to = 0;
  f.riversato_fino_a = 0;
  f.da_sincronizzare = 0;
  f.fopen_called = 0;
  f.streamed = 0;
  f.cltbl = nullptr;
  f.in_coda = 0;
  f.coda_da = 0;
  f.nas = 1;
  f.nas_crea = 0;
  f.nas_da = 0;
  f.nas_a = 0;
  strcpy(f.fname, percorso);
  f.in_use = 1;
  return slot;
}

extern "C" int _open(char *file, int flags, int mode) {
  SchedaInUso guardia("_open");
  bmc_scheda_file = file;
  (void) mode;
  int const masked_flags = flags & 7;
  if (masked_flags != O_RDONLY && masked_flags != O_WRONLY &&
      masked_flags != O_RDWR) {
    errno = ENOSYS;
    return -1;
  }

  // Handle fast fail here
  for (int i=0;i<g_bootStatNum;i++) {
     if (g_bootStatWhat[i] == BOOTSTAT_WHAT_FAIL) {
        if (strend(file, g_bootStatFile[i])) {
          errno = EACCES;
          return -1;
        }
     }
  }
  int slot = FindFreeFileSlot();

  if (slot != -1) {
    CirclePath circlePath(file);
    CircleFile &newFile = fileTab[slot];

    if (circlePath.troppo_lungo) {
      errno = ENAMETOOLONG;
      return -1;
    }



    if (masked_flags == O_RDONLY && sid_preload_prendi != nullptr && bmc_e_di_rete(circlePath.path)) {
      char *pre_dati = nullptr;
      unsigned pre_dim = 0;
      newFile.in_use = 1;
      newFile.nas = 1;
      newFile.contents = nullptr;
      if (sid_preload_prendi(circlePath.path, &pre_dati, &pre_dim) == 1) {
        return preso_prima(slot, circlePath.path, pre_dati, pre_dim);
      }
      newFile.in_use = 0;
      newFile.nas = 0;
    }
    if (e_del_hvsc(circlePath.path)) {
      return hvsc_open(slot, circlePath.path, masked_flags);
    }
    if (e_del_archivi(circlePath.path)) {
      return archivi_open(slot, circlePath.path, masked_flags);
    }
    if (e_del_modland(circlePath.path)) {
      return modland_open(slot, circlePath.path, masked_flags);
    }
    if (e_del_p4w(circlePath.path)) {
      return p4w_open(slot, circlePath.path, masked_flags);
    }
    if (e_del_csdb(circlePath.path)) {
      return csdb_open(slot, circlePath.path, masked_flags);
    }
    if (e_del_e8b(circlePath.path)) {
      return e8b_open(slot, circlePath.path, masked_flags);
    }
    if (e_in_zip(circlePath.path)) {
      return zip_open(slot, circlePath.path, masked_flags, flags);
    }
    if (e_del_nas(circlePath.path)) {
      return nas_open(slot, circlePath.path, masked_flags, flags);
    }








    int const in_coda = (flags & O_APPEND) ? 1 : 0;
    int result;
    if (masked_flags == O_RDONLY) {
      result = f_open(&newFile.file, circlePath.path, FA_READ);
    } else if (masked_flags == O_WRONLY) {
      result = f_open(&newFile.file, circlePath.path,
         in_coda ? (FA_WRITE | FA_OPEN_APPEND)
                 : (FA_WRITE | FA_OPEN_ALWAYS));
    } else {
      assert(masked_flags == O_RDWR);
      BYTE come = FA_READ | FA_WRITE;
      if (flags & O_TRUNC) {
        come |= FA_CREATE_ALWAYS;
      } else if (flags & O_CREAT) {
        come |= FA_OPEN_ALWAYS;
      }
      result = f_open(&newFile.file, circlePath.path, come);
    }

    if (result != FR_OK) {
      errno = EACCES;
      return -1;
    }

    newFile.fopen_called = 1;
    newFile.contents = nullptr;
    newFile.position = 0;
    newFile.size = 0;
    newFile.allocated = 0;
    newFile.mode = masked_flags;
    newFile.written_to = 0;
    newFile.riversato_fino_a = 0;
    newFile.da_sincronizzare = 0;
    newFile.da_svuotare = masked_flags == O_WRONLY && !in_coda && f_size(&newFile.file) > 0 ? 1 : 0;
    newFile.nato = masked_flags == O_WRONLY && (newFile.file.flag & FA_CREATE_ALWAYS) != 0;
    newFile.streamed = 0;
    newFile.cltbl = nullptr;
    newFile.nas = 0;
    newFile.in_coda = in_coda;




    if (in_coda && masked_flags == O_WRONLY && f_size(&newFile.file) >= STREAM_MAX_BYTES) {
      f_close(&newFile.file);
      errno = EFBIG;
      return -1;
    }
    newFile.coda_da = (in_coda && masked_flags == O_WRONLY)
                    ? (unsigned)f_size(&newFile.file) : 0;
    strcpy(newFile.fname, circlePath.path);







    if (masked_flags == O_RDWR) {

       FSIZE_t const sz = f_size(&newFile.file);
       if (sz >= STREAM_MAX_BYTES) {
          printf("_open: immagine troppo grande da indirizzare (>= 2 GB)\n");
          f_close(&newFile.file);
          errno = EFBIG;
          return -1;
       }
       if (sz > SLURP_MAX_BYTES || e_un_dischetto(newFile.fname) ||
           e_una_reu(newFile.fname)) {


          stream_setup(newFile);
       } else {
          int r = slurp_file(newFile);
          if (r == -2) {

             stream_setup(newFile);
          } else if (r != 0) {
             f_close(&newFile.file);
             errno = ENFILE;
             return -1;
          }
       }
    }

    newFile.in_use = 1;
  } else {
    errno = ENFILE;
    printf("[FT] TABELLA DEI FILE PIENA, non si apre %s\n", file);
    circle_file_aperti(1);
  }

  return slot;
}








static int posto_per_il_nuovo(CircleFile &file) {
  FSIZE_t const prima = f_size(&file.file);

  if (file.size > prima && (f_lseek(&file.file, file.size) != FR_OK || f_tell(&file.file) != file.size)) {
    f_lseek(&file.file, prima);
    f_truncate(&file.file);
    f_lseek(&file.file, 0);
    return -1;
  }
  return f_lseek(&file.file, 0) == FR_OK ? 0 : -1;
}

extern "C" int _close(int fildes) {
  SchedaInUso guardia("_close");
  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    errno = EBADF;
    return -1;
  }

  CircleFile &file = fileTab[fildes];
  bmc_scheda_file = file.fname;
  int esito = 0;
  int piena = 0;
  if (!file.in_use) {
    errno = EBADF;
    return -1;
  }
  if (file.nas) {
    return nas_close(file);
  }

    if (file.contents) {
      if (file.mode == O_WRONLY) {






        unsigned int num_written = 0;
        unsigned int da_scrivere = file.size > file.riversato_fino_a
                                 ? file.size - file.riversato_fino_a : 0;
        FRESULT scritto = FR_DISK_ERR;
        if (da_scrivere > 0 &&
            ((file.da_svuotare && posto_per_il_nuovo(file) != 0) ||
             (scritto = f_write(&file.file, file.contents + file.riversato_fino_a,
                      da_scrivere, &num_written)) != FR_OK ||
             num_written != da_scrivere)) {
           esito = -1;
           piena = scritto == FR_OK;
        }
     }
  }

  if (file.da_svuotare && esito == 0 && f_truncate(&file.file) != FR_OK) {
    esito = -1;
  }

  int need_close = file.fopen_called;
  int errore_scrittura = esito;

  int const via = file.nato && piena;
  char nome_via[CIRCLE_PATH_MAX];
  if (via) {
    strcpy(nome_via, file.fname);
  }

  file.nato = 0;
  file.da_svuotare = 0;
  file.allocated = 0;
  file.size = 0;
  file.mode = 0;
  file.in_use = 0;
  file.written_to = 0;
  file.riversato_fino_a = 0;
  file.da_sincronizzare = 0;
  file.fopen_called = 0;
  file.streamed = 0;
  file.in_coda = 0;
  file.coda_da = 0;
  file.fname[0] = '\0';

  if (file.contents) {
    free(file.contents);
    file.contents = nullptr;
  }

  stream_drop_cltbl(file);
  
  
  if (need_close && f_close(&file.file) != FR_OK) {
    errno = EIO;
    return -1;
  }

  if (errore_scrittura) {
    if (via) {
      f_unlink(nome_via);
    }
    errno = EIO;
    return -1;
  }

  return 0;
}







extern "C" int circle_file_da_sincronizzare(int fildes) {
  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    return 0;
  }
  CircleFile &file = fileTab[fildes];
  return file.in_use && (file.fopen_called || file.nas) &&
         file.da_sincronizzare;
}






extern "C" int bmc_sincronizza_file_scritti(void) {
  int n = 0;
  for (unsigned i = 0; i < MAX_OPEN_FILES; i++) {
    CircleFile &file = fileTab[i];
    if (!file.in_use || file.nas || file.mode != O_RDWR || !file.da_sincronizzare) {
      continue;
    }
    SchedaInUso guardia("bmc_sincronizza_file_scritti");
    bmc_scheda_file = file.fname;
    if (f_sync(&file.file) != FR_OK) {
      return -1;
    }
    file.da_sincronizzare = 0;
    n++;
  }
  return n;
}

extern "C" int fsync(int fildes) {
  SchedaInUso guardia("fsync");
  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    errno = EBADF;
    return -1;
  }

  CircleFile &file = fileTab[fildes];
  bmc_scheda_file = file.fname;
  if (file.in_use && file.nas) {


    int prima = bmc_nas_permetti_collegamento(0);
    int r = nas_riversa(file);
    bmc_nas_permetti_collegamento(prima);
    if (r != 0) {
      errno = EIO;
      return -1;
    }
    return 0;
  }
  if (!file.in_use || !file.fopen_called) {
    errno = EBADF;
    return -1;
  }









  if (file.mode == O_WRONLY && file.contents != nullptr &&
      file.size > file.riversato_fino_a) {
    unsigned int quanti = file.size - file.riversato_fino_a;
    unsigned int scritti = 0;
    int male = file.da_svuotare && posto_per_il_nuovo(file) != 0;
    if (!male) {
      FSIZE_t const inizio = f_tell(&file.file);
      FRESULT const scritto = f_write(&file.file, file.contents + file.riversato_fino_a, quanti, &scritti);
      if (scritto == FR_OK && scritti != quanti) {

        f_lseek(&file.file, inizio);
        f_truncate(&file.file);
      }
      male = scritto != FR_OK || scritti != quanti || (file.da_svuotare && f_truncate(&file.file) != FR_OK);
    }
    if (male) {
      errno = EIO;
      return -1;
    }
    file.da_svuotare = 0;
    file.nato = 0;
    file.riversato_fino_a = file.size;
  }

  if (f_sync(&file.file) != FR_OK) {
    errno = EIO;
    return -1;
  }
  file.da_sincronizzare = 0;

  return 0;
}












static int decidi_come_tenerlo(CircleFile &file) {
  FSIZE_t sz;

  if (file.mode != O_RDONLY || file.contents != nullptr || file.streamed) {
    return 0;
  }
  sz = f_size(&file.file);
  if (sz >= STREAM_MAX_BYTES) {
    errno = EFBIG;
    return -1;
  }
  if (sz > SLURP_MAX_BYTES || e_un_dischetto(file.fname) ||
      e_una_reu(file.fname)) {


    stream_setup(file);
    return 0;
  }
  {
    int r = slurp_file(file);
    if (r == -2) {


      stream_setup(file);
      return 0;
    }
    if (r != 0) {
      errno = EACCES;
      return -1;
    }
  }
  return 0;
}

extern "C" int _read(int fildes, char *ptr, int len) {
  SchedaInUso guardia("_read");
  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    errno = EBADF;
    return -1;
  }

  CircleFile &file = fileTab[fildes];
  bmc_scheda_file = file.fname;
  if (!file.in_use) {
    errno = EBADF;
    return -1;
  }

  unsigned int num_read;




  if (decidi_come_tenerlo(file) != 0) {
    return -1;
  }

  if (file.contents == nullptr) {
     // Assert file.FIL has been opened
     // else EBADF -1

     if (file.streamed) {




       if (file.position >= file.size) {

         return 0;
       }
       if (f_tell(&file.file) != file.position) {
         f_lseek(&file.file, file.position);
       }
     }

     // Read data from the file
     if (f_read(&file.file, ptr, len, &num_read) != FR_OK) {
       errno = EIO;
       return -1;
     }

     file.position += num_read;
     return static_cast<int>(num_read);
  } else {
     // Read data from our internal buffer
     unsigned int max = len;
     unsigned int remain;



     if (file.position >= file.size) {
        return 0;
     }
     remain = file.size - file.position;

     if (max > remain) {
        max = remain;
     }

     if (max > 0) {
        memcpy(ptr, file.contents + file.position, max);
        file.position += max;
     }
     return static_cast<int>(max);
  }
}









#define BOOT_RIGHE_MAX 12288
#define BOOT_RIGA_MAX 480
static char s_boot_righe[BOOT_RIGHE_MAX];
static unsigned s_boot_n = 0;
static unsigned s_boot_scritti = 0;
static int s_boot_piene = 0;
static char s_boot_riga[CORES][BOOT_RIGA_MAX];
static unsigned s_boot_riga_n[CORES];
static unsigned char s_boot_riga_lunga[CORES];
static CSpinLock s_boot_blocco;









#define V3D_RIGHE 8
static char s_v3d_riga[V3D_RIGHE][BOOT_RIGA_MAX + 5];
static unsigned s_v3d_tot = 0;
static unsigned s_v3d_scritte = 0;









#define ULTIME_RIGHE 24
#define ULTIMA_RIGA_MAX 160
static char s_ultime[ULTIME_RIGHE][ULTIMA_RIGA_MAX];
static unsigned s_ultime_tot = 0;

static unsigned metti_numero(char *d, unsigned long v, unsigned cifre) {
  char t[24];
  unsigned n = 0;
  do {
    t[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v != 0 && n < sizeof(t));
  unsigned k = 0;
  while (n + k < cifre) {
    d[k++] = ' ';
  }
  while (n > 0) {
    d[k++] = t[--n];
  }
  return k;
}

static void ultima_riga_tieni(unsigned c, const char *r, unsigned n) {
  if (n == 0) {
    return;
  }
  char *u = s_ultime[s_ultime_tot % ULTIME_RIGHE];
  unsigned k = metti_numero(u, (unsigned long)(CTimer::GetClockTicks64() /
                                               1000U), 8);
  u[k++] = ' ';
  u[k++] = 'c';
  u[k++] = (char)('0' + c % 10);
  u[k++] = ' ';
  unsigned resta = ULTIMA_RIGA_MAX - 1 - k;
  if (n > resta) {
    n = resta;
  }
  memcpy(u + k, r, n);
  u[k + n] = '\0';
  s_ultime_tot++;
}


extern "C" unsigned bmc_ultime_righe(char *d, unsigned spazio) {
  static char copia[ULTIME_RIGHE][ULTIMA_RIGA_MAX];
  s_boot_blocco.Acquire();
  const unsigned tot = s_ultime_tot;
  const unsigned quante = tot < ULTIME_RIGHE ? tot : ULTIME_RIGHE;
  for (unsigned i = 0; i < quante; i++) {
    memcpy(copia[i], s_ultime[(tot - quante + i) % ULTIME_RIGHE],
           ULTIMA_RIGA_MAX);
  }
  s_boot_blocco.Release();
  unsigned k = 0;
  for (unsigned i = 0; i < quante && spazio > 0; i++) {
    const unsigned n = (unsigned)strlen(copia[i]);
    if (k + n + 3 > spazio) {
      break;
    }
    memcpy(d + k, copia[i], n);
    k += n;
    d[k++] = '\r';
    d[k++] = '\n';
  }
  if (k < spazio) {
    d[k] = '\0';
  }
  return k;
}

static int riga_contiene(const char *r, unsigned n, const char *cosa) {
  const unsigned m = (unsigned)strlen(cosa);
  for (unsigned i = 0; i + m <= n; i++) {
    if (memcmp(r + i, cosa, m) == 0) {
      return 1;
    }
  }
  return 0;
}

static void boot_riga_chiudi(unsigned c) {
  const unsigned n = s_boot_riga_n[c];
  const int lunga = s_boot_riga_lunga[c];
  s_boot_riga_n[c] = 0;
  s_boot_riga_lunga[c] = 0;
  s_boot_blocco.Acquire();
  ultima_riga_tieni(c, s_boot_riga[c], n);
  s_boot_blocco.Release();
  if (n < 6 || memcmp(s_boot_riga[c], "boot: ", 6) != 0) {
    return;
  }
  if (riga_contiene(s_boot_riga[c], n, "v3d stats") ||
      riga_contiene(s_boot_riga[c], n, "bmc64 v3d ")) {
    s_boot_blocco.Acquire();
    char *d = s_v3d_riga[s_v3d_tot % V3D_RIGHE];
    memcpy(d, s_boot_riga[c], n);
    if (lunga) {
      memcpy(d + n, " ...", 4);
      d[n + 4] = '\0';
    } else {
      d[n] = '\0';
    }
    s_v3d_tot++;
    s_boot_blocco.Release();
  }
  const unsigned serve = n + (lunga ? 4 : 0) + 1;
  s_boot_blocco.Acquire();
  if (s_boot_n + serve <= BOOT_RIGHE_MAX) {
    memcpy(s_boot_righe + s_boot_n, s_boot_riga[c], n);
    if (lunga) {
      memcpy(s_boot_righe + s_boot_n + n, " ...", 4);
    }
    s_boot_righe[s_boot_n + serve - 1] = '\n';
    s_boot_n += serve;
  } else {
    s_boot_piene = 1;
  }
  s_boot_blocco.Release();
}

static void boot_righe_raccogli(const char *p, int len) {
  const unsigned c = CMultiCoreSupport::ThisCore() % CORES;
  for (int i = 0; i < len; i++) {
    const char ch = p[i];
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      boot_riga_chiudi(c);
      continue;
    }
    const unsigned n = s_boot_riga_n[c];
    if (n < BOOT_RIGA_MAX) {
      s_boot_riga[c][n] = ch;
      s_boot_riga_n[c] = n + 1;
    } else {
      s_boot_riga_lunga[c] = 1;
    }
  }
}




extern "C" void bmc_righe_boot_scrivi(FILE *fp) {
  static char copia[BOOT_RIGHE_MAX];
  s_boot_blocco.Acquire();
  const unsigned da = s_boot_scritti;
  const unsigned a = s_boot_n;
  const int piene = s_boot_piene;
  memcpy(copia, s_boot_righe + da, a - da);
  s_boot_scritti = a;
  s_boot_blocco.Release();
  if (a > da) {
    fwrite(copia, 1, a - da, fp);
  } else {
    fprintf(fp, "   (nessuna riga nuova)\n");
  }
  if (piene) {
    fprintf(fp, "   (lo spazio per le righe e' finito: quelle dopo non ci sono)\n");
  }


  static char copia_v3d[V3D_RIGHE][BOOT_RIGA_MAX + 5];
  s_boot_blocco.Acquire();
  unsigned vda = s_v3d_scritte;
  const unsigned va = s_v3d_tot;
  if (va - vda > V3D_RIGHE) {
    vda = va - V3D_RIGHE;
  }
  for (unsigned k = vda; k < va; k++) {
    memcpy(copia_v3d[k - vda], s_v3d_riga[k % V3D_RIGHE], BOOT_RIGA_MAX + 5);
  }
  s_v3d_scritte = va;
  s_boot_blocco.Release();
  if (va > vda) {
    fprintf(fp, "   -- la V3D: tempi e scelte (%u righe, le ultime) --\n",
            va - vda);
    for (unsigned k = 0; k < va - vda; k++) {
      fprintf(fp, "%s\n", copia_v3d[k]);
    }
  }
}



extern "C" unsigned bmc_righe_boot_nuove(void) {
  s_boot_blocco.Acquire();
  const unsigned nuove = s_boot_n - s_boot_scritti +
                         (s_v3d_tot - s_v3d_scritte);
  s_boot_blocco.Release();
  return nuove;
}

extern "C" int _write(int fildes, char *ptr, int len) {





  if (fildes == 1 || fildes == 2) {
    boot_righe_raccogli(ptr, len);
    if (g_serial) {
       return g_serial->Write(ptr, len);
    } 
    return len;
  }

  SchedaInUso guardia("_write");
  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    errno = EBADF;
    return -1;
  }

  CircleFile &file = fileTab[fildes];
  bmc_scheda_file = file.fname;
  if (!file.in_use) {
    errno = EBADF;
    return -1;
  }

  // Keep the RAM cache coherent with the on-disk image.
  file.written_to = 1;

  file.da_sincronizzare = 1;


  if (file.in_coda) {
    file.position = file.size;
  }





  if (file.streamed) {
     unsigned int num_written = 0;


     if (file.cltbl != nullptr && (unsigned long long)file.position + (unsigned long long)len > file.size) {
        stream_drop_cltbl(file);
     }


     if (file.position > file.size) {
        static char zeri[32768];
        unsigned int da = file.size;
        if (f_lseek(&file.file, da) != FR_OK) {
          errno = EIO;
          return -1;
        }
        while (da < file.position) {
          unsigned int n = file.position - da;
          unsigned int scritti = 0;
          if (n > sizeof(zeri)) {
            n = sizeof(zeri);
          }
          if (f_write(&file.file, zeri, n, &scritti) != FR_OK || scritti != n) {
            errno = EIO;
            return -1;
          }
          da += n;
        }
     }
     if (f_lseek(&file.file, file.position) != FR_OK ||
         f_write(&file.file, ptr, len, &num_written) != FR_OK ||
         num_written != static_cast<unsigned int>(len)) {
       errno = EIO;
       return -1;
     }
     file.position += len;
     if (file.position > file.size) {




        file.size = file.position;
        stream_drop_cltbl(file);
     }
     return len;
  }

  unsigned int write_position = file.position;
  unsigned int dimensione_prima = file.size;







  if (write_position < file.riversato_fino_a) {
    file.riversato_fino_a = 0;
    file.da_svuotare = file.mode == O_WRONLY && !file.in_coda && !file.nas;
    f_lseek(&file.file, 0);
  }

  // Nothing allocated yet? Allocate now.
  if (file.contents == nullptr) {
     file.allocated = WRITE_BUF_SIZE;
     file.contents = (char *) malloc(file.allocated);
     if (file.contents == nullptr) {
        file.allocated = 0;
        errno = ENOMEM;
        return -1;
     }
  }

  // Make sure we always have enough room allocated for the



  while (file.position + len >= (unsigned)file.allocated) {
     char *bigger = (char *)realloc(file.contents, file.allocated * 2);
     if (bigger == nullptr) {
        errno = ENOMEM;
        return -1;
     }
     file.contents = bigger;
     file.allocated *= 2;
  }



  if (file.position > file.size) {
     memset(file.contents + file.size, 0, file.position - file.size);
  }

  // Do the write.
  memcpy(file.contents + file.position, ptr, len);
  file.position += len;
  if (file.position > file.size) {
     file.size = file.position;
  }


  if (file.nas) {
     unsigned da = write_position > dimensione_prima ? dimensione_prima
                                                     : write_position;
     unsigned a = write_position + (unsigned)len;
     if (file.nas_a == file.nas_da) {
        file.nas_da = da;
        file.nas_a = a;
     } else {
        if (da < file.nas_da) {
           file.nas_da = da;
        }
        if (a > file.nas_a) {
           file.nas_a = a;
        }
     }
     return len;
  }

  if (file.mode == O_RDWR) {
     unsigned int num_written = 0;







     if (write_position > dimensione_prima) {
        static const char zeri[512] = { 0 };
        unsigned int da = dimensione_prima;
        if (f_lseek(&file.file, da) != FR_OK) {
          errno = EIO;
          return -1;
        }
        while (da < write_position) {
          unsigned int n = write_position - da;
          unsigned int scritti = 0;
          if (n > sizeof(zeri)) {
            n = sizeof(zeri);
          }
          if (f_write(&file.file, zeri, n, &scritti) != FR_OK || scritti != n) {
            errno = EIO;
            return -1;
          }
          da += n;
        }
     }

     if (f_lseek(&file.file, write_position) != FR_OK ||
         f_write(&file.file, ptr, len, &num_written) != FR_OK ||
         num_written != static_cast<unsigned int>(len)) {
       errno = EIO;
       return -1;
     }
  }

  return len;
}

extern "C" int _isatty(int fildes) {
  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    errno = EBADF;
    return -1;
  }

  CircleFile &file = fileTab[fildes];
  if (!file.in_use) {
    errno = EBADF;
    return -1;
  }

  return (fildes == 0 || fildes == 1 || fildes == 2) ? 1 : 0;
}

extern "C" int _fcntl(int fildes, int cmd, int arg) {
  (void) arg;

  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    errno = EBADF;
    return -1;
  }

  CircleFile &file = fileTab[fildes];
  if (!file.in_use) {
    errno = EBADF;
    return -1;
  }

  switch (cmd) {
  case F_GETFL:
    if (file.mode != 0) {
      return file.mode;
    }
    if (fildes == 0) {
      return O_RDONLY;
    }
    if (fildes == 1 || fildes == 2) {
      return O_WRONLY;
    }
    return 0;

  case F_SETFL:
#ifdef F_GETFD
  case F_GETFD:
#endif
#ifdef F_SETFD
  case F_SETFD:
#endif
    return 0;

  default:
    errno = EINVAL;
    return -1;
  }
}





#define opendir bmc_opendir_vero
extern "C" DIR *opendir(const char *name) {
  SchedaInUso guardia("opendir");
  bmc_scheda_file = name;
  CirclePath circlePath(name);
  if (circlePath.troppo_lungo) {
    errno = ENAMETOOLONG;
    return 0;
  }
  
  int const slotNum = FindFreeDirSlot();
  if (slotNum == -1) {
    errno = ENFILE;
    return 0;
  }

  CircleDir &slot = dirTab[slotNum];
  slot.e8b = nullptr;
  if (e_del_e8b(circlePath.path)) {
    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = e8b_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.e8b = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  slot.csdb = nullptr;
  if (e_del_csdb(circlePath.path)) {
    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = csdb_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.csdb = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  slot.p4w = nullptr;
  if (e_del_p4w(circlePath.path)) {
    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = p4w_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.p4w = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  slot.modland = nullptr;
  if (e_del_modland(circlePath.path)) {
    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = modland_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.modland = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  slot.archivi = nullptr;
  if (e_del_archivi(circlePath.path)) {
    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = archivi_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.archivi = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  slot.hvsc = nullptr;
  if (e_del_hvsc(circlePath.path)) {
    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = hvsc_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.hvsc = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  slot.zip = nullptr;
  if (zipsd_volume_locale(circlePath.path) && zipsd_di(circlePath.path) != 0) {
    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = zipsd_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.zip = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  if (e_del_nas(circlePath.path)) {

    slot.in_use = 1;
    slot.nas = nullptr;
    slot.dir.mOpen = 0;
    void *c = bmc_nas_apri_cartella(circlePath.path);
    if (c == nullptr) {
      slot.in_use = 0;
      errno = ENOENT;
      return 0;
    }
    slot.nas = c;
    slot.dir.mOpen = 1;
    slot.dir.mFirstRead = 1;
    return &slot.dir;
  }
  slot.nas = nullptr;
  {




    const FRESULT fr_dir = f_opendir(&slot.dir.mCurrentEntry, circlePath.path);
    if (fr_dir != FR_OK) {
      FILINFO fi_dir;
      if (fr_dir == FR_NO_PATH || fr_dir == FR_NO_FILE || fr_dir == FR_INVALID_NAME) {
        errno = (f_stat(circlePath.path, &fi_dir) == FR_OK && !(fi_dir.fattrib & AM_DIR)) ? ENOTDIR : ENOENT;
      } else if (fr_dir == FR_TOO_MANY_OPEN_FILES) {
        errno = ENFILE;
      } else {
        errno = EIO;
      }
      return 0;
    }
  }

  slot.dir.mOpen = 1;
  slot.dir.mFirstRead = 1;
  slot.in_use = 1;
  return &slot.dir;
}
#undef opendir

extern "C" DIR *opendir(const char *name) {
  DIR *d = bmc_opendir_vero(name);
  if (d == nullptr) {
    *__errno() = errno;
  }
  return d;
}

static bool read_next_entry(FATFS_DIR *currentEntry, FILINFO *filinfo) {
  if (f_readdir(currentEntry, filinfo) == FR_OK) {
    return filinfo->fname[0] != 0;
  }

  errno = EBADF;
  return false;
}

static struct dirent *do_readdir(DIR *dir, struct dirent *de) {
  assert(dir->mOpen);

  FILINFO fno;
  bool haveEntry;
  struct dirent *result = nullptr;

  if (dir->mFirstRead) {
    if (f_readdir(&dir->mCurrentEntry, nullptr) == FR_OK) {
      haveEntry = read_next_entry(&dir->mCurrentEntry, &fno);
    } else {
      errno = EBADF;
      haveEntry = false;
    }
    dir->mFirstRead = 0;
  } else {
    haveEntry = read_next_entry(&dir->mCurrentEntry, &fno);
  }

  if (haveEntry) {
    strcpy(de->d_name, fno.fname);
    de->d_ino = 0;




    de->d_type = (fno.fattrib & AM_DIR) ? DT_DIR : DT_REG;
    result = de;
  }

  return result;
}

extern "C" struct dirent *readdir(DIR *dir) {
  SchedaInUso guardia("readdir");
  CircleDir *c_dir = FindCircleDirFromDIR(dir);
  if (c_dir == nullptr) {
    errno = EBADF;
    return nullptr;
  }

  if (!dir->mOpen) {
    errno = EBADF;
    return nullptr;
  }

  if (c_dir->zip) {
    return zip_readdir(c_dir, &dir->mEntry);
  }
  if (c_dir->hvsc) {
    return hvsc_readdir(c_dir, &dir->mEntry);
  }
  if (c_dir->archivi) {
    return archivi_readdir(c_dir, &dir->mEntry);
  }
  if (c_dir->modland) {
    return modland_readdir(c_dir, &dir->mEntry);
  }
  if (c_dir->p4w) {
    return p4w_readdir(c_dir, &dir->mEntry);
  }
  if (c_dir->csdb) {
    return csdb_readdir(c_dir, &dir->mEntry);
  }
  if (c_dir->e8b) {
    return e8b_readdir(c_dir, &dir->mEntry);
  }
  return c_dir->nas ? nas_readdir(c_dir, &dir->mEntry)
                    : do_readdir(dir, &dir->mEntry);
}

extern "C" int readdir_r(DIR *__restrict dir, dirent *__restrict de,
                         dirent **__restrict ode) {
  int result;
  CircleDir *c_dir = FindCircleDirFromDIR(dir);

  if (c_dir == nullptr) {
    *ode = nullptr;
    result = EBADF;
  } else if (!dir->mOpen) {
    *ode = nullptr;
    result = EBADF;
  } else if (c_dir->zip) {
    *ode = zip_readdir(c_dir, de);
    result = 0;
  } else if (c_dir->hvsc) {
    *ode = hvsc_readdir(c_dir, de);
    result = 0;
  } else if (c_dir->archivi) {
    *ode = archivi_readdir(c_dir, de);
    result = 0;
  } else if (c_dir->modland) {
    *ode = modland_readdir(c_dir, de);
    result = 0;
  } else if (c_dir->p4w) {
    *ode = p4w_readdir(c_dir, de);
    result = 0;
  } else if (c_dir->csdb) {
    *ode = csdb_readdir(c_dir, de);
    result = 0;
  } else if (c_dir->e8b) {
    *ode = e8b_readdir(c_dir, de);
    result = 0;
  } else {
    *ode = c_dir->nas ? nas_readdir(c_dir, de) : do_readdir(dir, de);
    result = 0;
  }

  return result;
}

extern "C" void rewinddir(DIR *dir) {
  CircleDir *c_dir = FindCircleDirFromDIR(dir);
  if (c_dir != nullptr && c_dir->zip) {
    zipsd_riavvolgi_cartella(c_dir->zip);
  }
  if (c_dir != nullptr && c_dir->hvsc) {
    hvsc_riavvolgi_cartella(c_dir->hvsc);
  }
  if (c_dir != nullptr && c_dir->archivi) {
    archivi_riavvolgi_cartella(c_dir->archivi);
  }
  if (c_dir != nullptr && c_dir->modland) {
    modland_riavvolgi_cartella(c_dir->modland);
  }
  if (c_dir != nullptr && c_dir->p4w) {
    p4w_riavvolgi_cartella(c_dir->p4w);
  }
  if (c_dir != nullptr && c_dir->csdb) {
    csdb_riavvolgi_cartella(c_dir->csdb);
  }
  if (c_dir != nullptr && c_dir->e8b) {
    e8b_riavvolgi_cartella(c_dir->e8b);
  }
  if (c_dir != nullptr && c_dir->nas) {
    bmc_nas_riavvolgi_cartella(c_dir->nas);
  }
  dir->mFirstRead = 1;
}

extern "C" int closedir(DIR *dir) {
  SchedaInUso guardia("closedir");
  CircleDir *c_dir = FindCircleDirFromDIR(dir);
  if (c_dir == nullptr) {
    errno = EBADF;
    return -1;
  }

  if (!dir->mOpen) {
    errno = EBADF;
    return -1;
  }

  if (c_dir->zip) {
    zipsd_chiudi_cartella(c_dir->zip);
    c_dir->zip = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }
  if (c_dir->hvsc) {
    hvsc_chiudi_cartella(c_dir->hvsc);
    c_dir->hvsc = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }
  if (c_dir->archivi) {
    archivi_chiudi_cartella(c_dir->archivi);
    c_dir->archivi = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }
  if (c_dir->modland) {
    modland_chiudi_cartella(c_dir->modland);
    c_dir->modland = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }
  if (c_dir->p4w) {
    p4w_chiudi_cartella(c_dir->p4w);
    c_dir->p4w = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }
  if (c_dir->csdb) {
    csdb_chiudi_cartella(c_dir->csdb);
    c_dir->csdb = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }
  if (c_dir->e8b) {
    e8b_chiudi_cartella(c_dir->e8b);
    c_dir->e8b = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }
  if (c_dir->nas) {
    bmc_nas_chiudi_cartella(c_dir->nas);
    c_dir->nas = nullptr;
    c_dir->in_use = 0;
    dir->mOpen = 0;
    return 0;
  }

  c_dir->in_use = 0;
  dir->mOpen = 0;

  if (f_closedir(&dir->mCurrentEntry) != FR_OK) {
    errno = EIO;
    return -1;
  }

  return 0;
}

extern "C" int _stat(const char *file, struct stat *st) {
  SchedaInUso guardia("_stat");
  bmc_scheda_file = file;
  CirclePath circlePath(file);
  memset(st, 0, sizeof(struct stat));
  if (circlePath.troppo_lungo) {
    errno = ENAMETOOLONG;
    return -1;
  }

  if (e_del_hvsc(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (hvsc_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }
  if (e_del_archivi(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (archivi_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }
  if (e_del_modland(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (modland_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }
  if (e_del_p4w(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (p4w_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }
  if (e_del_csdb(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (csdb_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }
  if (e_del_e8b(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (e8b_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }
  if (e_in_zip(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (zipsd_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR | S_IWUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }
  if (e_del_nas(circlePath.path)) {
    unsigned long long dim = 0;
    int cartella = 0;
    if (bmc_nas_stat(circlePath.path, &dim, &cartella) == 0) {
      st->st_mode = (cartella ? S_IFDIR : S_IFREG) | S_IRUSR | S_IWUSR;
      st->st_size = (off_t)dim;
      return 0;
    }
    errno = ENOENT;
    return -1;
  }

  // Fastfail or fastsucceed
  for (int i=0;i<g_bootStatNum;i++) {
     if (g_bootStatWhat[i] == BOOTSTAT_WHAT_STAT) {






        if (strend(circlePath.path, g_bootStatFile[i])) {
          st->st_mode = S_IFREG | S_IRUSR | S_IWUSR;
          st->st_size = g_bootStatSize[i];
          return 0;
        }
     }
     else if (g_bootStatWhat[i] == BOOTSTAT_WHAT_FAIL) {
        if (strend(circlePath.path, g_bootStatFile[i])) {
          errno = EBADF;
          return -1;
        }
     }
  }

  FILINFO fno;
  if (f_stat(circlePath.path, &fno) == FR_OK) {
    if (fno.fattrib & AM_DIR) {
      st->st_mode |= S_IFDIR;
    } else {
      st->st_mode |= S_IFREG;
    }
    if (fno.fattrib & AM_RDO) {
      st->st_mode |= S_IRUSR;
    } else {
      st->st_mode |= S_IRUSR | S_IWUSR;
    }

    st->st_size = fno.fsize;
    return 0;
  }

  errno = EBADF;
  return -1;
}

extern "C" int _fstat(int fildes, struct stat *st) {


  if (fildes >= 0 && static_cast<unsigned int>(fildes) < MAX_OPEN_FILES &&
      fileTab[fildes].in_use && fileTab[fildes].nas) {
    memset(st, 0, sizeof(struct stat));
    st->st_mode = S_IFREG | S_IRUSR | S_IWUSR;
    st->st_size = (off_t)fileTab[fildes].size;
    return 0;
  }

  CircleFile &file = fileTab[fildes];
  if (!file.in_use) {
    errno = EBADF;
    return -1;
  }

  return _stat(file.fname, st);
}


extern "C" _off_t _lseek(int fildes, _off_t ptr, int dir) {
  SchedaInUso guardia("_lseek");

  if (fildes < 0 || static_cast<unsigned int>(fildes) >= MAX_OPEN_FILES) {
    errno = EBADF;
    return -1;
  }

  CircleFile &file = fileTab[fildes];
  bmc_scheda_file = file.fname;
  if (!file.in_use) {
    errno = EBADF;
    return -1;
  }



  if (decidi_come_tenerlo(file) != 0) {
    return -1;
  }

  long where;


  long const base = (file.mode == O_WRONLY && file.in_coda)
                  ? (long)file.coda_da : 0;

  if (dir == SEEK_SET) {
    where = ptr;
  } else if (dir == SEEK_CUR) {
    where = base + (long)file.position + ptr;
  } else if (dir == SEEK_END) {
    where = base + (long)file.size + ptr;
  } else {
    errno = EINVAL;
    return -1;
  }







  if (where < 0 || where - base > 0xFFFFFFFFL) {
    errno = EINVAL;
    return -1;
  }

  file.position = where > base ? (unsigned)(where - base) : 0;





  if (file.streamed && file.position <= file.size &&
      f_tell(&file.file) != file.position) {
    f_lseek(&file.file, file.position);
  }

  return (_off_t)(base + (long)file.position);
}

static int cartella_c_e(const char *p);

extern "C" int chdir (const char *path)
{
  int i;

  if (path == nullptr) {
     errno = EIO;
     return -1;
  }

  int len = strlen(path);
  if (len == 0) {
     return 0;
  }

  if (len == 1 && path[0] == '.') {
     return 0;
  }

  // Up to parent
  if (len == 2 && path[0] == '.' && path[1] == '.') {
     if (strlen(currentDir) == 0) {
        return 0;
     }
     if (strlen(currentDir) == 1 && currentDir[0] == '/') {
        return 0;
     }
     for (i=strlen(currentDir)-1; i >= 0; i--) {
        if (currentDir[i] == '/') {
           currentDir[i] = '\0';
           return 0;
        }
     }
     return 0;
  }

  CirclePath circlePath(path);
  if (circlePath.troppo_lungo) {
     errno = ENAMETOOLONG;
     return -1;
  }



  char dove[CIRCLE_PATH_MAX];
  const char *due = strchr(path, ':');
  const char *prima_barra = strchr(path, '/');
  if (path[0] == '/' || (due != nullptr && due - path <= 5 && (prima_barra == nullptr || due < prima_barra))) {
     // Absolute
     strcpy(dove, circlePath.path);
  } else {

     size_t n = strlen(currentDir);
     int barra = (n == 0 || currentDir[n-1] != '/') ? 1 : 0;
     if (n + barra + strlen(circlePath.path) >= sizeof(dove)) {
        errno = ENAMETOOLONG;
        return -1;
     }
     snprintf(dove, sizeof(dove), "%s%s%s", currentDir, barra ? "/" : "", circlePath.path);
  }
  if (!cartella_c_e(dove)) {
     errno = ENOENT;
     return -1;
  }
  strcpy(currentDir, dove);

  return 0;
}



extern "C" char *getcwd(char *buf, size_t size) {
  size_t n = strlen(currentDir);

  if (buf == nullptr || size == 0) {
     errno = EINVAL;
     return nullptr;
  }
  while (n > 1 && currentDir[n-1] == '/') {
     n--;
  }
  if (n == 0) {
     n = 1;
  }
  if (n + 1 > size) {
     errno = ERANGE;
     return nullptr;
  }
  memcpy(buf, currentDir[0] != '\0' ? currentDir : "/", n);
  buf[n] = '\0';
  return buf;
}

extern "C" char *getwd(char *buf) {
   if (buf) {
      strcpy(buf, currentDir);
      if (strlen(buf) > 1 && buf[strlen(buf)-1] == '/') {
         buf[strlen(buf)-1] = '\0';
      }
   }
   return buf;
}

extern "C" int access(const char *fn, int flags)
{
  struct stat st;

  if (stat(fn, &st) != 0) {
    return -1;
  }

  if (st.st_mode & S_IFDIR) {
    return 0;
  }

  if ((flags & W_OK) != 0 && (st.st_mode & S_IWUSR) == 0) {
    errno = EACCES;
    return -1;
  }

  return 0;
}

extern "C" int _link(char *existing, char *newname) {
  SchedaInUso guardia("_link");
  bmc_scheda_file = existing;
  if (e_del_e8b(existing) || e_del_e8b(newname)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_csdb(existing) || e_del_csdb(newname)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_p4w(existing) || e_del_p4w(newname)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_modland(existing) || e_del_modland(newname)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_archivi(existing) || e_del_archivi(newname)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_hvsc(existing) || e_del_hvsc(newname)) {
    errno = EROFS;
    return -1;
  }
  if (e_in_zip(existing) || e_in_zip(newname)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_nas(existing) || e_del_nas(newname)) {
    if (!e_del_nas(existing) || !e_del_nas(newname)) {
      errno = EXDEV;
      return -1;
    }
    if (bmc_nas_rinomina(existing, newname) < 0) {
      errno = EACCES;
      return -1;
    }
    return 0;
  }
  int result = f_rename(existing, newname);
  if (result != FR_OK) {
     if (result == FR_EXIST) errno = EEXIST;
     else errno = EBADF;
     return -1;
  }
  return 0;
}

extern "C" int _unlink(char *name) {
  SchedaInUso guardia("_unlink");
  bmc_scheda_file = name;
  if (e_del_e8b(name)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_csdb(name)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_p4w(name)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_modland(name)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_archivi(name)) {
    errno = EROFS;
    return -1;
  }
  if (e_del_hvsc(name)) {
    errno = EROFS;
    return -1;
  }
  if (e_in_zip(name)) {
    errno = EROFS;
    return -1;
  }


  if (e_del_nas(name)) {
    const int r = bmc_nas_cancella(name);
    if (r < 0) {
      errno = r == -ENOENT ? ENOENT : EACCES;
      return -1;
    }
    return 0;
  }
  const FRESULT fr = f_unlink(name);
  if (fr != FR_OK) {
    errno = (fr == FR_NO_FILE || fr == FR_NO_PATH) ? ENOENT : (fr == FR_WRITE_PROTECTED ? EROFS : EACCES);
    return -1;
  }
  return 0;
}







#include <strings.h>

static const char *senza_volume(const char *p) {
  const char *due = strchr(p, ':');
  if (due != nullptr && due - p <= 4) {
    p = due + 1;
  }
  while (*p == '/' || *p == '\\') {
    p++;
  }
  return p;
}

static void fop_volume(const char *p, char *v, size_t max);


static int stesso_volume(const char *a, const char *b) {
  char va[16], vb[16];
  fop_volume(a, va, sizeof(va));
  fop_volume(b, vb, sizeof(vb));
  return strcasecmp(va, vb) == 0;
}


static const char *fop_sta_leggendo = nullptr;
static const char *fop_sta_scrivendo = nullptr;


extern "C" int emux_file_riscritti(const char **nomi, int max) __attribute__((weak));

extern "C" int bmc_file_in_uso(const char *path, int is_dir) {
  if (path == nullptr) {
    return 0;
  }
  const char *cercato = senza_volume(path);
  size_t n = strlen(cercato);
  if (n == 0) {
    return 0;
  }
  for (int i = 0; i < 2; i++) {
    const char *copia = i == 0 ? fop_sta_leggendo : fop_sta_scrivendo;
    if (copia != nullptr && stesso_volume(copia, path)) {
      copia = senza_volume(copia);
      if (strncasecmp(copia, cercato, n) == 0 && (copia[n] == '\0' || (is_dir && (copia[n] == '/' || copia[n] == '\\')))) {
        return 1;
      }
    }
  }
  for (int i = 3; i < MAX_OPEN_FILES; i++) {

    if (!fileTab[i].in_use || (fileTab[i].nas && !fileTab[i].zip) || (fileTab[i].zip && e_del_nas(fileTab[i].fname)) ||
        !stesso_volume(fileTab[i].fname, path)) {
      continue;
    }
    const char *aperto = senza_volume(fileTab[i].fname);
    if (strcasecmp(aperto, cercato) == 0) {
      return 1;
    }
    if ((is_dir || fileTab[i].zip) && strncasecmp(aperto, cercato, n) == 0 &&
        (aperto[n] == '/' || aperto[n] == '\\')) {
      return 1;
    }
  }

  if (emux_file_riscritti != nullptr) {
    const char *riscritti[16];
    const int quanti = emux_file_riscritti(riscritti, 16);
    for (int i = 0; i < quanti; i++) {
      if (!stesso_volume(riscritti[i], path)) {
        continue;
      }
      const char *r = senza_volume(riscritti[i]);
      if (strncasecmp(r, cercato, n) == 0 && (r[n] == '\0' || (is_dir && (r[n] == '/' || r[n] == '\\')))) {
        return 1;
      }
    }
  }
  return 0;
}











#define BMC_FOP_OK 0
#define BMC_FOP_NON_TROVATO 1
#define BMC_FOP_ESISTE 2
#define BMC_FOP_NOME 3
#define BMC_FOP_IN_USO 4
#define BMC_FOP_PROTETTO 5
#define BMC_FOP_VOLUME 6
#define BMC_FOP_ERRORE 7
#define BMC_FOP_PROFONDO 8
#define BMC_FOP_NEGATO 9
#define BMC_FOP_NOME_LUNGO 10
#define BMC_FOP_DENTRO 11
#define BMC_FOP_GRANDE 12
#define BMC_FOP_PIENA 13
#define BMC_FOP_FERMATA 14
#define BMC_FOP_TIPO 15
#define BMC_FOP_STESSO 16
#define BMC_FOP_RETE 17
#define BMC_FOP_TROPPI 18
#define BMC_FOP_ALTROVE 19
#define BMC_FOP_ATTESA 20
#define BMC_FOP_MUTO 21
#define FOP_GRUPPO 24
#define FOP_NOME_MAX 256
#define FOP_PROFONDITA 12


static int fop_su_sd(const char *p) {
  return strncasecmp(p, "SD:", 3) == 0 || p[0] == '/' || p[0] == '\\';
}




static int fop_su_usb(const char *p) {
  return strncasecmp(p, "USB:", 4) == 0 || strncasecmp(p, "USB2:", 5) == 0 || strncasecmp(p, "USB3:", 5) == 0;
}







static int fop_solo_lettura(const char *p) {
  return e_in_zip(p) || e_del_hvsc(p) || e_del_archivi(p) || e_del_modland(p) || e_del_p4w(p) || e_del_csdb(p) || e_del_e8b(p);
}

#define FOP_RETE_MAX 500


static void fop_nome_pulito(const char *da, char *a, size_t max) {
  size_t n = 0;

  while (*da == ' ') {
    da++;
  }
  while (*da != '\0' && n + 5 < max && n < 250) {
    const unsigned char c = (unsigned char)*da;
    const int coda = c >= 0xc2 && c < 0xe0 ? 1 : c >= 0xe0 && c < 0xf0 ? 2 : c >= 0xf0 && c < 0xf5 ? 3 : 0;
    int buoni = 0;

    if (c < 0x80) {
      a[n++] = c < 0x20 || c == 0x7f || strchr("\\/:*?\"<>|", c) != nullptr ? '_' : (char)c;
      da++;
      continue;
    }
    while (buoni < coda && ((unsigned char)da[1 + buoni] & 0xc0) == 0x80) {
      buoni++;
    }
    if (coda == 0 || buoni != coda) {
      a[n++] = '_';
      da++;
      continue;
    }
    memcpy(a + n, da, (size_t)coda + 1);
    n += (size_t)coda + 1;
    da += coda + 1;
  }
  while (n > 0 && (a[n - 1] == ' ' || a[n - 1] == '.')) {
    n--;
  }
  a[n] = '\0';
  if (n == 0) {
    snprintf(a, max, "noname");
  }
}





static int fop_aperto(const char *percorso) {
  const int nas = e_del_nas(percorso);
  const char *cercato = senza_volume(percorso);
  size_t n = strlen(cercato);

  if (n == 0) {
    return 0;
  }
  for (int i = 3; i < MAX_OPEN_FILES; i++) {
    if (!fileTab[i].in_use) {
      continue;
    }


    if (fileTab[i].zip ? (e_del_nas(fileTab[i].fname) != 0) != (nas != 0) : (fileTab[i].nas != 0) != (nas != 0)) {
      continue;
    }
    if (!stesso_volume(fileTab[i].fname, percorso)) {
      continue;
    }
    const char *aperto = senza_volume(fileTab[i].fname);
    if (strcasecmp(aperto, cercato) == 0) {
      return 1;
    }
    if (strncasecmp(aperto, cercato, n) == 0 &&
        (aperto[n] == '/' || aperto[n] == '\\')) {
      return 1;
    }
  }
  return 0;
}





extern "C" int bmc_file_in_uso_dal_c64(const char *percorso) {
  char pulito[CIRCLE_PATH_MAX];
  size_t n = 0;

  if (percorso == nullptr) {
    return 0;
  }
  while (percorso[0] == '.' && percorso[1] == '/') {
    percorso += 2;
  }
  for (; *percorso != '\0' && n + 1 < sizeof(pulito); percorso++) {
    if (*percorso == '/' && n > 0 && pulito[n - 1] == '/') {
      continue;
    }
    pulito[n++] = *percorso;
  }
  pulito[n] = '\0';
  return fop_aperto(pulito);
}








static int fop_protetto(const char *percorso) {

  if (e_del_nas(percorso) || fop_su_usb(percorso)) {
    return 0;
  }
  const char *r = senza_volume(percorso);
  char primo[64];
  size_t n = strcspn(r, "/\\");

  if (n >= sizeof(primo)) {
    return 0;
  }
  memcpy(primo, r, n);
  primo[n] = '\0';
  const char *resto = r + n;
  while (*resto == '/' || *resto == '\\') {
    resto++;
  }
  if (strcasecmp(primo, "overlays") == 0 || strcasecmp(primo, "firmware") == 0) {
    return 1;
  }
  if (*resto != '\0') {
    return 0;
  }
  const size_t l = n;
  if (strncasecmp(primo, "kernel", 6) == 0 ||
      strcasecmp(primo, "config.txt") == 0 ||
      strcasecmp(primo, "cmdline.txt") == 0 ||
      strcasecmp(primo, "bootcode.bin") == 0 ||
      strncasecmp(primo, "armstub", 7) == 0 ||
      strcasecmp(primo, "config-pi3.txt") == 0) {
    return 1;
  }
  if (l > 4 && strcasecmp(primo + l - 4, ".dtb") == 0) {
    return 1;
  }
  if (l > 4 && strncasecmp(primo, "start", 5) == 0 &&
      strcasecmp(primo + l - 4, ".elf") == 0) {
    return 1;
  }
  if (l > 4 && strncasecmp(primo, "fixup", 5) == 0 &&
      strcasecmp(primo + l - 4, ".dat") == 0) {
    return 1;
  }
  return 0;
}




static int fop_c_e(const char *p, int *cartella) {
  if (e_del_nas(p)) {
    unsigned long long dim = 0;
    int cart = 0;
    const int r = bmc_nas_stat(p, &dim, &cart);
    if (r < 0) {
      return r == -ENOENT ? 1 : -1;
    }
    *cartella = cart;
    return 0;
  }
  SchedaInUso guardia("fop_c_e");
  FILINFO fno;
  const FRESULT fr = f_stat(p, &fno);
  if (fr != FR_OK) {
    return fr == FR_NO_FILE || fr == FR_NO_PATH ? 1 : -1;
  }
  *cartella = (fno.fattrib & AM_DIR) != 0;
  return 0;
}


static int cartella_c_e(const char *p) {
  const size_t l = strlen(p);
  int cart = 0;

  if (l == 0 || strcmp(p, "/") == 0 || p[l - 1] == ':' || (l >= 2 && p[l - 1] == '/' && p[l - 2] == ':')) {
    return 1;
  }
  if (e_in_zip(p)) {
    unsigned long long dim = 0;
    return zipsd_stat(p, &dim, &cart) == 0 && cart;
  }
  return fop_c_e(p, &cart) == 0 && cart;
}


static int fop_stato(const char *p, int *cartella) {
  if (fop_solo_lettura(p)) {
    struct stat st;
    if (_stat(p, &st) != 0) {
      return -1;
    }
    *cartella = S_ISDIR(st.st_mode) ? 1 : 0;
    return 0;
  }
  if (e_del_nas(p)) {
    unsigned long long dim = 0;
    int cart = 0;
    if (bmc_nas_stat(p, &dim, &cart) < 0) {
      return -1;
    }
    *cartella = cart;
    return 0;
  }
  SchedaInUso guardia("fop_stato");
  FILINFO fno;
  if (f_stat(p, &fno) != FR_OK) {
    return -1;
  }
  *cartella = (fno.fattrib & AM_DIR) != 0;
  return 0;
}



static int fop_nome_valido(const char *nome) {
  const size_t n = strlen(nome);

  if (n == 0 || n > 255) {
    return 0;
  }
  if (strcmp(nome, ".") == 0 || strcmp(nome, "..") == 0) {
    return 0;
  }
  if (nome[n - 1] == '.' || nome[n - 1] == ' ' || nome[0] == ' ') {
    return 0;
  }
  for (const char *p = nome; *p != '\0'; p++) {
    const unsigned char c = (unsigned char)*p;
    if (c < 0x20 || c == 0x7f || strchr("\\/:*?\"<>|", c) != nullptr) {
      return 0;
    }
  }
  return 1;
}

extern "C" const char *bmc_fop_errore(int codice) {
  switch (codice) {
    case BMC_FOP_OK:
      return "Done";
    case BMC_FOP_NON_TROVATO:
      return "Not found.\nIt may have been removed.";
    case BMC_FOP_ESISTE:
      return "A file or folder with\nthis name already exists.";
    case BMC_FOP_NOME:
      return "Invalid name.\nNot allowed: \\ / : * ? \" < > |\nNo dot or space at the end.";
    case BMC_FOP_IN_USO:
      return "The emulator is using it.\nDetach it first.";
    case BMC_FOP_PROTETTO:
      return "System file: the Raspberry\nneeds it to start.\nNot changed.";
    case BMC_FOP_VOLUME:
      return "Only on the microSD,\nthe USB sticks and the NAS.";
    case BMC_FOP_PROFONDO:
      return "Folder nested too deeply.\nDelete the inner ones first.";
    case BMC_FOP_NEGATO:
      return "Refused: read-only,\nor not empty.";
    case BMC_FOP_NOME_LUNGO:
      return "The name is too long.";
    case BMC_FOP_DENTRO:
      return "A folder cannot go\ninside itself.";
    case BMC_FOP_GRANDE:
      return "Too big: on this drive a file\ncan be up to 4 GB.";
    case BMC_FOP_PIENA:
      return "No free space there.";
    case BMC_FOP_FERMATA:
      return "Stopped.";
    case BMC_FOP_TIPO:
      return "A file and a folder\nhave the same name.";
    case BMC_FOP_STESSO:
      return "It is already here:\nthe very same one.";
    case BMC_FOP_RETE:
      return "It did not arrive:\nthe site does not answer.";
    case BMC_FOP_TROPPI:
      return "Too many files from the network\nin one go: copy smaller folders.";
    case BMC_FOP_ALTROVE:
      return "Another computer has it open:\nit was not changed. Close it\nthere, then try again.";
    case BMC_FOP_ATTESA:
      return "Already deleted: it goes away\nwhen the other computer that\nhas it open closes it.";
    case BMC_FOP_MUTO:
      return "No answer from the NAS: it is off,\nor another computer has it open.";
    default:
      return "The card or the NAS\nrefused it.";
  }
}



static int fop_dal_nas(int r) {
  if (r == 0) {
    return BMC_FOP_OK;
  }
  if (r == -ETXTBSY) {
    return BMC_FOP_ALTROVE;
  }
  if (r == -ETIMEDOUT) {
    return BMC_FOP_MUTO;
  }
  if (r == -ENOENT) {
    return bmc_nas_in_attesa() ? BMC_FOP_ATTESA : BMC_FOP_NON_TROVATO;
  }
  return BMC_FOP_ERRORE;
}



static int fop_nas_muto(int se_no) {
  return bmc_nas_risponde() ? se_no : BMC_FOP_MUTO;
}


static int fop_cartella_sparita(const char *p) {
  for (int i = 0; i < 5; i++) {
    unsigned long long dim = 0;
    int cart = 0;
    if (bmc_nas_stat(p, &dim, &cart) != -ENOENT || !bmc_nas_in_attesa()) {
      return BMC_FOP_OK;
    }
    CTimer::SimpleMsDelay(100);
  }
  return BMC_FOP_ATTESA;
}


extern "C" int bmc_fop_verifica(const char *percorso, int e_cartella) {
  int cart = 0;

  (void)e_cartella;
  if (percorso == nullptr || !(fop_su_sd(percorso) || fop_su_usb(percorso) || e_del_nas(percorso))) {
    return BMC_FOP_VOLUME;
  }
  if (e_in_zip(percorso)) {
    return BMC_FOP_NEGATO;
  }
  if (fop_protetto(percorso)) {
    return BMC_FOP_PROTETTO;
  }
  if (fop_aperto(percorso)) {
    return BMC_FOP_IN_USO;
  }
  if (fop_stato(percorso, &cart) != 0) {
    return !e_del_nas(percorso) ? BMC_FOP_NON_TROVATO : bmc_nas_in_attesa() ? BMC_FOP_ATTESA : fop_nas_muto(BMC_FOP_NON_TROVATO);
  }
  return BMC_FOP_OK;
}


extern "C" int bmc_fop_verifica_copia(const char *percorso) {
  return percorso != nullptr && fop_solo_lettura(percorso) ? BMC_FOP_OK : bmc_fop_verifica(percorso, 1);
}





extern "C" FRESULT f_creata(const TCHAR *path, WORD *day, WORD *hour);

static unsigned fop_giorno_fat(long long utc) {
  const time_t t = (time_t)(utc + (long long)CTimer::Get()->GetTimeZone() * 60);
  struct tm g;

  if (utc <= 0 || gmtime_r(&t, &g) == nullptr || g.tm_year < 80) {
    return 0;
  }
  return (unsigned)(g.tm_year - 80) << 25 | (unsigned)(g.tm_mon + 1) << 21 | (unsigned)g.tm_mday << 16 |
         (unsigned)g.tm_hour << 11 | (unsigned)g.tm_min << 5 | (unsigned)g.tm_sec / 2;
}

extern "C" int bmc_fop_proprieta(const char *percorso, unsigned long long *dim, int *cartella, unsigned *creata, unsigned *modificata, int *in_rete) {
  long long nato = 0, cambiato = 0;

  *dim = 0;
  *cartella = *in_rete = 0;
  *creata = *modificata = 0;
  if (percorso == nullptr) {
    return BMC_FOP_NON_TROVATO;
  }
  if (e_in_zip(percorso)) {
    if (zipsd_stat(percorso, dim, cartella) != 0) {
      return BMC_FOP_NON_TROVATO;
    }
    if (!*cartella && zipsd_data(percorso, modificata, &cambiato) == 0 && cambiato != 0) {
      *modificata = fop_giorno_fat(cambiato);
    }
    return BMC_FOP_OK;
  }
  if (e_del_nas(percorso)) {
    if (bmc_nas_proprieta(percorso, dim, cartella, &nato, &cambiato) < 0) {
      return bmc_nas_in_attesa() ? BMC_FOP_ATTESA : fop_nas_muto(BMC_FOP_NON_TROVATO);
    }
    *creata = fop_giorno_fat(nato);
    *modificata = fop_giorno_fat(cambiato);
    return BMC_FOP_OK;
  }
  if (fop_solo_lettura(percorso)) {
    *in_rete = 1;
    return BMC_FOP_OK;
  }

  SchedaInUso guardia("bmc_fop_proprieta");
  FILINFO fno;
  WORD giorno, ora;

  if (f_stat(percorso, &fno) != FR_OK) {
    return BMC_FOP_NON_TROVATO;
  }
  *dim = fno.fsize;
  *cartella = (fno.fattrib & AM_DIR) != 0;
  *modificata = (unsigned)fno.fdate << 16 | fno.ftime;
  if (f_creata(percorso, &giorno, &ora) == FR_OK) {
    *creata = (unsigned)giorno << 16 | ora;
  }
  return BMC_FOP_OK;
}




extern "C" int bmc_fop_somma(const char *cartella, int (*preso)(const char *nome), unsigned long long *somma, int *in_rete) {
  char nome[FOP_NOME_MAX];
  int cart = 0;

  *somma = 0;
  *in_rete = 0;
  if (cartella == nullptr) {
    return BMC_FOP_NON_TROVATO;
  }
  if (zipsd_volume_locale(cartella) && zipsd_di(cartella) != 0) {
    void *c = zipsd_apri_cartella(cartella);
    if (c == nullptr) {
      return BMC_FOP_NON_TROVATO;
    }
    while (zipsd_leggi_cartella(c, nome, (int)sizeof(nome), &cart)) {
      if (!cart && preso(nome)) {
        *somma += zipsd_misura_voce(c);
      }
    }
    zipsd_chiudi_cartella(c);
    return BMC_FOP_OK;
  }
  if (e_del_nas(cartella)) {
    void *c = bmc_nas_apri_cartella(cartella);
    if (c == nullptr) {
      return bmc_nas_in_attesa() ? BMC_FOP_ATTESA : fop_nas_muto(BMC_FOP_NON_TROVATO);
    }
    while (bmc_nas_leggi_cartella(c, nome, (int)sizeof(nome), &cart)) {
      if (!cart && preso(nome)) {
        *somma += bmc_nas_misura_voce(c);
      }
    }
    bmc_nas_chiudi_cartella(c);
    return BMC_FOP_OK;
  }
  if (fop_solo_lettura(cartella)) {
    *in_rete = 1;
    return BMC_FOP_OK;
  }

  SchedaInUso guardia("bmc_fop_somma");
  FATFS_DIR d;
  FILINFO fno;
  FRESULT fr;

  if (f_opendir(&d, cartella) != FR_OK) {
    return BMC_FOP_NON_TROVATO;
  }
  while ((fr = f_readdir(&d, &fno)) == FR_OK && fno.fname[0] != '\0') {
    if (!(fno.fattrib & AM_DIR) && preso(fno.fname)) {
      *somma += fno.fsize;
    }
  }
  f_closedir(&d);
  return fr == FR_OK ? BMC_FOP_OK : BMC_FOP_ERRORE;
}


extern "C" void bmc_file_data(const char *percorso, unsigned *data, unsigned *ora) {
  unsigned long long dim;
  unsigned nato, cambiato;
  int cartella, rete;

  *data = *ora = 0;
  if (bmc_fop_proprieta(percorso, &dim, &cartella, &nato, &cambiato, &rete) == BMC_FOP_OK) {
    *data = cambiato >> 16;
    *ora = cambiato & 0xFFFF;
  }
}




extern "C" int bmc_fop_rinomina(const char *percorso, const char *nuovo_nome) {
  char nuovo[CIRCLE_PATH_MAX];
  int r = bmc_fop_verifica(percorso, 1);

  if (r != BMC_FOP_OK) {
    return r;
  }
  if (nuovo_nome == nullptr || !fop_nome_valido(nuovo_nome)) {
    return strlen(nuovo_nome != nullptr ? nuovo_nome : "") > 255 ? BMC_FOP_NOME_LUNGO
                                                                   : BMC_FOP_NOME;
  }
  const char *ultima = strrchr(percorso, '/');
  const size_t dirlen = ultima != nullptr ? (size_t)(ultima - percorso) + 1 : 0;
  const char *vecchio_nome = ultima != nullptr ? ultima + 1 : percorso;

  if (dirlen + strlen(nuovo_nome) + 1 > sizeof(nuovo)) {
    return BMC_FOP_NOME_LUNGO;
  }
  memcpy(nuovo, percorso, dirlen);
  strcpy(nuovo + dirlen, nuovo_nome);
  if (strcasecmp(vecchio_nome, nuovo_nome) != 0) {
    int cart = 0;
    const int ce = fop_c_e(nuovo, &cart);
    if (ce <= 0) {
      return ce == 0 ? BMC_FOP_ESISTE : BMC_FOP_ERRORE;
    }
  }
  if (e_del_nas(percorso)) {
    return fop_dal_nas(bmc_nas_rinomina(percorso, nuovo));
  }
  SchedaInUso guardia("fop_rinomina");
  bmc_scheda_file = percorso;
  const FRESULT fr = f_rename(percorso, nuovo);
  if (fr == FR_OK) {
    return BMC_FOP_OK;
  }
  if (fr == FR_EXIST) {
    return BMC_FOP_ESISTE;
  }
  if (fr == FR_INVALID_NAME) {
    return BMC_FOP_NOME;
  }
  if (fr == FR_NO_FILE || fr == FR_NO_PATH) {
    return BMC_FOP_NON_TROVATO;
  }
  return BMC_FOP_ERRORE;
}


static int fop_toglie_uno(const char *p, int cartella) {
  if (e_del_nas(p)) {
    const int r = fop_dal_nas(cartella ? bmc_nas_cancella_cartella(p) : bmc_nas_cancella(p));
    return cartella && r == BMC_FOP_OK ? fop_cartella_sparita(p) : r;
  }
  SchedaInUso guardia("fop_unlink");
  bmc_scheda_file = p;
  const FRESULT fr = f_unlink(p);
  if (fr == FR_OK) {
    return BMC_FOP_OK;
  }
  if (fr == FR_NO_FILE || fr == FR_NO_PATH) {
    return BMC_FOP_NON_TROVATO;
  }
  if (fr == FR_DENIED) {
    return BMC_FOP_NEGATO;
  }
  return BMC_FOP_ERRORE;
}


static void fop_toglie_di_lavoro(const char *p) {
  if (e_del_nas(p)) {
    bmc_nas_cancella_comunque(p);
  } else {
    fop_toglie_uno(p, 0);
  }
}



static int fop_leggi_gruppo(const char *dir, char *nomi, unsigned char *e_dir,
                            int max) {
  int n = 0;

  if (e_del_nas(dir)) {
    void *c = bmc_nas_apri_cartella(dir);
    char nome[FOP_NOME_MAX];
    int cart = 0;

    if (c == nullptr) {
      return -1;
    }
    while (n < max && bmc_nas_leggi_cartella(c, nome, (int)sizeof(nome), &cart)) {
      if (strcmp(nome, ".") == 0 || strcmp(nome, "..") == 0) {
        continue;
      }
      snprintf(nomi + n * FOP_NOME_MAX, FOP_NOME_MAX, "%s", nome);
      e_dir[n++] = cart ? 1 : 0;
    }
    bmc_nas_chiudi_cartella(c);
    return n;
  }
  SchedaInUso guardia("fop_cartella");
  FATFS_DIR d;
  FILINFO fno;

  if (f_opendir(&d, dir) != FR_OK) {
    return -1;
  }
  while (n < max && f_readdir(&d, &fno) == FR_OK && fno.fname[0] != '\0') {
    if (strcmp(fno.fname, ".") == 0 || strcmp(fno.fname, "..") == 0) {
      continue;
    }
    snprintf(nomi + n * FOP_NOME_MAX, FOP_NOME_MAX, "%s", fno.fname);
    e_dir[n++] = (fno.fattrib & AM_DIR) ? 1 : 0;
  }
  f_closedir(&d);
  return n;
}



extern "C" int bmc_fop_avanti(const char *percorso, unsigned long long fatti, unsigned long long tutti) __attribute__((weak));
static int fop_ferma(const char *p, unsigned long long fatti, unsigned long long tutti) {
  return bmc_fop_avanti != nullptr && bmc_fop_avanti(p, fatti, tutti);
}




static int fop_svuota(const char *dir, int profondita, unsigned *tolti) {
  unsigned char e_dir[FOP_GRUPPO];
  char primo_prima[FOP_NOME_MAX];
  char figlio[CIRCLE_PATH_MAX];
  char *nomi;
  int esito = BMC_FOP_OK;

  if (profondita > FOP_PROFONDITA) {
    return BMC_FOP_PROFONDO;
  }
  nomi = (char *)malloc((size_t)FOP_GRUPPO * FOP_NOME_MAX);
  if (nomi == nullptr) {
    return BMC_FOP_ERRORE;
  }
  primo_prima[0] = '\0';
  for (;;) {
    const int n = fop_leggi_gruppo(dir, nomi, e_dir, FOP_GRUPPO);

    if (n < 0) {
      esito = BMC_FOP_ERRORE;
      break;
    }
    if (n == 0) {
      break;
    }


    if (strcmp(primo_prima, nomi) == 0) {
      esito = BMC_FOP_ERRORE;
      break;
    }
    snprintf(primo_prima, sizeof(primo_prima), "%s", nomi);
    for (int i = 0; i < n && esito == BMC_FOP_OK; i++) {
      const char *nome = nomi + i * FOP_NOME_MAX;
      const size_t dl = strlen(dir);

      if (dl + 1 + strlen(nome) + 1 > sizeof(figlio)) {
        esito = BMC_FOP_NOME_LUNGO;
        break;
      }
      memcpy(figlio, dir, dl);
      figlio[dl] = '/';
      strcpy(figlio + dl + 1, nome);
      if (fop_ferma(figlio, 0, 0)) {
        esito = BMC_FOP_FERMATA;
        break;
      }
      if (e_dir[i]) {
        esito = fop_svuota(figlio, profondita + 1, tolti);
      }
      if (esito == BMC_FOP_OK) {
        esito = fop_toglie_uno(figlio, e_dir[i]);
      }
      if (esito == BMC_FOP_OK) {
        (*tolti)++;
      }
    }
    if (esito != BMC_FOP_OK) {
      break;
    }
  }
  free(nomi);
  return esito;
}



extern "C" int bmc_fop_cancella(const char *percorso, unsigned *tolti) {
  unsigned dummy = 0;
  int cart = 0;
  int r;

  if (tolti == nullptr) {
    tolti = &dummy;
  }
  *tolti = 0;
  r = bmc_fop_verifica(percorso, 1);
  if (r != BMC_FOP_OK) {
    return r;
  }
  if (fop_stato(percorso, &cart) != 0) {
    return BMC_FOP_NON_TROVATO;
  }
  if (cart) {
    r = fop_svuota(percorso, 0, tolti);
    if (r != BMC_FOP_OK) {
      return r;
    }
  }
  r = fop_toglie_uno(percorso, cart);
  if (r == BMC_FOP_OK) {
    (*tolti)++;
  }
  return r;
}




















#define FOP_PEZZO 131072
#define FOP_NUOVO "~BMCNEW.TMP"
#define FOP_VECCHIO "~BMCOLD.TMP"


static void fop_volume(const char *p, char *v, size_t max) {
  const char *due = strchr(p, ':');
  size_t n;

  if (p[0] == '/' || p[0] == '\\' || due == nullptr) {
    snprintf(v, max, "SD:");
    return;
  }
  n = (size_t)(due - p) + 1;
  if (n >= max) {
    n = max - 1;
  }
  memcpy(v, p, n);
  v[n] = '\0';
}


static int fop_radice(const char *p) {
  const size_t l = strlen(p);
  return l > 0 && p[l - 1] == ':';
}

static int fop_crea_cartella(const char *p);


extern "C" int bmc_fop_cartella_nuova(const char *percorso) {
  const char *ultima = percorso != nullptr ? strrchr(percorso, '/') : nullptr;
  int cart = 0;

  if (ultima == nullptr || !fop_nome_valido(ultima + 1)) {
    return ultima != nullptr && strlen(ultima + 1) > 255 ? BMC_FOP_NOME_LUNGO : BMC_FOP_NOME;
  }
  if (strlen(percorso) + 1 > CIRCLE_PATH_MAX) {
    return BMC_FOP_NOME_LUNGO;
  }
  if (!(fop_su_sd(percorso) || fop_su_usb(percorso) || e_del_nas(percorso))) {
    return BMC_FOP_VOLUME;
  }
  if (e_in_zip(percorso)) {
    return BMC_FOP_NEGATO;
  }
  const int ce = fop_c_e(percorso, &cart);
  if (ce <= 0) {
    return ce == 0 ? BMC_FOP_ESISTE : BMC_FOP_ERRORE;
  }
  return fop_crea_cartella(percorso);
}

static int fop_crea_cartella(const char *p) {
  if (e_del_nas(p)) {
    return bmc_nas_crea_cartella(p) < 0 ? BMC_FOP_ERRORE : BMC_FOP_OK;
  }
  SchedaInUso guardia("fop_mkdir");
  bmc_scheda_file = p;
  const FRESULT fr = f_mkdir(p);
  if (fr == FR_OK) {
    return BMC_FOP_OK;
  }
  if (fr == FR_EXIST) {
    return BMC_FOP_ESISTE;
  }
  if (fr == FR_INVALID_NAME) {
    return BMC_FOP_NOME;
  }
  if (fr == FR_DENIED) {
    char v[16];
    DWORD liberi = 1;
    FATFS *fs = nullptr;
    fop_volume(p, v, sizeof(v));
    if (f_getfree(v, &liberi, &fs) == FR_OK && liberi == 0) {
      return BMC_FOP_PIENA;
    }
  }
  return fr == FR_DENIED || fr == FR_WRITE_PROTECTED ? BMC_FOP_NEGATO : BMC_FOP_ERRORE;
}


struct FopFile {
  FIL *fat;
  void *nas;
  FILE *fuori;
  unsigned long long posto;
};


static int fop_negato_o_piena(const char *p) {
  char v[16];
  DWORD liberi = 1;
  FATFS *fs = nullptr;

  fop_volume(p, v, sizeof(v));
  return f_getfree(v, &liberi, &fs) == FR_OK && liberi == 0 ? BMC_FOP_PIENA : BMC_FOP_NEGATO;
}


static int fop_apri(FopFile *f, const char *p, int come, unsigned long long *dim) {
  f->fat = nullptr;
  f->nas = nullptr;
  f->fuori = nullptr;
  f->posto = 0;
  if (come == 0 && fop_solo_lettura(p)) {
    long misura = -1;
    errno = 0;
    f->fuori = fopen(p, "rb");
    if (f->fuori == nullptr) {
      return errno == ENOENT || e_in_zip(p) ? BMC_FOP_NON_TROVATO : BMC_FOP_RETE;
    }
    if (fseek(f->fuori, 0, SEEK_END) == 0) {
      misura = ftell(f->fuori);
    }
    if (misura < 0 || fseek(f->fuori, 0, SEEK_SET) != 0) {
      fclose(f->fuori);
      f->fuori = nullptr;
      return BMC_FOP_ERRORE;
    }
    if (dim != nullptr) {
      *dim = (unsigned long long)misura;
    }
    return BMC_FOP_OK;
  }
  if (e_del_nas(p)) {
    f->nas = bmc_nas_apri(p, come, dim);
    return f->nas != nullptr ? BMC_FOP_OK : fop_nas_muto(come == 0 ? BMC_FOP_NON_TROVATO : BMC_FOP_ERRORE);
  }
  SchedaInUso guardia(come == 0 ? "fop_leggi" : "fop_scrivi");
  FIL *q = (FIL *)malloc(sizeof(FIL));
  if (q == nullptr) {
    return BMC_FOP_ERRORE;
  }
  bmc_scheda_file = p;
  const FRESULT fr = f_open(q, p, come == 0 ? FA_READ : FA_WRITE | (come == 1 ? FA_CREATE_ALWAYS : FA_CREATE_NEW));
  if (fr != FR_OK) {
    free(q);
    if (come == 0) {
      return BMC_FOP_NON_TROVATO;
    }
    return fr == FR_EXIST ? BMC_FOP_ESISTE : fr == FR_WRITE_PROTECTED ? BMC_FOP_NEGATO : fr == FR_DENIED ? fop_negato_o_piena(p) : BMC_FOP_ERRORE;
  }
  if (dim != nullptr) {
    *dim = f_size(q);
  }
  f->fat = q;
  return BMC_FOP_OK;
}

static int fop_leggi(FopFile *f, char *b, unsigned quanti, unsigned *letti) {
  if (f->fuori != nullptr) {
    *letti = (unsigned)fread(b, 1, quanti, f->fuori);
    if (*letti == 0 && ferror(f->fuori)) {
      return BMC_FOP_ERRORE;
    }
  } else if (f->nas != nullptr) {
    const int n = bmc_nas_leggi_pezzo(f->nas, b, quanti, f->posto);
    if (n < 0) {
      return fop_nas_muto(BMC_FOP_ERRORE);
    }
    *letti = (unsigned)n;
  } else {
    SchedaInUso guardia("fop_leggi");
    UINT n = 0;
    if (f_read(f->fat, b, quanti, &n) != FR_OK) {
      return BMC_FOP_ERRORE;
    }
    *letti = n;
  }
  f->posto += *letti;
  return BMC_FOP_OK;
}

static int fop_scrivi(FopFile *f, const char *b, unsigned quanti) {
  if (f->nas != nullptr) {
    if (bmc_nas_scrivi_pezzo(f->nas, b, quanti, f->posto) < 0) {
      return fop_nas_muto(BMC_FOP_ERRORE);
    }
  } else {
    SchedaInUso guardia("fop_scrivi");
    UINT n = 0;
    const FRESULT fr = f_write(f->fat, b, quanti, &n);
    if (fr != FR_OK || n != quanti) {
      return fr == FR_OK ? BMC_FOP_PIENA : BMC_FOP_ERRORE;
    }
  }
  f->posto += quanti;
  return BMC_FOP_OK;
}

static int fop_chiudi(FopFile *f) {
  int r = BMC_FOP_OK;

  if (f->fuori != nullptr) {
    fclose(f->fuori);
    f->fuori = nullptr;
    return r;
  }
  if (f->nas != nullptr) {
    r = bmc_nas_chiudi(f->nas) < 0 ? fop_nas_muto(BMC_FOP_ERRORE) : BMC_FOP_OK;
  } else {
    SchedaInUso guardia("fop_chiudi");
    r = f_close(f->fat) == FR_OK ? BMC_FOP_OK : BMC_FOP_ERRORE;
    free(f->fat);
  }
  f->nas = nullptr;
  f->fat = nullptr;
  return r;
}


static int fop_rinomina_a(const char *da, const char *a) {
  if (e_del_nas(da)) {
    return fop_dal_nas(bmc_nas_rinomina(da, a));
  }
  SchedaInUso guardia("fop_sposta");
  bmc_scheda_file = da;
  const FRESULT fr = f_rename(da, a);
  return fr == FR_OK ? BMC_FOP_OK : fr == FR_EXIST ? BMC_FOP_ESISTE : fr == FR_DENIED ? fop_negato_o_piena(a) : BMC_FOP_ERRORE;
}


static int fop_accanto(const char *p, const char *nome, char *b, size_t max) {
  const char *u = strrchr(p, '/');
  const int n = u != nullptr ? (int)(u - p) + 1 : 0;

  return (size_t)snprintf(b, max, "%.*s%s", n, p, nome) < max ? BMC_FOP_OK : BMC_FOP_NOME_LUNGO;
}


static int fop_al_posto(const char *nuovo, const char *a) {
  char vecchio[CIRCLE_PATH_MAX];
  int r = fop_accanto(a, FOP_VECCHIO, vecchio, sizeof(vecchio));

  if (r != BMC_FOP_OK) {
    return r;
  }
  fop_toglie_di_lavoro(vecchio);
  r = fop_rinomina_a(a, vecchio);
  if (r != BMC_FOP_OK) {
    return r;
  }
  r = fop_rinomina_a(nuovo, a);
  if (r != BMC_FOP_OK) {
    fop_rinomina_a(vecchio, a);
    return r;
  }
  fop_toglie_di_lavoro(vecchio);
  return BMC_FOP_OK;
}


static int fop_copia_file(const char *da, const char *a, int sopra) {
  char nuovo[CIRCLE_PATH_MAX];
  const char *dove = a;
  char *b;
  FopFile s, d;
  unsigned long long tutti = 0;
  unsigned letti = 0;
  int r;

  if (sopra) {
    r = fop_accanto(a, FOP_NUOVO, nuovo, sizeof(nuovo));
    if (r != BMC_FOP_OK) {
      return r;
    }
    dove = nuovo;
  }
  b = (char *)malloc(FOP_PEZZO);
  if (b == nullptr) {
    return BMC_FOP_ERRORE;
  }
  r = fop_apri(&s, da, 0, &tutti);
  if (r != BMC_FOP_OK) {
    free(b);
    return r;
  }
  r = fop_apri(&d, dove, sopra ? 1 : 2, nullptr);
  if (r != BMC_FOP_OK) {
    fop_chiudi(&s);
    free(b);
    return r;
  }
  fop_sta_leggendo = da;
  fop_sta_scrivendo = dove;
  if (d.fat != nullptr && tutti > 0xffffffffULL && d.fat->obj.fs->fs_type != FS_EXFAT) {
    r = BMC_FOP_GRANDE;
  }
  while (r == BMC_FOP_OK && s.posto < tutti) {
    if (fop_ferma(da, s.posto, tutti)) {
      r = BMC_FOP_FERMATA;
      break;
    }
    r = fop_leggi(&s, b, FOP_PEZZO, &letti);
    if (r == BMC_FOP_OK) {
      r = letti != 0 ? fop_scrivi(&d, b, letti) : BMC_FOP_ERRORE;
    }
  }
  free(b);
  fop_chiudi(&s);
  const int chiuso = fop_chiudi(&d);
  if (chiuso != BMC_FOP_OK && r == BMC_FOP_OK) {
    r = chiuso;
  }
  if (r == BMC_FOP_OK && sopra) {
    r = fop_al_posto(dove, a);
  }
  if (r != BMC_FOP_OK) {
    fop_toglie_di_lavoro(dove);
  }
  fop_sta_leggendo = nullptr;
  fop_sta_scrivendo = nullptr;
  return r;
}



static int fop_leggi_tutti_fuori(const char *dir, char **ns, unsigned char **ds, int posto) {
  DIR *d = opendir(dir);
  struct dirent *e;
  int n = 0;

  if (d == nullptr) {
    return -1;
  }
  while ((e = readdir(d)) != nullptr) {
    if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0 || strlen(e->d_name) >= FOP_NOME_MAX) {
      continue;
    }
    if (n == posto) {
      char *ns2 = (char *)realloc(*ns, (size_t)posto * 2 * FOP_NOME_MAX);
      unsigned char *ds2;
      if (ns2 == nullptr) {
        closedir(d);
        return -1;
      }
      *ns = ns2;
      ds2 = (unsigned char *)realloc(*ds, (size_t)posto * 2);
      if (ds2 == nullptr) {
        closedir(d);
        return -1;
      }
      *ds = ds2;
      posto *= 2;
    }
    snprintf(*ns + (size_t)n * FOP_NOME_MAX, FOP_NOME_MAX, "%s", e->d_name);
    (*ds)[n++] = e->d_type == DT_DIR ? 1 : 0;
  }
  closedir(d);
  return n;
}


static int fop_leggi_tutti(const char *dir, char **nomi, unsigned char **e_dir) {
  const int fuori = fop_solo_lettura(dir);
  int n = 0, posto = 64;
  char *ns = (char *)malloc((size_t)posto * FOP_NOME_MAX);
  unsigned char *ds = (unsigned char *)malloc((size_t)posto);

  *nomi = nullptr;
  *e_dir = nullptr;
  if (ns == nullptr || ds == nullptr) {
    free(ns);
    free(ds);
    return -1;
  }
  if (fuori) {
    n = fop_leggi_tutti_fuori(dir, &ns, &ds, posto);
    if (n < 0) {
      free(ns);
      free(ds);
      return -1;
    }
  } else if (e_del_nas(dir)) {
    void *c = bmc_nas_apri_cartella(dir);
    char nome[FOP_NOME_MAX];
    int cart = 0;
    if (c == nullptr) {
      free(ns);
      free(ds);
      return -1;
    }
    while (bmc_nas_leggi_cartella(c, nome, (int)sizeof(nome), &cart)) {
      if (strcmp(nome, ".") == 0 || strcmp(nome, "..") == 0) {
        continue;
      }
      if (n == posto) {
        char *ns2 = (char *)realloc(ns, (size_t)posto * 2 * FOP_NOME_MAX);
        unsigned char *ds2 = ns2 != nullptr ? (unsigned char *)realloc(ds, (size_t)posto * 2) : nullptr;
        if (ns2 == nullptr || ds2 == nullptr) {
          bmc_nas_chiudi_cartella(c);
          free(ns2 != nullptr ? ns2 : ns);
          free(ds);
          return -1;
        }
        ns = ns2;
        ds = ds2;
        posto *= 2;
      }
      snprintf(ns + n * FOP_NOME_MAX, FOP_NOME_MAX, "%s", nome);
      ds[n++] = cart ? 1 : 0;
    }
    bmc_nas_chiudi_cartella(c);
  } else {
    SchedaInUso guardia("fop_cartella_tutta");
    FATFS_DIR d;
    FILINFO fno;
    if (f_opendir(&d, dir) != FR_OK) {
      free(ns);
      free(ds);
      return -1;
    }


    FRESULT fr;
    while ((fr = f_readdir(&d, &fno)) == FR_OK && fno.fname[0] != '\0') {
      if (strcmp(fno.fname, ".") == 0 || strcmp(fno.fname, "..") == 0) {
        continue;
      }
      if (n == posto) {
        char *ns2 = (char *)realloc(ns, (size_t)posto * 2 * FOP_NOME_MAX);
        unsigned char *ds2 = ns2 != nullptr ? (unsigned char *)realloc(ds, (size_t)posto * 2) : nullptr;
        if (ns2 == nullptr || ds2 == nullptr) {
          f_closedir(&d);
          free(ns2 != nullptr ? ns2 : ns);
          free(ds);
          return -1;
        }
        ns = ns2;
        ds = ds2;
        posto *= 2;
      }
      snprintf(ns + n * FOP_NOME_MAX, FOP_NOME_MAX, "%s", fno.fname);
      ds[n++] = (fno.fattrib & AM_DIR) ? 1 : 0;
    }
    f_closedir(&d);
    if (fr != FR_OK) {
      free(ns);
      free(ds);
      return -1;
    }
  }
  *nomi = ns;
  *e_dir = ds;
  return n;
}


struct FopLivello {
  char *nomi;
  unsigned char *e_dir;
  int n, i;
  int saltate;
  size_t lda, la;
};

static struct {
  char da[CIRCLE_PATH_MAX];
  char a[CIRCLE_PATH_MAX];
  FopLivello liv[FOP_PROFONDITA + 1];
  int livelli;
  int cartella;
  int lungo;
  int aperto;
  int taglia, stesso;
  int fuori;
  int rete;
  int troppi;
  unsigned presi;
  int salta_sempre, riscrivi_sempre;
  size_t dove;
  unsigned fatti, saltate;
} fop_l;

static void fop_livello_via(void) {
  FopLivello *l = &fop_l.liv[--fop_l.livelli];

  free(l->nomi);
  free(l->e_dir);
  fop_l.da[l->lda] = '\0';
  fop_l.a[l->la] = '\0';
}


static int fop_e_lei(const char *a, const char *b) {
  return stesso_volume(a, b) && strcasecmp(senza_volume(a), senza_volume(b)) == 0;
}

static int fop_sola_lettura(const char *p) {
  FILINFO fno;

  if (e_del_nas(p)) {
    return 0;
  }
  SchedaInUso guardia("fop_stato");
  return f_stat(p, &fno) == FR_OK && (fno.fattrib & AM_RDO) != 0;
}


static int fop_voce(int scelta) {
  int cd = 0;
  int sopra = 0;
  int r;

  if (scelta == 1) {
    fop_l.saltate++;
    for (int i = 0; i < fop_l.livelli; i++) {
      fop_l.liv[i].saltate++;
    }
    return BMC_FOP_OK;
  }
  if (fop_ferma(fop_l.da, 0, 0)) {
    return BMC_FOP_FERMATA;
  }
  if (fop_l.lungo) {
    return BMC_FOP_NOME_LUNGO;
  }
  const int ce = fop_c_e(fop_l.a, &cd);
  if (ce < 0) {
    return e_del_nas(fop_l.a) ? fop_nas_muto(BMC_FOP_ERRORE) : BMC_FOP_ERRORE;
  }
  if (ce == 0) {
    if (cd != fop_l.cartella) {
      return BMC_FOP_TIPO;
    }
    if (fop_e_lei(fop_l.da, fop_l.a)) {
      return BMC_FOP_STESSO;
    }
    if (scelta != 2) {
      return BMC_FOP_ESISTE;
    }
    if (!cd) {
      if (fop_protetto(fop_l.a)) {
        return BMC_FOP_PROTETTO;
      }
      if (fop_aperto(fop_l.a)) {
        return BMC_FOP_IN_USO;
      }
      if (fop_sola_lettura(fop_l.a)) {
        return BMC_FOP_NEGATO;
      }
      sopra = 1;
    }
  }
  if (fop_l.taglia && fop_l.stesso && (ce != 0 || !cd)) {
    r = sopra ? fop_al_posto(fop_l.da, fop_l.a) : fop_rinomina_a(fop_l.da, fop_l.a);
    if (r == BMC_FOP_OK) {
      fop_l.fatti++;
    }
    return r;
  }
  if (!fop_l.cartella) {
    if (fop_l.rete && fop_l.presi >= FOP_RETE_MAX) {
      fop_l.troppi = 1;
      return BMC_FOP_TROPPI;
    }
    r = fop_copia_file(fop_l.da, fop_l.a, sopra);
    if (r == BMC_FOP_OK) {
      fop_l.fatti++;
      fop_l.presi++;
      if (fop_l.taglia) {
        r = fop_toglie_uno(fop_l.da, 0);
      }
    }
    return r;
  }
  if (fop_l.livelli > FOP_PROFONDITA) {
    return BMC_FOP_PROFONDO;
  }
  FopLivello *l = &fop_l.liv[fop_l.livelli];
  l->n = fop_leggi_tutti(fop_l.da, &l->nomi, &l->e_dir);
  if (l->n < 0) {
    return fop_l.rete ? BMC_FOP_RETE : e_del_nas(fop_l.da) ? fop_nas_muto(BMC_FOP_ERRORE) : BMC_FOP_ERRORE;
  }
  if (ce != 0) {
    r = fop_crea_cartella(fop_l.a);
    if (r != BMC_FOP_OK) {
      free(l->nomi);
      free(l->e_dir);
      return r;
    }
    fop_l.fatti++;
  }
  l->i = 0;
  l->saltate = 0;
  l->lda = strlen(fop_l.da);
  l->la = strlen(fop_l.a);
  fop_l.livelli++;
  return BMC_FOP_OK;
}


static int fop_prossima(void) {
  while (fop_l.livelli > 0) {
    FopLivello *l = &fop_l.liv[fop_l.livelli - 1];
    if (l->i < l->n) {
      const char *nome = l->nomi + (size_t)l->i * FOP_NOME_MAX;
      char pulito[FOP_NOME_MAX];
      fop_l.cartella = l->e_dir[l->i++];
      fop_l.lungo = (size_t)snprintf(fop_l.da + l->lda, sizeof(fop_l.da) - l->lda, "/%s", nome) >= sizeof(fop_l.da) - l->lda;
      if (fop_l.fuori) {
        fop_nome_pulito(nome, pulito, sizeof(pulito));
        nome = pulito;
      }
      fop_l.lungo |= (size_t)snprintf(fop_l.a + l->la, sizeof(fop_l.a) - l->la, "/%s", nome) >= sizeof(fop_l.a) - l->la;
      return 1;
    }
    const int vuota = l->saltate == 0;
    fop_livello_via();
    if (fop_l.taglia && vuota) {
      fop_toglie_uno(fop_l.da, 1);
    }
  }
  return 0;
}



extern "C" void bmc_fop_incolla_fine(void);
static int fop_chiudi_la_voce(void) {
  fop_l.saltate++;
  for (int i = 0; i < fop_l.livelli; i++) {
    fop_l.saltate += (unsigned)(fop_l.liv[i].n - fop_l.liv[i].i);
  }
  fop_l.troppi = 0;
  bmc_fop_incolla_fine();
  return BMC_FOP_OK;
}

static int fop_passi(int scelta) {
  for (;;) {
    int r = fop_voce(scelta);
    if (r == BMC_FOP_ESISTE && fop_l.riscrivi_sempre) {
      r = fop_voce(2);
    }

    if (fop_l.salta_sempre && r != BMC_FOP_OK && r != BMC_FOP_FERMATA && r != BMC_FOP_ERRORE && r != BMC_FOP_PIENA && r != BMC_FOP_TROPPI && r != BMC_FOP_MUTO) {
      r = fop_voce(1);
    }
    if (r == BMC_FOP_TROPPI && fop_l.salta_sempre) {
      return fop_chiudi_la_voce();
    }
    if (r != BMC_FOP_OK) {
      fop_l.aperto = 1;
      return r;
    }
    scelta = 0;
    if (!fop_prossima()) {
      fop_l.aperto = 0;
      return BMC_FOP_OK;
    }
  }
}


extern "C" int bmc_fop_incolla_avanti(int scelta) {
  if (!fop_l.aperto) {
    fop_l.saltate++;
    return BMC_FOP_OK;
  }
  if (fop_l.troppi) {
    return fop_chiudi_la_voce();
  }
  return fop_passi(scelta == 3 ? 0 : scelta);
}




static int fop_altro_nome(const char *nome, char *b, size_t max) {
  return (size_t)snprintf(b, max, "%.*s%s", (int)fop_l.dove, fop_l.a, nome) < max ? BMC_FOP_OK : BMC_FOP_NOME_LUNGO;
}


extern "C" int bmc_fop_incolla_nome_libero(char *nome, size_t max) {
  const char *base = fop_l.a + fop_l.dove;
  const char *punto = fop_l.cartella ? nullptr : strrchr(base, '.');
  char percorso[CIRCLE_PATH_MAX];

  if (punto == nullptr || punto == base) {
    punto = base + strlen(base);
  }
  size_t lb = (size_t)(punto - base);
  size_t k = lb;
  while (k > 0 && base[k - 1] >= '0' && base[k - 1] <= '9') {
    k--;
  }
  k = k < lb && k > 0 && base[k - 1] == ' ' ? k - 1 : lb;
  if (k > 5 && strncasecmp(base + k - 5, " copy", 5) == 0) {
    lb = k - 5;
  }
  for (int i = 1; i < 1000; i++) {
    char coda[16] = " copy";
    int cart = 0;
    size_t n = lb;
    if (i > 1) {
      snprintf(coda, sizeof(coda), " copy %d", i);
    }
    while (n > 0 && (n + strlen(coda) + strlen(punto) >= max || n + strlen(coda) + strlen(punto) > 255 || ((unsigned char)base[n] & 0xC0) == 0x80)) {
      n--;
    }
    snprintf(nome, max, "%.*s%s%s", (int)n, base, coda, punto);
    if (fop_altro_nome(nome, percorso, sizeof(percorso)) != BMC_FOP_OK) {
      return BMC_FOP_NOME_LUNGO;
    }
    const int ce = fop_c_e(percorso, &cart);
    if (ce != 0) {
      return ce > 0 ? BMC_FOP_OK : BMC_FOP_ERRORE;
    }
  }
  return BMC_FOP_ESISTE;
}


extern "C" int bmc_fop_incolla_nome(const char *nome) {
  char percorso[CIRCLE_PATH_MAX];
  int cart = 0;

  if (!fop_nome_valido(nome)) {
    return strlen(nome) > 255 ? BMC_FOP_NOME_LUNGO : BMC_FOP_NOME;
  }
  if (fop_altro_nome(nome, percorso, sizeof(percorso)) != BMC_FOP_OK) {
    return BMC_FOP_NOME_LUNGO;
  }
  const int ce = fop_c_e(percorso, &cart);
  if (ce <= 0) {
    return ce == 0 ? BMC_FOP_ESISTE : BMC_FOP_ERRORE;
  }
  snprintf(fop_l.a, sizeof(fop_l.a), "%s", percorso);
  return BMC_FOP_OK;
}


extern "C" void bmc_fop_incolla_fine(void) {
  while (fop_l.livelli > 0) {
    fop_livello_via();
  }
  fop_l.aperto = 0;
}

extern "C" void bmc_fop_incolla_sempre(int salta, int riscrivi) {
  fop_l.salta_sempre = salta;
  fop_l.riscrivi_sempre = riscrivi;
}


extern "C" const char *bmc_fop_incolla_quale(void) {
  return fop_l.a + fop_l.dove;
}


extern "C" void bmc_fop_incolla_conto(unsigned *fatti, unsigned *saltate) {
  *fatti = fop_l.fatti;
  *saltate = fop_l.saltate;
}


extern "C" int bmc_fop_incolla(const char *sorgente, const char *cartella, int taglia) {
  char dir[CIRCLE_PATH_MAX];
  char pulito[FOP_NOME_MAX];
  char vs[16], vd[16];
  int cart = 0, cd = 0, r;

  bmc_fop_incolla_fine();
  fop_l.fuori = !taglia && sorgente != nullptr && fop_solo_lettura(sorgente);
  fop_l.rete = fop_l.fuori && !e_in_zip(sorgente);
  fop_l.troppi = 0;
  fop_l.presi = 0;
  fop_l.fatti = 0;
  fop_l.saltate = 0;
  fop_l.lungo = 0;
  fop_l.dove = 0;
  const char *nome = sorgente != nullptr ? strrchr(sorgente, '/') : nullptr;
  nome = nome != nullptr ? nome + 1 : sorgente != nullptr ? sorgente : "";
  if (fop_l.fuori && *nome != '\0') {
    fop_nome_pulito(nome, pulito, sizeof(pulito));
    nome = pulito;
  }
  snprintf(fop_l.a, sizeof(fop_l.a), "%s", nome);
  r = taglia ? bmc_fop_verifica(sorgente, 1) : bmc_fop_verifica_copia(sorgente);
  if (r != BMC_FOP_OK) {
    return r;
  }
  if (cartella == nullptr || !(fop_su_sd(cartella) || fop_su_usb(cartella) || e_del_nas(cartella))) {
    return BMC_FOP_VOLUME;
  }
  if (e_in_zip(cartella)) {
    return BMC_FOP_NEGATO;
  }
  snprintf(dir, sizeof(dir), "%s", cartella);
  size_t l = strlen(dir);
  while (l > 0 && (dir[l - 1] == '/' || dir[l - 1] == '\\')) {
    dir[--l] = '\0';
  }
  if (l == 0) {
    snprintf(dir, sizeof(dir), "SD:");
  }
  if (!fop_radice(dir) && (fop_stato(dir, &cd) != 0 || !cd)) {
    return e_del_nas(dir) ? fop_nas_muto(BMC_FOP_NON_TROVATO) : BMC_FOP_NON_TROVATO;
  }
  if (*nome == '\0') {
    return BMC_FOP_NOME;
  }
  if (fop_stato(sorgente, &cart) != 0) {
    return e_del_nas(sorgente) ? fop_nas_muto(BMC_FOP_NON_TROVATO) : BMC_FOP_NON_TROVATO;
  }
  if ((size_t)snprintf(fop_l.a, sizeof(fop_l.a), "%s/%s", dir, nome) >= sizeof(fop_l.a) ||
      (size_t)snprintf(fop_l.da, sizeof(fop_l.da), "%s", sorgente) >= sizeof(fop_l.da)) {
    return BMC_FOP_NOME_LUNGO;
  }
  fop_l.dove = strlen(dir) + 1;
  if (cart) {
    const size_t ls = strlen(sorgente);
    if (strncasecmp(fop_l.a, sorgente, ls) == 0 && (fop_l.a[ls] == '/' || fop_l.a[ls] == '\\')) {
      return BMC_FOP_DENTRO;
    }
  }
  fop_volume(sorgente, vs, sizeof(vs));
  fop_volume(fop_l.a, vd, sizeof(vd));
  fop_l.cartella = cart;
  fop_l.taglia = taglia;
  fop_l.stesso = strcasecmp(vs, vd) == 0;
  return fop_passi(0);
}

