#include "header.h"

char* ext_cmd[153];
 char prompt[25] = "minishell$: ";
 char input_string[50];
 int status;
 struct stop arr[5];
int ind = 0;

int main()
{
    system("clear");
    extract_external_commands(ext_cmd);
    scan_input(prompt, input_string);


    return 0;
}
