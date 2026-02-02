#include "header.h"

int pid;
extern char prompt[];


void handler(int signum)
{

    if(signum == SIGINT)
    {

        write(1, "\n", 1);
    }
    else if(signum == SIGTSTP)
    {
        if(pid ==0)
        write(1, "\n", 1);
        else
        {
            char original_cmd[50];
            strcpy(original_cmd, input_string);

                    if(ind < 10)
                    {
                        arr[ind].spid = pid;  // store stopped job
                        strncpy(arr[ind].name, original_cmd, 14);
                        arr[ind].name[14] = '\0';
                        ind++;
                        printf("\nStopped: %s [%d]\n", original_cmd, pid);
                    }
        }

    }

    else if(signum == SIGCHLD)
    {
        waitpid(-1, &status, WNOHANG);
    }

}

void scan_input(char* prompt, char* input_string)
{
    // register signal handlers for Ctrl+C, Ctrl+Z and child termination

    signal(SIGINT, handler);
    signal(SIGTSTP, handler);
    signal(SIGCHLD, handler);

    // load external commands from file
    extract_external_commands(ext_cmd);   
    // infinite loop to keep shell running

    while(1)
    {

        printf("%s ", prompt);
        fgets(input_string, 50, stdin);
        input_string[strlen(input_string) - 1] = '\0';
      //  printf("%d\n",strlen(input_string));

        //PS1
        if(strlen(input_string) == 0)
            continue;
        if(strncmp(input_string, "PS1=", 4) == 0)
        {
            if(input_string[4] != ' ')
            {
                strcpy(prompt, input_string + 4);
                continue;
            }
            else
            {
                printf("Command '%s' not found, but can be installed with:\n", input_string);
                printf("sudo snap install hello              # version 2.10, or\n");
                printf("sudo apt  install hello              # version 2.10-3\n");
                printf("sudo apt  install hello-traditional  # version 2.10-6\n");
                printf("See 'snap info hello' for additional versions.\n");
                return;
            }
        }


        // extract command name from input
        char* cmd = get_command(input_string);

        // check whether command is builtin, external or invalid
        int type = check_command_type(cmd);
        if(type == BUILTIN)
        {
            //internal logic
            execute_internal_commands(input_string);
        }
        else if(type == EXTERNAL)
        {


            // create child process for external command
            pid = fork();
            if(pid == 0)
            {

                // child process restores default signal behavior
                signal(SIGINT, SIG_DFL);
                signal(SIGTSTP, SIG_DFL);
                //signal(SIGCHLD, SIG_DFL);
                execute_external_commands(input_string);
                exit(0);
            }
            else
            {
                waitpid(pid, &status, WUNTRACED);
		pid = 0;
                // Check if child was stopped
//                if (WIFSTOPPED(status))
  //              {
   //             }
            }

        }
        else if(type == NO_COMMAND)
        {
              printf("%s: command not found\n", cmd);
        }

        memset(input_string,'\0',strlen(input_string));
    }
}
