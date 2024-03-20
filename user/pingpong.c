#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char const *argv[])
{
    if(argc > 1){
    fprintf(2, "Usage: pingpong int...\n");
    exit(1);
    }
    int pipe_f2c[2];
    int pipe_c2f[2];
    pipe(pipe_c2f);pipe(pipe_f2c);
    int pid =  fork();
    
    if(pid ==0){
        close(pipe_f2c[1]);
        close(pipe_c2f[0]);
        char p;
        int readnum = read(pipe_f2c[0], (void *)&p ,1);
        close(pipe_f2c[0]);
        if (readnum==1){
            printf("%d: received ping\n",getpid());
            write(pipe_c2f[1], "p",1);
            close(pipe_c2f[1]);
        }
    } else {
        close(pipe_f2c[0]);
        close(pipe_c2f[1]);
        write(pipe_f2c[1],"p",1);
        close(pipe_f2c[1]);
        char p;
        int readnum = read(pipe_c2f[0],(void *)&p,1);
        close(pipe_c2f[0]);
        if (readnum==1){
            printf("%d: received pong\n",getpid());
        }
    }
}