#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
void do_son(int *fd){
    close(fd[1]);
    int current;
    read(fd[0], &current, 4);
    printf("prime %d\n",current);
    int new_num;
    int is_fork = 0;
    while (read(fd[0],&new_num,4)){
       if (new_num%current!=0) {is_fork =1;break;}
    }
    if(is_fork){
        int fd1[2];
        pipe(fd1);
        if (fork()==0){
            do_son(fd1);
        } else {
            close(fd1[0]);
            write(fd1[1],&new_num,4);
            while(read(fd[0],&new_num,4)){
                if(new_num%current!=0) write(fd1[1],&new_num,4);
            }
            close(fd1[1]);
            wait(0);
        }
    }
    close(fd[0]);
}

int main(int argc, char const *argv[])
{
    int fd[2];
    pipe(fd);
    if (fork() == 0){
        do_son(fd);
    } else{
        close(fd[0]);
        for(int number =2;number<=35;number++) write(fd[1],&number,4);
        close(fd[1]);
        wait(0);
    }
    return 0;
}
