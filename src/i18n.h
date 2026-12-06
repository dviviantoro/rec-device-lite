#pragma once
// tr("English text") returns the Indonesian text when the language is Indonesian.
// Unknown strings fall back to English, so a missing translation never breaks a screen.
const char *tr(const char *en);
void i18n_set_lang(int lang);       // 0 = English, 1 = Indonesian
int  i18n_lang(void);
