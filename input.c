#include <string.h>
#include <ctype.h>
#include "sim.h"

#define num_of_arg 9

int input(char *argv[], int index[])
{
    return input_with_reason(num_of_arg, argv, index, NULL, 0);
}

int input_with_reason(int argc, char *argv[], int index[], char reason[], size_t size)
{
    // options laid out, check-boxes for check(each once)
    const char *options[4] =
    {
    "--base",
    "--events",
    "--actions",
    "--output"
    };
    int checked[4] = {0};
    int status = PASSED;
    for (int j = 0; j < 4; j++)
        index[j] = 0;

    // verify inputs one by one
    for (int i = 1; i + 1 < argc; i += 2)
    {
        int j;
        for (j = 0; j < 4; j++)
        {
            if (strcmp(argv[i], options[j]) == 0)
                break;
        }
        if (j == 4)
        {
            if (status == PASSED)
                snprintf(reason, size, "Unknown option %s", argv[i]);
            status = INPUT_WRONG;
            continue;
        }

        checked[j]++;
        if (checked[j] == 1)
            index[j] = i;
        else
        {
            index[j] = 0;
            if (status == PASSED)
                snprintf(reason, size, "Duplicate option %s", options[j]);
            status = INPUT_WRONG;
        }
    }

    if (argc > 1 && argc % 2 == 0)
    {
        if (strcmp(argv[argc - 1], "--output") == 0)
            index[3] = 0;
        if (status == PASSED)
            snprintf(reason, size, "Missing file path after %s", argv[argc - 1]);
        status = INPUT_WRONG;
    }
    if (status != PASSED) {return status;}
    // individuality
    for (int i = 0; i < 4; i++)
    {
        if (checked[i] != 1)
        {
            snprintf(reason, size, "Missing option %s", options[i]);
            return INPUT_WRONG;
        }
    }

    return PASSED;
}

// reusable module for both reading events and actions
// skip blank lines and keep one space between fields
int read_record(FILE *file, char buffer[], size_t size)
{
    size_t length = 0;
    int space = false;
    int ch;
    while ((ch = fgetc(file)) != EOF)
    {
        if (ch == '\n' && length > 0)
            break;
        if (isspace(ch))
        {
            space = length > 0;
            // space only before word and once
            continue;
        }
        if (ch == '\0' || length + space + 1 >= size)
            return INVALID;
        if (space)
            buffer[length++] = ' ';
        buffer[length++] = (char)ch;
        space = false;
    }

    buffer[length] = '\0';

    if (ferror(file)) {return INVALID;}
    if (length == 0) {return EXCEPTION;}

    return PASSED;
}
