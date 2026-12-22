#ifndef I18N_H
#define I18N_H

/* Runtime language for the command-line interface. English is the canonical
 * text; Chinese is looked up from the catalogue in i18n.c. */

typedef enum
{
    LANGUAGE_EN = 0,
    LANGUAGE_ZH
} Language;

void i18n_set_language(Language language);
Language i18n_language(void);

/* Returns the translation of an English UI string. Unknown strings, and every
 * string while English is selected, come back unchanged. */
const char *i18n_text(const char *english);

/* printf() for player-facing text: translates the format string first, then
 * formats the arguments normally. */
#if defined(__GNUC__)
int i18n_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
#else
int i18n_printf(const char *format, ...);
#endif

#endif
