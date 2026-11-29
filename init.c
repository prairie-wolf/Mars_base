#include "sim.h"
#include <stdio.h>
#include <string.h>

int init(BaseState *base, char *base_path)
{
    //first, open the base file
    char full_path[10];
    snprinf(full_path, sizeof *full_path, "tests/%s", base_path);
    FILE *basefile = fopen(full_path, "r");
    if (basefile == NULL)
        return INIT_WRONG;
    //read line by line, initialize the base
        
    char buffer[20];
    const char *resource_type[6] =
    {
    "OXYGEN",
    "POWER",
    "WATER",
    "TEMPERATURE",
    "ROBOT",
    "HULL"
    };

    int checked[6] = {0};
    // and the time!!!
    for (int i = 0; i < 6; i++)
    {
        fgets(buffer, sizeof buffer, stdin);
        char *name;
        int number;
        char suffix;
        if (sscanf(buffer, "%s %d %c", &name, &number, &suffix) != 2)
            return INIT_WRONG;

        for (int j = 0; j < 6; j++)
        {
            if (strcmp(name, resource_type[j]) == 0)
            {   
                switch (j)
                {
                case 0:
                    if (number >= 0 && number <= 1000)
                    {
                        base->OXYGEN = number;
                    }
                    break;
                case 1:
                    if (number >= 0 && number <= 1000)
                    break;
                case 2:
                    if (number >= 0 && number <= 1000)
                case 3:
                    if (number >= -100 && number <= 100)
                case 4:
                    if (number >= 0 && number <= 10)
                case 5:
                    if (number >= 0 && number <= 100)
                }
                
                checked[j]++;
            }
        }

        for (int j = 0; j < 6; j++)
        {
            if (checked[i] != 1)
                return INIT_WRONG;
        }
    }

    return PASSED;
}




        /* a few further measures to prevent edge conditions
        1 the dir:entering unwanted items or typos
        2 missed or too much numbers
        3 numbers out of range
        4 repetitive items
        5 path not exist
        6 not formatted input
such as inline order and order between lines.
As well as no newline mark or the other insertion
          we don't consider too much for now */