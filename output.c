#include <stdio.h>
#include "sim.h"

// till this phase, we can guarantee our 'base' data won't go wrong because of the check step before it
int output(BaseState *base, char *output_path)
{
    // open the file
    FILE *output = fopen(output_path, "w");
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
    {"FAILED_ACTION", base->FAILED_ACTION},
    {"SCORE", base->SCORE}
    };

    
    // actually write to the output file
    if (items[0].value == false)
        fprintf(output, "%s %s\n", items[0].name, "FAILED");
    else
        fprintf(output, "%s %s\n", items[0].name, "SURVIVED");

    for (int i = 1; i < 12; i++)
    {
        fprintf(output, "%s %d\n", items[i].name, items[i].value);
    }

    
    // and close the file
    int write_failed = ferror(output);
    if (fclose(output) != 0 || write_failed)
        return EXCEPTION;
    return PASSED;
}
