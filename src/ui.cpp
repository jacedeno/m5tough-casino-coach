#include "ui.h"

#include <stdio.h>
#include <string.h>

namespace ui {
namespace {

const Font* const kBold[] = {&fonts::FreeSansBold24pt7b, &fonts::FreeSansBold18pt7b,
                             &fonts::FreeSansBold12pt7b, &fonts::FreeSansBold9pt7b};
const Font* const kPlain[] = {&fonts::FreeSans24pt7b, &fonts::FreeSans18pt7b,
                              &fonts::FreeSans12pt7b, &fonts::FreeSans9pt7b};

int clamp_size(int size) { return size < 0 ? 0 : (size > 3 ? 3 : size); }

int width(Gfx& g, const char* s, const Font* f) {
  g.setTextSize(1);
  return g.textWidth(s, f);
}

}  // namespace

const Font* bold(int size) { return kBold[clamp_size(size)]; }
const Font* plain(int size) { return kPlain[clamp_size(size)]; }

void text(Gfx& g, const char* s, int x, int y, const Font* f, uint16_t fg, Datum datum,
          float scale) {
  g.setFont(f);
  g.setTextSize(scale);
  g.setTextColor(fg);
  g.setTextDatum(datum);
  g.drawString(s, x, y);
  g.setTextSize(1);
}

void fit(Gfx& g, const char* s, int x, int y, int max_w, int largest, bool is_bold, uint16_t fg,
         Datum datum) {
  const Font* const* ladder = is_bold ? kBold : kPlain;
  for (int i = clamp_size(largest); i < 4; ++i) {
    if (width(g, s, ladder[i]) <= max_w) {
      text(g, s, x, y, ladder[i], fg, datum);
      return;
    }
  }
  const int w = width(g, s, ladder[3]);
  float scale = w > 0 ? float(max_w) / w : 1.0f;
  if (scale < 0.6f) scale = 0.6f;
  text(g, s, x, y, ladder[3], fg, datum, scale);
}

void big(Gfx& g, const char* s, int x, int y, int max_w, float max_scale, uint16_t fg) {
  const int w = width(g, s, kBold[0]);
  float scale = w > 0 ? float(max_w) / w : 1.0f;
  if (scale > max_scale) scale = max_scale;
  text(g, s, x, y, kBold[0], fg, lgfx::middle_center, scale);
}

void button(Gfx& g, const Rect& r, const char* label, uint16_t bg, uint16_t fg, int largest) {
  g.fillRoundRect(r.x, r.y, r.w, r.h, 8, bg);
  fit(g, label, r.cx(), r.cy(), r.w - 10, largest, true, fg);
}

int wrap(Gfx& g, const char* s, int x, int y, int w, const Font* f, uint16_t fg, int line_h) {
  g.setFont(f);
  g.setTextSize(1);
  g.setTextColor(fg);
  g.setTextDatum(lgfx::top_left);
  char line[128] = "";
  char trial[128];
  const char* p = s;
  while (*p) {
    while (*p == ' ') ++p;
    const char* end = p;
    while (*end && *end != ' ') ++end;
    if (end == p) break;
    const int word = int(end - p);
    if (line[0]) {
      snprintf(trial, sizeof trial, "%s %.*s", line, word, p);
    } else {
      snprintf(trial, sizeof trial, "%.*s", word, p);
    }
    if (line[0] && g.textWidth(trial) > w) {
      g.drawString(line, x, y);
      y += line_h;
      snprintf(line, sizeof line, "%.*s", word, p);
    } else {
      memcpy(line, trial, sizeof line);
    }
    p = end;
  }
  if (line[0]) {
    g.drawString(line, x, y);
    y += line_h;
  }
  return y;
}

void suit(Gfx& g, int which, int cx, int cy, int size, uint16_t color) {
  const int r = size / 4;
  switch (which) {
    case 0:  // spade: an upside-down heart with a stem
      g.fillCircle(cx - r, cy + r / 3, r, color);
      g.fillCircle(cx + r, cy + r / 3, r, color);
      g.fillTriangle(cx - 2 * r, cy + r / 6, cx + 2 * r, cy + r / 6, cx, cy - size / 2, color);
      g.fillTriangle(cx, cy, cx - r, cy + size / 2, cx + r, cy + size / 2, color);
      break;
    case 1:  // heart
      g.fillCircle(cx - r, cy - r / 2, r, color);
      g.fillCircle(cx + r, cy - r / 2, r, color);
      g.fillTriangle(cx - 2 * r, cy - r / 3, cx + 2 * r, cy - r / 3, cx, cy + size / 2, color);
      break;
    case 2:  // diamond
      g.fillTriangle(cx, cy - size / 2, cx - size * 2 / 5, cy, cx + size * 2 / 5, cy, color);
      g.fillTriangle(cx, cy + size / 2, cx - size * 2 / 5, cy, cx + size * 2 / 5, cy, color);
      break;
    default:  // club
      g.fillCircle(cx, cy - r, r, color);
      g.fillCircle(cx - r - r / 3, cy + r / 3, r, color);
      g.fillCircle(cx + r + r / 3, cy + r / 3, r, color);
      g.fillTriangle(cx, cy, cx - r, cy + size / 2, cx + r, cy + size / 2, color);
      break;
  }
}

void tabs(Gfx& g, const char* const* labels, int n, int active) {
  const int w = (kW - 8 - (n - 1) * 4) / n;
  for (int i = 0; i < n; ++i) {
    const Rect r{int16_t(4 + i * (w + 4)), int16_t(kTabTop), int16_t(w), int16_t(kTabH)};
    const bool on = i == active;
    button(g, r, labels[i], on ? col::kGold : col::kPanel, on ? col::kInk : col::kText, 3);
  }
}

int tab_at(int x, int y, int n) {
  if (y < kTabTop || y >= kTabTop + kTabH || n <= 0) return -1;
  const int w = (kW - 8 - (n - 1) * 4) / n;
  int i = (x - 4) / (w + 4);
  if (i < 0) i = 0;
  if (i >= n) i = n - 1;
  return i;
}

void money(char* buf, size_t n, int value, bool sign) {
  const char* lead = value < 0 ? "-" : (sign && value > 0 ? "+" : "");
  unsigned v = unsigned(value < 0 ? -value : value);
  char digits[16];
  snprintf(digits, sizeof digits, "%u", v);
  char grouped[24];
  const int len = int(strlen(digits));
  int o = 0;
  for (int i = 0; i < len; ++i) {
    if (i > 0 && (len - i) % 3 == 0) grouped[o++] = ',';
    grouped[o++] = digits[i];
  }
  grouped[o] = 0;
  snprintf(buf, n, "%s$%s", lead, grouped);
}

}  // namespace ui
