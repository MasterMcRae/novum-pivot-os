/**
 * Novum Pivot OS — bilingual strings (zh-CN default, en fallback).
 * Keys are the English literals that appear in the UI source; the table maps
 * them to Chinese. Anything without an entry renders as-is, so numbers and
 * formatted values pass through untouched.
 */
#pragma once
#include <stdbool.h>

typedef enum { NP_LANG_ZH = 0, NP_LANG_EN = 1 } np_lang_t;

void       np_lang_set(np_lang_t l);
np_lang_t  np_lang_get(void);
bool       np_is_zh(void);

/* English literal -> localized text (identity when the table has no entry) */
const char *np_t(const char *en);

/* "中文" / "English" — used by the settings row */
const char *np_lang_name(void);
