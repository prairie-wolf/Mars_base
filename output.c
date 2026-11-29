#include <stdio.h>

int output(BaseState *base, char *output_path)
{
    // open the file
    char full_path[20];
    snprintf(full_path, sizeof *full_path, "tests/%s", output_path);
    FILE *output = fopen(full_path, "w");
    if (output == NULL)
        return EXCEPTION;

    // write to it
    struct
    {
    char *name;
    int *ptr;
    } items[12] =
    {
    TIME,
    POWER,
    OXYGEN,
    WATER,
    TEMPERATURE,
    HULL,
    ROBOT,
    ACTIVE_ROBOT,
    REPAIRED,
    FAILDED_ACTION,
    RESULT,
    SCORE
    };

    for (int i = 0; i < 12; i++)
    {
        snpri
    }
