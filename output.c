#include <stdio.h>
#include "sim.h"

// till this phase, we can guarantee our 'base' data won't go wrong because of the check step before it
int output(BaseState *base, char *output_path)
{
    // open the file
    char full_path[20];
    snprintf(full_path, sizeof *full_path, "tests/%s", output_path);
    
    FILE *output = fopen(full_path, "w");
    if (output == NULL)
        return EXCEPTION;

    
    // create a mapping table connecting fields of the base to its name
    struct
    {
    char *name;
    int value;
    } items[12] =
    {
    {"RESULT", base->RESULT},
    {"TIME", base->TIME},
    {"POWER", base->POWER},
    {"OXYGEN", base->OXYGEN},
    {"WATER", base->WATER},
    {"TEMPERATURE", base->TEMPERATURE},
    {"HULL", base->HULL},
    {"ROBOT", base->ROBOT},
    {"ACTIVE_ROBOT", base->ACTIVE_ROBOT},
    {"REPAIRED", base->REPAIRED},
    {"FAILDED_ACTION", base->FAILED_ACTION},
    {"SCORE", base->SCORE}
    };

    
    // actually write to the output file
    if (items[0].value == false)
        fprintf(output, "%s %s\n", items[0].name, "FAILED");
    else
        fprintf(output, "%s %s\n", items[0].name, "SURVIVED");

    for (int i = 1; i < 12; i++)
    {
        fprintf(output, "%s %d\n", items[0].name, items[0].value);
    }

    
    // and close the file
    fclose(output);
    return PASSED;
}
