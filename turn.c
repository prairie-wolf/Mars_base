#include "sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// main calls run_turns_with_reason to load both scripts, check every command, then run the turns.
// events and actions are single-turn entry points that use the same command handlers.
enum {max_turns = 72, record_size = 256};

static int read_count(FILE *file, int *count, int wrong, char reason[], size_t size)
{
    const char *kind = wrong == EVENTS_WRONG ? "Event" : "Action";
    char record[record_size];
    int status = read_record(file, record, sizeof record);
    if (status == EXCEPTION)
    {
        snprintf(reason, size, "%s count is missing", kind);
        return wrong;
    }
    if (status != PASSED)
    {
        snprintf(reason, size, "Could not read %s count", kind);
        return wrong;
    }

    char *end;
    long number = strtol(record, &end, 10);
    if (*end != '\0')
    {
        snprintf(reason, size, "%s count needs an integer, got %s", kind, record);
        return wrong;
    }
    if (number < 1 || number > max_turns)
    {
        snprintf(reason, size, "%s count must be 1 to %d, got %s", kind, max_turns, record);
        return INPUT_WRONG;
    }
    *count = (int)number;
    return PASSED;
}


static int read_turn(char *path, char record[record_size], int wrong)
{
    FILE *file = fopen(path, "r");
    if (file == NULL) {return wrong;}

    char extra[record_size];
    int count;
    int status = read_count(file, &count, wrong, NULL, 0);
    if (status == PASSED)
    {
        if (count != 1) {status = INPUT_WRONG;}
        else if (read_record(file, record, record_size) != PASSED ||
                 read_record(file, extra, sizeof extra) != EXCEPTION)
            status = wrong;
    }

    fclose(file);
    return status;
}


static int process_event(BaseState *base, char record[record_size], env *environment, int apply,
                         int turn, char reason[], size_t size)
{
    // solar, oxygen and communication faults persist until an action clears them.
    // the other three events change only the resources named in this record.
    char *name = strtok(record, " ");
    int *fault = NULL;
    if (strcmp(name, "SOLAR_FAULT") == 0)
        fault = &environment->sol_fault;
    else if (strcmp(name, "OXYGEN_LEAK") == 0)
        fault = &environment->oxy_leak;
    else if (strcmp(name, "COMMUNICATION_LOSS") == 0)
        fault = &environment->commu_lose;
    else if (strcmp(name, "DUST_STORM") != 0 && strcmp(name, "WATER_CONTAMINATION") != 0 &&
             strcmp(name, "METEOR_STRIKE") != 0)
    {
        snprintf(reason, size, "Event %d: unknown event %s", turn, name);
        return EVENTS_WRONG;
    }
    if (apply && fault != NULL)
        *fault = true;

    int pairs = 0;
    while ((name = strtok(NULL, " ")) != NULL)
    {
        char *value = strtok(NULL, " ");
        if (pairs == 3)
        {
            snprintf(reason, size, "Event %d: at most 3 resource changes are allowed", turn);
            return EVENTS_WRONG;
        }
        if (value == NULL)
        {
            snprintf(reason, size, "Event %d: missing change for %s", turn, name);
            return EVENTS_WRONG;
        }

        // select the base field for this pair so every resource uses the same delta parser.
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
        {
            snprintf(reason, size, "Event %d: unknown resource %s", turn, name);
            return EVENTS_WRONG;
        }

        char *end;
        long number = strtol(value, &end, 10);
        if (*end != '\0')
        {
            snprintf(reason, size, "Event %d: %s needs an integer change, got %s", turn, name, value);
            return EVENTS_WRONG;
        }
        if (apply)
            *resource += (int)number;
        pairs++;
    }
    if (pairs == 0)
    {
        snprintf(reason, size, "Event %d: at least one resource change is required", turn);
        return EVENTS_WRONG;
    }
    return PASSED;
}


static int process_action(BaseState *base, const char record[record_size], env *environment, int apply,
                          int turn, char reason[], size_t size)
{
    // WAIT stands alone. every other command needs exactly one target.
    char name[16], target[16], suffix;
    int parts = sscanf(record, "%15s %15s %c", name, target, &suffix);
    if (parts == 1 && strcmp(name, "WAIT") == 0) {return PASSED;}
    if (parts != 2)
    {
        snprintf(reason, size, "Action %d: invalid command '%s'", turn, record);
        return ACTIONS_WRONG;
    }

    // both passes reject unknown commands. only execution checks the current base state.
    // a valid command with an unmet condition counts as a failed action and the turn continues.
    if (strcmp(name, "ACTIVATE") == 0 && strcmp(target, "ROBOT") == 0)
    {
        // an available robot can be activated once and stays active across turns.
        if (!apply) {return PASSED;}
        if (base->ROBOT > 0 && !base->ACTIVE_ROBOT)
            base->ACTIVE_ROBOT = true;
        else
            base->FAILED_ACTION++;
    }
    else if (strcmp(name, "REPAIR") == 0)
    {
        // select the same fault flag set by the event. an active robot spends 10 power to clear it.
        int *fault;
        if (strcmp(target, "SOLAR") == 0)
            fault = &environment->sol_fault;
        else if (strcmp(target, "OXYGEN") == 0)
            fault = &environment->oxy_leak;
        else
        {
            snprintf(reason, size, "Action %d: unknown repair target %s", turn, target);
            return ACTIONS_WRONG;
        }

        if (!apply) {return PASSED;}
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
        // restoring lost communication costs 5 power and does not require a robot.
        if (!apply) {return PASSED;}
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
        // closing the lab changes resource use starting with this turn's settlement.
        if (!apply) {return PASSED;}
        if (!environment->lab_close)
            environment->lab_close = true;
        else
            base->FAILED_ACTION++;
    }
    else
    {
        snprintf(reason, size, "Action %d: unknown command '%s'", turn, record);
        return ACTIONS_WRONG;
    }

    return PASSED;
}


int events(BaseState *base, char *events_path, env *environment)
{
    char record[record_size];
    int status = read_turn(events_path, record, EVENTS_WRONG);
    if (status != PASSED) {return status;}
    return process_event(base, record, environment, true, 1, NULL, 0);
}


int actions(BaseState *base, char *actions_path, env *environment)
{
    char record[record_size];
    int status = read_turn(actions_path, record, ACTIONS_WRONG);
    if (status != PASSED) {return status;}
    return process_action(base, record, environment, true, 1, NULL, 0);
}


static int read_script_records(FILE *file, char records[][record_size], int count, int wrong,
                               char reason[], size_t size)
{
    const char *kind = wrong == EVENTS_WRONG ? "Event" : "Action";
    for (int i = 0; i < count; i++)
    {
        int status = read_record(file, records[i], record_size);
        if (status == EXCEPTION)
        {
            snprintf(reason, size, "%s file declares %d records but contains %d", kind, count, i);
            return wrong;
        }
        if (status != PASSED)
        {
            snprintf(reason, size, "Could not read %s record %d", kind, i + 1);
            return wrong;
        }
    }

    // after the declared records, only end of input is valid. read_record skips blank lines.
    char extra[record_size];
    int status = read_record(file, extra, sizeof extra);
    if (status == EXCEPTION) {return PASSED;}
    if (status == PASSED)
        snprintf(reason, size, "%s file declares %d records but has an extra record at %d", kind, count, count + 1);
    else
        snprintf(reason, size, "Could not read %s record %d", kind, count + 1);
    return wrong;
}


// matching counts let the runner pair each event with the action at the same array index.
static int load_turns(FILE *events_file, FILE *actions_file,
                      char event_records[][record_size], char action_records[][record_size], int *count,
                      char reason[], size_t size)
{
    int action_count;
    int status = read_count(events_file, count, EVENTS_WRONG, reason, size);
    if (status != PASSED) {return status;}
    status = read_count(actions_file, &action_count, ACTIONS_WRONG, reason, size);
    if (status != PASSED) {return status;}
    if (*count != action_count)
    {
        snprintf(reason, size, "Action count %d does not match event count %d", action_count, *count);
        return INPUT_WRONG;
    }

    status = read_script_records(events_file, event_records, *count, EVENTS_WRONG, reason, size);
    if (status != PASSED) {return status;}
    return read_script_records(actions_file, action_records, *count, ACTIONS_WRONG, reason, size);
}

int run_turns(BaseState *base, env *environment, const char *events_path, const char *actions_path)
{
    return run_turns_with_reason(base, environment, events_path, actions_path, NULL, 0);
}

int run_turns_with_reason(BaseState *base, env *environment, const char *events_path,
                          const char *actions_path, char reason[], size_t size)
{
    FILE *events_file = fopen(events_path, "r");
    if (events_file == NULL)
    {
        snprintf(reason, size, "Could not open events file '%s'", events_path);
        return EVENTS_WRONG;
    }
    FILE *actions_file = fopen(actions_path, "r");
    if (actions_file == NULL)
    {
        snprintf(reason, size, "Could not open actions file '%s'", actions_path);
        fclose(events_file);
        return ACTIONS_WRONG;
    }

    char event_records[max_turns][record_size];
    char action_records[max_turns][record_size];
    int count;
    int status = load_turns(events_file, actions_file, event_records, action_records, &count, reason, size);
    fclose(events_file);
    fclose(actions_file);
    if (status != PASSED) {return status;}

    // validate even the turns the base might never reach. strtok splits the copy in place,
    // leaving the original event record intact for execution.
    for (int i = 0; i < count; i++)
    {
        char record[record_size];
        strcpy(record, event_records[i]);
        status = process_event(base, record, environment, false, i + 1, reason, size);
        if (status != PASSED) {return status;}
        status = process_action(base, action_records[i], environment, false, i + 1, reason, size);
        if (status != PASSED) {return status;}
    }

    // the action sees this turn's event effects. settle resources before checking survival.
    for (int i = 0; i < count; i++)
    {
        status = process_event(base, event_records[i], environment, true, i + 1, reason, size);
        if (status != PASSED) {return status;}
        status = process_action(base, action_records[i], environment, true, i + 1, reason, size);
        if (status != PASSED) {return status;}

        update_state(base, *environment);
        game_judge(base);
        if (!base->RESULT) {break;}
    }

    return PASSED;
}
