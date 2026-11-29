#include <string.h>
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
    for (int i = 1; i < 9; i += 2)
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