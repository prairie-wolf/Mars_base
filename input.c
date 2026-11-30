#include <string.h>
#include <ctype.h>
#include "sim.h"

#define num_of_arg 9

int input(char *argv[], int index[])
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

    // verify inputs one by one
    for (int i = 1; i < num_of_arg; i += 2)
    {
        for (int j = 0; j < 4; j++)
        {
            if (strcmp(argv[i], options[j]) == 0)
            {
                index[j] = i;
                checked[j]++;
                break;
            }
        }
    }

    // individuality
    for (int i = 0; i < 4; i++)
    {
        if (checked[i] != 1)
        {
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
