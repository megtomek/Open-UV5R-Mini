/* Experimental FM receive views inspired by cvhviz's personal/cvh branch.
 * Kept inside the FM module: no system/module ABI changes. */
#ifndef APP_FMVIEW_H
#define APP_FMVIEW_H
#include "lang/lang.h"
#include "ui/screen_apps.h"
#include "ui/helper.h"
#include "ui/status.h"
#include "ui/theme.h"

enum { VIEW_BARS, VIEW_DIAL, VIEW_RDS, VIEW_DIAG };
typedef struct { UiFm_t old; uint16_t freq; bool dial; } FmViewCache_t;

static bool fm_changed(const char *a, const char *b)
{
	while (*a && *a == *b) { a++; b++; }
	return *a != *b;
}

static void fm_dial(uint16_t freq)
{
	ST7735S_FillRect(0, 52, 128, 27, COLOR_BG);
	ST7735S_FillRect(4, 63, 120, 1, COLOR_DIM);
	/* 2 pixels per 100 kHz, with the current frequency under the needle. */
	for (int i = -29; i <= 29; i++) {
		int f = (int)freq + i;
		if (f < 640 || f > 1080) continue;
		unsigned x = (unsigned)(64 + 2 * i);
		unsigned h = f % 10 == 0 ? 9 : f % 5 == 0 ? 6 : 3;
		ST7735S_FillRect(x, 64 - h, 1, h, COLOR_DIM);
		if (f % 20 == 0 && x >= 12 && x <= 116) {
			char label[4];
			int m = f / 10;
			label[0] = m >= 100 ? '1' : (char)('0' + m / 10);
			label[1] = (char)('0' + (m >= 100 ? m / 10 % 10 : m % 10));
			label[2] = m >= 100 ? (char)('0' + m % 10) : 0;
			label[3] = 0;
			UI_PrintString(label, x - (m >= 100 ? 9 : 6), 69, COLOR_DIM, COLOR_BG, 1);
		}
	}
	ST7735S_FillRect(63, 53, 2, 14, COLOR_WARN);
}

static void fm_view_draw(FmViewCache_t *cache, const UiFm_t *f, bool dial, uint16_t freq, bool full)
{
	full = full || dial != cache->dial;
	if (full) {
		ST7735S_FillRect(0, 0, 128, 128, COLOR_BG);
		ST7735S_FillRect(0, 112, 128, 1, COLOR_BAR);
	}
	if (full || f->stereo != cache->old.stereo)
		UI_TitleBar(TR_FM_RADIO, f->stereo ? TR_STEREO : TR_MONO);
	if (full || fm_changed(f->freq, cache->old.freq)) {
		ST7735S_FillRect(0, 16, 128, 24, COLOR_BG);
		UI_PrintString(f->freq, 4, 16, COLOR_TEXT, COLOR_BG, 3);
		UI_PrintString("MHz", 104, 30, COLOR_DIM, COLOR_BG, 1);
	}
	if (full || f->level != cache->old.level) {
		unsigned lit = (f->level > 100 ? 100 : f->level) * 30u / 100u;
		for (unsigned i = 0; i < 30; i++)
			ST7735S_FillRect(4 + i * 4, 43, 3, 6, i < lit ? COLOR_RX : COLOR_FAINT);
	}
	if (dial) {
		if (full || freq != cache->freq) fm_dial(freq);
	} else if (full || f->level != cache->old.level || f->vol != cache->old.vol) {
		char vol[3] = { (char)('0' + f->vol / 10u), (char)('0' + f->vol % 10u), 0 };
		unsigned level = f->level > 100 ? 100 : f->level;
		char sig[5] = { (char)('0' + level / 100u), (char)('0' + level / 10u % 10u),
		                  (char)('0' + level % 10u), '%', 0 };
		UI_PrintPadded(TR_FM_SIGNAL, 4, 55, COLOR_DIM, COLOR_BG, 10);
		/* Separate label and digits: UTF-8 volume labels must not be byte-indexed. */
		UI_PrintPadded(TR_VOL, 76, 55, COLOR_DIM, COLOR_BG, 8);
		UI_PrintString(vol, 76, 66, COLOR_INFO, COLOR_BG, 1);
		/* wipe the previous longer percentage */
		ST7735S_FillRect(4, 66, 24, 8, COLOR_BG);
		UI_PrintString(sig + (level < 100 ? 1 : 0) + (level < 10 ? 1 : 0), 4, 66, COLOR_INFO, COLOR_BG, 1);
	}
	if (full || fm_changed(f->ps, cache->old.ps)) {
		unsigned n = 0;
		while (n < 8 && f->ps[n]) n++;
		while (n && f->ps[n - 1] == ' ') n--;
		ST7735S_FillRect(0, 80, 128, 19, COLOR_BG);
		char name[9];
		for (unsigned i = 0; i < n; i++) name[i] = f->ps[i];
		name[n] = 0;
		UI_PrintString(name, (128 - n * 12) / 2, 80, COLOR_TEXT, COLOR_BG, 2);
	}
	if (full || fm_changed(f->rt, cache->old.rt))
		UI_PrintPadded(f->rt, 1, 101, COLOR_INFO, COLOR_BG, 21);
	if (full || fm_changed(f->bottom, cache->old.bottom) || f->bottom_warn != cache->old.bottom_warn)
		UI_PrintPadded(f->bottom, 1, 116, f->bottom_warn ? COLOR_WARN : COLOR_DIM, COLOR_BG, 21);
	cache->old = *f;
	cache->freq = freq;
	cache->dial = dial;
}
#endif
