#ifndef SIM_H
#define SIM_H

#include <stdio.h>

#define true 1
#define false 0

typedef struct {
    int TIME;
    int POWER;
    int OXYGEN;
    int WATER;
    int TEMPERATURE;
    int HULL;
    int ROBOT;
    int ACTIVE_ROBOT;
    int REPAIRED;
    int FAILED_ACTION;
    int RESULT;
    int SCORE;
    // the above have to appear in the output
} BaseState;

typedef struct {
    // other env status
    int commu_lose;
    int oxy_leak;
    int sol_fault;
    int lab_close;
} env;


typedef enum {
    INVALID = -1,
    EXCEPTION,
    PASSED,
    INPUT_WRONG,
    INIT_WRONG,
    EVENTS_WRONG,
    ACTIONS_WRONG
} RaiseError;

int input(char *argv[], int index[]);
int input_with_reason(int argc, char *argv[], int index[], char reason[], size_t size);
int read_record(FILE *file, char buffer[], size_t size);
int init(BaseState *base, char *base_path);
int init_with_reason(BaseState *base, char *base_path, char reason[], size_t size);
int events(BaseState *base, char *events_path, env *environment);
int actions(BaseState *base, char *actions_path, env *environment);
int run_turns(BaseState *base, env *environment, const char *events_path, const char *actions_path);
int run_turns_with_reason(BaseState *base, env *environment, const char *events_path,
                          const char *actions_path, char reason[], size_t size);
void update_state(BaseState *base, env environment);
void game_judge(BaseState *base);
int cal_score(BaseState *base);
int output(BaseState *base, char *output_path);

#endif
