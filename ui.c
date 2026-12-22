#include <stdio.h>
#include <string.h>

#include "i18n.h"
#include "ui.h"

int ui_read_int(const char *prompt, int *value)
{
    char line[64];
    char extra;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(line, sizeof line, stdin) == NULL)
    {
        return -1;
    }

    if (sscanf(line, "%d %c", value, &extra) != 1)
    {
        return 0;
    }

    return 1;
}

void ui_read_line(const char *prompt, char *buffer, int size)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, size, stdin) == NULL)
    {
        buffer[0] = '\0';
        return;
    }

    size_t length = strlen(buffer);

    if (length > 0 && buffer[length - 1] == '\n')
    {
        buffer[length - 1] = '\0';
    }
}

void ui_pause(void)
{
    char line[8];

    printf("%s", i18n_text("\nPress Enter to continue..."));
    fflush(stdout);
    (void)fgets(line, sizeof line, stdin);
}

void ui_rule(void)
{
    printf("--------------------------------------------------\n");
}

void ui_title(const char *text)
{
    printf("\n=== %s ===\n", i18n_text(text));
}
