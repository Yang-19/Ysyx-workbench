#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

/* ==================== Output State ==================== */

typedef struct {
  char *buf;
  size_t capacity;
  size_t count;
  bool console;
} Output;


/* ==================== Helper Functions ==================== */

static void emit_char(Output *out, char c) {
  if (out->console) {
    putch(c);
  }
  else if (out->capacity > 0 &&
           out->count < out->capacity - 1) {
    out->buf[out->count] = c;
  }

  out->count++;
}


static void emit_number(Output *out,
                        unsigned long long value,
                        unsigned int base,
                        bool negative,
                        bool uppercase,
                        int width,
                        bool zero_pad) {
  char tmp[65];
  size_t len = 0;

  const char *digits = uppercase
      ? "0123456789ABCDEF"
      : "0123456789abcdef";

  /* Convert integer into characters */
  do {
    tmp[len++] = digits[value % base];
    value /= base;
  } while (value != 0);

  int padding = width - (int)len - (negative ? 1 : 0);

  /* Space padding */
  if (!zero_pad) {
    while (padding > 0) {
      emit_char(out, ' ');
      padding--;
    }
  }

  /* Negative sign */
  if (negative) {
    emit_char(out, '-');
  }

  /* Zero padding */
  if (zero_pad) {
    while (padding > 0) {
      emit_char(out, '0');
      padding--;
    }
  }

  /* Output digits in reverse order */
  while (len > 0) {
    emit_char(out, tmp[--len]);
  }
}


/* ==================== Core Formatter ==================== */

static int format_output(Output *out,
                         const char *fmt,
                         va_list ap) {
  while (*fmt != '\0') {

    /* Ordinary characters */
    if (*fmt != '%') {
      emit_char(out, *fmt);
      fmt++;
      continue;
    }

    /* Skip '%' */
    fmt++;

    /* Parse zero padding */
    bool zero_pad = false;

    if (*fmt == '0') {
      zero_pad = true;
      fmt++;
    }

    /* Parse field width */
    int width = 0;

    while (*fmt >= '0' && *fmt <= '9') {
      width = width * 10 + (*fmt - '0');
      fmt++;
    }

    /* Parse length modifiers */
    int length = 0;

    if (*fmt == 'l') {
      length = 1;
      fmt++;

      if (*fmt == 'l') {
        length = 2;
        fmt++;
      }
    }
    else if (*fmt == 'z') {
      length = 3;
      fmt++;
    }

    switch (*fmt) {

      /* Signed decimal integer */
      case 'd':
      case 'i': {
        long long value;

        if (length == 2) {
          value = va_arg(ap, long long);
        }
        else if (length == 1) {
          value = va_arg(ap, long);
        }
        else if (length == 3) {
          value = va_arg(ap, intptr_t);
        }
        else {
          value = va_arg(ap, int);
        }

        bool negative = value < 0;

        unsigned long long magnitude =
            (unsigned long long)value;

        /* Avoid signed integer overflow */
        if (negative) {
          magnitude = 0ULL - magnitude;
        }

        emit_number(out, magnitude, 10,
                    negative, false,
                    width, zero_pad);
        break;
      }

      /* Unsigned decimal, octal and hexadecimal */
      case 'u':
      case 'o':
      case 'x':
      case 'X': {
        unsigned long long value;

        if (length == 2) {
          value = va_arg(ap, unsigned long long);
        }
        else if (length == 1) {
          value = va_arg(ap, unsigned long);
        }
        else if (length == 3) {
          value = va_arg(ap, size_t);
        }
        else {
          value = va_arg(ap, unsigned int);
        }

        unsigned int base;

        if (*fmt == 'u') {
          base = 10;
        }
        else if (*fmt == 'o') {
          base = 8;
        }
        else {
          base = 16;
        }

        emit_number(out, value, base,
                    false, *fmt == 'X',
                    width, zero_pad);
        break;
      }

      /* Character */
      case 'c': {
        char c = (char)va_arg(ap, int);

        for (int i = 1; i < width; i++) {
          emit_char(out, ' ');
        }

        emit_char(out, c);
        break;
      }

      /* String */
      case 's': {
        const char *str = va_arg(ap, char *);

        if (str == NULL) {
          str = "(null)";
        }

        size_t len = strlen(str);

        if (width > 0 && (size_t)width > len) {
          for (size_t i = len; i < (size_t)width; i++) {
            emit_char(out, ' ');
          }
        }

        while (*str != '\0') {
          emit_char(out, *str++);
        }

        break;
      }

      /* Pointer address */
      case 'p': {
        uintptr_t addr =
            (uintptr_t)va_arg(ap, void *);

        emit_char(out, '0');
        emit_char(out, 'x');

        emit_number(out, addr, 16,
                    false, false, 0, false);
        break;
      }

      /* Literal percentage sign */
      case '%':
        emit_char(out, '%');
        break;

      /* Incomplete format specifier */
      case '\0':
        return (int)out->count;

      /* Unsupported format specifier */
      default:
        emit_char(out, '%');
        emit_char(out, *fmt);
        break;
    }

    fmt++;
  }

  return (int)out->count;
}


/* ==================== printf ==================== */

int printf(const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);

  int ret = vprintf(fmt, ap);

  va_end(ap);

  return ret;
}


/* ==================== vprintf ==================== */

int vprintf(const char *fmt, va_list ap) {
  Output state = {
    .buf = NULL,
    .capacity = 0,
    .count = 0,
    .console = true
  };

  return format_output(&state, fmt, ap);
}


/* ==================== vsprintf ==================== */

int vsprintf(char *out, const char *fmt, va_list ap) {
  return vsnprintf(out, (size_t)-1, fmt, ap);
}


/* ==================== sprintf ==================== */

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);

  int ret = vsprintf(out, fmt, ap);

  va_end(ap);

  return ret;
}


/* ==================== snprintf ==================== */

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);

  int ret = vsnprintf(out, n, fmt, ap);

  va_end(ap);

  return ret;
}


/* ==================== vsnprintf ==================== */

int vsnprintf(char *out, size_t n,
              const char *fmt, va_list ap) {
  Output state = {
    .buf = out,
    .capacity = n,
    .count = 0,
    .console = false
  };

  int ret = format_output(&state, fmt, ap);

  /* Null terminate the destination buffer */
  if (n > 0) {
    size_t end = state.count < n
                 ? state.count
                 : n - 1;

    out[end] = '\0';
  }

  return ret;
}


/* ==================== Existing scanf Functions ==================== */

int __am_vsscanf_internal(const char *str,
                          const char **end_pstr,
                          const char *fmt,
                          va_list ap) {
  const char *pstr = str;
  const char *pfmt = fmt;
  int item = -1;

  while (*pfmt) {
    char ch = *pfmt++;

    if (isspace(ch)) {
      for (ch = *pfmt; isspace(ch); ch = *(++pfmt));
      for (ch = *pstr; isspace(ch); ch = *(++pstr));

      item++;
      continue;
    }

    switch (ch) {
      case '%':
        break;

      default:
        if (*pstr == ch) {
          pstr++;
          item++;
          continue;
        }

        goto end;
    }

    char *p;
    ch = *pfmt++;

    switch (ch) {
      case 'd':
        *(va_arg(ap, int *)) = strtol(pstr, &p, 10);

        if (p == pstr) {
          goto end;
        }

        pstr = p;
        item++;
        break;

      case 'c':
        *(va_arg(ap, char *)) = *pstr++;
        item++;
        break;

      default:
        printf("Unsupported conversion specifier '%c'\n", ch);
        assert(0);
    }
  }

end:
  if (end_pstr) {
    *end_pstr = pstr;
  }

  return item;
}


int vsscanf(const char *str, const char *fmt, va_list ap) {
  return __am_vsscanf_internal(str, NULL, fmt, ap);
}


int sscanf(const char *str, const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);

  int r = vsscanf(str, fmt, ap);

  va_end(ap);

  return r;
}


int __isoc99_sscanf(const char *str, const char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);

  int r = vsscanf(str, fmt, ap);

  va_end(ap);

  return r;
}

#endif
