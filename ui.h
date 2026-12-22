#ifndef UI_H
#define UI_H

/* Reads one integer from a whole line of input.
 * Returns  1 on success,
 *          0 when the line is not a single integer,
 *         -1 on end of input (so callers can exit instead of looping). */
int ui_read_int(const char *prompt, int *value);

/* Reads a line, strips the trailing newline and always NUL-terminates. */
void ui_read_line(const char *prompt, char *buffer, int size);

void ui_pause(void);
void ui_rule(void);
void ui_title(const char *text);

#endif
