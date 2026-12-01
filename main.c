#include <stdio.h>
#include "sim.h"

static int input_error(char *output_path, const char *reason, int status)
{
    if (output_path != NULL)
    {
        FILE *file = fopen(output_path, "w");
        if (file != NULL)
        {
            int written = fprintf(file, "RESULT ERROR\nREASON %s\n", reason);
            if (fclose(file) == 0 && written >= 0) {return status;}
        }
        fprintf(stderr, "Could not write error result to '%s'\n", output_path);
    }
    fprintf(stderr, "%s\n", reason);
    return status;
}

int main(int argc, char *argv[])
{
// module: legal input
    // 0: base, 1: events, 2: actions, 3, output
    int argv_index[4];
    char reason[256];
    int status = input_with_reason(argc, argv, argv_index, reason, sizeof reason);
    char *output_path = argv_index[3] ? argv[argv_index[3] + 1] : NULL;
    if (status != PASSED) {return input_error(output_path, reason, status);}

    
// module: initialization
    BaseState base = {0};
    env environment = {false};
    status = init_with_reason(&base, argv[argv_index[0] + 1], reason, sizeof reason);
    if (status != PASSED) {return input_error(output_path, reason, status);}

    //by now, the program should have a valid inital base state
    

// module: run the event and action scripts
    status = run_turns_with_reason(&base, &environment, argv[argv_index[1] + 1],
                                   argv[argv_index[2] + 1], reason, sizeof reason);
    if (status != PASSED) {return input_error(output_path, reason, status);}


// module: calculate the score
    base.SCORE = cal_score(&base);


// module: print the result
    if (output(&base, output_path) != PASSED)
    {
        fprintf(stderr, "Could not write result to '%s'\n", output_path);
        return 1;
    }
    return 0;
}
