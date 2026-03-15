#include <am.h>
#include <klib-macros.h>
#include <klib.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
  char buffer[1024];
  va_list ap;
  va_start(ap, fmt);
  int len = vsnprintf(buffer, sizeof(buffer), fmt, ap);
  va_end(ap);
  for (int i = 0; i < len && buffer[i]; i++) {
    putch(buffer[i]);
  }
  return 0;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  return vsnprintf(out, -1, fmt, ap);
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  int ret;
  va_start(ap, fmt);
  ret = vsprintf(out, fmt, ap);
  va_end(ap);
  return ret;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  int ret;
  va_start(ap, fmt);
  ret = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return ret;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  size_t idx = 0;
  for (const char *p = fmt; *p != '\0'; p++) {
    if (*p != '%') {
      if (idx + 1 < n)
        out[idx] = *p;
      idx++;
      continue;
    }
    p++;

    // 解析标志（flags）：'0' 表示零填充
    int zero_pad = 0;
    if (*p == '0') {
      zero_pad = 1;
      p++;
    }

    // 解析宽度（width）
    int width = 0;
    while (*p >= '0' && *p <= '9') {
      width = width * 10 + (*p - '0');
      p++;
    }

    switch (*p) {
    case 'c': {
      char ch = va_arg(ap, int);
      if (idx + 1 < n)
        out[idx] = ch;
      idx++;
      break;
    }
    case 's': {
      const char *str = va_arg(ap, const char *);
      while (*str != '\0') {
        if (idx + 1 < n)
          out[idx] = *str;
        idx++;
        str++;
      }
      break;
    }
    case 'l': {
      p++;
      if (*p == 'd') {
        long num = va_arg(ap, long);
        char buf[21];
        int len = 0;
        long long val = num;
        int is_negative = 0;

        if (val < 0) {
          is_negative = 1;
          val = -val;
        }

        // 转换为字符串
        do {
          buf[len++] = (val % 10) + '0';
          val /= 10;
        } while (val > 0);

        // 处理宽度和零填充
        int total_len = len + (is_negative ? 1 : 0);
        int padding = width > total_len ? width - total_len : 0;

        if (zero_pad && is_negative) {
          // 零填充时，符号在最前面
          if (idx + 1 < n)
            out[idx] = '-';
          idx++;
        }

        if (zero_pad) {
          // 零填充
          for (int i = 0; i < padding; i++) {
            if (idx + 1 < n)
              out[idx] = '0';
            idx++;
          }
        }

        if (!zero_pad && is_negative) {
          // 非零填充时，先输出符号
          if (idx + 1 < n)
            out[idx] = '-';
          idx++;
        }

        // 倒序输出数字
        for (int i = len - 1; i >= 0; i--) {
          if (idx + 1 < n)
            out[idx] = buf[i];
          idx++;
        }

        // 空格填充
        if (!zero_pad) {
          for (int i = 0; i < padding; i++) {
            if (idx + 1 < n)
              out[idx] = ' ';
            idx++;
          }
        }
      } else {
        // 不支持的 %l 格式，原样输出
        if (idx + 1 < n)
          out[idx] = '%';
        idx++;
        if (idx + 1 < n)
          out[idx] = 'l';
        idx++;
        if (*p != '\0') {
          if (idx + 1 < n)
            out[idx] = *p;
          idx++;
        } else {
          p--;
        }
      }
      break;
    }
    case 'd': {
      int num = va_arg(ap, int);
      char buf[12];
      int len = 0;
      long long val = num;
      int is_negative = 0;

      if (val < 0) {
        is_negative = 1;
        val = -val;
      }

      // 转换为字符串
      do {
        buf[len++] = (val % 10) + '0';
        val /= 10;
      } while (val > 0);

      // 处理宽度和零填充
      int total_len = len + (is_negative ? 1 : 0);
      int padding = width > total_len ? width - total_len : 0;

      if (zero_pad && is_negative) {
        // 零填充时，符号在最前面
        if (idx + 1 < n)
          out[idx] = '-';
        idx++;
      }

      if (zero_pad) {
        // 零填充
        for (int i = 0; i < padding; i++) {
          if (idx + 1 < n)
            out[idx] = '0';
          idx++;
        }
      }

      if (!zero_pad && is_negative) {
        // 非零填充时，先输出符号
        if (idx + 1 < n)
          out[idx] = '-';
        idx++;
      }

      // 倒序输出数字
      for (int i = len - 1; i >= 0; i--) {
        if (idx + 1 < n)
          out[idx] = buf[i];
        idx++;
      }

      // 空格填充（通常用于左对齐）
      if (!zero_pad) {
        for (int i = 0; i < padding; i++) {
          if (idx + 1 < n)
            out[idx] = ' ';
          idx++;
        }
      }
      break;
    }
    case 'x': {
      unsigned int num = va_arg(ap, unsigned int);
      char buf[9];
      int len = 0;

      // 转换为十六进制字符串
      if (num == 0) {
        buf[len++] = '0';
      } else {
        do {
          int digit = num % 16;
          if (digit < 10)
            buf[len++] = digit + '0';
          else
            buf[len++] = digit - 10 + 'a';
          num /= 16;
        } while (num > 0);
      }

      // 处理宽度和零填充
      int padding = width > len ? width - len : 0;
      if (zero_pad) {
        // 零填充
        for (int i = 0; i < padding; i++) {
          if (idx + 1 < n)
            out[idx] = '0';
          idx++;
        }
      }

      // 倒序输出十六进制数字
      for (int i = len - 1; i >= 0; i--) {
        if (idx + 1 < n)
          out[idx] = buf[i];
        idx++;
      }

      // 空格填充（右对齐，但通常十六进制用零填充）
      if (!zero_pad) {
        for (int i = 0; i < padding; i++) {
          if (idx + 1 < n)
            out[idx] = ' ';
          idx++;
        }
      }
      break;
    }
    case '%': {
      if (idx + 1 < n)
        out[idx] = '%';
      idx++;
      break;
    }
    // 未定义情况保持原样
    default: {
      if (idx + 1 < n)
        out[idx] = '%';
      idx++;
      if (*p != '\0') {
        if (idx + 1 < n)
          out[idx] = *p;
        idx++;
      } else
        p--;
      break;
    }
    }
  }
  if (n > 0) {
    if (idx < n) {
      out[idx] = '\0';
    } else {
      out[n - 1] = '\0';
    }
  }
  return idx;
}
#endif
