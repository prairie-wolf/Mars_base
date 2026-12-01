#include "sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int init(BaseState *base, char *base_path)
{
    return init_with_reason(base, base_path, NULL, 0);
}

int init_with_reason(BaseState *base, char *base_path, char reason[], size_t size)
{
    // first, open the base file
    FILE *basefile = fopen(base_path, "r");
    if (basefile == NULL)
    {
        snprintf(reason, size, "Could not open base file '%s'", base_path);
        return INIT_WRONG;
    }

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
    int record = 0;
    char buffer[256];

    // read line by line, initialize the base
    int status;
    while ((status = read_record(basefile, buffer, sizeof buffer)) == PASSED)
    {
        record++;
        char name[16], value[32], suffix;
        if (sscanf(buffer, "%15s %31s %c", name, value, &suffix) != 2)
        {
            snprintf(reason, size, "Base record %d needs a field and one integer value: %s", record, buffer);
            break;
        }

        char *end;
        long number = strtol(value, &end, 10);
        int j;
        for (j = 0; j < 6; j++)
        {
            if (strcmp(name, resource_type[j]) == 0)
                break;
        }
        if (j == 6)
        {
            snprintf(reason, size, "Unknown base field %s", name);
            break;
        }
        if (checked[j])
        {
            snprintf(reason, size, "Duplicate base field %s", name);
            break;
        }
        if (*end != '\0')
        {
            snprintf(reason, size, "Base field %s needs an integer, got %s", name, value);
            break;
        }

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
        {
            snprintf(reason, size, "Base field %s out of range (%d to %d): %s", name, min, max, value);
            break;
        }

        *resource = (int)number;
        checked[j] = true;
    }

    if (status == INVALID)
        snprintf(reason, size, "Could not read base record %d", record + 1);
    fclose(basefile);
    if (status != EXCEPTION) {return INIT_WRONG;}
    for (int j = 0; j < 6; j++)
    {
        if (!checked[j])
        {
            snprintf(reason, size, "Missing base field %s", resource_type[j]);
            return INIT_WRONG;
        }
    }
    return PASSED;
}
