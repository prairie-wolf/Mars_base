// at this stage, we want at least to implement the minimal version that can run through one single time clip
#include <stdio.h>
#include "sim.h"

#define num_of_arg 9

static int input_error(char *output_path, const char *reason, int status)
{
    FILE *file = fopen(output_path, "w");
    if (file != NULL)
    {
        fprintf(file, "RESULT ERROR\nREASON %s\n", reason);
        fclose(file);
    }
    return status;
}

int main(int argc, char *argv[])
{
// module: legal input
    // handle the arguments that cli passing in
    if (argc != num_of_arg)
    {
        printf("Invalid command line arguments.\n");
        return INPUT_WRONG;
    }
 
    // 0: base, 1: events, 2: actions, 3, output
    // get a bunch of path names
    int argv_index[4];
    if (input(argv, argv_index) != PASSED)
    {
        return INPUT_WRONG;
    }

    
// module: initialization
    BaseState base = {0};
    env environment = {false};
    char *output_path = argv[argv_index[3] + 1];
    if (init(&base, argv[argv_index[0] + 1]) != PASSED) {return input_error(output_path, "Invalid base file", INIT_WRONG);}

    //by now, the program should have a valid inital base state
    

// module: apply the event
    int status = events(&base, argv[argv_index[1] + 1], &environment);
    if (status != PASSED) {return input_error(output_path, "Expected one valid event", status);}


// module: read actions
    status = actions(&base, argv[argv_index[2] + 1], &environment);
    if (status != PASSED) {return input_error(output_path, "Expected one valid action", status);}

    // interactive stage end, update the status


// module: update status
    update_state(&base, environment);


// module: decide the split fails or not
    game_judge(&base);


// module: calculate the score
    base.SCORE = cal_score(&base);


// module: print the result
    if (output(&base, output_path) != PASSED) {return 1;}
    return 0;
}
