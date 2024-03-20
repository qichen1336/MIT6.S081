#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"

int main(int argc, char const *argv[])
{
    char buf[1024];
    char *myargs[MAXARG];
    int current_char_static = 0;
    int current_str_static = 0;
    printf("cmd is %s\n",argv[0]);
    printf("argc is %d",argc);
    myargs[current_str_static++] = buf + current_char_static;
    for (int i = 1; i < argc; i++)
    {
        for (int j = 0; argv[i][j] != 0; j++)
        {
            buf[current_char_static++] = argv[i][j];
        }
        buf[current_char_static++] = 0;
        myargs[current_str_static++] = buf + current_char_static;
    }

    char myc;
    int current_str = current_str_static;
    int current_char = current_char_static;

    while (read(0, &myc, 1))
    {
        if (myc == ' ')
        {
            buf[current_char++] = '\0';
            myargs[current_str++] = buf + current_char;
        }
        else if (myc == '\n')
        {
            buf[current_char++] = '\0';
            buf[current_char] = '\0';
            myargs[current_str] = buf + current_char;
            current_str = current_str_static;
            current_char = current_char_static;
            if (fork() == 0)
            {
                exec(myargs[0], myargs);
                exit(0);
            }
            else
            {
                wait(0);
            }
        }
        else
        {
            buf[current_char++] = myc;
        }
    }
    return 0;
}
