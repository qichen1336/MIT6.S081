#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"

void search(char *path, const char *file_name)
{
    // 遍历目录下的文件和 且 递归所有的非 .. . 的目录！
    int fd;
    if ((fd = open(path, O_RDONLY)) < 0)
    {
        fprintf(2, "find: cannot open %s\n", path);
        return;
    }
    struct dirent de;
    struct stat st;
    char * pointer = path + strlen(path);
    *pointer++ = '/';
    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      if(de.inum == 0) continue;
      if (strcmp(de.name, ".")==0 || strcmp(de.name,"..")==0) continue;
      memcpy(pointer, de.name, DIRSIZ);
      if(stat(path, &st) < 0){
        printf("find: cannot stat %s\n", path);
        continue;
      }
      if (st.type ==1){
        search(path,file_name);
      } else if (st.type ==2)
      {
          if(strcmp(de.name,file_name)==0) printf("%s\n",path);
      }
    }
}

int main(int argc, char const *argv[])
{
    if (argc < 3)
    {
        printf("Usage: find arg1 arg2 ...");
        exit(1);
    }
    struct stat st;
    for (int i = 0; i < argc - 2; i++)
    { // 保证这里进去的是目录
        stat(argv[i + 1], &st);
        if (st.type != 1)
        {
            printf("%s not a dir", argv[i + 1]);
            exit(1);
        }
    }
    char path[512];
    for (int i = 0; i < argc - 2; i++)
    {
        memcpy(path, argv[i + 1], strlen(argv[i + 1]));
        search(path, argv[argc - 1]);
    }
    return 0;
}
