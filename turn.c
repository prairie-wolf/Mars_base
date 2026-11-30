#include "sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// read the count and the single record for this stage
static int read_turn(char *path, char record[256], int wrong)
{
    FILE *file = fopen(path, "r");
    if (file == NULL) {return wrong;}

    char buffer[256];
    int status = wrong;
    if (read_record(file, buffer, sizeof buffer) == PASSED)
    {
        char *end;
        long count = strtol(buffer, &end, 10);
        if (*end == '\0')
        {
            // to be refined
            if (count != 1) {status = INPUT_WRONG;}
            else if (read_record(file, record, 256) == PASSED &&
                     read_record(file, buffer, sizeof buffer) == EXCEPTION)
                status = PASSED;
        }
    }

    fclose(file);
    return status;
}

int events(BaseState *base, char *events_path, env *environment)
{
    char record[256];
    int status = read_turn(events_path, record, EVENTS_WRONG);
    if (status != PASSED) {return status;}

    // read the event name, then apply its changes
    char *name = strtok(record, " ");
    if (strcmp(name, "SOLAR_FAULT") == 0)
        environment->sol_fault = true;
    else if (strcmp(name, "OXYGEN_LEAK") == 0)
        environment->oxy_leak = true;
    else if (strcmp(name, "COMMUNICATION_LOSS") == 0)
        environment->commu_lose = true;
    else if (strcmp(name, "DUST_STORM") != 0 && strcmp(name, "WATER_CONTAMINATION") != 0 &&
             strcmp(name, "METEOR_STRIKE") != 0)
        return EVENTS_WRONG;

    int pairs = 0;
    while ((name = strtok(NULL, " ")) != NULL)
    {
        char *value = strtok(NULL, " ");
        if (value == NULL || pairs == 3) {return EVENTS_WRONG;}

        int *resource;
        if (strcmp(name, "POWER") == 0)
            resource = &base->POWER;
        else if (strcmp(name, "OXYGEN") == 0)
            resource = &base->OXYGEN;
        else if (strcmp(name, "WATER") == 0)
            resource = &base->WATER;
        else if (strcmp(name, "TEMPERATURE") == 0)
            resource = &base->TEMPERATURE;
        else if (strcmp(name, "HULL") == 0)
            resource = &base->HULL;
        else
            return EVENTS_WRONG;

        char *end;
        long number = strtol(value, &end, 10);
        if (*end != '\0')
            return EVENTS_WRONG;
        *resource += (int)number;
        pairs++;
    }
    if (pairs == 0) {return EVENTS_WRONG;}
    return PASSED;
}

int actions(BaseState *base, char *actions_path, env *environment)
{
    char record[256];
    int status = read_turn(actions_path, record, ACTIONS_WRONG);
    if (status != PASSED) {return status;}

    char name[16], target[16], suffix;
    int parts = sscanf(record, "%15s %15s %c", name, target, &suffix);
    if (parts == 1 && strcmp(name, "WAIT") == 0) {return PASSED;}
    if (parts != 2) {return ACTIONS_WRONG;}

    if (strcmp(name, "ACTIVATE") == 0 && strcmp(target, "ROBOT") == 0)
    {
        if (base->ROBOT > 0 && !base->ACTIVE_ROBOT)
            base->ACTIVE_ROBOT = true;
        else
            base->FAILED_ACTION++;
    }
    else if (strcmp(name, "REPAIR") == 0)
    {
        int *fault;
        if (strcmp(target, "SOLAR") == 0)
            fault = &environment->sol_fault;
        else if (strcmp(target, "OXYGEN") == 0)
            fault = &environment->oxy_leak;
        else
            return ACTIONS_WRONG;

        if (*fault && base->ACTIVE_ROBOT && base->POWER >= 10)
        {
            base->POWER -= 10;
            *fault = false;
            base->REPAIRED++;
        }
        else
            base->FAILED_ACTION++;
    }
    else if (strcmp(name, "RESTART") == 0 && strcmp(target, "COMMUNICATION") == 0)
    {
        if (environment->commu_lose && base->POWER >= 5)
        {
            base->POWER -= 5;
            environment->commu_lose = false;
        }
        else
            base->FAILED_ACTION++;
    }
    else if (strcmp(name, "SHUTDOWN") == 0 && strcmp(target, "LAB") == 0)
    {
        if (!environment->lab_close)
            environment->lab_close = true;
        else
            base->FAILED_ACTION++;
    }
    else
        return ACTIONS_WRONG;

    return PASSED;
}
