#include <string.h>
#include "sim.h"

#define num_of_arg 9

int input(char *argv[], int index[])
{
    const char *identifier[4] = 
    {
    "--base",
    "--events",
    "--actions",
    "--output"
    };
    int checked[4] = {0};
    
    for (int i = 1; i < 9; i += 2)
    {
        for (int j = 0; j < 4; j++)
        {
            if (strcmp(argv[i], identifier[j]) == 0)
            {
                index[j] = i;
                checked[j]++;
                break;
            }
        }
    }

    for (int i = 0; i < 4; i++)
    {
        if (checked[i] != 1)
        {
            return INPUT_WRONG;
        }
    }

    return PASSED;
}