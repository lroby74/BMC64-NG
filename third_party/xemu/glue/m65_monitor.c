/*
 * m65_monitor.c - the Matrix Mode of the MEGA65: its serial monitor, step by step
 * after src/monitor/monitor.a65 of mega65-core
 * (https://github.com/MEGA65/mega65-core, commit e60eea0, LGPL v3).
 */












#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "xemu/emutools.h"
#include "xemu/cpu65.h"
#include "mega65.h"
#include "memory_mapper.h"
#include "hypervisor.h"
#include "matrix_mode.h"
#include "io_mapper.h"
#include "vic4.h"
#include "dma65.h"
extern unsigned int cpu_cycles_per_scanline;
#include "xemu/emutools_hid.h"
#include "xemu/c64_kbd_mapping.h"
#include "m65_monitor_dis.h"
#include "m65_monitor_font.h"
#include "m65_monitor_lut.h"

extern void bmc_m65_reset(int soft);
void bmc_m65_340_metti(const bool acceso);




#define M340_VERSIONE "GIT: release-0.97,20250919.07,03b24c6"

static const char *const m340_testa_testo[5] = {
  "*** MEGA65 Memory/Machine Inspection Interface ***",
  "GIT commit: release-0.97,20250919.07,03b24c6",
  "F1/F3/UP/DOWN - View Memory, F7 - Wipe all memory",
  "ACCEPT - Accept entry/exit of secure compartment",
  "REJECT - Wipe secure compartment before exiting."
};
#define M340_CANCELLA_PEZZO 262144U


#define M340_TE_W     50
#define M340_TE_TESTA 5
#define M340_TE_H     25
static Uint8 m340_te_mem[(M340_TE_TESTA + M340_TE_H) * M340_TE_W];
#define M340_RIGA(y) (m340_te_mem + (M340_TE_TESTA + (y)) * M340_TE_W)
static int m340_cx, m340_cy, m340_inverti, m340_sporco = 1, m340_pronto;

static void m340_te_init(void) {
  for (int r = 0; r < M340_TE_TESTA; r++) {
    const size_t n = strlen(m340_testa_testo[r]);
    memset(m340_te_mem + r * M340_TE_W, ' ', M340_TE_W);
    memcpy(m340_te_mem + r * M340_TE_W, m340_testa_testo[r], n < M340_TE_W ? n : M340_TE_W);
  }
  memset(M340_RIGA(0), 0x00, M340_TE_H * M340_TE_W);
  m340_cx = m340_cy = 0;
  m340_pronto = 1;
}

static void m340_scorri(void) {
  memmove(M340_RIGA(0), M340_RIGA(1), (M340_TE_H - 1) * M340_TE_W);
  memset(M340_RIGA(M340_TE_H - 1), ' ', M340_TE_W);
}

static void m340_giu(void) {
  if (m340_cy < M340_TE_H - 1)
    m340_cy++;
  else
    m340_scorri();
}

static void m340_destra(void) {
  if (m340_cx < M340_TE_W - 1)
    m340_cx++;
  else {
    m340_cx = 0;
    m340_giu();
  }
}


static void m340_te(Uint8 c) {
  if (!m340_pronto)
    m340_te_init();
  m340_sporco = 1;
  switch (c) {
    case 0x13:
      m340_cx = m340_cy = 0;
      return;
    case 0x07:
      m340_inverti = 1;
      return;
    case 0x93:
      memset(M340_RIGA(0), ' ', M340_TE_H * M340_TE_W);
      m340_cx = m340_cy = 0;
      return;
    case 0x0A:
    case 0x11:
      m340_giu();
      return;
    case 0x0D:
      m340_cx = 0;
      return;
    case 0x91:
      if (m340_cy > 0)
        m340_cy--;
      return;
    case 0x1D:
      m340_destra();
      return;
    case 0x08:
    case 0x9D:
      if (m340_cx > 0)
        m340_cx--;
      else if (m340_cy > 0) {
        m340_cy--;
        m340_cx = M340_TE_W - 1;
      }
      return;
    default:
      M340_RIGA(m340_cy)[m340_cx] = c;
      m340_destra();
      return;
  }
}


static Uint8 m340_continuo;
static char m340_riga_ser[160];
static int m340_nser, m340_lser;
static unsigned m340_usciti;

static void m340_seriale(Uint8 c) {
  if (c == 13) {
    m340_nser = 0;
    return;
  }
  if (c == 10) {
    m340_riga_ser[m340_lser] = 0;
    if (!m340_continuo)
      printf("[M65] MON %s\n", m340_riga_ser);
    m340_nser = m340_lser = 0;
    return;
  }
  if (c == 8) {
    if (m340_nser > 0)
      m340_nser--;
    return;
  }
  if (c < 0x20 || c >= 0x7F)
    return;
  if (m340_nser < (int)sizeof m340_riga_ser - 1) {
    m340_riga_ser[m340_nser++] = (char)c;
    if (m340_nser > m340_lser)
      m340_lser = m340_nser;
  }
}

static void m340_out(Uint8 c) {
  m340_usciti++;
  m340_seriale(c);
  if (in_the_matrix)
    m340_te(c);
}

static void m340_out_monitor(Uint8 c) {
  m340_te(c);
}

static void m340_str(const char *s) {
  while (*s)
    m340_out((Uint8)*s++);
}

static void m340_nibble(Uint8 n) {
  n &= 15;
  m340_out((Uint8)(n < 10 ? '0' + n : 'A' + n - 10));
}

static void m340_hex(Uint8 b) {
  m340_nibble(b >> 4);
  m340_nibble(b);
}

static void m340_crlf(void) {
  m340_str("\r\n");
}


static Uint8 m340_cmdbuf[64];
static int m340_cmdlen, m340_x;
static Uint8 m340_cmdchar, m340_righe = 1, m340_cpu_vista;
static Uint32 m340_hex_value, m340_mem, m340_top;
static Uint8 m340_trace, m340_passo;
static Uint16 m340_flag_mask, m340_break, m340_bitrate;
static Uint32 m340_watch;
static Uint8 m340_watch_val, m340_in_matrix, m340_avviato;
static int m340_attesa_passo;
static int m340_bloccato;
static Uint32 m340_cancella_da, m340_cancella_a;
static Uint8 m340_cancella_val;
static int m340_cancella_fase, m340_cancella_reject;
static int m340_dopo_break;
static int m340_inh_cpu = -1;
#define M340_STORIA_N 1024
static Uint8 m340_storia[M340_STORIA_N][24];
static Uint16 m340_hist_w, m340_hist_r;

#define TRACE_EN        0x01
#define TRACE_FLAG_EN   0x02
#define TRACE_HIST_EN   0x04
#define TRACE_HIST_CONT 0x08
#define TRACE_IRQ_DIS   0x10
#define TRACE_HYPER     0x20
#define TRACE_WATCH_EN  0x40
#define TRACE_BREAK_EN  0x80


static Uint8 m340_leggi(Uint32 a) {
  a &= 0xFFFFFFFU;
  return (a >> 16) == 0x777 ? debug_read_cpu_byte((Uint16)a) : debug_read_linear_byte(a);
}

static void m340_scrivi(Uint32 a, Uint8 v) {
  a &= 0xFFFFFFFU;
  if ((a >> 16) == 0x777)
    debug_write_cpu_byte((Uint16)a, v);
  else
    debug_write_linear_byte(a, v);
}



static void m340_trace_metti(Uint8 v) {
  m340_trace = v;
  m340_passo &= 0x1F;
  paused = (v & TRACE_EN) ? 1 : 0;
  if (!(v & TRACE_IRQ_DIS) && m340_inh_cpu >= 0) {
    cpu65.cpu_inhibit_interrupts = m340_inh_cpu;
    m340_inh_cpu = -1;
  }
}


static void m340_registra(Uint8 *m) {
  const Uint8 p = (Uint8)(cpu65_get_pf() & ~CPU65_PF_B);
  const Uint16 sp = (Uint16)(cpu65.sphi | cpu65.s);
  const Uint16 maph = (Uint16)(((map_mask & 0xF0) << 8) | (map_offset_high >> 8));
  const Uint16 mapl = (Uint16)(((map_mask & 0x0F) << 12) | (map_offset_low >> 8));
  const Uint8 op = cpu65.op, d030 = vic_registers[0x30], port = memory_get_cpu_io_port(1);
  const int n = m340_opdata[op] & 3;
  m[0x00] = p;
  m[0x01] = cpu65.a;
  m[0x02] = cpu65.x;
  m[0x03] = cpu65.y;
  m[0x04] = cpu65.z;
  m[0x05] = (Uint8)cpu65.pc;
  m[0x06] = (Uint8)(cpu65.pc >> 8);
  m[0x07] = 0x00;
  m[0x08] = paused ? 0x15 : 0x17;
  m[0x09] = 0x00;
  m[0x0A] = (Uint8)(cpu65.bphi >> 8);
  m[0x0B] = (Uint8)sp;
  m[0x0C] = (Uint8)(sp >> 8);
  m[0x0D] = (Uint8)(mapl >> 8);
  m[0x0E] = (Uint8)mapl;



  const int inibiti = m340_inh_cpu >= 0 ? m340_inh_cpu : cpu65.cpu_inhibit_interrupts;
  m[0x0F] = (Uint8)((inibiti ? 0x80 : 0) | 0x10 | (n == 3 ? 3 : n == 2 ? 2 : 0));
  m[0x10] = (Uint8)(maph >> 8);
  m[0x11] = (Uint8)maph;
  m[0x12] = op;
  if (n > 1)
    m[0x13] = debug_read_cpu_byte((Uint16)(cpu65.old_pc + 1));
  if (n > 2)
    m[0x14] = debug_read_cpu_byte((Uint16)(cpu65.old_pc + 2));
  m[0x15] = m340_istruzione[(cpu65.nmos_mode ? 256 : 0) + op];

  m[0x16] = (Uint8)(((d030 & 0x01) << 7) | ((d030 & 0x80) >> 1) | (d030 & 0x20) | (d030 & 0x10) | (d030 & 0x08) | (port & 0x07));
  m[0x17] = 0x00;
}


static void m340_dis_operando(const Uint8 *op, int bytes, int pre, int post, Uint16 rel_base) {
  Uint16 eff;
  if (bytes < 2)
    return;
  if ((op[0] & 0x0F) == 0x0F) {
    m340_out('$');
    m340_hex(op[1]);
    m340_out(',');
    rel_base = (Uint16)m340_mem;
    eff = (Uint16)(rel_base + (Uint16)(Sint16)(Sint8)op[2]);
    m340_out('$');
    m340_hex((Uint8)(eff >> 8));
    m340_hex((Uint8)eff);
  } else {
    int relativo = 0;
    if (pre) {
      const Uint8 c = m340_prefix_chars[pre - 1];
      if (c == 0)
        relativo = 1;
      else
        m340_out(c);
    }
    if (relativo) {
      const Uint16 off = bytes == 3 ? (Uint16)(op[1] | (op[2] << 8)) : (Uint16)(Sint16)(Sint8)op[1];
      eff = (Uint16)(rel_base + off);
      m340_out('$');
      m340_hex((Uint8)(eff >> 8));
      m340_hex((Uint8)eff);
    } else {
      int x = bytes - 1;
      if (x) {
        m340_out('$');
        for (; x; x--)
          m340_hex(op[x]);
      }
    }
  }
  if (post)
    m340_str(m340_post_str[post - 1]);
}

static void m340_disassembla_una(void) {
  Uint8 op[3] = { 0, 0, 0 };
  Uint16 rel_base = (Uint16)m340_mem;
  int x, i;
  m340_out(',');
  for (i = 3; i >= 0; i--)
    m340_hex((Uint8)(m340_mem >> (8 * i)));
  m340_out(' ');
  op[0] = m340_leggi(m340_mem++);
  const Uint8 d = m340_opdata[op[0]];
  const int bytes = d & 3, post = (d >> 2) & 7, pre = d >> 5;
  const Uint16 nome = m340_opnames[m340_opnameidx[op[0]]];
  for (x = 1; x != bytes; ) {
    op[x] = m340_leggi(m340_mem++);
    x++;
    if (x == 2)
      rel_base = (Uint16)m340_mem;
  }
  for (x = 0; x < bytes; x++) {
    m340_out(' ');
    m340_hex(op[x]);
  }
  for (; x != 3; x++)
    m340_str("   ");
  m340_str("  ");
  for (i = 0; i < 3; i++)
    m340_out((Uint8)(((nome >> (5 * i)) & 31) + 'A'));
  if (nome >> 15) {


    m340_out((Uint8)('0' + ((op[0] >> 4) & 7)));
    m340_str("  ");
    m340_dis_operando(op, bytes, pre, post, rel_base);
    m340_crlf();
  }
  m340_str("   ");
  m340_dis_operando(op, bytes, pre, post, rel_base);
  m340_crlf();
}


static void m340_mostra(const Uint8 *m) {
  static const Uint8 fmt[] = {
    0x06, 0x05, 0x81, 0x82, 0x83, 0x84, 0x8A, 0x8C, 0x0B, 0x90, 0x11, 0x8D, 0x0E, 0x80 + 0x21, 0x15, 0x27,
    0x80 + 0x00, 0x80 + 0x23, 0x80 + 0x24, 0x88, 0x80 + 0x22, 0x89, 0x80 + 0x25, 0x00 + 0x26, 0x20
  };
  static const Uint8 bit[8] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };
  m340_str("\r\nPC   A  X  Y  Z  B  SP   MAPH MAPL LAST-OP In     P  P-FLAGS   RGP uS IO ws h RECA8LHC\r\n");
  for (unsigned i = 0; i < sizeof fmt; i++) {
    Uint8 f = fmt[i];
    const char *lettere = NULL;
    int quante = 0;
    Uint8 b = 0;
    if (f & 0x80) {
      m340_out(' ');
      f &= 0x7F;
    }
    if (f < 0x20) {
      m340_hex(m[f]);
      continue;
    }
    switch (f) {
      case 0x20:
        m340_crlf();
        m340_mem = 0x07770000U | m[0x05] | (m[0x06] << 8);
        m340_disassembla_una();
        return;
      case 0x21: {
        const int n = m[0x0F] & 3;
        int x;
        for (x = 0; x < n; x++)
          m340_hex(m[0x12 + x]);
        for (; x < 4; x++)
          m340_str("  ");
        break;
      }
      case 0x22:
        m340_out((m[0x0F] & 8) ? 'W' : (m[0x0F] & 4) ? 'R' : '-');
        m340_out(' ');
        break;
      case 0x23: lettere = "NVEBDIZC"; quante = 8; b = m[0x00]; break;
      case 0x24: lettere = "MRGP";     quante = 4; b = m[0x0F]; break;
      case 0x25:
        m340_out(in_hypervisor ? 'H' : '-');
        m340_out(' ');
        break;
      case 0x26: lettere = "reca8lhc"; quante = 8; b = m[0x16]; break;
      case 0x27:
        m340_str("    ");
        break;
    }
    for (int y = 0; y < quante; y++)
      m340_out((b & bit[y]) ? (Uint8)lettere[y] : '.');
  }
}


static void m340_prompt(void) {
  m340_str("\r\n.");
  m340_cmdlen = 0;
}

static void m340_banner(void) {
  m340_str("MEGA65 Serial Monitor\r\nbuild ");
  m340_str(M340_VERSIONE);
  m340_crlf();
}

static void m340_salta_spazi(void) {
  while (m340_x < m340_cmdlen && m340_cmdbuf[m340_x] == ' ')
    m340_x++;
}


static int m340_hex_valore(void) {
  int y = 0;
  m340_salta_spazi();
  m340_hex_value = 0;
  while (m340_x < m340_cmdlen) {
    Uint8 c = m340_cmdbuf[m340_x], n;
    if (c < '0')
      break;
    if (c <= '9')
      n = (Uint8)(c - '0');
    else {
      if (c < 'A')
        break;
      c &= 0xDF;
      if (c > 'F')
        break;
      n = (Uint8)(c - 0x37);
    }
    m340_hex_value = (m340_hex_value << 4) | n;
    m340_x++;
    y++;
  }
  return y;
}

static void m340_bad_addr(void) {
  m340_str("\r\nAddress parse error\r\n");
}


static int m340_indirizzo(int max) {
  const int y = m340_hex_valore();
  if (y == 0 || y > max) {
    m340_bad_addr();
    return 0;
  }
  return 1;
}

static int m340_indirizzo_o_continua(void) {
  const int y = m340_hex_valore();
  if (y != 0) {
    if (y >= 9) {
      m340_bad_addr();
      return 0;
    }
    m340_mem = m340_hex_value;
  }
  if (m340_cpu_vista)
    m340_mem = (m340_mem & 0xFFFFU) | 0x07770000U;
  return 1;
}

static void m340_dump(void) {
  for (int y = m340_righe; y > 0; y--) {
    m340_out(':');
    for (int i = 3; i >= 0; i--)
      m340_hex((Uint8)(m340_mem >> (8 * i)));
    m340_out(':');
    for (int k = 0; k < 16; k++)
      m340_hex(m340_leggi(m340_mem++));
    m340_crlf();
  }
}



static void m340_registri(void) {
  m340_registra(m340_storia[M340_STORIA_N - 1]);
  if (m340_trace & TRACE_HIST_CONT) {
    m340_hist_w = 0;
    m340_trace_metti(m340_trace | TRACE_HIST_EN);
  } else
    m340_trace_metti(m340_trace & (Uint8)~TRACE_HIST_EN);
  m340_mostra(m340_storia[M340_STORIA_N - 1]);
}

static void m340_cancella(int reject) {
  m340_cancella_da = 0;
  m340_cancella_a = 0x00100000U;
  m340_cancella_val = 0x10;
  m340_cancella_fase = 1;
  m340_cancella_reject = reject;
  printf("[M65] MON la cancellazione della memoria (%s), com'e' scritta nel ferro\n", reject ? "REJECT" : "F7");
}

static void m340_comando(void) {
  static const char tabella[] = "!@M?HRTZWBG+I#EFSLDJ";
  m340_crlf();
  if (m340_cmdlen == 0) {
    m340_hist_w = 0;
    m340_trace_metti(m340_trace | TRACE_HIST_EN);
    goto passo;
  }
  if (m340_cmdlen == 6 && (!memcmp(m340_cmdbuf, "ACCEPT", 6) || !memcmp(m340_cmdbuf, "REJECT", 6))) {
    if (m340_cmdbuf[0] == 'R') {
      m340_cancella(1);
      return;
    }
    bmc_m65_340_metti(false);
    m340_prompt();
    return;
  }
  m340_x = 1;
  m340_cmdchar = m340_cmdbuf[0];
  m340_righe = m340_cmdchar < 'a' ? 16 : 1;
  Uint8 c = m340_cmdchar;
  if (c >= 'a' && c <= 'z')
    c &= 0xDF;
  m340_salta_spazi();
  const char *p = memchr(tabella, c, sizeof tabella - 1);
  if (p == NULL) {
    m340_prompt();
    return;
  }
  switch (*p) {
    case '!':
      m340_out('@');
      bmc_m65_reset(0);
      break;
    case '@':
    case 'M':
      m340_cpu_vista = *p == '@';
      if (m340_indirizzo_o_continua())
        m340_dump();
      break;
    case '?':
    case 'H':
      m340_banner();
      break;
    case 'R':
      m340_registri();
      break;
    case 'T':
      if (m340_x >= m340_cmdlen)
        goto passo;
      switch (m340_cmdbuf[m340_x]) {
        case '1': m340_trace_metti((Uint8)(m340_trace | 0x11)); break;
        case '0': m340_hist_w = 0; m340_trace_metti((Uint8)((m340_trace & 0xE6) | 0x04)); break;
        case 'C': m340_continuo = 1; m340_trace_metti((Uint8)((m340_trace & 0xEF) | 0x01)); break;
        case 'c': m340_continuo = 1; m340_trace_metti((Uint8)(m340_trace | 0x11)); break;
        case 'l': m340_hist_w = 0; m340_trace_metti((Uint8)((m340_trace & 0xEE) | 0x0C)); break;
        default: break;
      }
      break;
    case 'Z':
      if (m340_x == m340_cmdlen) {
        m340_str("\r\nuS Address  Rd\r\n");
        break;
      }
      {
        const int y = m340_hex_valore();
        if (y == 0 || y >= 4 || ((m340_hex_value >> 8) & 0xFF) >= 3) {
          m340_str("\r\nBad index (must be 0-1023)\r\n");
          break;
        }
        m340_hist_r = (Uint16)m340_hex_value;
        m340_mostra(m340_storia[m340_hist_r & (M340_STORIA_N - 1)]);
      }
      break;
    case 'W': {
      const int y = m340_hex_valore();
      if (y != 0 && y < 9) {
        m340_watch = m340_hex_value;
        m340_watch_val = m340_leggi(m340_watch & 0xFFFFFFFU);
        m340_trace_metti(m340_trace | TRACE_WATCH_EN);
        break;
      }
      if (y != 0)
        m340_bad_addr();
      m340_trace_metti(m340_trace & (Uint8)~TRACE_WATCH_EN);
      break;
    }
    case 'B': {
      const int y = m340_hex_valore();
      if (y != 0 && y < 5) {
        m340_break = (Uint16)m340_hex_value;
        m340_trace_metti(m340_trace | TRACE_BREAK_EN);
        break;
      }
      if (y != 0)
        m340_bad_addr();
      m340_trace_metti(m340_trace & (Uint8)~TRACE_BREAK_EN);
      break;
    }
    case 'G':
      if (m340_indirizzo(4)) {
        m340_mem = m340_hex_value;
        cpu65_debug_set_pc((Uint16)m340_hex_value);
        m340_dopo_break = 0;
      }
      break;
    case '+': {
      const int y = m340_hex_valore();
      if (y == 0 || y >= 5)
        m340_str("\r\nBad bit rate divisor\r\n");
      else
        m340_bitrate = (Uint16)m340_hex_value;
      break;
    }
    case 'I':
      m340_trace_metti(m340_cmdchar == 'i' ? (Uint8)(m340_trace & 0xEF) : (Uint8)(m340_trace | TRACE_IRQ_DIS));
      break;
    case '#':
      if (m340_x < m340_cmdlen && m340_cmdbuf[m340_x] == '1')
        m340_trace_metti(m340_trace | TRACE_HYPER);
      else
        m340_trace_metti(m340_trace & 0xDF);
      break;
    case 'E':
      if (m340_x >= m340_cmdlen) {
        m340_trace_metti(m340_trace & 0xFD);
        break;
      }
      if (m340_hex_valore() != 4) {
        m340_str("\r\nBad flag mask\r\n");
        m340_trace_metti(m340_trace & 0xFD);
        break;
      }
      m340_flag_mask = (Uint16)m340_hex_value;
      m340_trace_metti(m340_trace | TRACE_FLAG_EN);
      break;
    case 'F': {
      Uint32 da;
      if (!m340_indirizzo(8))
        break;
      m340_mem = m340_hex_value;
      da = m340_mem;
      if (!m340_indirizzo(8))
        break;
      m340_top = m340_hex_value;
      const int y = m340_hex_valore();
      if (y == 0 || y >= 3) {
        m340_str("\r\nBad fill value\r\n");
        break;
      }

      m340_cancella_da = da;
      m340_cancella_a = m340_top;
      m340_cancella_val = (Uint8)m340_hex_value;
      m340_cancella_fase = 3;
      return;
    }
    case 'S':
      if (!m340_indirizzo(8))
        break;
      if (m340_cmdchar != 's')
        m340_hex_value = (m340_hex_value & 0xFFFFU) | 0x07770000U;
      m340_mem = m340_hex_value;
      for (;;) {
        const int y = m340_hex_valore();
        if (y == 0)
          break;
        if (y == 3) {
          m340_str("\r\nBad fill value\r\n");
          break;
        }
        m340_scrivi(m340_mem++, (Uint8)m340_hex_value);
      }
      break;
    case 'L':
      if (!m340_indirizzo(8))
        break;
      m340_mem = m340_hex_value;
      if (!m340_indirizzo(4))
        break;
      m340_top = (m340_top & 0xFFFF0000U) | (m340_hex_value & 0xFFFFU);
      if ((m340_mem & 0xFFFFU) == (m340_top & 0xFFFFU))
        break;
      m340_bloccato = 1;
      printf("[M65] MON la L aspetta i byte dalla seriale (come il ferro): il monitor non risponde piu'\n");
      return;
    case 'D':
      if (!m340_indirizzo_o_continua())
        break;
      for (int n = m340_righe; n > 0; n--)
        m340_disassembla_una();
      break;
    case 'J':
      if (m340_x < m340_cmdlen)
        m340_trace_metti((Uint8)m340_hex_value);
      m340_hex(m340_passo);
      m340_out_monitor(' ');
      m340_hex(m340_trace);
      m340_crlf();
      break;
  }
  m340_prompt();
  return;
passo:
  m340_passo = (Uint8)((m340_passo ^ 1) & 0x1F);
  if (paused) {
    trace_step_trigger = 1;
    m340_attesa_passo = 1;
    return;
  }
  m340_registri();
  m340_prompt();
}

static void m340_carattere(Uint8 c) {
  if (c >= 0x20 && c < 0x7F) {
    if (m340_cmdlen >= 64) {
      m340_out(0x07);
      return;
    }
    m340_cmdbuf[m340_cmdlen++] = c;
    m340_out(c);
    return;
  }
  switch (c) {
    case 0x08:
    case 0x14:
    case 0x7F:
      if (m340_cmdlen == 0) {
        m340_out(0x07);
        return;
      }
      m340_cmdlen--;
      m340_str("\x08 \x08");
      return;
    case 0x11:
    case 0xF3:
      m340_righe = 8;
      m340_out(0x0D);
      m340_mem -= 0x100;
      m340_dump();
      m340_prompt();
      return;
    case 0xF1:
    case 0x91:
      m340_righe = 8;
      m340_out(0x0D);
      m340_dump();
      m340_prompt();
      return;
    case 0xF7:
      m340_cancella(0);
      return;
    case 0x93:
      for (int i = 0; i < 26; i++)
        m340_out(0x0A);
      for (int i = 0; i < 26; i++)
        m340_out(0x91);
      m340_prompt();
      return;
    case 13:
    case 10:
      m340_comando();
      return;
    default:
      m340_out(0x07);
      return;
  }
}


static void m340_ferma(Uint8 matched) {
  m340_trace = (Uint8)(m340_trace | TRACE_EN | TRACE_IRQ_DIS);
  m340_passo |= matched;
  paused = 1;
}

int bmc_m65_340_passo(int n) {
  if (XEMU_LIKELY(!(m340_trace & (TRACE_BREAK_EN | TRACE_WATCH_EN | TRACE_HIST_EN | TRACE_FLAG_EN | TRACE_IRQ_DIS))))
    return cpu65_step(n);
  int fatti = 0;
  const unsigned int per_riga = cpu_cycles_per_scanline;
  do {
    const int libera = !(m340_trace & TRACE_EN);
    int dopo = 0;
    if (libera && (m340_trace & TRACE_FLAG_EN)) {
      const Uint8 p = (Uint8)(cpu65_get_pf() & ~CPU65_PF_B);
      if ((p & (m340_flag_mask >> 8)) || ((Uint8)~p & (Uint8)m340_flag_mask)) {
        m340_ferma(0x20);
        return fatti;
      }
    }
    if (libera && (m340_trace & TRACE_BREAK_EN) && cpu65.pc == m340_break) {
      if (!m340_dopo_break) {
        m340_dopo_break = 1;
        m340_ferma(0x80);
        return fatti;
      }
      dopo = 1;
    }
    m340_dopo_break = 0;
    if (m340_trace & TRACE_IRQ_DIS) {
      if (m340_inh_cpu < 0)
        m340_inh_cpu = cpu65.cpu_inhibit_interrupts;
      cpu65.cpu_inhibit_interrupts = 1;
    }
    fatti += cpu65_step(0);
    if (m340_inh_cpu >= 0) {
      if (cpu65.op == 0x5C)
        m340_inh_cpu = 1;
      else if (cpu65.op == 0xEA && !cpu65.nmos_mode)
        m340_inh_cpu = 0;
      cpu65.cpu_inhibit_interrupts = 1;
    }
    if (m340_trace & TRACE_HIST_EN) {
      m340_registra(m340_storia[m340_hist_w % 1023]);
      if (++m340_hist_w >= 1023) {
        if (m340_trace & TRACE_HIST_CONT)
          m340_hist_w = 0;
        else
          m340_trace &= (Uint8)~TRACE_HIST_EN;
      }
    }
    if (m340_trace & TRACE_WATCH_EN) {
      const Uint8 v = m340_leggi(m340_watch & 0xFFFFFFFU);
      if (v != m340_watch_val) {
        m340_watch_val = v;
        m340_ferma(0x40);
      }
    }
    if (dopo)
      m340_ferma(0x80);
  } while (fatti < n && !paused && !in_dma && cpu_cycles_per_scanline == per_riga);
  return fatti;
}


void bmc_m65_340_metti(const bool acceso) {
  if (acceso == in_the_matrix)
    return;
  in_the_matrix = acceso;
  if (acceso)
    D6XX_registers[0x72] |= 0x40;
  else
    D6XX_registers[0x72] &= ~0x40;
  m340_sporco = 1;
  printf("[M65] MON Matrix Mode %s (il monitor del ferro, voce 340)\n", acceso ? "accesa" : "spenta");
}


static Uint8 m340_coda[64];
static volatile unsigned m340_coda_in, m340_coda_out;

int bmc_m65_340_tasto(Uint8 c) {
  if (c == 0)
    return 1;
  const unsigned i = m340_coda_in;
  if (i - m340_coda_out < sizeof m340_coda) {
    m340_coda[i % sizeof m340_coda] = c;
    __sync_synchronize();
    m340_coda_in = i + 1;
  }
  return 1;
}




static const Uint8 m65_ascii_base[72] = {0x14,0x0D,0x1d,0xf7,0xf1,0xf3,0xf5,0x11,0x33,0x77,0x61,0x34,0x7a,0x73,0x65,0x00,0x35,0x72,0x64,0x36,0x63,0x66,0x74,0x78,0x37,0x79,0x67,0x38,0x62,0x68,0x75,0x76,0x39,0x69,0x6a,0x30,0x6d,0x6b,0x6f,0x6e,0x2b,0x70,0x6c,0x2d,0x2e,0x3a,0x40,0x2c,0xa3,0x2a,0x3b,0x13,0x00,0x3d,0xAF,0x2f,0x31,0x5f,0x00,0x32,0x20,0x00,0x71,0x03,0x00,0x09,0x00,0x1f,0xf9,0xfb,0xfd,0x1b};
static const Uint8 m65_ascii_shift[72] = {0x94,0x0D,0x9d,0xf8,0xf2,0xf4,0xf6,0x91,0x23,0x57,0x41,0x24,0x5a,0x53,0x45,0x00,0x25,0x52,0x44,0x26,0x43,0x46,0x54,0x58,0x27,0x59,0x47,0x28,0x42,0x48,0x55,0x56,0x29,0x49,0x4a,0x7b,0x4d,0x4b,0x4f,0x4e,0x00,0x50,0x4c,0x00,0x3e,0x5b,0x00,0x3c,0xE0,0x00,0x5d,0x93,0x00,0x5f,0x00,0x3f,0x21,0x60,0x00,0x22,0x20,0x00,0x51,0xa3,0x00,0x0f,0x00,0x1f,0xfa,0xfc,0xfe,0x1b};

void bmc_m65_340_tasto_sc(int sc, int maiuscolo) {
  const struct KeyMappingDefault *m;
  int pos = -1, scan;
  for (m = c64_key_map; m->pos != -1; m++) {
    if ((int)m->scan == sc && m->pos >= 0 && m->pos <= 0xFF) {
      pos = m->pos;
      break;
    }
  }
  if (pos < 0)
    return;
  scan = ((pos & 0xF0) >> 1) | (pos & 7);
  if (scan >= 72)
    return;
  bmc_m65_340_tasto((maiuscolo || (pos & 8)) ? m65_ascii_shift[scan] : m65_ascii_base[scan]);
}


void bmc_m65_340_tick(void) {
  m340_usciti = 0;
  if (!m340_avviato) {
    m340_avviato = 1;
    m340_te_init();
    for (int i = 0; i < 21; i++)
      m340_crlf();
    m340_banner();
    m340_prompt();
  }
  if (m340_bloccato)
    return;
  if (m340_cancella_fase) {
    Uint32 n = M340_CANCELLA_PEZZO;
    while (n-- && m340_cancella_da < m340_cancella_a)
      m340_scrivi(m340_cancella_da++, m340_cancella_val);
    if (m340_cancella_da < m340_cancella_a)
      return;
    if (m340_cancella_fase == 1) {
      m340_cancella_fase = 2;
      m340_cancella_da = 0x0FF00000U;
      m340_cancella_a = 0x0FFE0000U;
      m340_cancella_val = 0xFE;
      return;
    }
    const int fase = m340_cancella_fase;
    m340_cancella_fase = 0;
    m340_mem = m340_cancella_a;
    if (fase == 3)
      m340_prompt();
    else {
      if (m340_cancella_reject) {
        bmc_m65_340_metti(false);
        m340_prompt();
      }
      printf("[M65] MON cancellazione finita\n");
    }
  }
  for (int giri = 0; giri < 256; giri++) {

    if (in_the_matrix && !m340_in_matrix) {
      m340_banner();
      m340_in_matrix = 1;
    } else if (!in_the_matrix)
      m340_in_matrix = 0;
    if (m340_attesa_passo) {
      if (trace_step_trigger && paused)
        return;
      m340_attesa_passo = 0;
      m340_registri();
      m340_prompt();
      continue;
    }
    if (m340_in_matrix && m340_coda_out != m340_coda_in) {
      const Uint8 c = m340_coda[m340_coda_out % sizeof m340_coda];
      m340_coda_out++;
      m340_carattere(c);
      if (m340_cancella_fase || m340_bloccato || m340_attesa_passo)
        return;
      continue;
    }
    if (m340_passo & 0xC0) {
      m340_passo &= 0x1F;
      m340_out('!');
      m340_registri();
      m340_prompt();
      continue;
    }
    if (m340_continuo && m340_usciti < 4000) {
      m340_passo = (Uint8)((m340_passo ^ 1) & 0x1F);
      if (paused) {
        trace_step_trigger = 1;
        m340_attesa_passo = 1;
        return;
      }
      m340_registri();
      m340_prompt();
      continue;
    }
    break;
  }
}








#define M340_CELLE_W 56
#define M340_CELLE_H 36
#define M340_PX_W (M340_CELLE_W * 8)
#define M340_PX_H (M340_CELLE_H * 8)
#define M340_VERDE    0xC000FF00U
#define M340_CIANO    0xC000FFFFU
#define M340_BIANCO   0xC0FFFFFFU
#define M340_FONDO    0x80000000U
#define M340_SOTTO    0xC0000000U
#define M340_TESTA_ON 0xFFBFFFBFU
#define M340_NERO     0xFF000000U
#define M340_GIALLO   0xFFFFFF00U
#define M340_SCURO    0xC0000000U
#define M340_ROSSO    0xC0FF0000U
static Uint32 m340_pixel[M340_PX_W * M340_PX_H];

const Uint32 *bmc_m65_340_sopra(int *w, int *h, int *alpha) {
  static unsigned quadri;
  static int acceso_prima = -1;
  if (!in_the_matrix)
    return NULL;
  quadri++;
  const int acceso = ((quadri / 26) & 1) == 0;
  const int inverti = m340_inverti;
  m340_inverti = 0;
  if (m340_sporco || acceso != acceso_prima || inverti) {
    if (!m340_pronto)
      m340_te_init();
    for (int cy = 0; cy < M340_CELLE_H; cy++) {
      for (int cx = 0; cx < M340_CELLE_W; cx++) {
        Uint32 *px = m340_pixel + (cy * 8) * M340_PX_W + cx * 8;
        const int col = cx - 3;
        if (cy >= M340_TE_TESTA + M340_TE_H) {
          for (int l = 0; l < 8; l++, px += M340_PX_W)
            for (int k = 0; k < 8; k++)
              px[k] = M340_SOTTO;
          continue;
        }
        if (cy < M340_TE_TESTA) {
          const Uint8 *g = (cy < 3 && col >= 0 && col < M340_TE_W) ? &m340_font[m340_te_mem[cy * M340_TE_W + col] << 3] : NULL;
          for (int l = 0; l < 8; l++, px += M340_PX_W)
            for (int k = 0; k < 8; k++)
              px[k] = (g != NULL && (g[l] & (0x80 >> k))) ? M340_TESTA_ON : M340_NERO;
          continue;
        }
        if (col < 0 || col >= M340_TE_W) {
          for (int l = 0; l < 8; l++, px += M340_PX_W)
            for (int k = 0; k < 8; k++)
              px[k] = M340_FONDO;
          continue;
        }
        const Uint8 *riga = M340_RIGA(cy - M340_TE_TESTA);
        const Uint8 *g = &m340_font[riga[col] << 3];
        const int cursore = acceso && cy - M340_TE_TESTA == m340_cy && col == m340_cx;


        const int pari = riga[0] == ':' && col >= 10 && col <= 39 && ((col - 10) & 3) < 2;
        for (int l = 0; l < 8; l++, px += M340_PX_W) {
          const Uint32 on = cursore ? (inverti ? M340_ROSSO : M340_SCURO)
                                    : pari ? ((m340_font[(riga[8] << 3) + l] & 1) ? M340_BIANCO : M340_CIANO) : M340_VERDE;
          const Uint32 off = cursore ? M340_GIALLO : M340_FONDO;
          for (int k = 0; k < 8; k++)
            px[k] = (g[l] & (0x80 >> k)) ? on : off;
        }
      }
    }
    m340_sporco = 0;
    acceso_prima = acceso;
  }
  *w = M340_PX_W;
  *h = M340_PX_H;
  *alpha = 255;
  return m340_pixel;
}
