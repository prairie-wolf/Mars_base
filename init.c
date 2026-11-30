#include "sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int init(BaseState *base, char *base_path)
{
    // first, open the base file
    FILE *basefile = fopen(base_path, "r");
    if (basefile == NULL)
        return INIT_WRONG;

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
    int count = 0;
    char buffer[256];

    // read line by line, initialize the base
    int status;
    while ((status = read_record(basefile, buffer, sizeof buffer)) == PASSED)
    {
        char name[16], value[32], suffix;
        if (sscanf(buffer, "%15s %31s %c", name, value, &suffix) != 2)
            break;

        char *end;
        long number = strtol(value, &end, 10);
        int j;
        for (j = 0; j < 6; j++)
        {
            if (strcmp(name, resource_type[j]) == 0)
                break;
        }
        if (j == 6 || checked[j] || *end != '\0')
            break;

        int min = 0, max = 1000;
        int *resource;
        switch (j)
        {
        case 0:
            resource = &base->OXYGEN;
            break;
        case 1:
            resource = &base->POWER;
            break;
        case 2:
            resource = &base->WATER;
            break;
        case 3:
            resource = &base->TEMPERATURE;
            min = -100;
            max = 100;
            break;
        case 4:
            resource = &base->ROBOT;
            max = 10;
            break;
        default:
            resource = &base->HULL;
            max = 100;
        }
        if (number < min || number > max)
            break;

        *resource = (int)number;
        checked[j] = true;
        count++;
    }

    fclose(basefile);
    if (count != 6 || status != EXCEPTION) {return INIT_WRONG;}
    return PASSED;
}
